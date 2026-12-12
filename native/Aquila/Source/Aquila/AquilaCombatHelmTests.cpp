#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaSimulation.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaCombatHelmTest,"Aquila.Combat.CarrierHelm",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaCombatHelmTest::RunTest(const FString&)
{
    using enum EAquilaHelmIntent;
    constexpr double Dt=1./120.;
    for (bool Glacier : {false,true})
    {
        const int32 Side=int32(Glacier);
        FAquilaDuelLoadout Fit;
        Fit.ForShip(Glacier).Rack.Emplace().Stock.Add({6,EAquilaWeapon::TwinTurrets});
        Fit.ForShip(!Glacier).Rack.Emplace();
        FAquilaCampaign C;
        C.BeginDuel(Fit,true);
        C.Guns[Side].Deployment=1.;
        const FVector Start=Glacier ? C.EnemyPosition : C.ShipPosition;
        FVector& Target=Glacier ? C.ShipPosition : C.EnemyPosition;
        const double StartBearing=Glacier ? 150. : 100.;
        Target=Start+C.HullFacing(Glacier).RotateVector(FRotator(0,StartBearing,0).Vector())*35000.;
        C.Guns[Side].Clock[0]=0.;
        C.FireBattery(Glacier,FVector::ZeroVector,35000.,Dt);
        const auto& Sight=C.DuelStats->HelmReports[Side].Guns[6];
        if (!TestTrue(TEXT("The fitted twin starts with both barrels physically covered"),
            Sight.At>=0. && !Sight.bClear && C.Rounds.IsEmpty())) continue;
        auto& Flight=C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition);
        for (auto& D : Flight.Drives) D.Velocity=FVector::ZeroVector;
        Flight.Drives[1-Side].bPowered=false;
        C.Step(Dt);
        TestEqual(TEXT("An actual refused shot makes its own helm seek clearance"),Flight.Helms[Side].Intent,ClearView);
        for (int32 I=0; I<30*120 && !C.Guns[Side].LastMuzzleTime.Contains(6); ++I) C.Step(Dt);
        const double Travel=FVector::Distance(Start,Glacier ? C.EnemyPosition : C.ShipPosition);
        const double ShotTime=C.BattleTime;
        TestTrue(TEXT("Under engine power the same intact gun gains a view and fires"),
            C.Guns[Side].LastMuzzleTime.Contains(6) && Travel>1. && C.DuelStats->HelmReports[Side].Guns[6].bClear);
        C.Advance(.25); C.Advance(.25);
        TestTrue(TEXT("The helm releases its clearance order when the gun reports a usable view"),
            Flight.Helms[Side].Intent!=ClearView);
        AddInfo(FString::Printf(TEXT("Helm clearance %s | bearing %.0f | shot %.3f | travel %.1f"),
            Glacier ? TEXT("Glacier") : TEXT("Delta"),StartBearing,ShotTime,Travel));
    }

    FAquilaDuelLoadout Fit;
    Fit.Resolute.Rack.Emplace().Stock.Add({6,EAquilaWeapon::KineticCannon,EAquilaAmmo::Phase});
    Fit.Sentinel.Rack.Emplace().Stock.Add({6,EAquilaWeapon::TwinTurrets});
    FAquilaCampaign C;
    C.BeginDuel(Fit,true);
    C.EnemyPosition=FVector(35000,0,0);
    auto& Flight=C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition);
    Flight.Drives[0].Velocity=Flight.Drives[1].Velocity=FVector::ZeroVector;
    C.Guns[1].Receivers.FindOrAdd(0); // A defect that this helm has never observed.
    C.StepCarrierFlight(Dt,true);
    TestEqual(TEXT("No public contact means no enemy opening"),Flight.Helms[0].Intent,KeepRange);
    C.DuelStats->HelmReports[1].ExposedTurret={EAquilaHullSide::Starboard,6,C.BattleTime};
    Flight.Helms[0].NextReview=0.;
    Flight.Drives[1].bPowered=false;
    for (int32 I=0; I<8*120; ++I) { C.StepCarrierFlight(Dt,true); C.BattleTime+=Dt; }
    const FVector Exposed=C.HullFacing(true).RotateVector(FVector::RightVector);
    const double Reached=Exposed|(C.ShipPosition-C.EnemyPosition).GetSafeNormal2D();
    TestTrue(TEXT("The helm physically circles farther onto the marked side of the other hull"),
        Flight.Helms[0].Intent==SeekOpening && Reached>.08);
    AddInfo(FString::Printf(TEXT("Helm marked flank | alignment 0.000 to %.3f | seconds 8"),Reached));
    C.EditDuelShip(false,[](FAquilaShipLoadout& Ship){ Ship.Rack->Stock[0].Ammo=EAquilaAmmo::Standard; });
    C.BattleTime+=.6; C.StepCarrierFlight(Dt,true);
    TestEqual(TEXT("A live shield closes the opening to weapons that cannot bypass it"),Flight.Helms[0].Intent,KeepRange);
    C.EnemyShield=0.; C.BattleTime+=.6; C.StepCarrierFlight(Dt,true);
    TestEqual(TEXT("With the shield down the observed opening becomes usable"),Flight.Helms[0].Intent,SeekOpening);
    C.Order=EAquilaOrder::Hold; C.StepCarrierFlight(Dt,true);
    TestEqual(TEXT("A hold order immediately overrides an opportunity"),Flight.Helms[0].Intent,Hold);
    C.Order=EAquilaOrder::Withdraw; C.StepCarrierFlight(Dt,true);
    TestEqual(TEXT("Withdrawal also takes precedence"),Flight.Helms[0].Intent,Withdraw);
    C.Order=EAquilaOrder::CombatRange; C.BattleTime+=16.; C.StepCarrierFlight(Dt,true);
    TestEqual(TEXT("A stale sighting expires"),Flight.Helms[0].Intent,KeepRange);
    C.StepCarrierFlight(Dt,false);
    TestEqual(TEXT("Combat ending abandons the active maneuver"),Flight.Helms[0].Intent,Coast);

    FAquilaCampaign Stock;
    Stock.BeginDuel(FAquilaDuelLoadout::Carriers(),true);
    auto& DefaultFlight=Stock.DuelStats->Flight.Emplace(Stock.ShipPosition,Stock.EnemyPosition);
    FString FirstReason[2];
    double FirstTime[2]={};
    for (int32 I=0; I<30*120 && Stock.bBattle; ++I)
    {
        Stock.Step(Dt);
        for (int32 Side=0; Side<2; ++Side)
        {
            const auto& Helm=DefaultFlight.Helms[Side];
            if (FirstReason[Side].IsEmpty() && (Helm.Intent==ClearView || Helm.Intent==Shelter || Helm.Intent==SeekOpening))
            { FirstReason[Side]=Helm.Description(); FirstTime[Side]=Stock.BattleTime; }
        }
        if (!FirstReason[0].IsEmpty() && !FirstReason[1].IsEmpty()) break;
    }
    TestTrue(TEXT("Both ordinary full-fit helms react to live combat without a staged hit or player order"),
        !FirstReason[0].IsEmpty() && !FirstReason[1].IsEmpty());
    AddInfo(FString::Printf(TEXT("Helm stock duel | Delta %.3f %s | Glacier %.3f %s"),
        FirstTime[0],*FirstReason[0],FirstTime[1],*FirstReason[1]));
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

