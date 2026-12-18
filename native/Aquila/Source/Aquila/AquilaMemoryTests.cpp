#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaMemoryRoom.h"
#include "AquilaBoarding.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Exercise game actions directly. No operating system events or synthetic player input.
class FAquilaMemoryWalk : public IAutomationLatentCommand
{
    using Room=AAquilaMemoryRoom;
    FAutomationTestBase& Test;
    AAquilaGameMode& G;
    AAquilaFlightPawn& P;
    FString Path;
    int32 Stage=0, Count=0, Wait=0;
    double PausedAt=0;
    TWeakObjectPtr<Room> DeckRoom;
    TWeakObjectPtr<AAquilaBoardingWalker> Walker;
    TWeakObjectPtr<AController> Viewer;
    FVector StandingAt=FVector::ZeroVector;
    FGuid BattleId;
    int32 Row=0, Log=0, Filter=0;
    double SwitchedAt=0.;
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("AquilaMemoryFilm"));
    int32 Frame=0;
    bool Record(int32 Until)
    {
        if (!Film || Frame>=Until) return false;
        FScreenshotRequest::RequestScreenshot(Path/FString::Printf(TEXT("Wall%04d.png"),Frame++),true,false);
        return true;
    }
    bool Fail(const TCHAR* Msg){Test.AddError(Msg); return true;}
    void Snap(const TCHAR* Label)
    {
        FScreenshotRequest::RequestScreenshot(Path/(FString(Label)+TEXT(".png")),true,false);
        Wait=6;
    }
    void Look(FVector Eye,FRotator View)
    {
        auto* R=P.MemoryRoom.Get();
        R->Visitor->SetActorLocation(R->GetActorTransform().TransformPosition(Eye*100.),false,nullptr,ETeleportType::TeleportPhysics);
        R->Visitor->GetController()->SetControlRotation(View);
        Wait=8;
    }
    bool Press(Room::EKey Key)
    {
        auto* R=P.MemoryRoom.Get();
        const FVector At=R->Keys[Key].Face.GetLocation(), From(-5.3,0,1.64);
        const int32 Hit=R->PointedAt(From,(At-From).GetSafeNormal());
        if (Hit!=Key)
        {
            Test.AddError(FString::Printf(TEXT("Deck key %d occluded by %d"),int32(Key),Hit));
            return false;
        }
        R->Activate(Hit);
        return true;
    }
    bool EntryDisabled(Room& R)
    {
        if (R.Keys[Room::EnterReplay].Enabled) return false;
        R.Activate(Room::EnterReplay);
        return P.MemoryRoom==&R && !P.ReplayRoom && !G.InReplay() && R.Visitor && R.Visitor->GetController();
    }
    double Clock() const { return G.Arena ? G.Arena->Time : G.Campaign.BattleTime; }
    bool SameBattle(bool Fighter,bool Inside) const
    {
        auto* R=DeckRoom.Get();
        if (!R || !Walker.IsValid() || !Viewer.IsValid() || !G.InReplay() || G.ReplayFinished() ||
            G.Arena.IsSet()!=Fighter || G.bPaused==Fighter || !(Fighter ? G.bSlowArena : G.bFastDuel) ||
            R->Visitor!=Walker.Get() || R->Ship!=Row || R->Battle!=Log || R->Category!=Filter ||
            R->Selected()!=G.CurrentReplay() || !G.History.IsValidIndex(G.CurrentReplay()) ||
            G.History[G.CurrentReplay()].Id!=BattleId) return false;
        if (Inside) return !P.MemoryRoom && P.ReplayRoom==R && Viewer->GetPawn()==&P && P.GetController()==Viewer.Get();
        return P.MemoryRoom==R && !P.ReplayRoom && !P.bHistoryOpen && Viewer->GetPawn()==Walker.Get() &&
            Walker->GetController()==Viewer.Get() && Walker->GetActorLocation().Equals(StandingAt,2.);
    }
    bool EnterDirect(Room& R,bool Fighter)
    {
        if (!G.History.IsValidIndex(R.Selected()) || !R.Visitor || !Press(Room::Speed)) return false;
        DeckRoom=&R;
        Walker=R.Visitor.Get();
        Viewer=Walker->GetController();
        StandingAt=Walker->GetActorLocation();
        Row=R.Ship;
        Log=R.Battle;
        Filter=R.Category;
        BattleId=G.History[R.Selected()].Id;
        SwitchedAt=Clock();
        if (!SameBattle(Fighter,false) || !Press(Room::EnterReplay) ||
            !SameBattle(Fighter,true) || Clock()!=SwitchedAt) return false;
        P.StopMovieNight();
        if (Fighter)
        {
            P.WatchArena(0);
            P.SelectArenaLens(EAquilaArenaLens::Pilot);
        }
        else
        {
            P.ClearCarrierLens();
            P.WatchCarrier(1);
            P.ToggleCarrierTracking();
        }
        Wait=8;
        return true;
    }
