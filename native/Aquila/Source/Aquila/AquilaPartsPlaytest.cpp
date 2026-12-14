#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaMachineShop.h"
#include "AquilaShopGraphics.h"
#include "AquilaGameMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Each branch reopens the exact same win. Only the first duel's starting roster can be configured.
class FAquilaPartsPlaytest : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& G;
    AAquilaFlightPawn& P;
    FString Folder,Choice;
    bool Glacier;
    FAquilaShopGraphics Graphics;
    int32 Step=0,Wait=0,Frames=0,Slot=-1,Berth=-1;
    void View(const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
        Wait=4;
    }
    bool Manifest(bool Filled) const
    {
        const auto& Side=G.Campaign.Loadout.ForShip(Glacier);
        const auto& Other=G.Campaign.Loadout.ForShip(!Glacier);
        return Side.Rack && (Side.Rack->At(Slot)!=INDEX_NONE)==Filled &&
            Side.Rack->Installed()==FAquilaTurret::MountCount-int32(!Filled) &&
            Side.Rack->Stock.Num()==Side.Rack->Installed() && Other.Rack &&
            Other.Rack->Installed()==FAquilaTurret::MountCount;
    }
public:
    FAquilaPartsPlaytest(FAutomationTestBase& T,AAquilaGameMode& Mode,AAquilaFlightPawn& Pawn,FString Dir,FString Action,bool Side)
        : Test(T),G(Mode),P(Pawn),Folder(Dir),Choice(Action),Glacier(Side){}
    bool Update() override
    {
        if (Step==3 && Choice==TEXT("Fighter") && !Wait)
        {
            const auto State=Graphics.Prepare(Test,P.Workshop);
            if (State!=Graphics.Ready) return State==Graphics.Failed;
        }
        if (++Frames>5800) { Test.AddError(TEXT("Shared parts exceeded frame budget")); return true; }
        if (FScreenshotRequest::IsScreenshotRequested()) return false;
        if (Wait>0) { --Wait; return false; }
        const bool Win=Choice==TEXT("Win"), Keep=Choice==TEXT("Keep"), Turret=Choice==TEXT("Turret");
        const bool Fighter=Choice==TEXT("Fighter");
        const int32 Parts=Keep ? 3 : Glacier ? 1 : 2;
        auto& C=G.Campaign;
        if (Step==0 && Win)
        {
            auto Fit=FAquilaDuelLoadout::Carriers();
            auto& Other=Fit.ForShip(!Glacier);
            Other.FighterBerths=Glacier ? 8 : 5;
            if (!Glacier)
            {
                Other.Armor=EAquilaArmor::BareHull;
                Other.bReservePlates=Other.bShieldRecharger=false;
            }
            int32 Gap=0;
            FParse::Value(FCommandLine::Get(),TEXT("AquilaPartsGap="),Gap);
            if (Gap>0 && Gap<=FAquilaTurret::MountCount) Fit.ForShip(Glacier).Rack->Stock.RemoveAt(Gap-1);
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
            View(TEXT("win")); Step=2; return false;
        }
        if (Step==2 || Step==0)
        {
            if (!Test.TestTrue(TEXT("Open winning shop"),(Win ? P.ContinueDuel({},true) :
                P.ContinueDuel(Glacier,true)) && G.InShop() && G.Servicing->bGlacier==Glacier)) return true;
            // Freeze only this review clock while the initial scene loads. Read the exact saved millisecond.
            if (G.Servicing->InProgress()) G.bPaused=true;
            Step=3; Wait=10; return false;
        }
        if (Step>=3 && Step<=8)
        {
            if (!Test.TestTrue(TEXT("Shop active"),G.InShop() && P.Workshop && P.Workshop->Fits())) return true;
            const auto& W=*G.Servicing;
            if (Step==3)
            {
                Berth=W.Vacancy();
                Slot=W.EmptyMounts.IsEmpty() ? -1 : W.EmptyMounts[0];
                Test.AddInfo(FString::Printf(TEXT("Parts opened | %s %s | berth %d slot %d gaps %d parts %d time %.3f"),
                    W.Carrier(),*Choice,Berth+1,Slot+1,W.EmptyMounts.Num(),W.Supply.PartsMask,W.Work));
                if (!Test.TestTrue(TEXT("Same two vacancies"),W.Slots.Num()==2 && W.Count()==1 &&
                    W.EmptyMounts.Num()==1 && Manifest(false) && W.Supply.Duel==2)) return true;
                if (W.InProgress())
                {
                    if (!Test.TestTrue(TEXT("Resume correct single charge"),!Keep && !Win && W.Supply.PartsMask==Parts &&
                        W.Work>=2. && W.Work<4. && W.Job==(Fighter ? Berth : -1) && W.MountJob==(Turret ? Slot : -1) &&
                        !P.OrderShop() && !P.OrderShop(true) && !P.EndShop(false))) return true;
                    G.bPaused=false;
                    Step=6;return false;
                }
                if (!Test.TestTrue(TEXT("Same starting choices"),W.Supply.PartsMask==3 && W.CanOrder(true) &&
                    W.CanOrder(false) && W.Work==0.)) return true;
                if (Win) { View(TEXT("choice"));Step=4;return false; }
                if (Keep) { Step=8;return false; }
                if (!Test.TestTrue(TEXT("Order, reject both repeats and early departure"),P.OrderShop(Turret) &&
                    !P.OrderShop() && !P.OrderShop(true) && !P.EndShop(false))) return true;
                Step=5;return false;
            }
            if (Step==4)
            {
                Test.TestTrue(TEXT("Save to menu"),P.EndShop(true) && G.Session()==EAquilaSession::Menu);
                return true;
            }
            if (W.InProgress() && !Test.TestTrue(TEXT("Neither vacancy filled early"),W.Supply.PartsMask==Parts &&
                Manifest(false) && W.Count()==1 && W.EmptyMounts.Num()==1 && !P.Workshop->DispatchReady())) return true;
            if (Step==5 && W.Work>=2.)
            {
                if (Fighter && !Graphics.Check(Test,*P.Workshop,Graphics.Assembly,TEXT("ordered"))) return true;
                G.bPaused=true;View(TEXT("ordered"));Step=4;
            }
            else if (Step==6 && W.Work>=15.)
            {
                if (Fighter && !Graphics.Check(Test,*P.Workshop,Graphics.Hull,TEXT("cargo"))) return true;
                View(TEXT("cargo"));Step=7;
            }
            else if (Step==7 && !W.InProgress())
            {
                Wait=6;Step=8;
            }
            else if (Step==8)
            {
                if (!Test.TestTrue(TEXT("Only selected vacancy filled"),W.Supply.PartsMask==Parts && Manifest(Turret) &&
                    W.Count()==1+int32(Fighter) && W.EmptyMounts.Num()==int32(!Turret) &&
                    P.Workshop->DispatchReady()==Turret && (Keep || (!P.OrderShop(true) && !P.OrderShop())))) return true;
                if (Fighter && !Graphics.Check(Test,*P.Workshop,Graphics.Occupied,TEXT("result"))) return true;
                View(TEXT("result"));Step=9;
            }
            return false;
        }
        if (Step==9)
        {
            if (!Test.TestTrue(TEXT("Depart with the chosen manifest"),P.EndShop(false))) return true;
            Step=10;Wait=10;return false;
        }
        if (Step==10)
        {
            View(TEXT("next"));Step=11;return false;
        }
        if (G.Servicing) return false;
        G.bFastDuel=true;
        if (C.BattleTime<36.) return false;
        const auto& Store=C.DuelStats->Flight->Stores[int32(Glacier)];
        Test.TestTrue(TEXT("Same inventory after live launch"),Manifest(Turret) && G.Supply.PartsMask==Parts &&
            Store.Sorties==1+int32(Fighter) && Store.Fighters[Berth].Sorties==int32(Fighter));
        Test.AddInfo(FString::Printf(TEXT("Parts next | %s | sorties %d replacement %d slots %d parts %d"),
            *Choice,Store.Sorties,Store.Fighters[Berth].Sorties,C.Loadout.ForShip(Glacier).Rack->Installed(),G.Supply.PartsMask));
        return true;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaPartsWindowsTest,"Aquila.Windows.SharedParts",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)

