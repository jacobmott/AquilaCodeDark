#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaBoarding.h"
#include "AquilaMachineShop.h"
#include "AquilaShopGraphics.h"
#include "AquilaGameMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Production actions and autonomous movement only. No keystrokes, clicks or damage overrides.
class FAquilaShopPlaytest : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& G;
    AAquilaFlightPawn& P;
    FString Folder;
    bool Glacier,Reopen;
    bool WaitingForPilot=false;
    int32 Step=0,Wait=0,Frames=0;
    int32 Job=-1;
    FAquilaShopGraphics Graphics;
    double StartX=0.;
    void Photo(const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
        Wait=4;
    }
public:
    FAquilaShopPlaytest(FAutomationTestBase& In,AAquilaGameMode& Mode,AAquilaFlightPawn& Player,FString Dir,bool Side)
        : Test(In),G(Mode),P(Player),Folder(MoveTemp(Dir)),Glacier(Side),Reopen(Mode.Session()==EAquilaSession::Menu){}
    bool Update() override
    {
        if ((Step==3 || Step==5) && !Wait)
        {
            const auto State=Graphics.Prepare(Test,P.Workshop);
            if (State!=Graphics.Ready) return State==Graphics.Failed;
            if (Step==5) G.bPaused=false;
        }
        if (++Frames>5200) { Test.AddError(TEXT("Shop test exceeded frame budget")); return true; }
        if (FScreenshotRequest::IsScreenshotRequested()) return false;
        if (Wait>0) { --Wait; return false; }
        auto& C=G.Campaign;
        if (Step==0)
        {
            if (Reopen)
            {
                if (!Test.TestTrue(TEXT("Resume saved job from menu"),P.ContinueDuel(Glacier) && G.InShop())) return true;
                const auto& W=*G.Servicing;
                if (!Test.TestTrue(TEXT("Reopened after one charge"),W.bGlacier==Glacier && W.InProgress() &&
                    W.Work>=2. && W.Work<4. && W.Count()==1 && !W.HasParts())) return true;
                Test.AddInfo(FString::Printf(TEXT("Shop resumed | time %.3f berth %d parts %d"),W.Work,W.Job+1,W.Supply.PartsMask));
                // Hold this test's restored clock at its saved time while graphics load.
                G.bPaused=true;
                Step=5; Wait=6;
                return false;
            }
            // The same one-loss matchups used for the Next duel test.
            auto Fit=FAquilaDuelLoadout::Carriers();
            auto& Other=Fit.ForShip(!Glacier);
            Other.FighterBerths=Glacier ? 8 : 5;
            if (!Glacier)
            {
                Other.Armor=EAquilaArmor::BareHull;
                Other.bReservePlates=Other.bShieldRecharger=false;
            }
            G.StartDuel(MoveTemp(Fit),true);
            P.ResetSessionView();
            G.bFastDuel=true;
            Step=1;
            return false;
        }
        if (Step==1)
        {
            if (!FAquilaDuelWing::Recovered(C)) return false;
            G.bPaused=true;
            Photo(TEXT("winner")); Step=2;
            return false;
        }
        if (Step==2)
        {
            if (!Test.TestTrue(TEXT("Shop command after a real win"),P.ContinueDuel({},true) && G.InShop() &&
                G.Servicing->bGlacier==Glacier && G.Servicing->Count()==1 && G.Servicing->HasParts())) return true;
            Wait=7; Step=3;
            return false;
        }
        if (Step==3)
        {
            if (!Test.TestTrue(TEXT("Fighter and delivery opening fit"),P.Workshop && P.Workshop->Fits())) return true;
            Photo(TEXT("empty")); Step=4;
            return false;
        }
        if (Step==4)
        {
            if (!Test.TestTrue(TEXT("One replacement only"),P.OrderShop() && !P.OrderShop())) return true;
            Step=40;
            return false;
        }
        if (Step==40)
        {
            if (G.Servicing->Work<2.) return false;
            if (!Graphics.Check(Test,*P.Workshop,Graphics.Assembly,TEXT("assembly"))) return true;
            G.bPaused=true;
            Photo(TEXT("assembly")); Step=41;
            return false;
        }
        if (Step==41)
        {
            Test.TestTrue(TEXT("Leave through Save and exit"),P.EndShop(true) && G.Session()==EAquilaSession::Menu);
            return true;
        }
        if (Step>=5 && Step<=11)
        {
            if (!Test.TestTrue(TEXT("Job stays on active carrier"),G.InShop() && P.Workshop && !G.Servicing->HasParts())) return true;
            const auto& W=*G.Servicing;
            if (!Test.TestTrue(TEXT("No early launch"),C.BattleTime==0. && W.Count()==(W.InProgress()?1:2))) return true;
            if (Step==5)
            {
                Job=W.Job;
                if (!Test.TestTrue(TEXT("No repeat order or early departure"),!P.OrderShop() && !P.EndShop(false))) return true;
                Photo(TEXT("reopened")); Step=6;
            }
            else if (Step==6 && W.Work>=4.)
            {
                P.WalkShop();
                if (!Test.TestNotNull(TEXT("Visitor in room"),P.ShopVisitor.Get())) return true;
                StartX=P.Workshop->Local(P.ShopVisitor->GetActorLocation()).X;
                Step=7;
            }
            else if (Step==7 && W.Work>=8.)
            {
                if (!Graphics.Check(Test,*P.Workshop,Graphics.Assembly,TEXT("gallery"))) return true;
                Photo(TEXT("gallery")); Step=8;
            }
            else if (Step==8 && W.Work>=16.)
            {
                if (!Graphics.Check(Test,*P.Workshop,Graphics.Hull,TEXT("transfer"))) return true;
                Photo(TEXT("transfer")); Step=9;
            }
            else if (Step==9 && W.Work>=23.5)
            {
                const auto Walk=P.Workshop->Local(P.ShopVisitor->GetActorLocation());
                const double Metres=Walk.X-StartX;
                Test.AddInfo(FString::Printf(TEXT("Shop walk | distance %.2f x %.2f y %.2f z %.2f"),Metres,Walk.X,Walk.Y,Walk.Z));
                Test.TestTrue(TEXT("Walk crossed from shop into hangar on a real floor"),Metres>51. && Walk.X>34. &&
                    FMath::Abs(Walk.Y-P.Workshop->WalkY)<1. && P.ShopVisitor->GetCharacterMovement()->IsMovingOnGround());
                if (!Graphics.Check(Test,*P.Workshop,Graphics.Hull,TEXT("crossed"))) return true;
                Photo(TEXT("crossed")); Step=10;
            }
            else if (Step==10)
            {
                P.LeaveShopWalk();
                P.bDeckView=true;
                Wait=6; Step=11;
            }
            else if (Step==11 && !W.InProgress())
            {
                // The pilot becomes visible on the delivery tick. Let the renderer
                // draw the occupied cockpit before checking this same shop.
                if (!WaitingForPilot)
                {
                    WaitingForPilot=true;
                    Wait=6;
                    return false;
                }
                Test.TestTrue(TEXT("Berthed at stop with one new fighter"),W.Mask()==3 && W.Job==Job &&
                    P.Workshop->Travel==P.Workshop->Dock && !P.OrderShop());
                if (!Graphics.Check(Test,*P.Workshop,Graphics.Occupied,TEXT("delivered"))) return true;
                Photo(TEXT("delivered")); Step=12;
            }
            return false;
        }
        if (Step==12)
        {
            if (!Test.TestTrue(TEXT("Leave for automatic service"),P.EndShop(false))) return true;
            Step=13; return false;
        }
        if (G.Servicing) return false;
        if (Step==13)
        {
            G.bFastDuel=true;
            if (C.BattleTime<36.) return false;
            const auto& W=C.DuelStats->Flight->Stores[int32(Glacier)];
            Test.TestTrue(TEXT("Survivor and replacement both flew"),W.Sorties==2 && W.Fighters[Job].Sorties==1 &&
                G.Supply.Duel==2 && G.Supply.PartsMask==(Glacier ? 1 : 2));
            Test.AddInfo(FString::Printf(TEXT("Shop second | sorties %d replacement %d"),W.Sorties,W.Fighters[Job].Sorties));
            Photo(TEXT("second")); Step=14; return false;
        }
        if (Step==14)
        {
            if (!FAquilaDuelWing::Recovered(C)) return false;
            if (!Test.TestTrue(TEXT("Third duel uses real second winner"),P.ContinueDuel())) return true;
            Test.TestTrue(TEXT("Parts not refreshed"),G.Supply.Duel==3 && G.Supply.PartsMask==(Glacier ? 1 : 2));
            Test.AddInfo(FString::Printf(TEXT("Shop third | winner %s parts %d"),G.Servicing->Carrier(),G.Supply.PartsMask));
            Step=15; return false;
        }
        if (Step==15)
        {
            G.bFastDuel=true;
            if (C.BattleTime<36.) return false;
            G.bPaused=true;
            Photo(TEXT("third")); Step=16; return false;
        }
        P.ReplayDuel();
        Test.TestTrue(TEXT("Replay resets trial"),G.Supply.Duel==1 && G.Supply.PartsMask==3 && C.BattleTime==0.);
        return true;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaShopWindowsTest,"Aquila.Windows.MachineShop",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaShopWindowsTest::RunTest(const FString&)
{
    UGameViewportClient* V=GEngine->GameViewport;
    auto* World=V ? V->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    FString Dir,Side,Saves;
    const auto Args=FCommandLine::Get();
    if (!TestTrue(TEXT("Isolated simulator shop"),
        Pawn && Game && (Game->Session()==EAquilaSession::Simulator || Game->Session()==EAquilaSession::Menu)
        && FParse::Value(Args,TEXT("AquilaDuelDir="),Saves) && !FPaths::IsRelative(Saves)
        && FPaths::GetCleanFilename(Saves)==TEXT("NextDuel")
        && FParse::Value(Args,TEXT("AquilaDuelFrames="),Dir) && !FPaths::IsRelative(Dir)
        && FParse::Value(Args,TEXT("AquilaWinner="),Side) && (Side==TEXT("Delta") || Side==TEXT("Glacier")))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaShopPlaytest(*this,*Game,*Pawn,Dir,Side==TEXT("Glacier")));
    return true;
}
#endif
