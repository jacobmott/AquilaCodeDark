#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaAtlas.h"
#include "AquilaBoarding.h"
#include "Engine/World.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaShopGraphics.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Each run earns a fresh victory. Only the starting loadout differs from a
// normal match. Inspect the real projected instruments without injecting input.
class FAquilaServiceWalk : public IAutomationLatentCommand
{
    using EPhase=FAquilaDuelWing::EPhase;
    FAutomationTestBase& Test;
    AAquilaGameMode& G;
    AAquilaFlightPawn& P;
    FString Dir,Side,Choice;
    bool Glacier,Film,Fighter,Turret,Keep;
    FAquilaShopGraphics Graphics;
    int32 Step=0,Frames=0,Wait=16,Take=0,Remaining=0,Berth=INDEX_NONE,Slot=INDEX_NONE;
    double EndWork=0.,InspectAge=0.;

    bool Fail(const TCHAR* Reason)
    {
        Test.AddError(FString::Printf(TEXT("Service step %d view %d %s %s: %s"),Step,P.ConsoleView,*Side,*Choice,Reason));
        return true;
    }
    void Stop(const TCHAR* Name,int32 Length,bool Still=true,double Through=0.)
    {
        Remaining=Film ? Length : int32(Still);
        EndWork=Through;
        if (Remaining) UE_LOG(LogTemp,Display,TEXT("Service stop | %s | %d"),Name,Take);
    }
    bool View(int32 Page) const
    {
        return P.ConsoleMode()==Page && P.ConsoleView==Page && P.ConsoleDeck && !P.ConsoleDeck->IsHidden() &&
            !P.ConsoleDeck->Inlays.IsEmpty() && !P.ConsoleHits.IsEmpty();
    }
    bool Pick(int32 Key)
    {
        const auto* H=P.ConsoleHits.FindByPredicate([Key](const auto& Hit){ return Hit.Key==Key; });
        if (!H) return false;
        const FVector2D UV=H->UV;
        return P.ConsoleHit(UV)==Key && P.ConsolePick(UV) && (!P.ConsoleDeck || P.ConsoleDeck->PinIndex==INDEX_NONE);
    }
    bool Mark(int32 Key,bool Pin=false)
    {
        if (!P.ConsoleDeck || P.ConsoleWidth<=0.) return false;
        auto& D=*P.ConsoleDeck;
        const int32 I=D.Inlays.IndexOfByPredicate([Key](const auto& T){return T.Key==Key;});
        if (I==INDEX_NONE) return false;
        const FVector Ray=D.Inlays[I].Center-D.Eye;
        if (Ray.X<=0. || D.FindInlay(Ray.GetSafeNormal())!=I) return false;
        const double K=2.*Ray.X*P.ConsoleWidth;
        const FVector2D UV(.5+Ray.Y/K,.5-Ray.Z*P.ConsoleAspect/K);
        return UV.X>0. && UV.X<1. && UV.Y>0. && UV.Y<1. && (!Pin || (P.ConsolePick(UV) && D.PinKey==Key));
    }
    bool Manifest(bool Filled) const
    {
        const auto& Rack=G.Campaign.Loadout.ForShip(Glacier).Rack;
        const auto& Other=G.Campaign.Loadout.ForShip(!Glacier).Rack;
        return Slot!=INDEX_NONE && Rack && (Rack->At(Slot)!=INDEX_NONE)==Filled &&
            Rack->Installed()==FAquilaTurret::MountCount-int32(!Filled) && Rack->Stock.Num()==Rack->Installed() &&
            Other && Other->Installed()==FAquilaTurret::MountCount;
    }
    bool Served(bool Ready) const
    {
        const auto& Store=G.Campaign.DuelStats->Flight->Stores[int32(Glacier)];
        if (Store.Sorties || G.Campaign.BattleTime!=0.) return false;
        for (int32 I=0; I<2; ++I)
        {
            const auto& F=Store.Fighters[I];
            const auto& Saved=G.Servicing->Slots[I];
            if (I==Berth && !Fighter)
            {
                if (F.Leg!=EAquilaEscortLeg::Vacant || F.Hull!=0.) return false;
            }
            else if (F.Leg!=EAquilaEscortLeg::Berthed || F.Hull!=(Ready ? F.FullHull : Saved.Hull) ||
                F.Shield!=(Ready ? F.FullShield : Saved.Shield) || F.ShotsLeft!=(Ready ? F.Magazine : Saved.ShotsLeft) ||
                F.SeekersLeft!=(Ready ? F.SeekerCapacity : Saved.SeekersLeft)) return false;
        }
        return true;
    }

public:
    FAquilaServiceWalk(FAutomationTestBase& T,AAquilaGameMode& Mode,AAquilaFlightPawn& Pawn,FString Folder,
        FString Carrier,FString Job,bool Movie)
        : Test(T),G(Mode),P(Pawn),Dir(Folder),Side(Carrier),Choice(Job),Glacier(Side==TEXT("Glacier")),Film(Movie),
          Fighter(Choice==TEXT("Fighter")),Turret(Choice==TEXT("Turret")),Keep(Choice==TEXT("Keep")) {}

