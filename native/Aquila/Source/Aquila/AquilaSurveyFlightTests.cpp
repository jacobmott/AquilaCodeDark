#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "Camera/CameraTypes.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

class FSurveyFlightPlaytest : public IAutomationLatentCommand
{
    using EFlight=AAquilaBoardingBay::EFlight;
    using ELeg=AAquilaBoardingBay::ESurveyLeg;
    FAutomationTestBase& Test;
    FString Frames,Pending;
    TSet<FString> Photos;
    TWeakObjectPtr<AWorldSettings> Settings;
    float OriginalDilation=1.;
    double Deadline=0.;
    bool bStarted=false, bDelta=true, bDeck=false, bFinished=false;
    struct FTrip
    {
        double Furthest=0., Highest=0., Side=0., LeastDoor=1., WorstPositionError=0., WorstEyeError=0.;
        TOptional<FRotator> InitialLook;
        double WorstAngleError=0.;
        bool bDeparted=false,bClearedOut=false,bSampled=false,bSealedAway=false,bClearedIn=false,bLanding=false,bWrongRole=false;
    } Trip;

    void Capture(const TCHAR* Name)
    {
        const FString File=Frames/(FString(bDelta?TEXT("delta-"):TEXT("glacier-"))+Name+TEXT(".png"));
        if (!Pending.IsEmpty() || Photos.Contains(File)) return;
        FScreenshotRequest::RequestScreenshot(File,true,false);
        Photos.Add(File);
        Pending=File;
    }

    void Watch(AAquilaBoardingWalker& Walk,AAquilaBoardingBay& Bay)
    {
        const double D=Bay.Craft.Y-Bay.HangarDoorY();
        Trip.Furthest=FMath::Max(Trip.Furthest,D);
        Trip.Highest=FMath::Max(Trip.Highest,Bay.Craft.Z);
        Trip.Side=FMath::Max(Trip.Side,FMath::Abs(Bay.Craft.X));
        Trip.bDeparted|=Bay.Flight==EFlight::TakingOff;
        Trip.bSampled|=Bay.SurveyLeg==ELeg::Sampling;
        Trip.bSealedAway|=Bay.SurveyLeg==ELeg::Sampling && Bay.DoorOpening==0.;
        Trip.bLanding|=Bay.Flight==EFlight::Landing;
        Trip.bWrongRole|=Walk.IsAboardShuttle()==bDeck || Walk.GetActorEnableCollision()!=bDeck;
        FMinimalViewInfo Camera;
        Walk.CalcCamera(0.,Camera);
        if (!Trip.InitialLook.IsSet()) Trip.InitialLook=Camera.Rotation;
        Trip.WorstAngleError=FMath::Max(Trip.WorstAngleError,FMath::RadiansToDegrees(
            Camera.Rotation.Quaternion().AngularDistance(Trip.InitialLook.GetValue().Quaternion())));
        if (bDeck)
        {
            const FVector Pad=Bay.SurveyBoardingPoint().GetLocation();
            Trip.WorstPositionError=FMath::Max(Trip.WorstPositionError,FVector::Dist2D(Pad,Walk.GetActorLocation()));
            Trip.WorstEyeError=FMath::Max(Trip.WorstEyeError,FVector::Dist2D(Pad,Camera.Location));
        }
        else
        {
            const FVector Seat=Bay.SurveySeatPosition();
            Trip.WorstPositionError=FMath::Max(Trip.WorstPositionError,FVector::Dist(Seat,Walk.GetActorLocation()));
            Trip.WorstEyeError=FMath::Max(Trip.WorstEyeError,FVector::Dist(Seat,Camera.Location));
        }
        if (FMath::Abs(D)<=34.)
        {
            Trip.LeastDoor=FMath::Min(Trip.LeastDoor,Bay.DoorOpening);
            Trip.bClearedOut|=Bay.bOutbound;
            Trip.bClearedIn|=!Bay.bOutbound;
        }
        if (Bay.Flight==EFlight::Flying && Bay.SurveyLeg==ELeg::Outbound)
        {
            if (bDeck && D>-111. && D<-73.) Capture(TEXT("deck-departure"));
            if (!bDeck && D>-28. && D<8.) Capture(TEXT("seat-departure"));
        }
        if (!bDeck && Bay.SurveyLeg==ELeg::Sampling && Bay.BuoyRange>0.
            && Bay.SurveyClock>.3 && Bay.SurveyClock<3.5) Capture(TEXT("seat-survey"));
        if (Bay.Flight==EFlight::Flying && Bay.SurveyLeg==ELeg::Inbound)
        {
            if (!bDeck && D>46. && D<83.) Capture(TEXT("seat-return"));
            if (bDeck && D<-47. && D>-86.) Capture(TEXT("deck-return"));
        }
    }

