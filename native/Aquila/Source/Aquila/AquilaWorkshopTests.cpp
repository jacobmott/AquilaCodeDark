#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaAtlas.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

class FAquilaWorkshopWalk : public IAutomationLatentCommand
{
    using A=AAquilaAtlas;
    using C=FAquilaCargo;
    FAutomationTestBase& Test;
    FString Dir,Pending;
    double Deadline=FPlatformTime::Seconds()+540.;
    int32 Step=0,Frames=0,N=0;
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("AquilaWorkshopFilm"));

    bool Fail(const TCHAR* What)
    {
        Test.AddError(FString::Printf(TEXT("Workshop | step %d frame %d | %s"),Step,N,What));
        return true;
    }
    bool Take(const TCHAR* Mark=nullptr)
    {
        if (Mark) UE_LOG(LogTemp,Display,TEXT("Workshop mark | %s | %d"),Mark,Frames);
        if (Film || Mark)
        {
            Pending=Dir/FString::Printf(TEXT("Mill%04d.png"),Frames++);
            FScreenshotRequest::RequestScreenshot(Pending,true,false);
        }
        ++N;
        return false;
    }
    bool Next() { ++Step; N=0; return false; }

public:
    FAquilaWorkshopWalk(FAutomationTestBase& Owner,const FString& Folder) : Test(Owner),Dir(Folder) {}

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
        auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
        if (!Pawn || !Mode || !Pawn->Lobby || !Pawn->Lobby->ChartReady()) return false;
        if (Mode->bCargoFault) return Fail(TEXT("Hold unavailable"));
        auto& Deck=*Pawn->Lobby;
        auto& Hold=Mode->Cargo;
        auto Pick=[&](int32 Key)
        {
            const auto* Node=Deck.Nodes.FindByPredicate([Key](const auto& Item){return Item.Key==Key;});
            if (!Node) return false;
            const FVector Ray=(Node->Center-Deck.Eye).GetSafeNormal();
            const FVector V=Deck.Look.UnrotateVector(Ray);
            if (V.X<=0. || FMath::Abs(V.Y)>.753*V.X || FMath::Abs(V.Z)>.423*V.X ||
                Deck.Hit(Ray)!=Key || Deck.InspectClick(Ray)) return false;
            Pawn->Dispatch(Key);
            return true;
        };
        auto Read=[&](int32 Key)
        {
            const auto* Mark=Deck.Inlays.FindByPredicate([Key](const auto& Item){return Item.Key==Key;});
            if (!Mark) return false;
            const FVector Ray=(Mark->Center-Deck.Eye).GetSafeNormal();
            return Deck.InspectClick(Ray) && Deck.PinKey==Key;
        };
        if (Step==0)
        {
            if (!Pawn->OnDispatchDeck()) return false;
            if (!Pick(A::ShipCore) || Hold.Total() || !Hold.FinishRobot(C::Scout) || !Hold.FinishRobot(C::Hauler))
                return Fail(TEXT("Expected two unused kits"));
            // Exact stock fixture in a fresh automation profile. No changed odds or fabricated receipts.
            Hold.Stock[0][0]=8;
            Hold.Stock[0][1]=2;
            Hold.Stock[0][2]=1;
            if (!Hold.Save()) return Fail(TEXT("Fixture"));
            return Next();
        }
        if (Step==1)
        {
            if (N==12 && !Read(A::Workshop)) return Fail(TEXT("Workshop info"));
            if (N<78) return Take(!N ? TEXT("core") : nullptr);
            if (!Deck.DismissInspection() || !Pick(A::Workshop)) return Fail(TEXT("Workshop entrance"));
            return Next();
        }
        if (Step==2)
        {
            if (N==14 && !Read(A::CutMagazine)) return Fail(TEXT("Mill reader"));
            if (N<85) return Take(!N ? TEXT("mill") : nullptr);
            if (Hold.Order()!=INDEX_NONE || !Deck.DismissInspection() || !Pick(A::CutMagazine) ||
                Hold.Order()!=C::MagazineJob || Hold.Units(0)!=6) return Fail(TEXT("Payment"));
            return Next();
        }
        if (Step==3)
        {
            if (N==20 && (!Pick(A::CutMagazine) || !Pick(A::ArmFighter) || Hold.NextEscort().IsValid() ||
                Hold.Units(0)!=6)) return Fail(TEXT("Early assignment or duplicate payment"));
            if (Hold.Order()!=INDEX_NONE) return Take(N==0 ? TEXT("iron") : N==90 ? TEXT("press") :
                N==184 ? TEXT("drive") : N==246 ? TEXT("carry") : N==312 ? TEXT("handoff") : nullptr);
            if (Hold.LoadState()!=C::Parked || !Mode->LoadCargo() || Hold.LoadState()!=C::Parked)
                return Fail(TEXT("No delivered magazine"));
            return Next();
        }
        if (Step==4)
        {
            if (N==22 && !Read(A::ArmFighter)) return Fail(TEXT("Assignment reader"));
            if (N==122 && (!Deck.DismissInspection() || !Pick(A::ArmFighter))) return Fail(TEXT("Crew assignment"));
            if (N<165) return Take(!N ? TEXT("loaded") : N==123 ? TEXT("armed") : nullptr);
            if (!Hold.NextEscort().IsValid() || !Pick(A::CoreBack)) return Fail(TEXT("Arm or leave"));
            return Next();
        }
        if (Step==5)
        {
            if (!Pick(A::FreightPress) || Hold.Job!=INDEX_NONE || !Pick(A::CoreBack)) return Fail(TEXT("Double assignment"));
            return Next();
        }
        if (Step==6)
        {
            if (!Pick(A::Expedition) || !Pawn->bCharting) return Fail(TEXT("Expedition gate"));
            auto& R=*Pawn->Atlas;
            int32 Star=0;
            while (Star<AquilaAtlas::Stars && AquilaAtlas::Risk(0,Star)!=5) ++Star;
            if (Star==AquilaAtlas::Stars || !R.Yard.Found(0)) return Fail(TEXT("Danger five base"));
            R.DockAt(0,Star,0);
            R.VisitDeck(A::Outfitting,true);
            R.Draw();
            R.CampaignOrder(A::Launch);
            if (!R.Yard.bActive || R.Yard.Battle.ScoutRounds!=12 || Hold.LoadState()!=C::Deployed)
                return Fail(TEXT("Launch did not claim crew"));
            return Next();
        }
        if (Step==7)
        {
            auto& R=*Pawn->Atlas;
            if (R.bPortFault) return Fail(TEXT("Expedition blocked"));
            if (R.Warp>0.f || R.Plane!=A::Raid) return false;
            if (N<135) return Take(!N ? TEXT("combat") : N==100 ? TEXT("fire") : nullptr);
            if (R.Yard.Battle.ScoutRounds>=12) return Fail(TEXT("No fighter fire"));
            for (int32 I=0;I<240 && R.Yard.bActive;++I) R.RunRaid(.5f);
            if (R.bPortFault || !R.Yard.ShipLost() || !Hold.NeedsReplacement(C::Scout) ||
                !Hold.NeedsReplacement(C::Hauler)) return Fail(TEXT("Missing casualties"));
            R.Draw();
            return Next();
        }
        if (Step==8)
        {
            if (N<55) return Take(!N ? TEXT("loss") : nullptr);
            Pawn->LeaveAtlas();
            return Next();
        }
        if (Step==9)
        {
            if (!Pawn->OnDispatchDeck()) return false;
            if (!Pick(A::ShipCore)) return Fail(TEXT("Back to presses"));
            return Next();
        }
        if (Step==10 || Step==11)
        {
            const int32 Slot=Step==10 ? C::Scout : C::Hauler;
            const int32 Key=Step==10 ? A::ScoutPress : A::FreightPress;
            if (!N && !Read(Key)) return Fail(TEXT("Recipe reader"));
            if (N==92 && (!Deck.DismissInspection() || !Pick(Key) || Hold.Order()!=Slot))
                return Fail(TEXT("Replacement order"));
            if (!Hold.HasRobot(Slot)) return Take(N==1 ? (Step==10 ? TEXT("scout") : TEXT("hauler")) :
                N==170 ? (Step==10 ? TEXT("assembly") : TEXT("rebuild")) : nullptr);
            return Next();
        }
        if (N<60) return Take(!N ? TEXT("restored") : nullptr);
        if (!Mode->LoadCargo() || !Hold.HasRobot(C::Hauler) || !Hold.HasRobot(C::Scout) ||
            Hold.Total()!=0 || Hold.LoadState()!=C::Empty) return Fail(TEXT("Final hold"));
        UE_LOG(LogTemp,Display,TEXT("Workshop verified | %d frames | danger 5 | ship lost | two replacements | 11 units spent"),Frames);
        return true;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaWorkshopTest,"Aquila.Windows.Workshop",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaWorkshopTest::RunTest(const FString&)
{
    FString Frames;
    if (!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("AquilaHistoryTest")) ||
        !FParse::Value(FCommandLine::Get(),TEXT("AquilaArenaFrames="),Frames) ||
        !IFileManager::Get().DirectoryExists(*Frames)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaWorkshopWalk(*this,Frames));
    return true;
}
#endif