class FAquilaCombatHelmFrames : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& Game;
    AAquilaFlightPawn& Pawn;
    APlayerController& Player;
    FString Folder, Pending;
    int32 Take=0, Frame=0;
    double Requested=0., Warm=0., HitTime=0., StartExposure=0., LeastExposure=1.;
    FVector Start, LocalSide;
    bool Prepared=false, Opposed=false, BothBurned=false;
    static constexpr float Dt=1.f/24.f;

    double Exposure() const
    {
        const auto& C=Game.Campaign;
        const auto Toward=(Take==1 ? C.ShipPosition-C.EnemyPosition : C.EnemyPosition-C.ShipPosition).GetSafeNormal2D();
        return C.HullFacing(Take==1).RotateVector(LocalSide)|Toward;
    }
    bool Prepare()
    {
        using enum EAquilaHullSide;
        auto& C=Game.Campaign;
        Pawn.WatchTwinDuel(Take==1,false,EAquilaTwinAim::Casing);
        const auto& Seen=C.DuelStats->HelmReports[Take];
        bool PhysicalHit=false;
        for (int32 I=0; I<18*24; ++I)
        {
            Game.Tick(Dt);
            PhysicalHit=C.Impacts.ContainsByPredicate([this](const FAquilaImpact& H) {
                return int32(H.bTargetEnemy)==Take && H.StruckMount==6 && H.ReceiverContact==EAquilaReceiverContact::Casing &&
                    H.bHull && !H.bBlocked && !H.bShield;
            });
            if (PhysicalHit) break;
            if (Seen.ExposedTurret.Mount!=INDEX_NONE)
            { Test.AddError(TEXT("An enemy opening appeared before a real turret contact.")); return false; }
        }
        if (!Test.TestTrue(TEXT("A real casing strike through the live shield exposes the fitted twin"),
            PhysicalHit && Seen.ExposedTurret.Mount==6 && (Take==1 ? C.EnemyShield : C.Shield)>0.)) return false;
        switch (Seen.ExposedTurret.Side)
        {
        case Bow: LocalSide=FVector::ForwardVector; break;
        case Stern: LocalSide=-FVector::ForwardVector; break;
        case Port: LocalSide=-FVector::RightVector; break;
        case Starboard: LocalSide=FVector::RightVector; break;
        default: Test.AddError(TEXT("Turret contact has no exposed hull side.")); return false;
        }
        const uint64 Shot=C.DuelStats->NextRoundId, Impact=C.LastImpactSerial;
        const int32 InFlight=C.Rounds.Num();
        HitTime=C.BattleTime;
        Start=Take==1 ? C.EnemyPosition : C.ShipPosition;
        const double Hull=Take==1 ? C.EnemyHull : C.Hull;
        StartExposure=LeastExposure=Exposure();
        Pawn.ReleaseDuelHelms();
        if (!Test.TestTrue(TEXT("Watch moving duel keeps the live exchange and releases both ships from rest"),
            C.DuelStats->Flight && Seen.ExposedTurret.Mount==6 && C.BattleTime==HitTime &&
            C.DuelStats->NextRoundId==Shot && C.LastImpactSerial==Impact && C.Rounds.Num()==InFlight &&
            (Take==1 ? C.EnemyHull : C.Hull)==Hull && !Game.bFastDuel && !Game.bPaused &&
            C.DuelStats->Flight->Drives[0].Velocity.IsZero() && C.DuelStats->Flight->Drives[1].Velocity.IsZero())) return false;
        Pawn.UpdateCamera(); Pawn.RenderCampaign(0.f); Player.PlayerCameraManager->UpdateCamera(0.f);
        Player.PlayerCameraManager->SetGameCameraCutThisFrame();
        int32 Width, Height;
        Player.GetViewportSize(Width,Height);
        for (const auto& Body : Pawn.HullBodies)
        {
            const FBox Box=Body->Bounds.GetBox();
            for (int32 Corner=0; Corner<8; ++Corner)
            {
                const FVector P(Corner&1 ? Box.Max.X : Box.Min.X, Corner&2 ? Box.Max.Y : Box.Min.Y,
                    Corner&4 ? Box.Max.Z : Box.Min.Z);
                FVector2D Pixels;
                Test.TestTrue(TEXT("Both opening hulls fit above the live helm panel"),
                    Player.ProjectWorldLocationToScreen(P,Pixels) && Pixels.X>Width*.02 && Pixels.X<Width*.98 &&
                    Pixels.Y>Height*.02 && Pixels.Y<Height*.68);
            }
        }
        Warm=FPlatformTime::Seconds()+.5;
        Opposed=BothBurned=false;
        return true;
    }
    bool Finish()
    {
        Game.SetActorTickEnabled(true); Pawn.SetActorTickEnabled(true);
        return true;
    }
