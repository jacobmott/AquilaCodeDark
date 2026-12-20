#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaAtlas.h"
#include "AquilaConsole.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Use the same surface queries as the player. No controller input, prewritten
// records or player saves. Both cuts follow the same orders on a fresh profile.
class FAquilaConsoleWalk : public IAutomationLatentCommand
{
    using A=AAquilaAtlas;
    FAutomationTestBase& Test;
    AAquilaGameMode& G;
    AAquilaFlightPawn& P;
    FString Dir;
    bool Film;
    int32 Phase=0,Frames=0,Wait=18,Remaining=0,Take=0;
    double PausedAt=0.,DraftAt=0.;
    FGuid Record,Hull;
    bool Fail(const TCHAR* Why)
    {
        Test.AddError(FString::Printf(TEXT("Console phase %d view %d: %s"),Phase,P.ConsoleView,Why));
        return true;
    }
    void Stop(const TCHAR* Name,int32 Length,bool Still=true)
    {
        Remaining=Film ? Length : int32(Still);
        if (Remaining) UE_LOG(LogTemp,Display,TEXT("Console stop | %s | %d"),Name,Take);
    }
    bool View(int32 Page) const
    {
        return P.ConsoleView==Page && P.ConsoleMode()==Page && P.ConsoleDeck &&
            !P.ConsoleDeck->IsHidden() && !P.ConsoleHits.IsEmpty() && !P.ConsoleDeck->Inlays.IsEmpty();
    }
    bool CheckSockets() const
    {
        auto& Deck=*P.ConsoleDeck;
        FAquilaConsole C{P,Deck,INDEX_NONE,P.ConsoleAspect,P.ConsoleWidth};
        for (const auto& H : P.ConsoleHits)
        {
            // The hull has overlapping projections. Every port is also in the tray.
            if (!H.Priority) continue;
            const int32 I=Deck.Inlays.IndexOfByPredicate([&H](const auto& T){return T.Key==H.Key;});
            if (I==INDEX_NONE || P.ConsoleHit(H.UV)!=H.Key || Deck.FindInlay(C.Point(H.UV,1.).GetSafeNormal())!=INDEX_NONE ||
                Deck.FindInlay(Deck.Inlays[I].Center.GetSafeNormal())!=I)
            {
                UE_LOG(LogTemp,Error,TEXT("Console socket %d at phase %d"),H.Key,Phase);
                return false;
            }
        }
        return true;
    }
    bool Has(int32 Key) const
    {
        return P.ConsoleHits.ContainsByPredicate([Key](const auto& H){ return H.Key==Key; });
    }
    bool Pick(int32 Key)
    {
        const auto* Hit=P.ConsoleHits.FindByPredicate([Key](const auto& H){return H.Key==Key;});
        if (!Hit) return false;
        const FVector2D UV=Hit->UV;
        if (P.ConsoleHit(UV)!=Key || !P.ConsolePick(UV)) return false;
        return !P.ConsoleDeck || P.ConsoleDeck->PinIndex==INDEX_NONE;
    }
    bool Pin(int32 Key)
    {
        auto& Deck=*P.ConsoleDeck;
        const int32 I=Deck.Inlays.IndexOfByPredicate([Key](const auto& T){return T.Key==Key;});
        if (I==INDEX_NONE || P.ConsoleWidth<=0.) return false;
        const FVector V=Deck.Inlays[I].Center-Deck.Eye;
        if (V.X<=0. || Deck.FindInlay(V.GetSafeNormal())!=I) return false;
        const double K=2.*V.X*P.ConsoleWidth;
        const FVector2D UV(.5+V.Y/K,.5-V.Z*P.ConsoleAspect/K);
        return UV.X>0. && UV.X<1. && UV.Y>0. && UV.Y<1. && P.ConsolePick(UV) && Deck.PinKey==Key;
    }
    bool DeckPick(int32 Key)
    {
        if (!P.OnDispatchDeck()) return false;
        auto& Deck=*P.Lobby;
        const auto* N=Deck.Nodes.FindByPredicate([Key](const auto& Node){ return Node.Key==Key; });
        if (!N) return false;
        const FVector Ray=(N->Center-Deck.Eye).GetSafeNormal();
        if (Deck.Hit(Ray)!=Key || Deck.FindInlay(Ray)!=INDEX_NONE || Deck.InspectClick(Ray)) return false;
        if (P.bHistoryOpen) P.SelectHistory(Key);
        else P.Dispatch(Key);
        return true;
    }
    bool PinRecord(int32 Key)
    {
        auto& Deck=*P.Lobby;
        const int32 I=Deck.Inlays.IndexOfByPredicate([Key](const auto& T){return T.Key==Key;});
        if (I==INDEX_NONE) return false;
        const FVector Ray=(Deck.Inlays[I].Center-Deck.Eye).GetSafeNormal();
        return Deck.FindInlay(Ray)==I && Deck.InspectClick(Ray) && Deck.PinKey==Key;
    }
public:
    FAquilaConsoleWalk(FAutomationTestBase& T,AAquilaGameMode& Mode,AAquilaFlightPawn& Pawn,const FString& Path,bool Movie)
        : Test(T),G(Mode),P(Pawn),Dir(Path),Film(Movie) {}

