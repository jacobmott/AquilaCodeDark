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

// Exercise the same two commands as the spectator panel and menu. No injected input or forced damage.
class FAquilaDuelWingPlaytest : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& Game;
    AAquilaFlightPawn& Pawn;
    FString Dir;
    bool Glacier, Resume;
    int32 Survivors, Step=0, Frames=0, Mask=0;
    using Phase=FAquilaDuelWing::EPhase;
    TOptional<Phase> Last;
    void Photo(const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),true,false);
        Frames=3;
    }
    void Setup()
    {
        // These are ordinary simulator fittings. Alter the opposing wing and protection before combat.
        auto Fit=FAquilaDuelLoadout::Carriers();
        auto& Other=Fit.ForShip(!Glacier);
        Other.FighterBerths=Survivors==0 ? 10 : (Glacier && Survivors==1) ? 8 : 5;
        if (!Glacier)
        {
            Other.Armor=EAquilaArmor::BareHull;
            Other.bReservePlates=Other.bShieldRecharger=false;
            Other.bShield=Survivors==1;
        }
        else if (Survivors==0)
        {
            Other.bShieldRecharger=false;
            Fit.Sentinel.bReserveCapacitor=true;
        }
        Game.StartDuel(MoveTemp(Fit),true);
        Pawn.ResetSessionView();
        Game.bFastDuel=true;
    }
public:
    FAquilaDuelWingPlaytest(FAutomationTestBase& InTest, AAquilaGameMode& G, AAquilaFlightPawn& P,
        const FString& Folder, bool Side, int32 Expected)
        : Test(InTest),Game(G),Pawn(P),Dir(Folder),Glacier(Side),Resume(G.Session()==EAquilaSession::Menu),Survivors(Expected) {}
    bool Update() override
    {
        if (FScreenshotRequest::IsScreenshotRequested()) return false;
        if (Frames>0) { --Frames; return false; }
        auto& C=Game.Campaign;
        if (Step==0)
        {
            if (Resume)
            {
                if (!Test.TestTrue(TEXT("The requested carrier is available on the menu"),Game.HasSavedWing[int32(Glacier)])) return true;
                Photo(TEXT("menu"));
                Step=3;
            }
            else
            {
                Setup();
                Step=1;
            }
            return false;
        }
        if (Step==1)
        {
            if (C.BattleTime>280.) { Test.AddError(TEXT("No decisive result within 280 simulated seconds")); return true; }
            if (!FAquilaDuelWing::Recovered(C)) return false;
            const auto& W=C.DuelStats->Flight->Stores[int32(Glacier)];
            if (!Test.TestTrue(TEXT("Real duel won, launched both fighters"),(Glacier ? C.EnemyHull : C.Hull)>0. && W.Fighters[0].Sorties && W.Fighters[1].Sorties)) return true;
            for (int32 I=0; I<2; ++I)
                if (W.Fighters[I].Leg==EAquilaEscortLeg::Berthed) Mask|=1<<I;
            Test.AddInfo(FString::Printf(TEXT("Winner %s | time %.2f | hull %.3f | mask %d | launches %d | landings %d"),
                Glacier ? TEXT("Glacier") : TEXT("Delta"),C.BattleTime,Glacier ? C.EnemyHull : C.Hull,Mask,W.Sorties,W.Dockings));
            Game.bPaused=true;
            Step=2; Frames=3;
            return false;
        }
        if (Step==2) { Photo(TEXT("winner")); Step=3; return false; }
        if (Step==3)
        {
            const bool Started=Resume ? Pawn.ContinueDuel(Glacier) : Pawn.ContinueDuel();
            if (!Test.TestTrue(TEXT("Start through the same action as the visible button"),Started && Game.Servicing.IsSet())) return true;
            const auto& W=*Game.Servicing;
            if (Resume) Mask=W.Mask();
            if (!Test.TestTrue(TEXT("Winning berths saved without renumbering"),W.bGlacier==Glacier && W.Count()==Survivors && W.Mask()==Mask)) return true;
            Step=4;
            return false;
        }
        if (Step==4 && Game.Servicing)
        {
            const auto& W=*Game.Servicing;
            const auto& Store=C.DuelStats->Flight->Stores[int32(Glacier)];
            if (!Last || *Last!=W.Phase()) { Last=W.Phase(); Frames=9; return false; }
            const TCHAR* Files[]={TEXT("arrival"),TEXT("repair"),TEXT("rearm"),TEXT("ready")};
            const TCHAR* Name=Files[int32(*Last)];
            if (Captured!=Name)
            {
                Captured=Name;
                Test.TestTrue(TEXT("The next fight waits for service"),C.BattleTime==0. && Store.Sorties==0);
                for (int32 I=0; I<2; ++I)
                {
                    const auto& F=Store.Fighters[I];
                    const auto& Saved=W.Slots[I];
                    if (!(Mask&(1<<I)))
                        Test.TestTrue(TEXT("Lost berth stays vacant"),F.Leg==EAquilaEscortLeg::Vacant && F.Hull==0.);
                    else if (*Last==Phase::Inspect)
                        Test.TestTrue(TEXT("Damage and supplies present before service"),F.Hull==Saved.Hull && F.Shield==Saved.Shield &&
                            F.ShotsLeft==Saved.ShotsLeft && F.SeekersLeft==Saved.SeekersLeft);
                    else if (*Last==Phase::Ready)
                        Test.TestTrue(TEXT("Fully serviced before launch"),F.Hull==F.FullHull && F.Shield==F.FullShield &&
                            F.ShotsLeft==F.Magazine && F.SeekersLeft==F.SeekerCapacity);
                }
                Photo(Name);
            }
            return false;
        }
        if (Step==4)
        {
            if (!Test.TestTrue(TEXT("Reached flight check"),Last && *Last==Phase::Ready)) return true;
            Game.bFastDuel=true;
            Step=5;
            return false;
        }
        if (Step==5)
        {
            if (C.BattleTime<36.) return false;
            const auto& W=C.DuelStats->Flight->Stores[int32(Glacier)];
            const auto& Other=C.DuelStats->Flight->Stores[int32(!Glacier)];
            int32 Flown=0;
            for (int32 I=0; I<FAquilaCarrierStores::MaxFighters; ++I)
                if (W.Fighters[I].Sorties) Flown|=1<<I;
            Test.AddInfo(FString::Printf(TEXT("Second duel | time %.2f | saved %d | flown %d | opponent %d"),C.BattleTime,Mask,Flown,Other.Sorties));
            Test.TestTrue(TEXT("Only recovered fighters launch against a fresh opponent"),Flown==Mask && W.Sorties==Survivors && Other.Sorties==2);
            Game.bPaused=true;
            Step=6; Frames=3;
            return false;
        }
        if (Step==6) { Photo(TEXT("second")); Step=7; return false; }
        Pawn.ReplayDuel();
        const auto& Replay=C.DuelStats->Flight->Stores[int32(Glacier)];
        Test.TestTrue(TEXT("Replay restores both starting berths"),C.BattleTime==0. && !Game.Servicing &&
            Replay.Fighters[0].Leg==EAquilaEscortLeg::Berthed && Replay.Fighters[1].Leg==EAquilaEscortLeg::Berthed);
        return true;
    }
