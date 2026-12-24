#include "AquilaFlightPawn.h"
#include "AquilaAtlas.h"
#include "AquilaBoardingBay.h"
#include "AquilaConsole.h"
#include "AquilaGameMode.h"
#include "AquilaMachineShop.h"

// Choose the piece on the workshop counter. The inspection socket lives on a
// separate surface, so even a very small scale model has a safe centre to press.
void AAquilaFlightPawn::ShopInstruments(FAquilaConsole& C)
{
    namespace K=AquilaConsoleArt;
    namespace D=AquilaDockArt;
    using namespace AquilaOrbitArt;
    auto* G=Game();
    if (!G || !G->InShop() || !Workshop || ShopVisitor) return;
    const auto& W=*G->Servicing;
    const bool Ordered=W.HasOrder();
    const bool Busy=W.InProgress();
    const bool Drawing=C.Press==INDEX_NONE;
    const bool Ready=Workshop->Fits();
    const bool HasRoute=ShopDeck && ShopDeck->ShopDeckReady();
    auto& Deck=C.Deck;
    const double Span=C.Width*2./C.Aspect;
    const int32 Accent=W.bGlacier ? Ice : Lamp;
    if (Drawing)
    {
        // A low brass rail at the visitor's station carries the optical controls.
        // It leaves the loading doors and travelling gantry unobstructed.
        auto Edge=[&](double X){return C.Point({.5+.088*X,.982-.00124*X*X},689.+5.*X*X);};
        for (int32 I=-5;I<5;++I)
        {
            const FVector A=Edge(I),B=Edge(I+1);
            Deck.Tools->Segment(Dark,A,B,56.*Span);
            Deck.Tools->Segment(Steel,A+FVector(-21.,0.,15.)*Span,B+FVector(-21.,0.,15.)*Span,16.*Span);
            Deck.Tools->Segment(Accent,A+FVector(-25.,0.,25.)*Span,B+FVector(-25.,0.,25.)*Span,3.*Span);
        }
        for (double X : {-5.,5.})
            Deck.Tools->Segment(Slate,Edge(X),Edge(X)+FVector(87.,0.,-139.)*Span,38.*Span);
    }
    if (!Ordered && !bDeckView)
    {
        const FString Stock=FString::Printf(TEXT("%s\nParts %d of 1\nFighters %d of %d\nTurrets %d of %d\n%s"),W.Carrier(),
            int32(W.HasParts()),W.Count(),W.Slots.Num(),FAquilaTurret::MountCount-W.EmptyMounts.Num(),FAquilaTurret::MountCount,
            W.HasParts() ? TEXT("One set buys one job") : TEXT("No parts left"));
        auto Socket=[&](int32 Key,FVector Body,FVector Badge,const FString& Hint,bool Enabled)
        {
            if (!Drawing) return C.Press==Key;
            const FVector2D UV=C.Site(Body);
            const FVector2D Mark=C.Site(Badge);
            if (UV.X<=0. || UV.Y<=0. || UV.X>=1. || UV.Y>=1.) return false;
            ConsoleHits.Add({Key,UV,.095,1});
            // Position the engraving just proud of the casting. Project the
            // world point each frame to account for lens and viewport changes.
            const FVector At=C.Point(Mark,890.);
            const FQuat Face=(-At).ToOrientationQuat();
            const double Size=890.*Span*.046;
            const FVector Across=Face.GetRightVector()*Size;
            const int32 Color=Deck.Focus==Key ? Pearl : Enabled ? Accent : Steel;
            for (double Side : {-1.,1.})
                Deck.Metal(Color,At+Across*(Side*.64),Size*FVector(.12,.13,.65),Face);
            Deck.Etch(Key,At,Face,Size,Hint);
            return false;
        };
        Socket(5003,Workshop->StockPoint(),Workshop->StockBadge(),Stock,W.HasParts());
        for (int32 Side=0;Side<2;++Side)
        {
            const bool Turret=Side!=0;
            const int32 Target=Turret ? (W.EmptyMounts.IsEmpty() ? INDEX_NONE : W.EmptyMounts[0]) : W.Vacancy();
            const bool Can=Ready && W.CanOrder(Turret);
            FString Hint=Turret ? TEXT("Build turret") : TEXT("Fighter / Robot pilot");
            if (Can)
            {
                Hint+=FString::Printf(TEXT("\n%s %02d\n1 set of parts\n%.0f seconds\n%s"),
                    Turret ? TEXT("Dispatch to mount") : TEXT("Deliver to berth"),Target+1,W.DeliverySeconds,
                    Turret ? TEXT("T to order") : TEXT("B to order"));
            }
            else Hint+=!Ready ? TEXT("\nCheck shop clearance") : !W.HasParts() ? TEXT("\nNo parts left") :
                Turret ? TEXT("\nAll mounts filled") : TEXT("\nNo empty berths");
            if (Socket(5001+Side,Workshop->OrderPoint(Turret),Workshop->OrderBadge(Turret),Hint,Can))
            {
                if (Can) OrderShop(Turret);
                return;
            }
        }
    }
    if (C.Key(5007,-4,-3,D::Return,TEXT("Save and exit\nResume this carrier at dispatch")))
    {
        EndShop(true);
        return;
    }
    const FString Route=HasRoute ? TEXT("Send a deck robot\nWASD to take over\nF to rejoin\nR to return\nTab to leave") :
        TEXT("Robot route unavailable");
    if (C.Key(5008,-3,-3,D::Tower,Route,HasRoute))
    {
        if (HasRoute) WalkShop(true);
        return;
    }
    if (C.Key(5009,-2,-3,K::Eye,TEXT("Survey the gallery\nF follows delivery\nHold Z near a robot pilot\nTab to return")))
    {
        WalkShop();
        return;
    }
    if (Ordered)
    {
        const bool Gun=W.MountJob!=INDEX_NONE;
        const double Fill=FMath::Clamp(W.Work/W.DeliverySeconds,0.,1.);
        const TCHAR* Stage=Gun ?
            (W.Work<10. ? TEXT("Packing turret") : W.Work<18. ? TEXT("Moving to dispatch") :
                Busy ? TEXT("Deck handoff") : TEXT("Turret delivered")) :
            (W.Work<4. ? TEXT("Setting fuselage") : W.Work<9. ? TEXT("Joining wings") :
                W.Work<12. ? TEXT("Assembly check") : W.Work<13. ? TEXT("Opening hangar") :
                W.Work<25. ? TEXT("Moving to berth") : Busy ? TEXT("Securing cart") : TEXT("Fighter delivered"));
        const int32 Left=FMath::Max(0,FMath::CeilToInt32(W.DeliverySeconds-W.Work));
        const FString Status=FString::Printf(TEXT("%s\n%s %02d\n%d%% complete\n%s"),Stage,
            Gun ? TEXT("Turret mount") : TEXT("Hangar berth"),1+(Gun ? W.MountJob : W.Job),FMath::FloorToInt32(Fill*100.),
            Busy ? *FString::Printf(TEXT("Handoff in %d s"),Left) : TEXT("No parts left"));
        C.Key(5010,0,-3,Gun ? K::Gun : D::Fighter,Status,!Busy,Fill);
        if (Drawing)
        {
            for (int32 I=0;I<20;++I)
            {
                const double X=(I-9.5)*.0104+(I<10 ? -.049 : .049);
                const FVector Pt=C.Point({.5+X,.943},614.);
                const int32 Coat=I+1<=20.*Fill ? (Busy ? Accent : Mint) :
                    Busy && I==FMath::FloorToInt32(20.*Fill) ? Amber : Slate;
                Deck.Metal(Dark,Pt,FVector(16.,11.,23.)*Span,FQuat::Identity);
                Deck.Metal(Coat,Pt-FVector(9.,0.,0.)*Span,FVector(4.,7.,16.)*Span,FQuat::Identity);
            }
        }
    }
    if (C.Key(5005,2,-3,K::Camera,bDeckView ? (Ordered ? TEXT("Follow delivery") : TEXT("Return to counter")) :
        TEXT("Watch the hangar"),bDeckView))
    {
        bDeckView=!bDeckView;
        return;
    }
    if (C.Key(5006,3,-3,G->bPaused ? K::Play : K::Pause,G->bPaused ? TEXT("Resume work") : TEXT("Pause work"),G->bPaused))
    {
        G->Command(8);
        return;
    }
    const TCHAR* Launch=Busy ? TEXT("Delivery pending\nWait for handoff") :
        W.HasParts() ? TEXT("Save parts and fly\nService survivors\nKeep the spare parts") :
        TEXT("Next duel\nService the wing\nLaunch when ready");
    if (C.Key(5004,4,-3,Busy ? K::Anchor : D::Gate,Launch,!Busy))
    {
        if (!Busy) EndShop(false);
        return;
    }
    if (!G->WingError.IsEmpty())
        C.Key(5011,0,3,K::Stop,G->WingError,true);
}
