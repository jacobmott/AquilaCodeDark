#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaDuelContact.h"
#include "Components/StaticMeshComponent.h"
#include "AquilaGameMode.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

class FAquilaPhasePassageFrames : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& Game;
    AAquilaFlightPawn& Pawn;
    APlayerController& Player;
    FString Folder, Pending;
    int32 Side = 0, Frame = 0;
    bool bControl = false, bCapturedControl = false;
    int32 Profile = 0;
    double ProfileSince = 0., Requested = 0., CrossTime = 0., HitTime = 0.;
    static constexpr float Step = 1.f / 60;

    void Advance(float Seconds = Step)
    {
        Game.Tick(Seconds);
        Pawn.RenderCampaign(Seconds);
    }

    bool Prepare()
    {
        Pawn.WatchTwinDuel(Side != 0, true);
        Pawn.RenderCampaign(0);
        auto& C = Game.Campaign;
        auto* Shell = Pawn.HullShieldRoots[Side].Get();
        auto* Skin = Cast<UStaticMeshComponent>(Shell->GetChildComponent(0));
        if (!Test.TestTrue(TEXT("Player launch shows one continuous carrier shield at the hull pivot"),
            Shell->IsVisible() && Shell->GetNumChildrenComponents()==1 && Skin && Skin->IsVisible() &&
            Skin->GetStaticMesh()==AquilaHulls::LoadShieldMesh(Side!=0) &&
            Skin->GetRelativeTransform().Equals(AquilaHulls::Layout(Side!=0).MeshToShip,.001) &&
            Shell->GetRelativeScale3D().Equals(FVector(AquilaHulls::ShieldScale),.001))) return false;
        Game.PhasePaths.Add(700, {FVector(0,0,1800), FVector(500,0,1800), Side!=0, true, false});
        Pawn.RenderCampaign(0);
        Test.TestTrue(TEXT("Flying past open space leaves the field quiet"), Pawn.PhaseRipples[Side].IsEmpty());
        Pawn.ReplayDuel();
        Pawn.RenderCampaign(0);
        Test.TestTrue(TEXT("Replay restores the powered hull shield and clears passage history"),
            Shell->IsVisible() && Pawn.PhaseRipples[Side].IsEmpty() && Pawn.Bursts.IsEmpty());

        uint64 Projectile = 0;
        FVector Crossing, Strike;
        for (int32 I = 0; I < 120*30; ++I)
        {
            Advance(1.f/120);
            if (!Projectile && !Pawn.PhaseRipples[Side].IsEmpty())
            {
                const auto& Ripple=Pawn.PhaseRipples[Side][0];
                Projectile=Ripple.RoundId;
                Crossing=Ripple.Point;
                CrossTime=C.BattleTime;
                const auto* Shot=C.Rounds.FindByPredicate([&](const auto& R){ return R.Id==Projectile; });
                if (!Test.TestTrue(TEXT("The automatic phase round keeps flying after its shield crossing"),
                    Shot && Shot->Ammo==EAquilaAmmo::Phase && !C.Impacts.ContainsByPredicate([&](const auto& H){ return H.RoundId==Projectile; }))) return false;
                const FRotator Facing(0,Side ? 180. : FMath::RadiansToDegrees(C.Heading),0);
                const FVector Dir=Facing.UnrotateVector(Shot->Velocity.GetSafeNormal());
                const auto& World=(Side ? Pawn.EnemyRoot : Pawn.ShipRoot)->GetComponentTransform();
                auto* Metal=Pawn.ClosedShieldHulls[Side] ? Pawn.ClosedShieldHulls[Side].Get() : Pawn.HullBodies[Side].Get();
                FHitResult Face;
                const FVector A=World.TransformPosition((Crossing-Dir*2.)/AquilaHulls::ShieldScale);
                const FVector B=World.TransformPosition((Crossing+Dir*2.)/AquilaHulls::ShieldScale);
                Test.TestTrue(TEXT("The crossing coincides with a triangle of the displayed shield"),
                    Metal->LineTraceComponent(Face,A,B,FCollisionQueryParams(NAME_None,true)) &&
                    (World.InverseTransformPosition(Face.ImpactPoint)*AquilaHulls::ShieldScale).Equals(Crossing,.15));
                Test.TestTrue(TEXT("Passage alone leaves shield charge and shot tally intact"),
                    (Side ? C.EnemyShield : C.Shield)==100. && C.DuelStats->Shots[1-Side].Hits==0);
            }
            if (!Projectile) continue;
            const auto* Hit = C.Impacts.FindByPredicate([&](const auto& H){ return H.RoundId==Projectile; });
            if (!Hit) continue;
            Strike = Hit->LocalContact * Pawn.ExteriorScale;
            HitTime = C.BattleTime;
            Test.TestTrue(TEXT("Only the subsequent turret contact breaks the barrel"), Hit->bHull && !Hit->bShield &&
                Hit->StruckBarrel!=INDEX_NONE && HitTime>CrossTime && (Side ? C.EnemyShield : C.Shield)==100.);
            break;
        }
        if (!Test.TestTrue(TEXT("Both ends of a real automatic shot were observed"), HitTime>CrossTime && CrossTime>0.)) return false;
        Test.AddInfo(FString::Printf(TEXT("Phase passage %s | entry %.4f | barrel %.4f | charge 100 | separation %.2f"),
            Side ? TEXT("Glacier") : TEXT("Delta"), CrossTime, HitTime, FVector::Distance(Crossing,Strike)));

        Pawn.ReplayDuel();
        Pawn.RenderCampaign(0);
        Pawn.UpdateCamera();
        Player.PlayerCameraManager->UpdateCamera(0);
        const auto& Ship = (Side ? Pawn.EnemyRoot : Pawn.ShipRoot)->GetComponentTransform();
        int32 Width, Height;
        Player.GetViewportSize(Width, Height);
        for (const auto& Point : {Crossing, Strike})
        {
            FVector2D Pixel;
            Test.TestTrue(TEXT("The opening player camera includes both the crossing and the barrel"), Pawn.bFrameShieldPassage &&
                Player.ProjectWorldLocationToScreen(Ship.TransformPosition(Point),Pixel) &&
                Pixel.X > Width*.05 && Pixel.X < Width*.95 && Pixel.Y > Height*.05 && Pixel.Y < Height*.95);
        }
        while (C.BattleTime < CrossTime - .38) Advance();
        Player.PlayerCameraManager->SetGameCameraCutThisFrame();
        return true;
    }

