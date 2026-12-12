#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

class FWalkingOrbitPlaytest : public IAutomationLatentCommand
{
    using EView=AAquilaBoardingWalker::ESurveyView;
    enum class EStep { Start, Controls, Walk, Finish };
    FAutomationTestBase& Test;
    FString Frames,Pending;
    EStep Step=EStep::Start;
    FKey Held;
    uint64 AfterFrame=0;
    double Deadline=0.;
    bool Requested=false,Second=false,SawStride=false;
    int32 Waypoint=0,Samples=0;
    double LowestClearance=1000.,WorstHeading=0.;
    FRotator Chosen;
    TArray<FVector2D> Route;

    static void Key(APlayerController& PC,FKey Button,bool Down)
    {
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(Button,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
        PC.PlayerTick(1.f/60);
    }
    static void Tap(APlayerController& PC,FKey Button) { Key(PC,Button,true); Key(PC,Button,false); }
    static FMinimalViewInfo View(APlayerController& PC)
    {
        PC.PlayerCameraManager->UpdateCamera(0.f);
        return PC.PlayerCameraManager->GetCameraCacheView();
    }
    static FVector Focus(const AAquilaBoardingWalker& Walk) { return Walk.GetActorLocation()+FVector(0,0,37.); }
    void Move(APlayerController& PC,FKey NewKey)
    {
        if (NewKey==Held) return;
        if (Held.IsValid()) Key(PC,Held,false);
        Held=NewKey;
        if (Held.IsValid()) Key(PC,Held,true);
    }
    static void Turn(APlayerController& PC,AAquilaBoardingWalker& Walk,FKey Button,double Degrees)
    {
        Key(PC,Button,true);
        Walk.ReadSurveyTurn(PC,Degrees/120.,0.,0.);
        Key(PC,Button,false);
    }
    static void Aim(APlayerController& PC,AAquilaBoardingWalker& Walk,double Yaw,double Pitch)
    {
        const auto Before=View(PC).Rotation;
        const double Delta=FMath::FindDeltaAngleDegrees(Before.Yaw,Yaw);
        Turn(PC,Walk,Delta>=0.?EKeys::Left:EKeys::Right,FMath::Abs(Delta));
        Turn(PC,Walk,Pitch<Before.Pitch?EKeys::Up:EKeys::Down,FMath::Abs(Pitch-Before.Pitch));
    }
    void Capture(const AAquilaBoardingWalker& Walk,const TCHAR* Label)
    {
        Pending=Frames/(FString(Walk.IsDeltaTree()?TEXT("delta-"):TEXT("glacier-"))+Label+TEXT(".png"));
        AfterFrame=GFrameCounter+4;
        Requested=false;
    }
    bool Clear(APlayerController& PC,const AAquilaBoardingWalker& Walk)
    {
        const auto Camera=View(PC);
        const FVector Pivot=Focus(Walk);
        const FCollisionQueryParams Query(NAME_None,false,&Walk);
        const double Range=FVector::Dist(Camera.Location,Pivot);
        LowestClearance=FMath::Min(LowestClearance,Range);
        return Range<=Walk.WalkRange+.1 && FVector::DotProduct((Pivot-Camera.Location).GetSafeNormal(),Camera.Rotation.Vector())>.9999
            && !Walk.GetWorld()->SweepTestByChannel(Pivot,Camera.Location,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(15.f),Query);
    }
    void CheckControls(APlayerController& PC,AAquilaBoardingWalker& Walk)
    {
        const auto Start=View(PC);
        const FVector Feet=Walk.GetActorLocation();
        for (int32 I=0; I<12; ++I)
        {
            Turn(PC,Walk,EKeys::Left,30.);
            Test.TestTrue(TEXT("A full horizontal circle keeps the walking pivot centered and the lens clear"),Clear(PC,Walk));
        }
        Test.TestTrue(TEXT("A full turn returns to the same world heading and upright view"),
            View(PC).Rotation.Equals(Start.Rotation,.01) && Walk.GetActorLocation().Equals(Feet,.1));
        auto MouseTurn=[&](FKey Axis,float Motion)
        {
            const FRotator Before=View(PC).Rotation;
            PC.InputKey(FInputKeyEventArgs::CreateSimulated(Axis,IE_Axis,Motion));
            PC.PlayerTick(1.f/60);
            Walk.Tick(0.f);
            PC.PlayerTick(1.f/60);
            return (View(PC).Rotation-Before).GetNormalized();
        };
        const FRotator Left=MouseTurn(EKeys::MouseX,-12.f);
        Test.TestTrue(TEXT("A leftward mouse movement turns the walking view left around the character"),
            Left.Yaw<-.1 && FMath::IsNearlyZero(Left.Pitch,.01) && Clear(PC,Walk));
        const FRotator Right=MouseTurn(EKeys::MouseX,12.f);
        Test.TestTrue(TEXT("An equal rightward movement turns right and restores the original view"),
            Right.Yaw>.1 && View(PC).Rotation.Equals(Start.Rotation,.02) && View(PC).Location.Equals(Start.Location,.1));
        const FRotator Up=MouseTurn(EKeys::MouseY,12.f);
        Test.TestTrue(TEXT("Moving the mouse up raises the walking view while holding its heading and pivot"),
            Up.Pitch>.1 && FMath::IsNearlyZero(Up.Yaw,.01) && Clear(PC,Walk));
        const FRotator Down=MouseTurn(EKeys::MouseY,-12.f);
        Test.TestTrue(TEXT("An equal downward movement lowers the view and restores the starting angle and eye"),
            Down.Pitch<-.1 && View(PC).Rotation.Equals(Start.Rotation,.02) && View(PC).Location.Equals(Start.Location,.1));
        Test.TestTrue(TEXT("Mouse orbit leaves the standing character in place and facing down the ramp"),
            Walk.GetActorLocation().Equals(Feet,.1) && FMath::IsNearlyEqual(Walk.GetActorRotation().Yaw,90.,.2));
        Test.AddInfo(FString::Printf(TEXT("Walking mouse axes | %s | left %.3f | right %.3f | up %.3f | down %.3f deg"),
            Walk.IsDeltaTree()?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Left.Yaw,Right.Yaw,Up.Pitch,Down.Pitch));
        Tap(PC,EKeys::P);
        const auto First=View(PC);
        Test.TestTrue(TEXT("P returns to a clear first-person eye on the same spot"),
            Walk.SurveyView==EView::Personal && !Walk.GetMesh()->IsVisible() && First.Location.Equals(Walk.GetPawnViewLocation(),2.));
        Tap(PC,EKeys::F);
        Tap(PC,EKeys::P);
        Test.TestTrue(TEXT("The walking toggle leaves a seated passenger in the cabin"),Walk.IsAboardShuttle() && Walk.SurveyView==EView::Personal);
        Tap(PC,EKeys::F);
        Tap(PC,EKeys::P);
        Test.TestTrue(TEXT("Disembarking from the normal window seat permits the walking orbit"),!Walk.IsAboardShuttle() && Walk.SurveyView==EView::Walking);
        const auto Attached=View(PC);
        Tap(PC,EKeys::G);
        Test.TestTrue(TEXT("Detached flight starts at the walking eye"),Walk.SpectatorLook.IsValid() && View(PC).Location.Equals(Attached.Location,1.));
        Tap(PC,EKeys::G);
        Tap(PC,EKeys::Tab); Tap(PC,EKeys::Tab);
        Test.TestTrue(TEXT("Returning from free flight and the carrier restores the walker"),Walk.SurveyView==EView::Walking && !Walk.IsOutside());
        Tap(PC,EKeys::R);
        Tap(PC,EKeys::M);
        Tap(PC,EKeys::C);
        for (int32 I=0; I<10; ++I) Tap(PC,EKeys::MouseScrollUp);
        Test.TestTrue(TEXT("The wheel reaches the close walking range"),Walk.WalkRange==150.);
        for (int32 I=0; I<20; ++I) Tap(PC,EKeys::MouseScrollDown);
        Test.TestTrue(TEXT("The wheel reaches the wide walking range"),Walk.WalkRange==1000.);
        Chosen=View(PC).Rotation;
    }
public:
    FWalkingOrbitPlaytest(FAutomationTestBase& InTest,FString InFrames)
        : Test(InTest),Frames(MoveTemp(InFrames)),Deadline(FPlatformTime::Seconds()+155.) {}
    virtual bool Update() override
    {
        UGameViewportClient* VP=GEngine->GameViewport;
        auto* PC=VP && VP->GetWorld()?VP->GetWorld()->GetFirstPlayerController():nullptr;
        auto* Walk=PC?Cast<AAquilaBoardingWalker>(PC->GetPawn()):nullptr;
        if (FPlatformTime::Seconds()>Deadline)
        {
            Test.AddError(FString::Printf(TEXT("Walking route timed out at step %d, waypoint %d, position %s"),int32(Step),Waypoint,
                Walk?*Walk->GetActorLocation().ToString():TEXT("unavailable")));
            return true;
        }
        if (!Walk || !Walk->Bay || GFrameCounter<AfterFrame) return false;
        if (!Pending.IsEmpty())
        {
            if (!Requested) { FScreenshotRequest::RequestScreenshot(Pending,true,false); Requested=true; return false; }
            if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0) return false;
            Pending.Reset();
        }
        auto& Bay=*Walk->Bay;
        switch (Step)
        {
        case EStep::Start:
        {
            if (!Walk->bManualWalk)
            {
                Tap(*PC,EKeys::R);
                Tap(*PC,EKeys::M);
                AfterFrame=GFrameCounter+2;
                return false;
            }
            if (!Walk->GetCharacterMovement()->IsMovingOnGround()) return false;
            const auto Initial=View(*PC);
            if (!Test.TestTrue(TEXT("The real boarding pawn starts standing on Peregrine's ramp in third person"),
                Walk->SurveyView==EView::Walking && !Walk->IsAboardShuttle() && Walk->WalkIdle && Walk->WalkStride
                && Walk->GetMesh()->GetSkeletalMeshAsset() && Walk->GetMesh()->IsVisible()
                && FVector::Dist(Walk->GetActorLocation(),Bay.RampStart().GetLocation())<70.)) return true;
            Test.AddInfo(FString::Printf(TEXT("Walking start | %s | eye %.2f m | body %s"),Walk->IsDeltaTree()?TEXT("Delta Tree"):TEXT("Glacier Tongue"),
                FVector::Dist(Initial.Location,Focus(*Walk))/100.,*GetNameSafe(Walk->GetMesh()->GetSkeletalMeshAsset())));
            const double Door=Bay.HangarDoorY(),Stand=Door-137.;
            const double Lock=Walk->IsDeltaTree()?-42.:0.;
            Route={{0,Stand+50.},{38.,Stand+50.},{38.,Door-186.},{0,Door-186.},{0,Lock},{0,Walk->IsDeltaTree()?-72.:-18.},
                   {0,Door-186.},{38.,Door-186.},{38.,Stand+50.}};
            Waypoint=Samples=0; SawStride=false; WorstHeading=0.; LowestClearance=1000.;
            Capture(*Walk,TEXT("walking-ramp"));
            Step=EStep::Controls; break;
        }
        case EStep::Controls:
            CheckControls(*PC,*Walk);
            Step=EStep::Walk; break;
        case EStep::Walk:
        {
            const auto Current=View(*PC);
            if (!Clear(*PC,*Walk)) { Test.AddError(TEXT("Walking camera or lens entered scenery or lost its pivot")); return true; }
            ++Samples;
            WorstHeading=FMath::Max(WorstHeading,FMath::Abs(FMath::FindDeltaAngleDegrees(Chosen.Yaw,Current.Rotation.Yaw)));
            auto* Animation=Walk->GetMesh()->GetSingleNodeInstance();
            SawStride |= Animation && Animation->GetCurrentAsset()==Walk->WalkStride && Walk->GetVelocity().Size2D()>100.;
            const FVector Position=Walk->GetActorLocation()/100.;
            const FVector2D To=Route[Waypoint]-FVector2D(Position.X,Position.Y);
            if (To.Size()>1.1)
            {
                const FRotationMatrix Frame(FRotator(0.,Current.Rotation.Yaw,0.));
                const FVector Offset(To.X,To.Y,0.);
                const double Front=FVector::DotProduct(Offset,Frame.GetUnitAxis(EAxis::X));
                const double Side=FVector::DotProduct(Offset,Frame.GetUnitAxis(EAxis::Y));
                Move(*PC,FMath::Abs(Front)>=FMath::Abs(Side) ? (Front>=0.?EKeys::W:EKeys::S) : (Side>=0.?EKeys::D:EKeys::A));
                break;
            }
            Move(*PC,FKey());
            if (Waypoint==1)
            {
                Aim(*PC,*Walk,0.,-10.);
                Chosen=View(*PC).Rotation;
                Capture(*Walk,TEXT("walking-side"));
            }
            if (Waypoint==4)
            {
                Aim(*PC,*Walk,0.,0.);
                const double Wall=FVector::Dist(Focus(*Walk),View(*PC).Location)/100.;
                Aim(*PC,*Walk,-90.,-78.);
                const double Roof=FVector::Dist(Focus(*Walk),View(*PC).Location)/100.;
                Test.TestTrue(TEXT("The real airlock wall and overhead stop the lens while preserving the selected zoom"),
                    Wall<9.9 && Roof<9.9 && Walk->WalkRange==1000. && Clear(*PC,*Walk));
                Test.AddInfo(FString::Printf(TEXT("Airlock clearance | %s | wall %.3f m | roof %.3f m | selected %.2f m"),
                    Walk->IsDeltaTree()?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Wall,Roof,Walk->WalkRange/100.));
                // The return uses S down this same narrow passage, aligned with the door.
                Aim(*PC,*Walk,-90.,-7.);
                Chosen=View(*PC).Rotation;
                Capture(*Walk,TEXT("walking-airlock"));
            }
            if (Waypoint==5)
            {
                Test.TestTrue(TEXT("WASD walked the observer down the ramp and through the crew airlock"),Walk->CompletedBoardingRoute());
                Capture(*Walk,TEXT("walking-interior"));
            }
            if (++Waypoint==Route.Num()) Step=EStep::Finish;
            break;
        }
        case EStep::Finish:
            Test.TestTrue(TEXT("The walking body animates and the world heading holds through turns, stops and doorways"),
                SawStride && Samples>40 && WorstHeading<.02);
            Test.TestTrue(TEXT("Returning to the open deck restores the player's clear 10 m zoom"),
                FMath::IsNearlyEqual(FVector::Dist(Focus(*Walk),View(*PC).Location),1000.,1.));
            Test.AddInfo(FString::Printf(TEXT("Walking route | %s | %d poses | minimum range %.3f m | worst heading drift %.5f deg | walk animation %d"),
                Walk->IsDeltaTree()?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Samples,LowestClearance/100.,WorstHeading,int32(SawStride)));
            if (Second) return true;
            Second=true; Tap(*PC,EKeys::N); Step=EStep::Start;
            AfterFrame=GFrameCounter+5;
            break;
        }
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaWalkingOrbitTest,"Aquila.Boarding.WalkingOrbit",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaWalkingOrbitTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    FString Frames,Start;
    const auto* Args=FCommandLine::Get();
    if (FParse::Param(Args,TEXT("AquilaHangar")) && FParse::Param(Args,TEXT("AquilaReviewCameraInput"))
        && FParse::Value(Args,TEXT("AquilaBoardingStart="),Start) && Start==TEXT("Walk")
        && FParse::Value(Args,TEXT("AquilaReviewFrames="),Frames))
    { Names.Add(TEXT("BothCarriers")); Commands.Add(Frames); }
}
bool FAquilaWalkingOrbitTest::RunTest(const FString& Frames)
{
    IFileManager::Get().MakeDirectory(*Frames,true);
    ADD_LATENT_AUTOMATION_COMMAND(FWalkingOrbitPlaytest(*this,Frames));
    return true;
}
#endif
