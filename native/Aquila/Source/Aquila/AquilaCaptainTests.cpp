#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaAtlas.h"
#include "AquilaBoarding.h"
#include "AquilaCrewArt.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaTreasureRoom.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

// Follow the former captain's dispatch route through the ship's two machines.
class FAquilaCoreWalk : public IAutomationLatentCommand
{
    using A=AAquilaAtlas;
    using C=FAquilaCargo;
    FAutomationTestBase& Test;
    FString Dir,Pending;
    double Deadline=FPlatformTime::Seconds()+390.;
    int32 Step=0,Frames=0,Ticks=0;
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("AquilaCoreFilm"));
    TWeakObjectPtr<AAquilaFlightPawn> Host;
    FVector Ramp=FVector::ZeroVector;

    bool Fail(const TCHAR* What)
    {
        Test.AddError(FString::Printf(TEXT("Core | step %d | %s"),Step,What));
        return true;
    }
    bool Take(const TCHAR* Mark=nullptr)
    {
        if (Mark) UE_LOG(LogTemp,Display,TEXT("Core mark | %s | %d"),Mark,Frames);
        if (Film || Mark)
        {
            Pending=Dir/FString::Printf(TEXT("Core%04d.png"),Frames++);
            FScreenshotRequest::RequestScreenshot(Pending,true,false);
        }
        ++Ticks;
        return false;
    }
    bool Next()
    {
        ++Step;
        Ticks=0;
        return false;
    }
