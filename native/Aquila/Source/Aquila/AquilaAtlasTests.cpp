#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaAtlas.h"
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

// Aim rays at actual objects. No synthetic mouse, keyboard, or OS input.
class FAquilaAtlasWalk : public IAutomationLatentCommand
{
    using A=AAquilaAtlas;
    FAutomationTestBase& Test;
    AAquilaGameMode& G;
    AAquilaFlightPawn& P;
    FString Path;
    int32 Phase=0,Frames=0,Wait=0,Count=0,Take=0;
    bool bMenuShot=false;
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("AquilaAtlasTour"));

    bool Fail(const TCHAR* Why)
    {
        Test.AddError(FString::Printf(TEXT("Atlas step %d: %s"),Phase,Why));
        return true;
    }

    bool Press(int32 Key)
    {
        auto& R=*P.Atlas;
        for (const auto& N : R.Nodes) if (N.Key==Key)
        {
            if (R.Hit((N.Center-R.Eye).GetSafeNormal())!=Key) return false;
            R.Choose(Key);
            if (P.bCharting) R.Draw();
            return true;
        }
        return false;
    }

    bool Select(int32 Score)
    {
        auto& R=*P.Atlas;
        for (const auto& M : R.Marks)
        {
            const FVector Ray=(M.Center-R.Eye).GetSafeNormal();
            if (Ray.X<.926 || FMath::Abs(Ray.Z)>.24 || M.Strength<Score || R.Hit(Ray)!=M.Key) continue;
            R.Focus=M.Key;
            return true;
        }
        return false;
    }

    void Snap(const TCHAR* Name)
    {
        if (Film)
        {
            UE_LOG(LogTemp,Display,TEXT("Atlas stop | %s | %d"),Name,Take-1);
            Wait=Phase==15 ? 7 : Phase==17 ? 55 : 59;
            return;
        }
        FScreenshotRequest::RequestScreenshot(Path/(FString(Name)+TEXT(".png")),true,false);
        Wait=6;
    }