    void CheckTrip(AAquilaBoardingWalker& Walk,AAquilaBoardingBay& Bay)
    {
        Test.TestTrue(TEXT("Autonomous departure, survey stop, return and landing observed"),
            Trip.bDeparted && Trip.bSampled && Trip.bLanding && Trip.bClearedOut && Trip.bClearedIn);
        Test.TestTrue(TEXT("Whole shuttle cleared a fully open gate both ways; gate sealed away and after return"),
            Trip.LeastDoor>=.999 && Trip.bSealedAway && Bay.DoorOpening==0.);
        Test.TestTrue(TEXT("Shuttle took the curved climbing track to the remote buoy"),
            FMath::IsNearlyEqual(Trip.Furthest,480.,.02) && Trip.Highest>35.4 && Trip.Side>45.9);
        Test.TestTrue(TEXT("Onboard sensor measured the physical buoy"),Bay.BuoyRange>30. && Bay.BuoyRange<41.);
        Test.TestTrue(TEXT("Exact berth, inbound heading, landing gear down and ramp deployed"),
            Bay.Craft.Equals({0,Bay.HangarDoorY()-137.,0},.02) && FMath::IsNearlyEqual(Bay.CraftYaw,180.,.02)
            && Bay.ShuttleRamp->GetRelativeLocation().IsNearlyZero() && Bay.Flight==EFlight::Parked);
        Test.TestTrue(TEXT("Rider stayed in the seat or observer stayed on the physical deck"),
            !Trip.bWrongRole && Trip.WorstPositionError<5. && Trip.WorstEyeError<5.
            && (!bDeck || Walk.GetCharacterMovement()->IsMovingOnGround()));
        Test.TestTrue(TEXT("Personal view holds its world heading throughout the complete hands-off trip"),Trip.WorstAngleError<.01);
        Test.AddInfo(FString::Printf(TEXT("Passenger heading | %s | %s | maximum drift %.6f deg"),
            bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),bDeck?TEXT("deck"):TEXT("seat"),Trip.WorstAngleError));
        Test.AddInfo(FString::Printf(TEXT("Survey proof | %s | %s | range %.2f m | buoy reading %.2f m | altitude %.2f m | gate minimum %.4f | position error %.2f cm | camera error %.2f cm | berth 01 | no flight commands"),
            bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),bDeck?TEXT("deck observer"):TEXT("window passenger"),
            Trip.Furthest,Bay.BuoyRange,Trip.Highest,Trip.LeastDoor,Trip.WorstPositionError,Trip.WorstEyeError));
    }

