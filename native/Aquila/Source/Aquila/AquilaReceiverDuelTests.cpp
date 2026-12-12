#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaGunRig.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

class FAquilaReceiverDuelFrames : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& Game;
    AAquilaFlightPawn& Pawn;
    APlayerController& Player;
    FString Folder, Pending;
    int32 Take=0, Frame=0, ArcFrame=INDEX_NONE;
    bool bPrepared=false, bControl=false, bCapturedControls=false, bProbe;
    double HitTime=0., Requested=0., WarmUntil=0.;
    FVector FirstCamera;
    FRotator FirstRotation;
    static constexpr float Step=1.f/24.f;
    bool Glacier() const { return Take>=2; }
    bool Power() const { return (Take&1)!=0; }
    FString Name() const { return FString(Glacier() ? TEXT("glacier-") : TEXT("delta-"))+(Power() ? TEXT("power") : TEXT("casing")); }
    UAquilaGunRig* WatchedRig() const
    {
        const auto* Ptr=Pawn.MountedRigs[int32(Glacier())].FindByPredicate([](const auto& Rig){ return Rig.IsValid() && Rig->Gun.Mount==6; });
        return Ptr ? Ptr->Get() : nullptr;
    }

    bool Prepare()
    {
        const int32 Side=int32(Glacier()), Neighbor=Glacier() ? 16 : 19;
        const auto Aim=Power() ? EAquilaTwinAim::Power : EAquilaTwinAim::Casing;
        Pawn.WatchTwinDuel(Glacier(),false,Aim);
        auto& C=Game.Campaign;
        const auto* Gun=C.DuelTwin(Glacier());
        if (!Test.TestTrue(TEXT("Both player presets open the watched twin at normal speed in the ordinary duel"),
            Gun && Gun->Mount==6 && Pawn.WatchingReceiver() && !C.TrialSupply && !Game.bPaused && !Game.bFastDuel)) return false;
        if (!Power()) { FirstCamera=Pawn.ObserverOrigin; FirstRotation=Pawn.ObserverRotation(); }
        else Test.TestTrue(TEXT("Both exchanges share the opening camera position and orientation"),
            Pawn.ObserverOrigin.Equals(FirstCamera,.001) && Pawn.ObserverRotation().Equals(FirstRotation,.001));
        const auto& Cycle=C.Guns[Side];
        auto Times=[&](int32 Mount){
            const auto* T=Cycle.LastMuzzleTime.Find(Mount);
            return T ? *T : FVector2D(-1.,-1.);
        };
        TSet<uint64> Incoming;
        uint64 LastHit=0;
        HitTime=0.;
        FVector2D AtHit(-1.,-1.);
        for (int32 I=0;I<24*24;++I)
        {
            Game.Tick(Step);
            for (const auto& R:C.Rounds)
                if (R.bEnemy!=Glacier() && R.Ammo==EAquilaAmmo::Phase && R.bMeshFlight) Incoming.Add(R.Id);
            for (const auto& H:C.Impacts)
            {
                if (H.bTargetEnemy!=Glacier() || H.Serial<=LastHit) continue;
                LastHit=H.Serial;
                if (HitTime || H.ReceiverContact==EAquilaReceiverContact::None) continue;
                HitTime=C.BattleTime;
                AtHit=Times(6);
                Test.TestTrue(TEXT("The traveling round opens the twin through the live shield"),
                    Incoming.Contains(H.RoundId) && H.bHull && !H.bBlocked && !H.bShield && H.StruckMount==6 &&
                    H.StruckBarrel==INDEX_NONE && (Glacier() ? C.EnemyShield : C.Shield)==100.);
                Test.TestEqual(TEXT("The path inside the shell determines the affected part"),H.ReceiverContact,
                    Power() ? EAquilaReceiverContact::Power : EAquilaReceiverContact::Casing);
            }
            if (HitTime>0. && C.BattleTime>HitTime+4.5) break;
        }
        const auto* D=Cycle.Receivers.Find(C.DuelStats->TwinItem[Side]);
        const auto After=Times(6), Other=Times(Neighbor);
        Test.AddInfo(FString::Printf(TEXT("Receiver duel %s | contact %.4f | watched before %.4f %.4f | watched after %.4f %.4f | neighbor after %.4f %.4f | clock %.4f"),
            *Name(),HitTime,AtHit.X,AtHit.Y,After.X,After.Y,Other.X,Other.Y,C.BattleTime));
        if (!Test.TestTrue(TEXT("An ordinary shot physically breached the watched housing"),HitTime>0. && D)) return false;
        Test.TestEqual(TEXT("The opening belongs only to a breached turret that can still fire"),
            C.DuelStats->HelmReports[Side].ExposedTurret.Mount,Power() ? INDEX_NONE : 6);
        Test.TestTrue(TEXT("The sibling gun stays healthy and both of its barrels keep firing"),
            Cycle.Receivers.Num()==1 && Other.X>HitTime+.3 && Other.Y>HitTime+.3);
        Test.TestTrue(TEXT("Both watched barrels fired before the strike"),AtHit.X>=0. && AtHit.Y>=0.);
        Test.TestTrue(TEXT("Only the power hit silences both intact barrels"),
            Cycle.BrokenBarrels[C.DuelStats->TwinItem[Side]]==0 && (Power() ?
                D->PowerLostAt>=0. && After.Equals(AtHit,.0001) : D->PowerLostAt<0. && After.X>HitTime+.3 && After.Y>HitTime+.3));
        Pawn.ReplayDuel();
        Pawn.RenderCampaign(0);
        Test.TestTrue(TEXT("Replay keeps the chosen shot and camera and clears component damage"),
            C.DuelStats->TwinAim==Aim && Cycle.Receivers.IsEmpty() && C.BattleTime==0. &&
            Pawn.ObserverOrigin.Equals(FirstCamera,.001) && Pawn.ObserverRotation().Equals(FirstRotation,.001));
        if (bProbe) return true;
        while (C.BattleTime<HitTime-1.25) { Game.Tick(Step); Pawn.RenderCampaign(Step); }
        Pawn.UpdateCamera();
        Player.PlayerCameraManager->UpdateCamera(0);
        Player.PlayerCameraManager->SetGameCameraCutThisFrame();
        int32 W,H;
        Player.GetViewportSize(W,H);
        int32 Visible=0;
        for (const auto& Rig:Pawn.MountedRigs[Side])
        {
            if (!Rig.IsValid() || (Rig->Gun.Mount!=6 && Rig->Gun.Mount!=Neighbor)) continue;
            FVector2D Pixel;
            if (Player.ProjectWorldLocationToScreen(Rig->Head->GetComponentLocation(),Pixel))
            {
                Test.AddInfo(FString::Printf(TEXT("Receiver framing %s mount %d | %.1f %.1f | %d %d"),*Name(),Rig->Gun.Mount,Pixel.X,Pixel.Y,W,H));
                if (Pixel.X>W*.08 && Pixel.X<W*.92 && Pixel.Y>H*.12 && Pixel.Y<H*.68) ++Visible;
            }
        }
        Test.TestEqual(TEXT("The player can see both mount centers from the opening camera"),Visible,2);
        WarmUntil=FPlatformTime::Seconds()+.65;
        return true;
    }

    void Capture(const FString& File,bool bHud=false)
    {
        Pending=Folder/File;
        Requested=FPlatformTime::Seconds();
        FScreenshotRequest::RequestScreenshot(Pending,bHud,false);
    }