public:
    FAquilaCombatHelmFrames(FAutomationTestBase& T,AAquilaGameMode& G,AAquilaFlightPawn& P,APlayerController& PC,FString Out)
        : Test(T), Game(G), Pawn(P), Player(PC), Folder(MoveTemp(Out))
    { Game.SetActorTickEnabled(false); Pawn.SetActorTickEnabled(false); }
    bool Update() override
    {
        if (!Pending.IsEmpty() && (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0))
        {
            if (FPlatformTime::Seconds()-Requested<25.) return false;
            Test.AddError(TEXT("Missing Windows helm viewport frame.")); return Finish();
        }
        if (Take==2) return Finish();
        if (!Prepared)
        {
            if (!Prepare()) return Finish();
            Prepared=true;
            return false;
        }
        if (FPlatformTime::Seconds()<Warm) return false;
        using enum EAquilaHelmIntent;
        Game.Tick(Dt); Pawn.UpdateCamera(); Pawn.RenderCampaign(Dt); Player.PlayerCameraManager->UpdateCamera(0.f);
        const auto& C=Game.Campaign;
        const auto& Flight=C.DuelStats->Flight.GetValue();
        const auto& Guard=Flight.Helms[Take];
        const auto& Chase=Flight.Helms[1-Take];
        Opposed|=Guard.Intent==Shelter && Chase.Intent==SeekOpening && Guard.Mount==6 && Chase.Mount==6;
        auto Burning=[](const FAquilaDrive& Drive) { for (double Power : Drive.Output) if (Power>0.) return true; return false; };
        BothBurned|=Burning(Flight.Drives[Take]) && Burning(Flight.Drives[1-Take]);
        LeastExposure=FMath::Min(LeastExposure,Exposure());
        const TCHAR* Ship=Take ? TEXT("glacier") : TEXT("delta");
        Pending=Folder/FString::Printf(TEXT("%s-%03d.png"),Ship,Frame);
        Requested=FPlatformTime::Seconds();
        FScreenshotRequest::RequestScreenshot(Pending,true,false);
        if (++Frame==144)
        {
            const double Travel=FVector::Distance(Start,Take==1 ? C.EnemyPosition : C.ShipPosition);
            Test.TestTrue(TEXT("Two independent helms take opposing roles over the same observed working turret"),Opposed);
            Test.TestTrue(TEXT("The defending hull turns its exposed side away under engine force"),
                BothBurned && StartExposure-LeastExposure>.08 && Travel>100.);
            Test.AddInfo(FString::Printf(TEXT("Combat helm %s | contact %.3f | exposure %.3f to %.3f | travel %.1f m | defender %s | attacker %s"),
                Ship,HitTime,StartExposure,LeastExposure,Travel,*Guard.Description(),*Chase.Description()));
            ++Take; Frame=0; Prepared=false;
        }
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaCombatHelmPlayerTest,"Aquila.Input.CarrierHelm",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaCombatHelmPlayerTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    FString Dir;
    if (FParse::Value(FCommandLine::Get(),TEXT("AquilaHelmFrames="),Dir))
    { Names.Add(TEXT("BothShips")); Commands.Add(TEXT("BothShips")); }
}
bool FAquilaCombatHelmPlayerTest::RunTest(const FString&)
{
    FString Dir;
    FParse::Value(FCommandLine::Get(),TEXT("AquilaHelmFrames="),Dir);
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* G=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* P=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    if (!TestTrue(TEXT("Isolated Windows combat simulator"),G && PC && P && G->Session()==EAquilaSession::Simulator)) return false;
    IFileManager::Get().MakeDirectory(*Dir,true);
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaCombatHelmFrames(*this,*G,*P,*PC,Dir));
    return true;
}
#endif