private:
    FString Captured;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaWingWindowsTest,"Aquila.Windows.NextDuel",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaWingWindowsTest::RunTest(const FString&)
{
    UGameViewportClient* V=GEngine->GameViewport;
    auto* W=V ? V->GetWorld() : nullptr;
    auto* PC=W ? W->GetFirstPlayerController() : nullptr;
    auto* P=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* G=W ? W->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    FString Dir,Side,Saves;
    int32 Count=-1;
    const auto Args=FCommandLine::Get();
    if (!TestTrue(TEXT("Simulator or menu, isolated wing saves and requested test case"),
        G && P && (G->Session()==EAquilaSession::Simulator || G->Session()==EAquilaSession::Menu)
        && FParse::Value(Args,TEXT("AquilaDuelDir="),Saves) && !FPaths::IsRelative(Saves) && FPaths::GetCleanFilename(Saves)==TEXT("NextDuel")
        && FParse::Value(Args,TEXT("AquilaDuelFrames="),Dir) && FParse::Value(Args,TEXT("AquilaWinner="),Side)
        && (Side==TEXT("Delta") || Side==TEXT("Glacier")) && FParse::Value(Args,TEXT("AquilaExpected="),Count)
        && Count>=0 && Count<=2)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaDuelWingPlaytest(*this,*G,*P,Dir,Side==TEXT("Glacier"),Count));
    return true;
}
#endif