public:
    FAquilaReceiverDuelFrames(FAutomationTestBase& T,AAquilaGameMode& G,AAquilaFlightPawn& P,APlayerController& PC,FString Out)
        : Test(T),Game(G),Pawn(P),Player(PC),Folder(MoveTemp(Out)),bProbe(FParse::Param(FCommandLine::Get(),TEXT("AquilaReceiverProbe")))
    {
        Game.SetActorTickEnabled(false);
        Pawn.SetActorTickEnabled(false);
    }
    bool Update() override
    {
        if (!Pending.IsEmpty() && (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0))
        {
            if (FPlatformTime::Seconds()-Requested<20.) return false;
            Test.AddError(TEXT("Native receiver capture timed out."));
            Take=4;
        }
        Pending.Reset();
        if (Take==4) { Pawn.SetActorTickEnabled(true); Game.SetActorTickEnabled(true); return true; }
        if (!bPrepared)
        {
            if (!Prepare() || bProbe) { ++Take; return false; }
            bPrepared=true;
            return false;
        }
        if (FPlatformTime::Seconds()<WarmUntil) return false;
        if (!bCapturedControls && Power())
        {
            bCapturedControls=true;
            Capture(Name()+TEXT("-controls.png"),true);
            return false;
        }
        auto* Rig=WatchedRig();
        if (bControl)
        {
            for (const auto& Arc:Rig->PowerArcs) Arc->SetVisibility(false);
            bControl=false;
            Capture(Name()+TEXT("-arcs-off.png"));
            return false;
        }
        Game.Tick(Step);
        Pawn.RenderCampaign(Step);
        Player.PlayerCameraManager->UpdateCamera(0);
        const auto& C=Game.Campaign;
        if (C.BattleTime>=HitTime+.1 && Frame%12==0)
        {
            Test.TestTrue(TEXT("The open shell and exposed cell follow the fitted turret in the game viewport"),
                Rig && Rig->OpenReceiver && Rig->Head->GetStaticMesh()==Rig->OpenReceiver && Rig->PowerCell && Rig->PowerCell->IsVisible());
            if (!Power() && Rig) Test.TestFalse(TEXT("The casing-only hole produces no electrical discharge"),
                Rig->PowerArcs.ContainsByPredicate([](const auto& S){ return S->GetVisibleFlag(); }));
        }
        if (Power() && ArcFrame==INDEX_NONE && Rig && C.BattleTime>=HitTime+1. &&
            Rig->PowerArcs.ContainsByPredicate([](const auto& S){ return S->IsVisible(); }))
        {
            ArcFrame=Frame;
            bControl=true;
            Test.AddInfo(FString::Printf(TEXT("Receiver arc frame %s | %d"),*Name(),Frame));
        }
        Capture(FString::Printf(TEXT("%s-%03d.png"),*Name(),Frame++));
        if (Frame>=144)
        {
            if (Power()) Test.TestTrue(TEXT("The power strike lights the exposed terminal"),ArcFrame!=INDEX_NONE);
            ++Take;
            bPrepared=bCapturedControls=false;
            Frame=0; ArcFrame=INDEX_NONE;
        }
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaReceiverDuelTest,"Aquila.Input.ReceiverDuel",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaReceiverDuelTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    FString Folder;
    if (FParse::Value(FCommandLine::Get(),TEXT("AquilaReceiverFrames="),Folder))
    { Names.Add(TEXT("BothShips")); Commands.Add(TEXT("BothShips")); }
}
bool FAquilaReceiverDuelTest::RunTest(const FString&)
{
    FString Folder;
    FParse::Value(FCommandLine::Get(),TEXT("AquilaReceiverFrames="),Folder);
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* G=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* P=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    if (!TestTrue(TEXT("The isolated player launch opens Glacier's power case directly"),G && PC && P && P->WatchingReceiver() &&
        P->WatchedTwinOnGlacier.Get(false) && G->Campaign.DuelStats->TwinAim==EAquilaTwinAim::Power &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")))) return false;
    IFileManager::Get().MakeDirectory(*Folder,true);
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaReceiverDuelFrames(*this,*G,*P,*PC,Folder));
    return true;
}
#endif
