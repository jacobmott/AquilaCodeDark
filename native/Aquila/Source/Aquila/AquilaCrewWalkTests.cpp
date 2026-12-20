#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

class FCrewWalkPlaytest : public IAutomationLatentCommand
{
    enum class EStep { Start, RampWalk, OnDuty, PadWalk, Manual, Resume };
    FAutomationTestBase& Test;
    FString Frames,Pending;
    EStep Step=EStep::Start;
    TWeakObjectPtr<AWorldSettings> Settings;
    float PreviousRate=1.;
    double Deadline=0.,Until=0.,Distance=0.,PeakStep=0.;
    FRotator Chosen;
    FQuat PreviousWheel=FQuat::Identity;
    FVector Previous,Station,FreeEye;
    bool SawAisle=false,SawWheelTurn=false,LastShip=false;

    static void Key(APlayerController& PC,FKey K,bool Down)
    {
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
        PC.PlayerTick(1.f/60);
    }
    static void Tap(APlayerController& PC,FKey K) { Key(PC,K,true); Key(PC,K,false); }
    static FMinimalViewInfo View(APlayerController& PC)
    {
        PC.PlayerCameraManager->UpdateCamera(0.f);
        return PC.PlayerCameraManager->GetCameraCacheView();
    }
    void Photo(const AAquilaBoardingWalker& Walk,const TCHAR* Name)
    {
        Pending=Frames/(FString(Walk.IsDeltaTree()?TEXT("delta-"):TEXT("glacier-"))+Name+TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(Pending,true,false);
    }
public:
    FCrewWalkPlaytest(FAutomationTestBase& T,FString F):Test(T),Frames(MoveTemp(F)),Deadline(FPlatformTime::Seconds()+90.) {}
    virtual ~FCrewWalkPlaytest() { if (Settings.IsValid()) Settings->SetTimeDilation(PreviousRate); }
    virtual bool Update() override
    {
        auto* VP=GEngine?GEngine->GameViewport.Get():nullptr;
        auto* PC=VP && VP->GetWorld()?VP->GetWorld()->GetFirstPlayerController():nullptr;
        auto* Walk=PC?Cast<AAquilaBoardingWalker>(PC->GetPawn()):nullptr;
        if (FPlatformTime::Seconds()>Deadline)
        {
            Test.AddError(FString::Printf(TEXT("Crew walk timed out at stage %d, location %s, %d remaining waypoints, %d manual marks"),
                int32(Step),Walk?*Walk->GetActorLocation().ToString():TEXT("unknown"),Walk?Walk->CrewWaypoints.Num():0,
                Walk?Walk->ManualFootsteps.Num():0));
            return true;
        }
        if (!Walk || !Walk->Bay || !PC->PlayerCameraManager) return false;
        if (!Pending.IsEmpty())
        {
            if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0) return false;
            Pending.Reset();
        }
        const bool Delta=Walk->IsDeltaTree();
        const TCHAR* Ship=Delta?TEXT("Delta Tree"):TEXT("Glacier Tongue");
        const FVector Here=Walk->GetActorLocation();
        const FVector Goal(0.,Delta?-7200.:-1800.,Here.Z);
        const double Now=Walk->GetWorld()->GetTimeSeconds();
        switch (Step)
        {
        case EStep::Start:
            if (!Settings.IsValid())
            {
                Settings=Walk->GetWorld()->GetWorldSettings();
                PreviousRate=Settings->TimeDilation;
                Settings->SetTimeDilation(4.);
            }
            Walk->ResetRamp();
            Previous=Walk->GetActorLocation();
            Chosen=View(*PC).Rotation;
            Test.TestTrue(TEXT("Ordinary ramp start assigns a destination with automatic walking and the player orbit"),
                !Walk->bManualWalk && !Walk->CrewWaypoints.IsEmpty() && Walk->SurveyView==AAquilaBoardingWalker::ESurveyView::Walking);
            if (!Test.TestTrue(TEXT("Survey robot prepared and visible"),Walk->SurveyRobotReady())) return true;
            PreviousWheel=Walk->RobotParts[1]->GetRelativeTransform().GetRotation();
            Distance=PeakStep=0.; SawAisle=SawWheelTurn=false;
            Deadline=FPlatformTime::Seconds()+105.;
            Photo(*Walk,TEXT("crew-ramp")); Step=EStep::RampWalk; break;
        case EStep::RampWalk:
        {
            const double Travel=FVector::Dist2D(Here,Previous);
            Distance+=Travel; PeakStep=FMath::Max(PeakStep,Travel); Previous=Here;
            if (!SawWheelTurn && Walk->SurveyRobotReady())
            {
                const FQuat Wheel=Walk->RobotParts[1]->GetRelativeTransform().GetRotation();
                SawWheelTurn=Walk->GetVelocity().Size2D()>100. && !Wheel.Equals(PreviousWheel,.001);
                PreviousWheel=Wheel;
            }
            if (!View(*PC).Rotation.Equals(Chosen,.02)) { Test.AddError(TEXT("Crew movement turned the walking camera")); return true; }
            if (!SawAisle && Here.X>3690.) { SawAisle=true; Photo(*Walk,TEXT("crew-aisle")); }
            if (!Walk->CrewWaypoints.IsEmpty()) break;
            Test.TestTrue(TEXT("Without movement input, the survey robot crossed the aisle and airlock to the crew post"),
                SawAisle && SawWheelTurn && Walk->bCrossedLock && Walk->CompletedBoardingRoute() && Distance>14000.
                && PeakStep<300. && FVector::Dist2D(Goal,Here)<60. && Walk->GetCharacterMovement()->IsMovingOnGround());
            Test.AddInfo(FString::Printf(TEXT("Crew duty | %s | %.2f m walked | largest sampled step %.2f m | post error %.2f m"),
                Ship,Distance/100.,PeakStep/100.,FVector::Dist2D(Goal,Here)/100.));
            Station=Here; Until=Now+1.2; Step=EStep::OnDuty;
            Photo(*Walk,TEXT("crew-station")); Key(*PC,EKeys::W,true); break;
        }
        case EStep::OnDuty:
            if (Now<Until) break;
            Key(*PC,EKeys::W,false);
            Test.TestTrue(TEXT("W alone leaves the observer at the assigned station"),FVector::Dist2D(Here,Station)<5.);
            Walk->ResetRamp(); Walk->UseLift(); Walk->UseLift(); // Normal seat-to-mark exit.
            Test.TestTrue(TEXT("Leaving the window seat starts the on-foot assignment from the boarding mark"),
                !Walk->IsAboardShuttle() && !Walk->bManualWalk &&
                Walk->GetActorLocation().Equals(Walk->Bay->SurveyBoardingPoint().GetLocation(),5.));
            Tap(*PC,EKeys::G); FreeEye=View(*PC).Location; Step=EStep::PadWalk; break;
        case EStep::PadWalk:
            if (!View(*PC).Location.Equals(FreeEye,1.)) { Test.AddError(TEXT("The walking character moved the detached camera")); return true; }
            if (!Walk->CrewWaypoints.IsEmpty()) break;
            Test.TestTrue(TEXT("The normal deck route crosses the airlock during detached observation"),
                Walk->bCrossedLock && Walk->CompletedBoardingRoute() && FVector::Dist2D(Goal,Here)<60.);
            Test.AddInfo(FString::Printf(TEXT("Deck assignment | %s | detached eye held | post error %.2f m"),Ship,FVector::Dist2D(Goal,Here)/100.));
            Tap(*PC,EKeys::G); Tap(*PC,EKeys::P); Tap(*PC,EKeys::C); Tap(*PC,EKeys::M);
            Station=Here; Key(*PC,EKeys::S,true); Step=EStep::Manual; break;
        case EStep::Manual:
            if (FVector::Dist2D(Here,Station)<240.) break;
            Key(*PC,EKeys::S,false);
            Test.TestTrue(TEXT("Opting into manual walking allows a physical detour"),Walk->bManualWalk);
            Tap(*PC,EKeys::M); Step=EStep::Resume; break;
        case EStep::Resume:
            if (!Walk->ManualFootsteps.IsEmpty()) break;
            Test.TestTrue(TEXT("Handing movement back returns to the station without resetting the visit"),
                !Walk->bManualWalk && Walk->bArrived && FVector::Dist2D(Here,Station)<65.);
            if (LastShip) return true;
            LastShip=true; Walk->SwitchShip(); Step=EStep::Start; break;
        }
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaCrewWalkTest,"Aquila.Boarding.CrewWalk",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaCrewWalkTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    FString Frames,Start;
    const auto* Args=FCommandLine::Get();
    if (FParse::Param(Args,TEXT("AquilaHangar")) && FParse::Param(Args,TEXT("AquilaReviewCameraInput"))
        && FParse::Value(Args,TEXT("AquilaBoardingStart="),Start) && Start==TEXT("Walk")
        && FParse::Value(Args,TEXT("AquilaReviewFrames="),Frames))
    { Names.Add(TEXT("BothCarriers")); Commands.Add(Frames); }
}
bool FAquilaCrewWalkTest::RunTest(const FString& Frames)
{
    IFileManager::Get().MakeDirectory(*Frames,true);
    ADD_LATENT_AUTOMATION_COMMAND(FCrewWalkPlaytest(*this,Frames)); return true;
}
#endif
