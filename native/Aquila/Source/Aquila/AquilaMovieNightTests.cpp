#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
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

// Directly exercise the spectator actions. Leave all OS and game input alone.
class FAquilaMovieNightPlaytest : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& G;
    AAquilaFlightPawn& P;
    FString Dir;
    int32 Stage=0, Frames=0, Wait=0, Index=0, Count=0;
    bool Reopen=false;
    FGuid Winner;
    void Picture(const TCHAR* Label)
    {
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Label)+TEXT(".png")),true,false);
        Wait=5;
    }
    void Menu()
    {
        G.ReturnToMenu();
        P.ResetSessionView();
        P.OpenShipHistory();
    }
    bool Fail(const TCHAR* Why) { Test.AddError(Why); return true; }
public:
    FAquilaMovieNightPlaytest(FAutomationTestBase& T,AAquilaGameMode& Game,AAquilaFlightPawn& Pawn,const FString& Path,bool Again)
        : Test(T),G(Game),P(Pawn),Dir(Path),Reopen(Again) {}
    virtual bool Update() override
    {
        // On a cold launch thousands of offscreen frames can pass while shaders prepare.
        if (++Frames>16000) return Fail(TEXT("Movie Night timeout"));
        if (Wait>0) { --Wait; return false; }
        switch (Stage)
        {
        case 0:
            G.ListHistory();
            if (Reopen)
            {
                if (G.History.Num()!=3) return Fail(TEXT("History did not survive relaunch"));
                P.OpenShipHistory();
                Stage=6;
                break;
            }
            if (!G.History.IsEmpty()) return Fail(TEXT("Expected an empty test archive"));
            P.OpenArena(true);
            P.ToggleMovieNight();
            ++Stage;
            break;
        case 1:
            if (!G.bArenaReady || G.Arena->Time<4.) break;
            if (!P.bMovieNight || P.MovieNightCuts<2) return Fail(TEXT("No fighter cuts"));
            G.bPaused=true;
            Count=P.MovieNightCuts;
            Picture(TEXT("arena"));
            ++Stage;
            break;
        case 2:
            Test.TestEqual(TEXT("Pause holds the camera"),P.MovieNightCuts,Count);
            P.StopMovieNight();
            P.WatchArena(0);
            P.SelectArenaLens(EAquilaArenaLens::Orbit);
            G.bPaused=false;
            // Advance the real game clock faster between displayed frames.
            for (int32 I=0; I<500 && G.Arena->FinishedAt<0.; ++I) G.Tick(.2f);
            Menu();
            if (G.History.Num()!=1 || !G.History[0].bSwap) return Fail(TEXT("Fighter history missing"));
            G.StartDuel(FAquilaDuelLoadout::Carriers(),true);
            P.ResetSessionView();
            P.ToggleMovieNight();
            ++Stage;
            break;
        case 3:
            if (G.Campaign.BattleTime<5.) break;
            if (!P.bMovieNight || P.MovieNightCuts<2) return Fail(TEXT("No carrier cuts"));
            Picture(TEXT("carriers"));
            ++Stage;
            break;
        case 4:
            if (G.Campaign.BattleTime>900.) return Fail(TEXT("Carrier fight did not finish"));
            if (!FAquilaDuelWing::Recovered(G.Campaign))
            {
                for (int32 I=0; I<3 && !FAquilaDuelWing::Recovered(G.Campaign); ++I) G.Tick(.25f);
                break;
            }
            if (!G.NextDuel()) return Fail(TEXT("No follow-up duel"));
            Winner=G.Supply.Winner;
            if (!Winner.IsValid()) return Fail(TEXT("No survivor identity"));
            P.ResetSessionView();
            ++Stage;
            break;
        case 5:
            if (G.Campaign.BattleTime>900.) return Fail(TEXT("Second fight did not finish"));
            if (G.HistoryStatus.IsEmpty()) { for (int32 I=0; I<4; ++I) G.Tick(.25f); break; }
            Menu();
            if (G.History.Num()!=3) return Fail(TEXT("Missing second carrier record"));
            {
                const auto& First=G.History[1];
                const auto& Second=G.History[0];
                const int32 S=First.Lost==1 ? 1 : 0;
                Test.TestTrue(TEXT("Only the survivor keeps its identity"),
                    First.Ship[S]==Winner && Second.Ship[S]==Winner && First.Ship[1-S]!=Second.Ship[1-S]);
            }
            Picture(TEXT("ships"));
            ++Stage;
            break;
        case 6:
            if (Index==G.History.Num())
            {
                Test.TestEqual(TEXT("Playback creates no new records"),Index,3);
                G.StartDuel(FAquilaDuelLoadout::Carriers(),true);
                P.ResetSessionView();
                P.ToggleDeltaDrive();
                Test.TestTrue(TEXT("An altered duel cannot pretend to be original"),G.HistoryStatus.Contains(TEXT("Edited")));
                Menu();
                UE_LOG(LogTemp,Display,TEXT("Movie Night test | verified %d replays | reopen %d"),Index,int32(Reopen));
                return true;
            }
            P.HistoryShip=G.History[Index].Ship[G.History[Index].Lost==2 ? 1 : 0];
            P.ShowHistoryPage();
            if (!Index) Picture(TEXT("battles"));
            if (Index==1)
            {
                P.HistoryShip=G.History[Index].Ship[G.History[Index].Lost==1 ? 1 : 0];
                P.ShowHistoryPage();
                Picture(TEXT("survivor"));
            }
            ++Stage;
            break;
        case 7:
            P.WatchHistory(Index);
            if (!P.bMovieNight || !G.InReplay() || G.NextDuel() || G.Save())
                return Fail(TEXT("Replay isolation failed"));
            ++Stage;
            break;
        case 8:
            if (G.Arena && !G.bArenaReady) break;
            if ((G.Arena ? G.Arena->Time : G.Campaign.BattleTime)<6.) break;
            if (!Index) Picture(TEXT("replay"));
            P.StopMovieNight();
            if (G.Arena) P.WatchArena(1);
            else P.WatchCarrier(0);
            ++Stage;
            break;
        case 9:
            if (P.bMovieNight) return Fail(TEXT("Manual camera released unexpectedly"));
            if (!G.ReplayFinished())
            {
                // Intentionally different frame intervals from capture.
                for (int32 I=0; I<8 && !G.ReplayFinished(); ++I) G.Tick(.167f);
                break;
            }
            if (!G.HistoryStatus.Contains(TEXT("verified"))) return Fail(TEXT("Replayed outcome changed"));
            P.OpenShipHistory();
            ++Index;
            Stage=6;
            break;
        }
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaMovieNightTest,"Aquila.Windows.MovieNight",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaMovieNightTest::RunTest(const FString&)
{
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    FString Dir,Saves,Wing;
    const TCHAR* Args=FCommandLine::Get();
    if (!TestTrue(TEXT("Isolated test menu"),Game && Pawn && Game->Session()==EAquilaSession::Menu &&
        FParse::Param(Args,TEXT("AgentMode")) && FParse::Param(Args,TEXT("RenderOffscreen")) &&
        FParse::Param(Args,TEXT("AquilaHistoryTest")) &&
        FParse::Value(Args,TEXT("AquilaSaveDir="),Saves) && !FPaths::IsRelative(Saves) &&
        FParse::Value(Args,TEXT("AquilaDuelDir="),Wing) && !FPaths::IsRelative(Wing) &&
        FPaths::GetCleanFilename(Wing)==TEXT("NextDuel") && FPaths::GetPath(Saves)==FPaths::GetPath(Wing) &&
        FParse::Value(Args,TEXT("AquilaArenaFrames="),Dir) && !FPaths::IsRelative(Dir))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaMovieNightPlaytest(*this,*Game,*Pawn,Dir,FParse::Param(Args,TEXT("ReopenHistory"))));
    return true;
}
#endif
