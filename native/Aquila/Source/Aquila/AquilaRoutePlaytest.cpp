#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "AquilaMachineShop.h"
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

class FAquilaRoutePlaytest : public IAutomationLatentCommand
{
    using Leg=AAquilaFlightPawn::EShopLeg;
    FAutomationTestBase& Test;
    AAquilaGameMode& G;
    AAquilaFlightPawn& P;
    FString Dir;
    TWeakObjectPtr<AAquilaBoardingWalker> Visitor;
    bool Glacier;
    int32 Step=0,Frames=0,Wait=0,Progress=0,Idle=0;
    double Distance=0.,Biggest=0.;
    FVector Last=FVector::ZeroVector;
    bool CrossedOut=false,CrossedBack=false,Entered=false,Returned=false;
    int32 Issued=-1;
    void View(const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),true,false);
        Wait=4;
    }
public:
    FAquilaRoutePlaytest(FAutomationTestBase& Owner,AAquilaGameMode& Mode,AAquilaFlightPawn& Pawn,FString Folder,bool B)
        :Test(Owner),G(Mode),P(Pawn),Dir(MoveTemp(Folder)),Glacier(B){}
    bool Update() override
    {
        if (++Frames>6400) { Test.AddError(TEXT("Round trip exceeded frame budget")); return true; }
        if (Step>0 && Step<13)
        {
            if (!Test.TestTrue(TEXT("Same walker in same shop"),Visitor.IsValid() && Visitor.Get()==P.ShopVisitor &&
                P.ShopDeck && P.Workshop && G.InShop() && G.Campaign.BattleTime==0.)) return true;
            const auto Here=Visitor->GetActorLocation();
            const double M=FVector::Distance(Last,Here)*.01;
            Distance+=M;
            Biggest=FMath::Max(Biggest,M);
            Last=Here;
            const auto Local=P.ShopDeck->GetActorTransform().InverseTransformPosition(Here)*.01;
            const double A=Glacier ? -4.9 : -45.4;
            if (FMath::Abs(Local.Y-A)<.3 && FMath::Abs(Local.X)<.9)
            {
                if (P.ShopLeg==Leg::Outward) CrossedOut=true;
                if (P.ShopLeg==Leg::Return) CrossedBack=true;
            }
            const auto Shop=P.Workshop->Local(Here);
            if (FMath::Abs(Shop.X+35.)<.3 && FMath::Abs(Shop.Y+31.)<.8 && Shop.Z>8.8 && Shop.Z<9.1)
            {
                if (P.ShopLeg==Leg::Outward) Entered=true;
                if (P.ShopLeg==Leg::Return) Returned=true;
            }
            if (M>.005) Idle=0;
            else if (++Idle>390)
            {
                Test.AddError(FString::Printf(TEXT("Crew stopped | step %d point %d | deck %s | shop %s"),
                    Step,P.ShopStop,*Local.ToString(),*Shop.ToString()));
                return true;
            }
        }
        if (FScreenshotRequest::IsScreenshotRequested()) return false;
        if (Wait>0) { --Wait; return false; }
        if (Step==0)
        {
            if (!Test.TestTrue(TEXT("Valid one-loss shop at rest"),G.InShop() && G.Servicing->bGlacier==Glacier &&
                G.Servicing->HasParts() && G.Servicing->Count()==1 && P.Workshop && P.Workshop->Fits() &&
                P.ShopDeck && P.ShopDeck->ShopDeckReady() && P.ShopDeck->IsDeltaTree()!=Glacier)) return true;
            if (!Test.TestTrue(TEXT("Peregrine lift and lane clear"),P.ShopDeck->ShopFlightLaneClear())) return true;
            P.WalkShop(true);
            Visitor=P.ShopVisitor.Get();
            if (!Test.TestTrue(TEXT("Start on foot without ordering"),Visitor.IsValid() && !P.OrderShop())) return true;
            Last=Visitor->GetActorLocation();
            Wait=6; Step=1; return false;
        }
        if (Step<13)
        {
            const auto Deck=P.ShopDeck->GetActorTransform().InverseTransformPosition(Last)*.01;
            const auto Shop=P.Workshop->Local(Last);
            auto& W=*G.Servicing;
            if (Step<7 && !Test.TestTrue(TEXT("No spend while walking"),W.HasParts() && W.Job==INDEX_NONE)) return true;
            if (Step==1) { View(TEXT("station")); Step=2; }
            else if (Step==2 && CrossedOut) { View(TEXT("airlock")); Step=3; }
            else if (Step==3 && P.ShopStop==3 && Deck.Y>P.ShopDeck->HangarDoorY()-171.)
            { View(TEXT("shuttle")); Step=4; }
            else if (Step==4 && P.ShopStop==5 && Deck.X< -51.)
            { View(TEXT("ramp")); Step=5; }
            else if (Step==5 && P.ShopLeg==Leg::Counter)
            { Wait=22; Step=6; }
            else if (Step==6)
            {
                if (!Test.TestTrue(TEXT("Reached shop on original deck"),Entered && CrossedOut &&
                    Visitor->GetCharacterMovement()->IsMovingOnGround() && FMath::Abs(Shop.X+17.)<.6)) return true;
                View(TEXT("counter")); Step=7;
            }
            else if (Step==7)
            {
                Issued=W.Vacancy();
                if (!Test.TestTrue(TEXT("One order at counter"),P.OrderShop() && W.Job==Issued && !P.OrderShop())) return true;
                Step=8;
            }
            else if (Step==8 && W.Work>7.) { View(TEXT("assembly")); Step=9; }
            else if (Step==9 && W.Work>16.) { View(TEXT("cart")); Step=10; }
            else if (Step==10 && !W.InProgress() && Shop.X>63.4)
            {
                if (!Test.TestTrue(TEXT("Same deck, spent once, reached hangar"),W.Count()==2 &&
                    !W.HasParts() && P.ShopDeck->ShopFlightLaneClear() && !P.OrderShop())) return true;
                View(TEXT("berth")); Step=11;
            }
            else if (Step==11) { P.ReturnFromShop(); Step=12; }
            else if (Step==12)
            {
                if (Progress==0 && P.ShopStop==4 && Deck.X> -68.)
                { View(TEXT("descent")); ++Progress; }
                else if (P.ShopLeg==Leg::Home)
                {
                    const auto FromStart=FVector::Dist2D(P.ShopStops[0],Last)*.01;
                    Test.AddInfo(FString::Printf(TEXT("Crew round trip | %s | distance %.2f step %.3f home %.3f | berth %d"),
                        W.Carrier(),Distance,Biggest,FromStart,Issued+1));
                    if (!Test.TestTrue(TEXT("Both thresholds twice, no jumps, back at origin"),CrossedBack && Returned &&
                        FromStart<.4 && Distance>485. && Biggest<.21 && Visitor->GetCharacterMovement()->IsMovingOnGround())) return true;
                    View(TEXT("home")); Step=13;
                }
            }
            return false;
        }
        if (Step==13)
        {
            P.LeaveShopWalk();
            if (!Test.TestTrue(TEXT("Quick gallery still available"),G.InShop() && !P.ShopVisitor && P.Workshop)) return true;
            P.WalkShop();
            if (!Test.TestTrue(TEXT("Direct entrance"),P.ShopVisitor && P.ShopLeg==Leg::Gallery)) return true;
            P.LeaveShopWalk();
            if (!Test.TestTrue(TEXT("Return to ordinary service"),P.EndShop(false) && !P.ShopDeck && !P.Workshop)) return true;
            Step=14;return false;
        }
        if (G.Servicing) return false;
        G.bFastDuel=true;
        if (G.Campaign.BattleTime<36.) return false;
        const auto& Wing=G.Campaign.DuelStats->Flight->Stores[int32(Glacier)];
        Test.TestTrue(TEXT("One survivor and one replacement launched"),Wing.Sorties==2 && Wing.Fighters[Issued].Sorties==1);
        Test.AddInfo(FString::Printf(TEXT("Crew launch | total %d replacement %d"),Wing.Sorties,Wing.Fighters[Issued].Sorties));
        return true;
    }
};
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaShopRouteWindowsTest,"Aquila.Windows.CrewRoute",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaShopRouteWindowsTest::RunTest(const FString&)
{
    UGameViewportClient* V=GEngine->GameViewport;
    auto* World=V ? V->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    FString Dir,Side,Saves;
    const auto Args=FCommandLine::Get();
    if (!TestTrue(TEXT("Isolated saved simulator wing"),
        Pawn && Game && Game->Session()==EAquilaSession::Simulator && FParse::Param(Args,TEXT("AgentMode")) &&
        FParse::Value(Args,TEXT("AquilaDuelDir="),Saves) && !FPaths::IsRelative(Saves)
        && FPaths::GetCleanFilename(Saves)==TEXT("NextDuel")
        && FParse::Value(Args,TEXT("AquilaDuelFrames="),Dir) && !FPaths::IsRelative(Dir)
        && FParse::Value(Args,TEXT("AquilaResumeWing="),Side) && (Side==TEXT("Delta") || Side==TEXT("Glacier")))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaRoutePlaytest(*this,*Game,*Pawn,Dir,Side==TEXT("Glacier")));
    return true;
}
#endif