public:
    FAquilaCoreWalk(FAutomationTestBase& Owner,const FString& Folder) : Test(Owner),Dir(Folder) {}

    virtual bool Update() override
    {
        if (FPlatformTime::Seconds()>Deadline) return Fail(TEXT("Timeout"));
        if (!Pending.IsEmpty())
        {
            if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0) return false;
            Pending.Reset();
        }
        auto* Window=GEngine ? GEngine->GameViewport.Get() : nullptr;
        auto* World=Window ? Window->GetWorld() : nullptr;
        auto* PC=World ? World->GetFirstPlayerController() : nullptr;
        auto* Mode=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
        if (!PC || !Mode) return false;
        if (Step==10)
        {
            if (!Host.IsValid() || !Host->TreasureRoom || Mode->bCargoFault ||
                Mode->Cargo.Boxes[0]+Mode->Cargo.Boxes[1]!=1) return Fail(TEXT("Cargo hatch"));
            if (Ticks<20) { ++Ticks; return false; }
            if (Ticks<89) return Take(Ticks==20 ? TEXT("hold") : nullptr);
            Host->LeaveTreasureRoom();
            Step=6;
            Ticks=0;
            return false;
        }
        if (Step==8)
        {
            auto* Unit=Cast<AAquilaBoardingWalker>(PC->GetPawn());
            if (!Unit || !Unit->Bay || !Unit->GetCharacterMovement()->IsMovingOnGround() || Unit->SurveyStartDeadline>0.) return false;
            using View=AAquilaBoardingWalker::ESurveyView;
            if (!Mode->bScoutLink || !Mode->bRobotSurvey || Unit->bManualWalk || Unit->IsAboardShuttle() ||
                Unit->SurveyView!=(Ticks<96 ? View::Personal : View::Walking)) return Fail(TEXT("Wrong link"));
            if (!Ticks) Ramp=Unit->GetActorLocation();
            if (Ticks<95) return Take(!Ticks ? TEXT("scout") : nullptr);
            if (Ticks==95)
            {
                if (FVector::Distance(Ramp,Unit->GetActorLocation())<100.) return Fail(TEXT("Scout stalled"));
                Unit->ToggleWalkingCamera();
                ++Ticks;
                return false;
            }
            if (Ticks<170) return Take(Ticks==96 ? TEXT("orbit") : nullptr);
            Unit->MainMenu();
            return Next();
        }
        auto* P=Cast<AAquilaFlightPawn>(PC->GetPawn());
        if (!P || !P->OnDispatchDeck() || !P->Lobby->ChartReady()) return false;
        auto& Deck=*P->Lobby;
        const auto Pick=[&](int32 Key)
        {
            const auto* N=Deck.Nodes.FindByPredicate([Key](const auto& Node){ return Node.Key==Key; });
            if (!N) return false;
            const FVector Ray=(N->Center-Deck.Eye).GetSafeNormal();
            return Deck.Hit(Ray)==Key && Deck.FindInlay(Ray)==INDEX_NONE && !Deck.InspectClick(Ray);
        };
        const auto Inspect=[&](int32 Key)
        {
            const auto* Mark=Deck.Inlays.FindByPredicate([Key](const auto& Item){return Item.Key==Key;});
            return Mark && Deck.InspectClick((Mark->Center-Deck.Eye).GetSafeNormal()) && Deck.PinKey==Key &&
                Deck.DismissInspection() && Pick(Key);
        };
        const auto& Cargo=Mode->Cargo;
        const auto Ready=[&](){return Cargo.HasRobot(C::Scout) && Cargo.HasRobot(C::Hauler);};
        const auto Saved=[&](){return Ready() && Cargo.Boxes[0]+Cargo.Boxes[1]==1 && Cargo.Job==INDEX_NONE;};
        if ((Deck.TextCount && Step!=0) || Mode->bCargoFault) return Fail(TEXT("Overlay or cargo fault"));
        if (Step==0)
        {
            if (!Ticks)
            {
                for (int32 Index=0;Index<2;++Index)
                {
                    UStaticMesh* Mesh=AquilaCrewArt::Operator(Index);
                    if (!Mesh || Mesh->GetStaticMaterials().Num()!=7) return Fail(TEXT("Missing pilot finishes"));
                    for (const auto& Slot:Mesh->GetStaticMaterials())
                        if (!Slot.UVChannelData.IsInitialized()) return Fail(TEXT("Missing pilot UV density"));
                }
                if (!Inspect(A::ShipCore) || Deck.bCoreOpen) return Fail(TEXT("Core out of reach"));
            }
            if (Ticks==20)
            {
                const auto* Mark=Deck.Inlays.FindByPredicate([](const auto& Item){return Item.Key==A::ShipCore;});
                if (!Mark || !Deck.InspectClick((Mark->Center-Deck.Eye).GetSafeNormal())) return Fail(TEXT("Pin core"));
            }
            if (Ticks<106) return Take(!Ticks ? TEXT("dispatch") : nullptr);
            if (!Deck.TextCount || !Deck.DismissInspection()) return Fail(TEXT("No identity reader"));
            P->Dispatch(A::ShipCore);
            return Next();
        }
        if (Step==6 || Step==9)
        {
            if (Mode->bRobotSurvey || Mode->bScoutLink || Deck.bCoreOpen || !Pick(A::ShipCore) || !Pick(A::Expedition))
                return Fail(TEXT("Return to dispatch"));
            if (Step==6)
            {
                P->Dispatch(A::ShipCore);
                return Next();
            }
            if (!Mode->LoadCargo() || !Saved()) return Fail(TEXT("Lost machines or delivery after travel"));
            UE_LOG(LogTemp,Display,TEXT("Core verified | %d frames | 2 robots | 1 crate | scout linked | saved"),Frames);
            return true;
        }
        if (Step==1 && Ticks==36)
        {
            if (Deck.bCoreOpen || !Pick(A::ShipCore)) return Fail(TEXT("Return control"));
            P->Dispatch(A::ShipCore);
            ++Ticks;
            return false;
        }
        if (!Deck.bCoreOpen || !Pick(A::ScoutPress) || !Pick(A::FreightPress) ||
            !Pick(A::CargoHatch) || !Pick(A::CoreBack)) return Fail(TEXT("Blocked control"));
        if (Step==1)
        {
            if (!Ticks && (!Inspect(A::ScoutPress) || !Inspect(A::FreightPress) ||
                Cargo.HasRobot(C::Scout) || Cargo.HasRobot(C::Hauler))) return Fail(TEXT("Starter kits"));
            if (Ticks<35) return Take(!Ticks ? TEXT("presses") : nullptr);
            if (Ticks==35)
            {
                P->Dispatch(A::CoreBack);
                ++Ticks;
                return false;
            }
            P->Dispatch(A::FreightPress);
            return Next();
        }
        if (Step==2)
        {
            if (Ticks<24) return Take();
            const double Start=Deck.Assembling[C::Hauler];
            P->Dispatch(A::FreightPress);
            if (Start<0. || Deck.Assembling[C::Hauler]!=Start) return Fail(TEXT("Restarted press"));
            P->Dispatch(A::ScoutPress);
            return Next();
        }
        if (Step==3)
        {
            if (!Ready()) return Take(Ticks==60 ? TEXT("assembly") : nullptr);
            return Next();
        }
        if (Step==4)
        {
            if (Ticks<34) return Take(!Ticks ? TEXT("ready") : nullptr);
            P->Dispatch(A::FreightPress);
            if (Cargo.Job!=0) return Fail(TEXT("Missing order"));
            return Next();
        }
        if (Step==5)
        {
            if (Cargo.Job!=INDEX_NONE)
            {
                const double ETA=Cargo.Remaining;
                P->Dispatch(A::FreightPress);
                if (Cargo.Remaining!=ETA || Cargo.Job!=0) return Fail(TEXT("Duplicate order"));
                if (Ticks==1) P->Dispatch(A::ScoutPress);
                return Take(Ticks==24 ? TEXT("vale") : nullptr);
            }
            if (!Saved()) return Fail(TEXT("Missing crate"));
            Host=P;
            P->Dispatch(A::CargoHatch);
            Step=10;
            Ticks=0;
            return false;
        }
        if (!Saved()) return Fail(TEXT("Missing delivery after reload"));
        if (Ticks<40) return Take(!Ticks ? TEXT("delivery") : nullptr);
        P->Dispatch(A::ScoutPress);
        return Next();
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaCoreTest,"Aquila.Windows.Core",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaCoreTest::RunTest(const FString&)
{
    FString Frames;
    if (!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("AquilaHistoryTest")) ||
        !FParse::Value(FCommandLine::Get(),TEXT("AquilaArenaFrames="),Frames) ||
        !IFileManager::Get().DirectoryExists(*Frames)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaCoreWalk(*this,Frames));
    return true;
}
#endif
