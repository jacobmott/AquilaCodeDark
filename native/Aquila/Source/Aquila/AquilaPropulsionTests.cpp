#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaPropulsion.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaDrivePhysicsTest,"Aquila.Combat.CarrierPropulsion",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAquilaDrivePhysicsTest::RunTest(const FString&)
{
    constexpr double Dt=1./120.;
    for (bool Glacier : {false,true})
    {
        const auto Ports=FAquilaDrive::Ports(Glacier);
        TestEqual(TEXT("Every installed engine has an output channel"),Ports.Num(),Glacier ? 13 : 12);
        FVector Position=FVector::ZeroVector;
        double Yaw=0.;
        FAquilaDrive Drive;
        auto Run=[&](const FAquilaHelmDemand& Demand,int32 Steps){
            for (int32 I=0; I<Steps; ++I) Drive.Step(Glacier,Demand,Dt,Position,Yaw);
        };
        Run({1,0,0},120);
        const auto AllAhead=Drive.Velocity;
        TestTrue(TEXT("Trimmed main engines accelerate ahead with no sideways drift or yaw"),
            AllAhead.X>200 && FMath::Abs(AllAhead.Y)<1.e-6 && FMath::Abs(Yaw)<1.e-8);
        Drive=FAquilaDrive(); Position=FVector::ZeroVector; Yaw=0.; Drive.DisabledPorts=1;
        Run({1,0,0},120);
        TestTrue(TEXT("Disabling one stern engine removes its force and leaves a real turning moment"),
            Drive.Output[0]==0 && Drive.Velocity.X<AllAhead.X && FMath::Abs(Drive.YawRate)>.0001);
        Drive=FAquilaDrive(); Position=FVector::ZeroVector; Yaw=0.;
        Run({0,0,1},120);
        const double Spin=Drive.YawRate;
        TestTrue(TEXT("Opposed side jets rotate a stationary hull without translating it"),Spin>.04 && Position.IsNearlyZero());
        Drive.Velocity=FVector(140,-25,0);
        const auto Initial=Position, Velocity=Drive.Velocity;
        const double StartYaw=Yaw;
        Drive.bPowered=false;
        Run({1,1,-1},1200);
        bool Dark=true;
        for (double Value : Drive.Output) Dark&=Value==0.;
        TestTrue(TEXT("Ten seconds without power preserve velocity and spin under a conflicting helm request"),
            Dark && Drive.Velocity.Equals(Velocity,1.e-8) && Position.Equals(Initial+10.*Velocity,1.e-6) &&
            FMath::Abs(FMath::FindDeltaAngleRadians(Yaw,StartYaw+10.*Spin))<1.e-7 && Drive.YawRate==Spin);
        Drive.bPowered=true;
        Run({0,0,-1},120);
        TestTrue(TEXT("The opposite couple arrests spin while preserving the ship's drift"),
            FMath::Abs(Drive.YawRate)<1.e-7 && Drive.Velocity.Equals(Velocity,1.e-7));
        Drive=FAquilaDrive(); Yaw=0.; Drive.Velocity=AllAhead;
        Run({-1,0,0},60);
        TestTrue(TEXT("Bow engines slow a forward-moving carrier over time"),Drive.Velocity.X>0 && Drive.Velocity.X<AllAhead.X);
        Run({-1,0,0},240);
        TestTrue(TEXT("Sustained braking can reverse the direction of travel"),Drive.Velocity.X<0 && FMath::Abs(Yaw)<1.e-7);
        Drive=FAquilaDrive(); Position=FVector::ZeroVector; Yaw=0.; Drive.DisabledPorts=(1u<<Ports.Num())-1u;
        Run({1,1,1},120);
        TestTrue(TEXT("A helm command alone cannot move or turn a hull"),Position.IsZero() && Yaw==0.);
    }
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

class FAquilaPropulsionFrames : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& Game;
    AAquilaFlightPawn& Pawn;
    APlayerController& Player;
    FString Folder, Pending;
    int32 Take=0, Frame=0;
    double Requested=0., WarmUntil=0.;
    FVector CutPosition, CutVelocity, GlacierAtCut, GlacierVelocityAtCut;
    double CutYaw=0., CutSpin=0.;
    FRotator CameraFacing;
    bool bPrepared=false, bGlacierBurn=false, bRestored=false, bShots=false;
    static constexpr float Dt=1.f/24.f;
    static constexpr int32 Cut=72, Restore=168, End=240;

    void RestoreTicks()
    {
        Pawn.SetActorTickEnabled(true);
        Game.SetActorTickEnabled(true);
    }
public:
    FAquilaPropulsionFrames(FAutomationTestBase& T,AAquilaGameMode& G,AAquilaFlightPawn& P,APlayerController& PC,FString Out)
        : Test(T),Game(G),Pawn(P),Player(PC),Folder(MoveTemp(Out))
    {
        Game.SetActorTickEnabled(false); Pawn.SetActorTickEnabled(false);
    }
    bool Update() override
    {
        if (!Pending.IsEmpty() && (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0))
        {
            if (FPlatformTime::Seconds()-Requested<25.) return false;
            Test.AddError(TEXT("Missing propulsion viewport frame.")); RestoreTicks(); return true;
        }
        Pending.Reset();
        if (Take==3) { RestoreTicks(); return true; }
        auto& C=Game.Campaign;
        if (!bPrepared)
        {
            if (!Test.TestTrue(TEXT("Normal Windows Simulator entry opens the moving fight at normal speed"),
                C.DuelStats && C.DuelStats->Flight && !Game.bFastDuel && !Game.bFittingOpen))
            { RestoreTicks(); return true; }
            Pawn.ReplayDuel();
            const auto Target=Take==0 ? EAquilaCameraTarget::Free : Take==1 ? EAquilaCameraTarget::Resolute : EAquilaCameraTarget::Sentinel;
            Pawn.FrameCarrierFlight(Target);
            Pawn.RenderCampaign(0.f);
            Player.PlayerCameraManager->UpdateCamera(0.);
            if (Take==0)
            {
                int32 Width=0, Height=0;
                Player.GetViewportSize(Width,Height);
                for (const auto& Hull : Pawn.HullBodies)
                {
                    const FBox Box=Hull->Bounds.GetBox();
                    for (int32 Corner=0; Corner<8; ++Corner)
                    {
                        const FVector Point(Corner&1 ? Box.Max.X : Box.Min.X,Corner&2 ? Box.Max.Y : Box.Min.Y,
                            Corner&4 ? Box.Max.Z : Box.Min.Z);
                        FVector2D Screen;
                        Test.TestTrue(TEXT("The opening wide shot contains both complete hulls"),
                            Player.ProjectWorldLocationToScreen(Point,Screen) && Screen.X>Width*.02 && Screen.X<Width*.98 &&
                            Screen.Y>Height*.02 && Screen.Y<Height*.98);
                    }
                }
            }
            CameraFacing=Pawn.ObserverRotation();
            Test.TestTrue(TEXT("Replay restores initial drift and power on both ships"),
                C.DuelStats->Flight->Drives[0].bPowered && C.DuelStats->Flight->Drives[1].bPowered &&
                FMath::IsNearlyEqual(C.DuelStats->Flight->Drives[0].Velocity.Size(),160.,1.e-6) && C.BattleTime==0.);
            WarmUntil=FPlatformTime::Seconds()+.5;
            bPrepared=true;
            return false;
        }
        if (FPlatformTime::Seconds()<WarmUntil) return false;
        auto& Flight=C.DuelStats->Flight.GetValue();
        auto& Delta=Flight.Drives[0];
        if (Frame==Cut)
        {
            CutPosition=C.ShipPosition; CutVelocity=Delta.Velocity;
            GlacierAtCut=C.EnemyPosition; GlacierVelocityAtCut=Flight.Drives[1].Velocity;
            CutYaw=C.Heading; CutSpin=Delta.YawRate;
            Test.TestTrue(TEXT("Both moving carriers have accelerated and turned under the helm"),
                CutVelocity.Size()>200. && C.ShipPosition.Size()>500. &&
                Flight.Drives[1].Velocity.Size()>200. && FMath::Abs(CutYaw)>.03 &&
                FMath::Abs(FMath::FindDeltaAngleRadians(UE_DOUBLE_PI,Flight.GlacierYaw))>.03);
            Pawn.ToggleDeltaDrive();
        }
        if (Frame==Restore)
        {
            Test.TestTrue(TEXT("Four seconds without power preserve Delta's drift, spin and coast position"),
                Delta.Velocity.Equals(CutVelocity,.00001) && FMath::IsNearlyEqual(CutSpin,Delta.YawRate,1.e-8) &&
                C.ShipPosition.Equals(CutPosition+4.*CutVelocity,.01) &&
                FMath::Abs(FMath::FindDeltaAngleRadians(C.Heading,CutYaw+4.*CutSpin))<.00001);
            const double Departure=FVector::Distance(GlacierAtCut+4.*GlacierVelocityAtCut,C.EnemyPosition);
            Test.TestTrue(TEXT("Glacier's working engines change its course independently while Delta coasts"),
                bGlacierBurn && Departure>100. && !C.EnemyPosition.Equals(GlacierAtCut,1.));
            Test.AddInfo(FString::Printf(TEXT("Glacier ended %.3f m from its unpowered course."),Departure));
            Test.AddInfo(FString::Printf(TEXT("Engine coast | speed %.3f m/s | distance %.3f m | spin %.3f deg/s | Glacier travel %.3f m"),
                CutVelocity.Size(),FVector::Distance(CutPosition,C.ShipPosition),FMath::RadiansToDegrees(CutSpin),FVector::Distance(GlacierAtCut,C.EnemyPosition)));
            Pawn.ToggleDeltaDrive();
        }
        Game.Tick(Dt);
        Pawn.UpdateCamera(); Pawn.RenderCampaign(Dt);
        Player.PlayerCameraManager->UpdateCamera(0.);
        bool Any[2]={};
        int32 Part=0;
        for (int32 Side=0; Side<2; ++Side)
        {
            const auto Ports=FAquilaDrive::Ports(Side!=0);
            for (int32 I=0; I<Ports.Num(); ++I,++Part)
            {
                const bool bFiring=Flight.Drives[Side].Output[I]>0.;
                Any[Side]|=bFiring;
                const bool bPresent=Pawn.EnginePlumes.IsValidIndex(Part) && Pawn.EnginePlumes[Part]->GetStaticMesh() &&
                    Pawn.EnginePlumes[Part]->GetVisibleFlag()==bFiring;
                if (!bPresent) { Test.AddError(TEXT("Viewport plume and its engine disagree.")); RestoreTicks(); return true; }
            }
        }
        if (Frame>=Cut && Frame<Restore)
        {
            if (Any[0]) { Test.AddError(TEXT("Delta produced exhaust without power.")); RestoreTicks(); return true; }
            bGlacierBurn|=Any[1];
        }
        if (Frame>=Restore) bRestored|=Any[0] && !Delta.Velocity.Equals(CutVelocity,.1);
        bShots|=!C.Rounds.IsEmpty();
        if (!Pawn.ObserverRotation().Equals(CameraFacing,.0001) ||
            (Take!=0 && !Pawn.ObserverOrigin.Equals(Take==1 ? C.ShipPosition : C.EnemyPosition,.001)))
        { Test.AddError(TEXT("The orbit did not maintain the player-selected orientation or target.")); RestoreTicks(); return true; }
        const TCHAR* View=Take==0 ? TEXT("wide") : Take==1 ? TEXT("delta") : TEXT("glacier");
        Pending=Folder/FString::Printf(TEXT("%s-%03d.png"),View,Frame);
        Requested=FPlatformTime::Seconds();
        FScreenshotRequest::RequestScreenshot(Pending,false,false);
        if (++Frame==(Take==2 ? Cut : End))
        {
            if (Take<2) Test.TestTrue(TEXT("Restoring Delta's engines changes its velocity again during the fight"),bRestored && bShots);
            Test.AddInfo(FString::Printf(TEXT("Engine view %s | frames %d | Delta yaw %.2f | Glacier yaw %.2f | shots %d"),
                View,Frame,C.HullFacing(false).Yaw,C.HullFacing(true).Yaw,int32(bShots)));
            Frame=0; bPrepared=false; bGlacierBurn=bRestored=bShots=false;
            ++Take;
        }
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaPropulsionPlayerTest,"Aquila.Input.CarrierPropulsion",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaPropulsionPlayerTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    FString Dir;
    if (FParse::Value(FCommandLine::Get(),TEXT("AquilaDriveFrames="),Dir))
    { Names.Add(TEXT("BothShips")); Commands.Add(TEXT("BothShips")); }
}
bool FAquilaPropulsionPlayerTest::RunTest(const FString&)
{
    FString Dir;
    FParse::Value(FCommandLine::Get(),TEXT("AquilaDriveFrames="),Dir);
    auto* W=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* G=W ? W->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    auto* PC=W ? W->GetFirstPlayerController() : nullptr;
    auto* P=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    if (!TestTrue(TEXT("Isolated Windows player world"),G && PC && P && G->Session()==EAquilaSession::Simulator)) return false;
    IFileManager::Get().MakeDirectory(*Dir,true);
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaPropulsionFrames(*this,*G,*P,*PC,Dir));
    return true;
}
#endif