    virtual bool Update() override
    {
        if (++Frames>8000) return Fail(TEXT("Timeout"));
        if (FScreenshotRequest::IsScreenshotRequested()) return false;
        if (!G.WingError.IsEmpty()) return Fail(*G.WingError);
        if (Step>=3 && Step<=14 && (!G.InShop() || G.Servicing->bGlacier!=Glacier)) return Fail(TEXT("Left shop"));
        if (Step>=15 && Step<=20 && (!G.Servicing || G.InShop())) return Fail(TEXT("Left service early"));
        const int32 Parts=Keep ? 3 : Glacier ? 1 : 2;
        const int32 Order=Turret ? 5002 : 5001;
        auto& C=G.Campaign;
        if (G.InShop() && G.Servicing->InProgress() && (C.BattleTime!=0. || G.Supply.PartsMask!=Parts ||
            G.Servicing->Count()!=1 || G.Servicing->EmptyMounts.Num()!=1 || !Manifest(false)))
            return Fail(TEXT("Manifest changed before delivery"));
        if (Wait>0) { --Wait; return false; }
        if (Remaining)
        {
            // Compress fabrication time through normal game ticks. Never alter
            // the order clock, the fighter's condition or the shop inventory.
            if (Film && EndWork>0. && G.InShop() && G.Servicing->InProgress())
            {
                const double Extra=(EndWork-G.Servicing->Work)/Remaining-1./30.;
                if (Extra>0.) G.Tick(float(FMath::Min(.2,Extra)));
            }
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Bay%04d.png"),Take++),true,false);
            --Remaining;
            return false;
        }
        switch (Step)
        {
        case 0:
        {
            FActorSpawnParameters Spawn;
            Spawn.Owner=&P;
            Spawn.ObjectFlags|=RF_Transient;
            Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* Unit=P.GetWorld()->SpawnActor<AAquilaBoardingWalker>(FVector(0.,0.,-8000.),FRotator::ZeroRotator,Spawn);
            if (!Unit) return Fail(TEXT("Deploy inspection robot"));
            const bool Checked=Unit->CheckSurveyRobot();
            Unit->Destroy();
            if (!Checked) return Fail(TEXT("Robot drive and camera visibility"));
            UE_LOG(LogTemp,Display,TEXT("Survey robot | drive and visibility verified"));
            // Same documented matchups and open mounts as the shared parts trial.
            auto Fit=FAquilaDuelLoadout::Carriers();
            auto& Other=Fit.ForShip(!Glacier);
            Other.FighterBerths=Glacier ? 8 : 5;
            if (!Glacier)
            {
                Other.Armor=EAquilaArmor::BareHull;
                Other.bReservePlates=Other.bShieldRecharger=false;
            }
            Fit.ForShip(Glacier).Rack->Stock.RemoveAt(Glacier ? 59 : 58);
            G.StartDuel(MoveTemp(Fit),true);
            P.ResetSessionView();
            G.bFastDuel=true;
            break;
        }
        case 1:
            if (!FAquilaDuelWing::Recovered(C)) return false;
            if ((C.EnemyHull>0.)!=Glacier) return Fail(TEXT("Unexpected winner"));
            G.bPaused=true;
            break;
        case 2:
            if (!View(1) || !Pick(3041) || !G.InShop()) return Fail(TEXT("Open winning shop"));
            Wait=12;
            break;
        case 3:
        {
            const auto State=Graphics.Prepare(Test,P.Workshop);
            if (State!=Graphics.Ready) return State==Graphics.Failed;
            const auto& W=*G.Servicing;
            Berth=W.Vacancy();
            Slot=W.EmptyMounts.IsEmpty() ? INDEX_NONE : W.EmptyMounts[0];
            UE_LOG(LogTemp,Display,TEXT("Service opened | %s | %s | berth %d | mount %d | repair %.1f | rearm %.1f"),
                *Side,*Choice,Berth+1,Slot+1,W.RepairTime(),W.RearmTime());
            if (W.Slots.Num()!=2 || W.Count()!=1 || W.EmptyMounts.Num()!=1 || Berth==INDEX_NONE ||
                !W.CanOrder(false) || !W.CanOrder(true) || W.Supply.PartsMask!=3 || !Manifest(false))
                return Fail(TEXT("Expected one loss and one turret vacancy"));
            if (!View(5) || !Mark(5001) || !Mark(5002) || !Mark(5003)) return Fail(TEXT("Unreachable order marks"));
            Stop(TEXT("overview"),34);
            break;
        }
        case 4:
            if (!Mark(5003,true)) return Fail(TEXT("Stock pin"));
            Stop(TEXT("stock"),36,Keep);
            break;
        case 5:
            if (!P.ConsoleDeck->TextCount || !Mark(Order,true)) return Fail(TEXT("Switch to order pin"));
            Stop(TEXT("inspect"),44);
            break;
        case 6:
            if (!P.ConsoleDeck->TextCount || !Pick(Order) || !G.Servicing->HasParts() ||
                G.Servicing->HasOrder() || G.Servicing->Work!=0.) return Fail(TEXT("Inspection spent parts"));
            break;
        case 7:
            if (!Pick(5005) || !P.bDeckView) return Fail(TEXT("Hangar view"));
            break;
        case 8:
            if (!Pick(5005) || P.bDeckView) return Fail(TEXT("Workshop view"));
            break;
        case 9:
            if (Keep) { Step=13; return false; }
            if (!Pick(Order) || !G.Servicing->InProgress() || G.Supply.PartsMask!=Parts ||
                G.Servicing->Job!=(Fighter ? Berth : INDEX_NONE) || G.Servicing->MountJob!=(Turret ? Slot : INDEX_NONE) ||
                P.OrderShop() || P.OrderShop(true) || P.EndShop(false)) return Fail(TEXT("Single order and departure lock"));
            Stop(TEXT("order"),24,false,2.);
            break;
        case 10:
            if (G.Servicing->Work<2.) return false;
            if (!Mark(5010) || !Pick(5006) || !G.bPaused) return Fail(TEXT("Order gauge or pause"));
            InspectAge=G.Servicing->Work;
            break;
        case 11:
            if (G.Servicing->Work!=InspectAge || !Pick(5006) || G.bPaused) return Fail(TEXT("Resume assembly"));
            if (Fighter && !Graphics.Check(Test,*P.Workshop,Graphics.Assembly,TEXT("assembly"))) return true;
            Stop(TEXT("assembly"),76,true,12.);
            break;
        case 12:
            if (G.Servicing->Work<12.) return false;
            if (Fighter && !Graphics.Check(Test,*P.Workshop,Graphics.Hull,TEXT("transport"))) return true;
            Stop(TEXT("transfer"),106,true,25.8);
            break;
        case 13:
            if (G.Servicing->InProgress()) return false;
            if (!Manifest(Turret) || G.Supply.PartsMask!=Parts || G.Servicing->Count()!=1+int32(Fighter) ||
                G.Servicing->EmptyMounts.Num()!=int32(!Turret) || P.Workshop->DispatchReady()!=Turret ||
                G.Servicing->Work!=(Keep ? 0. : FAquilaDuelWing::DeliverySeconds)) return Fail(TEXT("Wrong delivery"));
            Stop(TEXT("delivered"),31,!Keep);
            break;
        case 14:
            if (Fighter && !Graphics.Check(Test,*P.Workshop,Graphics.Occupied,TEXT("delivery"))) return true;
            if (!Pick(5004) || G.InShop() || !G.Servicing) return Fail(TEXT("Depart shop"));
            Wait=8;
            break;
        case 15:
            if (!View(6) || !Mark(6100) || !Mark(6101) || !Mark(6110) || !Pick(6090) || !G.bPaused ||
                G.Servicing->Phase()!=EPhase::Inspect || !Served(false)) return Fail(TEXT("Arrival and berth controls"));
            InspectAge=G.Servicing->Age;
            Stop(TEXT("bay"),27,Keep);
            break;
        case 16:
            if (!Mark(6100+1-Berth,true)) return Fail(TEXT("Survivor pin"));
            Stop(TEXT("berth"),42);
            break;
        case 17:
            if (!P.ConsoleDeck->TextCount || !Pick(6090) || !G.bPaused || G.Servicing->Age!=InspectAge)
                return Fail(TEXT("Inspection advanced service"));
            break;
        case 18:
            if (!Pick(6090) || G.bPaused) return Fail(TEXT("Resume service"));
            break;
        case 19:
            if (G.Servicing->Age<2.25) return false;
            if (G.Servicing->Phase()!=EPhase::Repair && G.Servicing->Phase()!=EPhase::Rearm)
                return Fail(TEXT("Expected a working service arm"));
            Stop(TEXT("service"),65);
            break;
        case 20:
            if (G.Servicing->Phase()!=EPhase::Ready) return false;
            if (!Served(true)) return Fail(TEXT("Fighter condition or empty berth changed incorrectly"));
            Stop(TEXT("ready"),27,Keep);
            break;
        case 21:
            if (G.Servicing || C.BattleTime<.2) return false;
            if (!View(1) || !Pick(Glacier ? 3020 : 3010)) return Fail(TEXT("Next duel camera"));
            G.bFastDuel=true;
            Stop(TEXT("launch"),40);
            break;
        default:
        {
            if (C.BattleTime<36.) return false;
            const auto& Store=C.DuelStats->Flight->Stores[int32(Glacier)];
            if (!Manifest(Turret) || G.Supply.PartsMask!=Parts || Store.Sorties!=1+int32(Fighter) ||
                Store.Fighters[Berth].Sorties!=int32(Fighter)) return Fail(TEXT("Unexpected next launch"));
            UE_LOG(LogTemp,Display,TEXT("Service verified | %d frames | %s | %s | sorties %d | replacement %d | mounts %d | parts %d"),
                Take,*Side,*Choice,Store.Sorties,Store.Fighters[Berth].Sorties,C.Loadout.ForShip(Glacier).Rack->Installed(),Parts);
            return true;
        }
        }
        ++Step;
        Wait=FMath::Max(Wait,4);
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaServiceTest,"Aquila.Windows.Service",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaServiceTest::RunTest(const FString&)
{
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    const TCHAR* Args=FCommandLine::Get();
    FString Dir,Saves,Wing,Side,Job;
    const bool Film=FParse::Param(Args,TEXT("AquilaServiceFilm"));
    if (!TestTrue(TEXT("Fresh isolated service test"),Game && Pawn && Game->Session()==EAquilaSession::Menu &&
        FParse::Param(Args,TEXT("AgentMode")) && FParse::Param(Args,TEXT("RenderOffscreen")) &&
        FParse::Value(Args,TEXT("AquilaServiceSide="),Side) && (Side==TEXT("Delta") || Side==TEXT("Glacier")) &&
        FParse::Value(Args,TEXT("AquilaServiceJob="),Job) && (Job==TEXT("Fighter") || Job==TEXT("Turret") ||
        (!Film && Job==TEXT("Keep"))) &&
        FParse::Value(Args,TEXT("AquilaSaveDir="),Saves) && !FPaths::IsRelative(Saves) &&
        FParse::Value(Args,TEXT("AquilaDuelDir="),Wing) && !FPaths::IsRelative(Wing) &&
        FParse::Value(Args,TEXT("AquilaArenaFrames="),Dir) && !FPaths::IsRelative(Dir) &&
        FPaths::GetCleanFilename(Wing)==TEXT("NextDuel") && FPaths::GetCleanFilename(Saves)==TEXT("Campaign") &&
        FPaths::GetCleanFilename(Dir)==TEXT("frames") && FPaths::GetPath(Wing)==FPaths::GetPath(Saves) &&
        FPaths::GetPath(Dir)==FPaths::GetPath(Wing) && !IFileManager::Get().DirectoryExists(*Wing))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaServiceWalk(*this,*Game,*Pawn,Dir,Side,Job,Film));
    return true;
}
#endif