bool FAquilaPartsWindowsTest::RunTest(const FString&)
{
    UGameViewportClient* View=GEngine->GameViewport;
    auto* World=View ? View->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* G=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    const auto Args=FCommandLine::Get();
    FString Action,Side,Dir,Saves;
    if (!TestTrue(TEXT("Private simulator branch"),Pawn && G &&
        FParse::Value(Args,TEXT("AquilaParts="),Action) && (Action==TEXT("Win") || Action==TEXT("Keep") ||
        Action==TEXT("Fighter") || Action==TEXT("Turret")) &&
        G->Session()==(Action==TEXT("Win") ? EAquilaSession::Simulator : EAquilaSession::Menu) &&
        FParse::Value(Args,TEXT("AquilaDuelDir="),Saves) && !FPaths::IsRelative(Saves) &&
        FPaths::GetCleanFilename(Saves)==TEXT("NextDuel") &&
        FParse::Value(Args,TEXT("AquilaDuelFrames="),Dir) && !FPaths::IsRelative(Dir) &&
        FParse::Value(Args,TEXT("AquilaWinner="),Side) && (Side==TEXT("Delta") || Side==TEXT("Glacier")))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaPartsPlaytest(*this,*G,*Pawn,Dir,Action,Side==TEXT("Glacier")));
    return true;
}
#endif