public:
    FAquilaAtlasWalk(FAutomationTestBase& T,AAquilaGameMode& Game,AAquilaFlightPawn& Pawn,FString Dir)
        : Test(T),G(Game),P(Pawn),Path(MoveTemp(Dir)) {}
    virtual bool Update() override
    {
        if (Phase==3 && P.Atlas && !P.Atlas->ChartReady()) return false;
        if (++Frames>6000) return Fail(TEXT("Timed out"));
        if (Film && Phase>=3 && Phase<=23 && (Phase!=3 || Wait<49))
            FScreenshotRequest::RequestScreenshot(Path/FString::Printf(TEXT("Chart%04d.png"),Take++),true,false);
        if (Wait>0)
        {
            if (Film && Phase==3 && Wait<=48)
            {
                const double Wave=FMath::Sin(PI*Wait/48.);
                P.Atlas->Eye=FVector(-2800.+Wave*78.,Wave*80.,0.);
                if (Wait==1) P.Atlas->Frame();
            }
            --Wait;
            return false;
        }
        auto* R=P.Atlas.Get();
        if (G.bCargoFault) return Fail(TEXT("Cargo fault"));
        if (R && R->Warp>0.f) return false;
        auto* B=R && R->Plane==A::Orbit ? &R->Visited.FindChecked(R->Current).Battle : nullptr;
        if (Phase>=12 && Phase<=21 && !B) return Fail(TEXT("Orbit unavailable"));
        switch (Phase)
        {
        case 0:
        {
            TSet<FString> Names;
            for (int32 Id=0;Id<AquilaAtlas::Galaxies;++Id) Names.Add(AquilaAtlas::Region(Id));
            if (Names.Num()!=2048 || AquilaAtlas::Describe(2047,1048575,5).Name.IsEmpty())
                return Fail(TEXT("Galaxy address collision"));
            G.ListHistory();
            if (!G.History.IsEmpty() || !G.LoadCargo() || G.Cargo.Total()!=0) return Fail(TEXT("Expected fresh profile"));
            G.StartDuel(FAquilaDuelLoadout::Carriers(),true);
            P.ResetSessionView();
            break;
        }
        case 1:
            if (G.HistoryStatus.IsEmpty())
            {
                if (G.Campaign.BattleTime>900.) return Fail(TEXT("Carrier duel stalled"));
                for (int32 I=0;I<6 && G.HistoryStatus.IsEmpty();++I) G.Tick(.25f);
                return false;
            }
            if (!G.ReturnToMenu()) return Fail(TEXT("Carrier duel exit"));
            P.ResetSessionView();
            Wait=12;
            break;
        case 2:
            if (P.Lobby && !P.Lobby->ChartReady()) return false;
            if (!Film && !bMenuShot) { bMenuShot=true; Snap(TEXT("menu")); return false; }
            P.EnterAtlas();
            if (!P.bCharting || P.Atlas->Pending!=0) return Fail(TEXT("Atlas entry or carrier loss"));
            Wait=Film ? 90 : 45;
            break;
        case 3:
        {
            const auto* Marker=R->Nodes.FindByPredicate([](const auto& N){return N.Key==A::Trait+4;});
            if (!Marker) return Fail(TEXT("Missing explosive lens"));
            const FVector Anchor=Marker->Center;
            R->Eye+=FVector(20.,-75.,60.);
            R->Draw();
            if (R->Hit((Anchor-R->Eye).GetSafeNormal())!=A::Trait+4 ||
                !R->Nodes.ContainsByPredicate([&](const auto& N){return N.Key==A::Trait+4 && N.Center.Equals(Anchor);}))
                return Fail(TEXT("Lens moved with camera"));
            R->Frame();
            R->Draw();
            if (R->Marks.Num()!=2048 || !Press(A::Trait+1) || !Press(A::Trait+1) || !Press(A::Trait+4) ||
                !Select(79)) return Fail(TEXT("Galaxy trait filtering or hit"));
            Wait=5;
            break;
        }
        case 4: Snap(TEXT("universe")); break;
        case 5: R->Choose(R->Focus); break;
        case 6:
            if (R->Plane!=A::Galaxy || !Press(A::Previous) || R->Sector!=1023 || !Press(A::Next) ||
                !Press(A::Jump) || R->Sector!=32 || !Press(A::Trait+1) || !Select(97))
                return Fail(TEXT("Sector wrap or difficulty"));
            Wait=5;
            break;
        case 7: Snap(TEXT("galaxy")); break;
        case 8: R->Choose(R->Focus); break;
        case 9:
            if (R->Plane!=A::System || R->Marks.Num()!=6 || AquilaAtlas::Risk(R->Region,R->Star)!=2)
                return Fail(TEXT("System travel"));
            if (R->Hit((R->Marks[1].Center-R->Eye).GetSafeNormal())!=A::Point+1) return Fail(TEXT("Planet hit"));
            R->Choose(A::Point+1);
            Wait=12;
            break;
        case 10: Snap(TEXT("planet")); break;
        case 11:
            if (!Press(A::Explore)) return Fail(TEXT("Explore planet"));
            break;
        case 12:
            if (B->Threats() || !R->PlotCourse((FVector(40.,-476.,0.)-R->Eye).GetSafeNormal()) ||
                !B->bMoving || !Press(A::Mine)) return Fail(TEXT("Mine or set course"));
            Wait=51;
            break;
        case 13:
            if (B->bMoving || FVector::Dist(B->Flagship,FVector(40.,-476.,0.))>1. ||
                !B->bShuttle || B->Landed) return Fail(TEXT("Premature cargo"));
            Snap(TEXT("mine"));
            break;
        case 14:
            if (!B->Landed) return false;
            if (B->Ore<3 || !Press(A::Mine) || !Press(A::Upgrade) || !B->bUpgraded || !Press(A::Hunt))
                return Fail(TEXT("Delivery, refit and patrol"));
            break;
        case 15:
            if (!B->Shots.ContainsByPredicate([](const auto& Shot){return Shot.bFriendly && !Shot.bBlast;})) return false;
            Snap(TEXT("fight"));
            break;
        case 16:
            if (!B->Wrecks.ContainsByPredicate([](const auto& W){return W.bLarge;})) return false;
            if (B->Unclaimed()<28 || !Press(A::Defend) || !Press(A::Collect)) return Fail(TEXT("Carrier kill and salvage"));
            break;
        case 17:
            if (B->Landed<5 || !B->Raids) return false;
            Snap(TEXT("salvage"));
            break;
        case 18:
            if (!Press(A::History) || !Press(A::Confirm) || R->Pending!=INDEX_NONE || G.Cargo.Recovered.Num()!=1)
                return Fail(TEXT("Historical loss claim"));
            Count=B->Landed;
            if (!Press(A::Flee)) return Fail(TEXT("Retreat"));
            if (!Film) R->Simulate(14.f);
            Wait=5;
            break;
        case 19:
            if (Film && B->Stolen<5) return false;
            if (!B->bAway || B->Stolen<5 || B->Landed!=Count) return Fail(TEXT("Wreck theft"));
            Snap(TEXT("repair"));
            break;
        case 20:
            if (!Press(A::Flee) || B->bAway || !B->Unclaimed()) return Fail(TEXT("Return to contested site"));
            Wait=Film ? 36 : 0;
            break;
        case 21:
            if (!Press(A::Bread+A::Galaxy) || R->Risk!=2 || R->Sector!=32 || !Press(A::Bread) ||
                R->Filters[1]!=70 || R->Filters[4]!=50 || !Press(A::Reset) || R->Filters[1] || R->Filters[4])
                return Fail(TEXT("Preserved filters or clear"));
            Wait=7;
            break;
        case 22: Snap(TEXT("clear")); break;
        case 23:
            if (!Press(A::Menu) || P.bCharting) return Fail(TEXT("Menu exit"));
            P.EnterAtlas();
            if (R->Pending!=INDEX_NONE || !Press(A::Resume)) return Fail(TEXT("Reopen or repeated loss"));
            break;
        case 24:
        {
            int32 Boxes=0;
            for (int32 N : G.Cargo.Boxes) Boxes+=N;
            if (!B || !B->bUpgraded || !B->bAway || B->Landed!=Count || Boxes!=Count || !Press(A::Menu))
                return Fail(TEXT("Retained site or cargo reload"));
            UE_LOG(LogTemp,Display,TEXT("Star Atlas | verified galaxy and sector boundaries, mining, patrol, theft, return and %d boxes"),Boxes);
            if (Film) UE_LOG(LogTemp,Display,TEXT("Star Atlas | filmed %d frames"),Take);
            return true;
        }
        }
        ++Phase;
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaAtlasTest,"Aquila.Windows.StarAtlas",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaAtlasTest::RunTest(const FString&)
{
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    const TCHAR* Args=FCommandLine::Get();
    FString Dir,Saves,Wing;
    if (!TestTrue(TEXT("Isolated star atlas test"),Game && Pawn && Game->Session()==EAquilaSession::Menu &&
        FParse::Param(Args,TEXT("AgentMode")) && FParse::Param(Args,TEXT("RenderOffscreen")) &&
        FParse::Param(Args,TEXT("AquilaHistoryTest")) &&
        FParse::Value(Args,TEXT("AquilaSaveDir="),Saves) && !FPaths::IsRelative(Saves) &&
        FParse::Value(Args,TEXT("AquilaDuelDir="),Wing) && !FPaths::IsRelative(Wing) &&
        FParse::Value(Args,TEXT("AquilaArenaFrames="),Dir) && !FPaths::IsRelative(Dir) &&
        FPaths::GetCleanFilename(Wing)==TEXT("NextDuel") && FPaths::GetCleanFilename(Saves)==TEXT("Campaign") &&
        FPaths::GetCleanFilename(Dir)==TEXT("frames") && FPaths::GetPath(Wing)==FPaths::GetPath(Saves) &&
        FPaths::GetPath(Dir)==FPaths::GetPath(Wing))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaAtlasWalk(*this,*Game,*Pawn,Dir));
    return true;
}
#endif