    virtual bool Update() override
    {
        if (++Frames>4800) return Fail(TEXT("Timeout"));
        if (Wait>0) { --Wait; return false; }
        if (FScreenshotRequest::IsScreenshotRequested()) return false;
        if (Remaining)
        {
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Desk%04d.png"),Take++),true,false);
            --Remaining;
            return false;
        }
        if (P.ConsoleView && !CheckSockets()) return Fail(TEXT("Shared surface or missing mark"));
        switch (Phase)
        {
        case 0:
            if (!P.OnDispatchDeck() || !P.Lobby->ChartReady()) return false;
            G.ListHistory();
            if (!G.History.IsEmpty() || G.UnreadableBattles || !DeckPick(A::HistoryBook)) return Fail(TEXT("Fresh archive"));
            break;
        case 1:
            if (!P.bHistoryOpen || !P.HistoryRows.IsEmpty() || !PinRecord(720)) return Fail(TEXT("Empty archive socket"));
            break;
        case 2:
            if (!P.Lobby->TextCount || !P.Lobby->DismissInspection() || !DeckPick(701)) return Fail(TEXT("Archive return"));
            break;
        case 3:
            if (!DeckPick(A::Simulator)) return Fail(TEXT("Simulator dispatch"));
            Wait=15;
            break;
        case 4:
            if (!View(1) || !Pick(3070) || !P.bIntercomOpen) return Fail(TEXT("Carrier radio"));
            Phase=49;
            Wait=4;
            return false;
        case 49:
            if (!Has(3071) || !Has(3072) || !Has(3073) || !Pick(3070) || P.bIntercomOpen)
                return Fail(TEXT("Radio fold"));
            Phase=50;
            Wait=4;
            return false;
        case 50:
            Phase=4;
            if (!View(1)) return Fail(TEXT("Carrier instruments"));
            Stop(TEXT("simulator"),30);
            break;
        case 5:
            if (!Pick(3010)) return Fail(TEXT("Delta camera"));
            Stop(TEXT("delta"),26,false);
            break;
        case 6:
            if (P.CarrierSide()!=0 || !Pick(3020)) return Fail(TEXT("Glacier camera"));
            Stop(TEXT("glacier"),26,false);
            break;
        case 7:
            if (P.CarrierSide()!=1 || !Pick(3001) || !P.bMovieNight) return Fail(TEXT("Movie Night"));
            Stop(TEXT("movie"),23,false);
            break;
        case 8:
            if (!Pick(3002) || P.bMovieNight) return Fail(TEXT("Overview"));
            break;
        case 9:
            if (!Pick(3003) || !G.bPaused) return Fail(TEXT("Pause"));
            PausedAt=G.Campaign.BattleTime;
            break;
        case 10:
            if (!Pin(3004)) return Fail(TEXT("Fitting mark"));
            Stop(TEXT("inspect"),42);
            break;
        case 11:
            if (!P.ConsoleDeck->TextCount || !Pick(3004) || G.bFittingOpen ||
                G.Campaign.BattleTime!=PausedAt) return Fail(TEXT("Inspection fired order or advanced battle"));
            break;
        case 12:
            if (!Pick(3004) || !G.bFittingOpen) return Fail(TEXT("Fitting"));
            Wait=10;
            break;
        case 13:
            if (!View(2) || !Pick(1000)) return Fail(TEXT("Delta bench"));
            Stop(TEXT("fitting"),30);
            break;
        case 14:
            if (P.bFitEnemy || !Pick(1001) || !P.bFitEnemy) return Fail(TEXT("Glacier bench"));
            Stop(TEXT("second"),35,false);
            break;
        case 15:
            if (!Pick(1003) || P.SelectedPart!=P.ArmorPart) return Fail(TEXT("Plating"));
            Stop(TEXT("armor"),33);
            break;
        case 16:
            if (!Has(1040) || !Has(1041) || !Has(1042) || !Pick(1004) || P.SelectedPart!=P.ShieldPart)
                return Fail(TEXT("Armor samples or shield"));
            Stop(TEXT("shield"),30);
            break;
        case 17:
            if (!Has(1043) || !Has(1044) || !Has(1045) || !Pick(1000)) return Fail(TEXT("Field samples"));
            break;
        case 18:
            if (!Pick(1002) || P.SelectedPart<0) return Fail(TEXT("Turret carousel"));
            break;
        case 19:
            if (!Has(1020) || !Has(1021) || !Has(1022) || !Pick(1023) ||
                P.PlacementWeapon!=EAquilaWeapon::PulseRepeater) return Fail(TEXT("Pulse selection"));
            break;
        case 20:
            if (!Pin(1023)) return Fail(TEXT("Sample reader"));
            Stop(TEXT("sample"),45);
            break;
        case 21:
            if (!P.ConsoleDeck->TextCount || !P.CloseReading() || !Pick(1010)) return Fail(TEXT("Socket tray"));
            Stop(TEXT("mounts"),25);
            break;
        case 22:
            for (int32 K=1200;K<1210;++K) if (!Has(K)) return Fail(TEXT("Mount missing"));
            if (!Pick(1206) || P.SelectedPart!=6 || !P.FittedTurret() ||
                P.FittedTurret()->Weapon!=EAquilaWeapon::PulseRepeater) return Fail(TEXT("Socket did not accept sample"));
            Stop(TEXT("fitted"),34,false);
            break;
        case 23:
            if (!Pick(1006) || G.bFittingOpen) return Fail(TEXT("Close fitting"));
            break;
        case 24:
            if (!View(1) || !Pick(3000)) return Fail(TEXT("Leave simulator"));
            break;
        case 25:
            if (P.ConsoleView || !DeckPick(A::Arena)) return Fail(TEXT("Arena dispatch"));
            break;
        case 26:
            if (!G.bArenaReady) return false;
            if (!View(3)) return Fail(TEXT("Fighter instruments"));
            Stop(TEXT("arena"),35);
            break;
        case 27:
            if (!Pick(2008) || !G.ArenaDraft) return Fail(TEXT("Equipment"));
            DraftAt=G.Arena->Time;
            break;
        case 28:
            if (!View(4) || !Pick(2104) || G.ArenaDraft->Side[0].Mount[0]!=EAquilaArenaTurret::Echo)
                return Fail(TEXT("Delta missile draft"));
            break;
        case 29:
            if (!Pin(2104)) return Fail(TEXT("Wing reader"));
            Stop(TEXT("equipment"),34);
            break;
        case 30:
            if (!P.ConsoleDeck->TextCount || !Pick(2122) || !G.ArenaDraft || G.Arena->Time!=DraftAt)
                return Fail(TEXT("Draft reader dismiss"));
            break;
        case 31:
            if (!Pick(2122) || G.ArenaDraft || G.Arena->Loadout.Side[0].Mount[0]!=EAquilaArenaTurret::Pulse)
                return Fail(TEXT("Discard draft"));
            break;
        case 32:
            if (!View(3)) return Fail(TEXT("Return to arena"));
            for (int32 I=0;I<600 && G.Arena->FinishedAt<0.;++I) G.Tick(.2f);
            if (G.Arena->FinishedAt<0. || !G.HistoryStatus.Contains(TEXT("Saved")) || !Pick(2000))
                return Fail(TEXT("Live duel did not save"));
            break;
        case 33:
            if (!DeckPick(A::HistoryBook)) return Fail(TEXT("History dispatch"));
            break;
        case 34:
            if (!P.bHistoryOpen || G.History.Num()!=1 || !G.History[0].bArena || P.HistoryRows.Num()!=2)
                return Fail(TEXT("Ship index"));
            Record=G.History[0].Id;
            Hull=G.History[0].Ship[0];
            Stop(TEXT("ships"),33);
            break;
        case 35:
            if (!PinRecord(710)) return Fail(TEXT("Ship reader"));
            Stop(TEXT("identity"),36,false);
            break;
        case 36:
            if (!P.Lobby->TextCount || !P.Lobby->DismissInspection() || !DeckPick(710) ||
                P.HistoryShip!=Hull || P.HistoryRows.Num()!=1) return Fail(TEXT("Choose ship"));
            Stop(TEXT("battles"),25,false);
            break;
        case 37:
            if (!PinRecord(710)) return Fail(TEXT("Battle reader"));
            Stop(TEXT("record"),41);
            break;
        case 38:
            if (!P.Lobby->TextCount || !P.Lobby->DismissInspection() || !DeckPick(710) ||
                !G.InReplay() || !P.bMovieNight) return Fail(TEXT("Enter replay"));
            break;
        case 39:
            if (!G.bArenaReady) return false;
            if (!View(3) || Has(2008) || Has(2007)) return Fail(TEXT("Replay edit controls"));
            Stop(TEXT("replay"),75);
            break;
        case 40:
            for (int32 I=0;I<720 && !G.ReplayFinished();++I) G.Tick(.167f);
            if (!G.ReplayFinished() || !G.HistoryStatus.Contains(TEXT("verified")) || !Pick(2000))
                return Fail(TEXT("Replay verification or exit"));
            break;
        case 41:
            if (!P.bHistoryOpen || G.InReplay() || G.History.Num()!=1 || G.History[0].Id!=Record ||
                P.HistoryShip!=Hull || !DeckPick(701) || P.HistoryShip.IsValid()) return Fail(TEXT("Battle return"));
            break;
        case 42:
            if (!DeckPick(701) || P.bHistoryOpen) return Fail(TEXT("Ship return"));
            break;
        default:
            if (!P.OnDispatchDeck() || G.Session()!=EAquilaSession::Menu || P.ConsoleView || G.UnreadableBattles)
                return Fail(TEXT("Final dispatch"));
            UE_LOG(LogTemp,Display,TEXT("Console verified | %d frames | carrier, fitting, mounted Pulse, wing discard, archive, verified replay"),Take);
            return true;
        }
        ++Phase;
        Wait=FMath::Max(Wait,4);
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaConsoleTest,"Aquila.Windows.Console",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaConsoleTest::RunTest(const FString&)
{
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    const TCHAR* Args=FCommandLine::Get();
    FString Dir,Saves,Wing;
    if (!TestTrue(TEXT("Isolated console test"),Game && Pawn && Game->Session()==EAquilaSession::Menu &&
        FParse::Param(Args,TEXT("AgentMode")) && FParse::Param(Args,TEXT("RenderOffscreen")) &&
        FParse::Param(Args,TEXT("AquilaHistoryTest")) &&
        FParse::Value(Args,TEXT("AquilaSaveDir="),Saves) && !FPaths::IsRelative(Saves) &&
        FParse::Value(Args,TEXT("AquilaDuelDir="),Wing) && !FPaths::IsRelative(Wing) &&
        FParse::Value(Args,TEXT("AquilaArenaFrames="),Dir) && !FPaths::IsRelative(Dir) &&
        FPaths::GetCleanFilename(Wing)==TEXT("NextDuel") && FPaths::GetCleanFilename(Saves)==TEXT("Campaign") &&
        FPaths::GetCleanFilename(Dir)==TEXT("frames") && FPaths::GetPath(Wing)==FPaths::GetPath(Saves) &&
        FPaths::GetPath(Dir)==FPaths::GetPath(Wing))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaConsoleWalk(*this,*Game,*Pawn,Dir,FParse::Param(Args,TEXT("AquilaConsoleFilm"))));
    return true;
}
#endif