public:
    FAquilaMemoryWalk(FAutomationTestBase& T,AAquilaGameMode& Game,AAquilaFlightPawn& Pawn,FString Dir)
        : Test(T),G(Game),P(Pawn),Path(MoveTemp(Dir)) {}
    virtual bool Update() override
    {
        if (++Count>16000) return Fail(TEXT("Memory Room timed out"));
        if (Wait>0) { --Wait; return false; }
        auto* R=P.MemoryRoom.Get();
        const bool Inside=Stage==32 || Stage==33 || Stage==42 || Stage==43;
        if (!R && !Inside && Stage!=0 && Stage!=9 && Stage!=10 && Stage!=22) return Fail(TEXT("Missing deck"));
        switch (Stage)
        {
        case 0:
            P.EnterMemoryRoom();
            Wait=25;
            break;
        case 1:
        {
            if (!R->Visitor || !R->Hulls.IsEmpty() || !R->ScreenMaterial) return Fail(TEXT("Empty deck state"));
            if (!EntryDisabled(*R)) return Fail(TEXT("Entered an empty archive"));
            auto* Capsule=R->Visitor->GetCapsuleComponent();
            const auto Shape=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight());
            const auto Deck=R->GetActorTransform();
            FCollisionQueryParams Q(SCENE_QUERY_STAT(MemoryWalk),false,R->Visitor);
            if (G.GetWorld()->SweepTestByChannel(Deck.TransformPosition(FVector(-530,0,96)),
                Deck.TransformPosition(FVector(-1600,0,96)),FQuat::Identity,ECC_Pawn,Shape,Q))
                return Fail(TEXT("Doorway blocked"));
            if (!G.GetWorld()->SweepTestByChannel(Deck.TransformPosition(FVector(-530,0,96)),
                Deck.TransformPosition(FVector(-110,0,96)),FQuat::Identity,ECC_Pawn,Shape,Q))
                return Fail(TEXT("Console lacks collision"));
            Snap(TEXT("arrival"));
            break;
        }
        case 2:
            if (!Press(Room::Play) || !G.Arena || G.InReplay()) return Fail(TEXT("New duel unavailable"));
            break;
        case 3:
            if (!G.bArenaReady || G.Arena->Time<2. || Record(150) || G.Arena->Time<4.) return false;
            if (!EntryDisabled(*R) || !R->Live) return Fail(TEXT("Entered a live recording"));
            Snap(TEXT("first"));
            break;
        case 4:
            if (!G.InReplay())
            {
                if (G.HistoryStatus.IsEmpty()) for (int32 I=0;I<6;++I) G.Tick(.25f);
                return false;
            }
            if (R->Hulls.Num()!=2 || !R->NewSave || !G.bPaused || !Press(Room::ScreenKey)) return Fail(TEXT("First duel not stored"));
            break;
        case 5:
            if (!G.bArenaReady || G.Arena->Time<6.) return false;
            Snap(TEXT("fighter"));
            Stage=31;
            return false;
        case 31:
        case 41:
            if (!EnterDirect(*R,Stage==31)) return Fail(TEXT("Direct view changed replay or possession"));
            break;
        case 32:
        case 42:
            if (!SameBattle(Stage==32,true) || P.bMovieNight) return Fail(TEXT("Lost direct manual camera"));
            if (Stage==32)
            {
                if (Clock()<=SwitchedAt || P.ArenaView!=0 || P.ArenaLens!=EAquilaArenaLens::Pilot)
                    return Fail(TEXT("Running fighter replay lost pilot view"));
                Snap(TEXT("inside-fighter"));
            }
            else
            {
                if (Clock()!=PausedAt || P.CarrierSide()!=1 || P.CarrierContact!=0)
                    return Fail(TEXT("Paused carrier lost target or advanced"));
                Snap(TEXT("inside-carrier"));
            }
            break;
        case 33:
        case 43:
            SwitchedAt=Clock();
            if (Stage==33) P.OpenShipHistory();
            else P.ReturnToMemoryRoom();
            if (!SameBattle(Stage==33,false) || Clock()!=SwitchedAt)
                return Fail(TEXT("Return changed the room, battle, rate, time or visitor"));
            Wait=8;
            break;
        case 34:
        case 44:
            if (!P.bMovieNight || !SameBattle(Stage==34,false) || (Stage==34 ? Clock()<=SwitchedAt : Clock()!=PausedAt))
                return Fail(TEXT("Room playback lost clock or selection after return"));
            if (!Press(Room::Speed) || (Stage==34 ? G.bSlowArena : G.bFastDuel))
                return Fail(TEXT("Room controls failed after direct view"));
            UE_LOG(LogTemp,Display,TEXT("Direct replay | %s | %s | returned at %.3f | selection and possession preserved"),
                Stage==34 ? TEXT("fighter") : TEXT("carrier"),*BattleId.ToString(EGuidFormats::Digits),SwitchedAt);
            if (Stage==44) Snap(TEXT("returned"));
            Stage=Stage==34 ? 6 : 15;
            return false;
        case 6:
            if (!G.ReplayFinished())
            {
                for (int I=0;I<8 && !G.ReplayFinished();++I) G.Tick(.16f);
                return false;
            }
            if (!G.HistoryStatus.Contains(TEXT("verified"))) return Fail(TEXT("Fighter playback mismatch"));
            Look({-4.38,0,.93},FRotator(10,180,0));
            break;
        case 7:
            Snap(TEXT("passage"));
            break;
        case 8:
            if (!Press(Room::Exit) || P.InMemoryRoom() || G.InReplay()) return Fail(TEXT("Exit did not reset"));
            Wait=4;
            break;
        case 9:
            G.StartDuel(FAquilaDuelLoadout::Carriers(),true);
            P.ResetSessionView();
            break;
        case 10:
            if (G.HistoryStatus.IsEmpty())
            {
                for (int I=0;I<6;++I) G.Tick(.25f);
                return false;
            }
            G.ReturnToMenu();
            P.ResetSessionView();
            P.EnterMemoryRoom(true);
            Wait=28;
            break;
        case 11:
            if (R->Hulls.Num()!=4 || G.History.Num()!=2 || !G.bPaused || !G.InReplay() || G.Arena)
                return Fail(TEXT("Reopened archive is incomplete"));
            if (!Press(Room::NextShip) || R->Ship!=1 || !Press(Room::PreviousShip) || R->Ship) return Fail(TEXT("Ship selection"));
            if (!Press(Room::Filter) || R->VisibleShips.Num()!=2 || !Press(Room::BattleRows)) return Fail(TEXT("Carrier filter"));
            if (!Press(Room::Play)) return true;
            break;
        case 12:
            if (Record(510) || G.Campaign.BattleTime<5.) return false;
            Snap(TEXT("theater"));
            break;
        case 13:
            if (!Press(Room::Play) || !G.bPaused) return Fail(TEXT("Pause failed"));
            PausedAt=G.Campaign.BattleTime;
            Look({-4.33,0,.93},FRotator(-16,0,0));
            break;
        case 14:
            if (G.Campaign.BattleTime!=PausedAt) return Fail(TEXT("Clock advanced on pause"));
            Snap(TEXT("desk"));
            Stage=41;
            return false;
        case 15:
            if (!Press(Room::Restart) || G.bPaused || G.Campaign.BattleTime>0.) return Fail(TEXT("Restart failed"));
            if (!Press(Room::Speed) || !G.bFastDuel || !Press(Room::Speed) || G.bFastDuel) return Fail(TEXT("Rate failed"));
            Look({-3.7,-2.5,.93},FRotator(6,14,0));
            break;
        case 16:
            if (G.Campaign.BattleTime<7.7) return false;
            Snap(TEXT("angle"));
            break;
        case 17:
            Look({-.5,2.0,.93},FRotator(9,22,0));
            break;
        case 18:
            Snap(TEXT("log"));
            break;
        case 19:
            if (!G.ReplayFinished())
            {
                for (int I=0;I<8 && !G.ReplayFinished();++I) G.Tick(.167f);
                return false;
            }
            if (!G.HistoryStatus.Contains(TEXT("verified"))) return Fail(TEXT("Carrier playback mismatch"));
            if (!Press(Room::Filter) || !G.Arena || !Press(Room::Filter) || R->VisibleShips.Num()!=2)
                return Fail(TEXT("Fighters and lost hulls"));
            Look({-5.3,0,.93},FRotator(2,0,0));
            break;
        case 20:
            Snap(TEXT("final"));
            break;
        case 21:
            if (!Press(Room::Exit)) return true;
            Wait=10;
            break;
        case 22:
            if (P.InMemoryRoom() || P.ReplayRoom || !P.GetController() || G.Session()!=EAquilaSession::Menu || G.InReplay() || G.Arena)
                return Fail(TEXT("Menu not restored"));
            G.ListHistory();
            if (G.History.Num()!=2 || G.UnreadableBattles) return Fail(TEXT("Unexpected write during playback"));
            UE_LOG(LogTemp,Display,TEXT("Memory Room | verified both replay results, doorway, controls and menu return"));
            return true;
        }
        ++Stage;
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaDeckTest,"Aquila.Windows.MemoryRoom",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaDeckTest::RunTest(const FString&)
{
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    const TCHAR* Args=FCommandLine::Get();
    FString Dir,Saves,Wing;
    if (!TestTrue(TEXT("Isolated empty archive"),Game && Pawn && Game->Session()==EAquilaSession::Menu &&
        FParse::Param(Args,TEXT("AgentMode")) && FParse::Param(Args,TEXT("RenderOffscreen")) &&
        FParse::Param(Args,TEXT("AquilaHistoryTest")) &&
        FParse::Value(Args,TEXT("AquilaSaveDir="),Saves) && !FPaths::IsRelative(Saves) &&
        FParse::Value(Args,TEXT("AquilaDuelDir="),Wing) && !FPaths::IsRelative(Wing) &&
        FPaths::GetCleanFilename(Wing)==TEXT("NextDuel") && FPaths::GetPath(Saves)==FPaths::GetPath(Wing) &&
        FParse::Value(Args,TEXT("AquilaArenaFrames="),Dir) && !FPaths::IsRelative(Dir))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaMemoryWalk(*this,*Game,*Pawn,Dir));
    return true;
}
#endif
