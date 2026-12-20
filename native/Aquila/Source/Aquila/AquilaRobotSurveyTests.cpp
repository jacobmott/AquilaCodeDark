#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaAtlas.h"
#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

// Enter through the real dispatch model. Observe both automatic assignments
// without steering, camera overrides or any synthesized input.
class FAquilaRobotTour : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    FString Folder, Pending;
    TWeakObjectPtr<AWorldSettings> Clock;
    double Deadline=FPlatformTime::Seconds()+212., Travel=0.;
    float OldRate=1.f;
    enum class EStep { Pick, Start, Drive, Change, Home, Done };
    EStep Step=EStep::Pick;
    bool FirstDelta=false,Second=false,Turned=false,Aisle=false;
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("AquilaRobotFilm"));
    int32 Frames=0,Ticks=0;
    FVector Previous=FVector::ZeroVector;
    FQuat Wheel=FQuat::Identity;

    bool Fail(const TCHAR* Why)
    {
        Test.AddError(FString::Printf(TEXT("Robot survey step %d: %s"),int32(Step),Why));
        return true;
    }

    void Take(bool Delta,const TCHAR* Name)
    {
        if (Film)
        {
            if (Name) UE_LOG(LogTemp,Display,TEXT("Robot frame | %s | %s | %d"),Delta ? TEXT("Delta") : TEXT("Glacier"),Name,Frames);
            Pending=Folder/FString::Printf(TEXT("Drive%04d.png"),Frames++);
        }
        else Pending=Folder/(FString(Delta ? TEXT("Delta-") : TEXT("Glacier-"))+Name+TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(Pending,true,false);
    }

public:
    FAquilaRobotTour(FAutomationTestBase& Owner,const FString& Path) : Test(Owner),Folder(Path) {}
    virtual ~FAquilaRobotTour() { if (Clock.IsValid()) Clock->SetTimeDilation(OldRate); }

    virtual bool Update() override
    {
        if (FPlatformTime::Seconds()>Deadline) return Fail(TEXT("Timed out"));
        if (!Pending.IsEmpty())
        {
            if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0) return false;
            Pending.Reset();
        }
        auto* View=GEngine ? GEngine->GameViewport.Get() : nullptr;
        auto* World=View ? View->GetWorld() : nullptr;
        auto* PC=World ? World->GetFirstPlayerController() : nullptr;
        auto* Mode=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
        if (!Mode || !PC) return false;
        if (Step==EStep::Pick || Step==EStep::Done)
        {
            auto* P=Cast<AAquilaFlightPawn>(PC->GetPawn());
            if (!P || !P->OnDispatchDeck() || !P->Lobby->ChartReady()) return false;
            if (Mode->bRobotSurvey) return Fail(TEXT("Survey leaked into dispatch"));
            if (Step==EStep::Done)
            {
                UE_LOG(LogTemp,Display,TEXT("Robot survey returned | %d film frames"),Frames);
                return true;
            }
            const auto& Deck=*P->Lobby;
            const int32 Key=AAquilaAtlas::Boarding;
            for (const auto& N:Deck.Nodes) if (N.Key==Key)
            {
                const FVector Ray=(N.Center-Deck.Eye).GetSafeNormal();
                if (Deck.Hit(Ray)!=Key || Deck.FindInlay(Ray)!=INDEX_NONE) return Fail(TEXT("Robot off target"));
                P->Dispatch(Key);
                Step=EStep::Start;
                return false;
            }
            return Fail(TEXT("Missing robot control"));
        }
        auto* Unit=Cast<AAquilaBoardingWalker>(PC->GetPawn());
        if (!Unit || !Unit->Bay) return false;
        const bool Delta=Unit->IsDeltaTree();
        if (Step==EStep::Home)
        {
            Clock->SetTimeDilation(OldRate);
            Clock.Reset();
            Unit->MainMenu();
            Step=EStep::Done;
            return false;
        }
        if (Step==EStep::Change)
        {
            Second=true;
            Unit->SwitchShip();
            Step=EStep::Start;
            return false;
        }
        if (!Mode->bRobotSurvey || Unit->bManualWalk || Unit->IsAboardShuttle() ||
            Unit->SurveyView!=AAquilaBoardingWalker::ESurveyView::Walking) return Fail(TEXT("Expected autonomous deck view"));
        const FVector Here=Unit->GetActorLocation();
        if (Step==EStep::Start)
        {
            if (!Unit->GetCharacterMovement()->IsMovingOnGround() || Unit->SurveyStartDeadline>0.) return false;
            if (!Unit->SurveyBodyDrawn()) return Fail(TEXT("Robot not rendered on ramp"));
            if (!Unit->SurveyRobotReady() || Unit->CrewWaypoints.IsEmpty()) return Fail(TEXT("Ramp or robot missing"));
            if (Second && FirstDelta==Delta) return Fail(TEXT("Ship did not switch"));
            if (!Second)
            {
                FirstDelta=Delta;
                Clock=World->GetWorldSettings();
                OldRate=Clock->TimeDilation;
                Clock->SetTimeDilation(4.f);
            }
            Travel=0.;
            Previous=Here;
            Wheel=Unit->RobotParts[1]->GetRelativeTransform().GetRotation();
            Aisle=Turned=false;
            Take(Delta,TEXT("ramp"));
            Step=EStep::Drive;
            return false;
        }
        Travel+=FVector::Dist2D(Previous,Here);
        Previous=Here;
        if (Unit->SurveyRobotReady() && Unit->GetVelocity().Size2D()>100.)
            Turned|=!Unit->RobotParts[1]->GetRelativeTransform().GetRotation().Equals(Wheel,.001);
        if (!Aisle && Here.X>3690.)
        {
            Aisle=true;
            Take(Delta,TEXT("aisle"));
        }
        else if (Film && !Unit->CrewWaypoints.IsEmpty() && ++Ticks%2==0) Take(Delta,nullptr);
        if (!Unit->CrewWaypoints.IsEmpty()) return false;
        const double Error=FVector::Dist2D(FVector(0.,Delta ? -7200. : -1800.,Here.Z),Here);
        if (!Turned || !Aisle || !Unit->bCrossedLock || !Unit->CompletedBoardingRoute() ||
            Travel<14000. || Error>60. || !Unit->GetCharacterMovement()->IsMovingOnGround())
            return Fail(TEXT("Drive, airlock or endpoint"));
        UE_LOG(LogTemp,Display,TEXT("Robot at post | %s | %.2f m | error %.2f m"),Delta ? TEXT("Delta") : TEXT("Glacier"),
            Travel/100.,Error/100.);
        Take(Delta,TEXT("post"));
        Step=Second ? EStep::Home : EStep::Change;
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaRobotSurveyTest,"Aquila.Windows.RobotSurvey",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaRobotSurveyTest::RunTest(const FString&)
{
    FString Frames;
    if (!FApp::IsUnattended() || !FParse::Value(FCommandLine::Get(),TEXT("AquilaArenaFrames="),Frames) ||
        !IFileManager::Get().DirectoryExists(*Frames)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaRobotTour(*this,Frames));
    return true;
}
#endif