public:
    FAquilaPhasePassageFrames(FAutomationTestBase& T, AAquilaGameMode& G, AAquilaFlightPawn& P, APlayerController& PC, FString Out)
        : Test(T), Game(G), Pawn(P), Player(PC), Folder(MoveTemp(Out))
    {
        Game.SetActorTickEnabled(false);
        Pawn.SetActorTickEnabled(false);
    }

    bool Update() override
    {
        if (!Pending.IsEmpty() && (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0))
        {
            if (FPlatformTime::Seconds()-Requested < 15.) return false;
            Test.AddError(TEXT("Shield passage capture timed out."));
            Side=2;
        }
        Pending.Reset();
        if (Side<2 && Profile<2)
        {
            const FString Ship=Side ? TEXT("glacier") : TEXT("delta");
            if (!ProfileSince)
            {
                if (Profile==0)
                {
                    Pawn.WatchTwinDuel(Side!=0,true);
                    Pawn.OrbitYaw=Side ? 103. : -77.;
                    Pawn.OrbitPitch=32.;
                    Pawn.OrbitDistance=1700.;
                    Pawn.FrameFreeView(Side ? Game.Campaign.EnemyPosition : Game.Campaign.ShipPosition);
                    Pawn.RenderCampaign(0);
                    Pawn.UpdateCamera();
                    Player.PlayerCameraManager->UpdateCamera(0);
                }
                else Pawn.HullShieldRoots[Side]->SetVisibility(false,true);
                ProfileSince=FPlatformTime::Seconds();
                return false;
            }
            if (FPlatformTime::Seconds()-ProfileSince<1.) return false;
            if (Profile==0)
            {
                auto* Skin=CastChecked<UStaticMeshComponent>(Pawn.HullShieldRoots[Side]->GetChildComponent(0));
                if (!Skin->GetSceneProxy() || Skin->IsPSOPrecaching())
                {
                    if (FPlatformTime::Seconds()-ProfileSince<20.) return false;
                    Test.AddError(TEXT("Carrier field did not finish rendering."));
                    return true;
                }
            }
            ProfileSince=0.;
            Player.PlayerCameraManager->SetGameCameraCutThisFrame();
            Pending=Folder / (Ship+(Profile==0 ? TEXT("-profile.png") : TEXT("-profile-off.png")));
            ++Profile;
            Requested=FPlatformTime::Seconds();
            FScreenshotRequest::RequestScreenshot(Pending,false,false);
            return false;
        }
        if (Side<2 && !Frame && !Prepare()) Side=2;
        if (Side>=2)
        {
            Pawn.SetActorTickEnabled(true);
            Game.SetActorTickEnabled(true);
            return true;
        }
        const FString Ship = Side ? TEXT("glacier") : TEXT("delta");
        if (bControl)
        {
            Pawn.HullShieldMaterials[Side]->SetVectorParameterValue(TEXT("PassAges"), FLinearColor::White);
            Pending = Folder / FString::Printf(TEXT("%s-control-%03d.png"), *Ship, Frame-1);
            bControl=false;
        }
        else
        {
            Advance();
            Player.PlayerCameraManager->UpdateCamera(0);
            const auto& Wakes = Pawn.PhaseRipples[Side];
            if (!bCapturedControl && !Wakes.IsEmpty() && Wakes[0].Age >= .11f && Wakes[0].Age < .11f+Step)
                bControl=bCapturedControl=true;
            Pending = Folder / FString::Printf(TEXT("%s-%03d.png"), *Ship, Frame++);
        }
        Requested = FPlatformTime::Seconds();
        FScreenshotRequest::RequestScreenshot(Pending, false, false);
        if (Game.Campaign.BattleTime > FMath::Max(CrossTime+.75,HitTime+.32))
        {
            ++Side;
            Frame=Profile=0;
            HitTime=CrossTime=0.;
            bControl=bCapturedControl=false;
        }
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaPhasePassageTest, "Aquila.Input.PhaseShieldPassage",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaPhasePassageTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    FString Folder;
    if (FParse::Value(FCommandLine::Get(),TEXT("AquilaPhaseFrames="),Folder))
    {
        Names.Add(TEXT("BothShips")); Commands.Add(TEXT("BothShips"));
    }
}
bool FAquilaPhasePassageTest::RunTest(const FString&)
{
    FString Folder;
    FParse::Value(FCommandLine::Get(),TEXT("AquilaPhaseFrames="),Folder);
    auto* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* Game = World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    auto* PC = World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn = PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    if (!TestTrue(TEXT("Isolated Windows simulator"), Game && Pawn && Game->Session()==EAquilaSession::Simulator &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")))) return false;
    IFileManager::Get().MakeDirectory(*Folder,true);
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaPhasePassageFrames(*this,*Game,*Pawn,*PC,Folder));
    return true;
}
#endif