public:
    FSurveyFlightPlaytest(FAutomationTestBase& InTest,FString Path)
        :Test(InTest),Frames(MoveTemp(Path)),Deadline(FPlatformTime::Seconds()+150.) {}

    virtual ~FSurveyFlightPlaytest()
    {
        if (auto* WorldSettings=Settings.Get()) WorldSettings->SetTimeDilation(OriginalDilation);
    }

    virtual bool Update() override
    {
        if (FPlatformTime::Seconds()>Deadline)
        {
            Test.AddError(FString::Printf(TEXT("Survey timed out: %s, %s, furthest %.1f m, capture %s"),
                bDelta?TEXT("Delta"):TEXT("Glacier"),bDeck?TEXT("deck"):TEXT("seat"),Trip.Furthest,*Pending));
            return true;
        }
        UGameViewportClient* View=GEngine->GameViewport;
        auto* PC=View && View->GetWorld() ? View->GetWorld()->GetFirstPlayerController() : nullptr;
        auto* Walk=PC ? Cast<AAquilaBoardingWalker>(PC->GetPawn()) : nullptr;
        if (!Walk || !Walk->Bay) return false;
        auto& Bay=*Walk->Bay;
        if (!bStarted)
        {
            if (!Test.TestTrue(TEXT("Survey runs in the real reviewed carrier"),Walk->HasSurveyFlight()
                && Walk->UsesReviewedExterior() && Walk->IsDeltaTree()==bDelta)) return true;
            if (!Settings.IsValid())
            {
                Settings=Walk->GetWorld()->GetWorldSettings();
                OriginalDilation=Settings->TimeDilation;
                Settings->SetTimeDilation(3.);
            }
            Walk->ResetRamp();
            Test.TestTrue(TEXT("Default visitor seated at the docked shuttle"),Walk->IsAboardShuttle() && Walk->SurveyView==AAquilaBoardingWalker::ESurveyView::Personal
                && Bay.Flight==EFlight::Parked && Bay.SurveyTrips==0 && !Walk->GetActorEnableCollision());
            Test.TestFalse(TEXT("Direct manual pilot command is disabled in passenger mode"),Bay.UseHangar(Walk->GetActorLocation()));
            bStarted=true;
        }
        if (!Pending.IsEmpty() && !FScreenshotRequest::IsScreenshotRequested() && IFileManager::Get().FileSize(*Pending)>0)
            Pending.Reset();
        if (bFinished)
        {
            if (!Pending.IsEmpty()) return false;
            if (bDeck)
            {
                Walk->FocusExterior();
                Test.TestTrue(TEXT("The observer can use the deck overview"),Walk->SurveyView==AAquilaBoardingWalker::ESurveyView::Hangar);
                Walk->UseLift();
                Test.TestTrue(TEXT("Boarding from the deck overview returns to the window seat"),
                    Walk->IsAboardShuttle() && Walk->SurveyView==AAquilaBoardingWalker::ESurveyView::Personal);
                Test.TestTrue(TEXT("Every requested view was captured"),Photos.Num()==(bDelta?6:12));
                if (!bDelta)
                {
                    // Deliberately obstruct the next departure only after all four hands-off routes finished.
                    Bay.ScheduleSurvey(12.,Bay.RampStart().GetLocation(),false);
                    Test.TestTrue(TEXT("A person on the ramp holds dispatch"),Bay.Flight==EFlight::Parked && Bay.bWaitingForWalker);
                    Bay.ScheduleSurvey(.1,Bay.SurveyBoardingPoint().GetLocation(),false);
                    Test.TestTrue(TEXT("A clear boarding lane releases the hold"),Bay.Flight==EFlight::TakingOff);
                    return true;
                }
                Walk->SwitchShip();
                bDelta=bDeck=bStarted=false;
            }
            else
            {
                Walk->UseLift();
                if (!Test.TestFalse(TEXT("Passenger can step onto the deck for the next trip"),Walk->IsAboardShuttle())) return true;
                Walk->ToggleManualWalk(); // The stationary deck observer is an explicit override.
                bDeck=true;
            }
            bFinished=false;
            Trip=FTrip();
            Deadline=FPlatformTime::Seconds()+150.;
            return false;
        }
        Watch(*Walk,Bay);
        if (Bay.SurveyTrips!=(bDeck?2:1)) return false;
        CheckTrip(*Walk,Bay);
        if (bDeck) Capture(TEXT("deck-parked"));
        bFinished=true;
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaSurveyFlightTest,"Aquila.Boarding.PassengerSurvey",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaSurveyFlightTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    FString Mode,Save,Frames;
    const auto* Args=FCommandLine::Get();
    if (FParse::Param(Args,TEXT("AquilaHangar")) && !FParse::Param(Args,TEXT("AquilaManualHangar"))
        && FParse::Value(Args,TEXT("AquilaMode="),Mode) && Mode==TEXT("Boarding")
        && FParse::Value(Args,TEXT("AquilaSaveDir="),Save) && FParse::Value(Args,TEXT("AquilaReviewFrames="),Frames))
    { Names.Add(TEXT("BothCarriers")); Commands.Add(Frames); }
}
bool FAquilaSurveyFlightTest::RunTest(const FString& Frames)
{
    IFileManager::Get().MakeDirectory(*Frames,true);
    ADD_LATENT_AUTOMATION_COMMAND(FSurveyFlightPlaytest(*this,Frames));
    return true;
}
#endif
