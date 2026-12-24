#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"
#include "AquilaShipwright.h"
#include "Misc/CommandLine.h"

namespace AquilaFoundry
{
    FString Blocker(const FAquilaBase& Base,int32 Tier)
    {
        using namespace AquilaShipyard;
        if (Tier==HarvesterTier)
        {
            if (Base.bHarvester) return TEXT("Already in service here");
        }
        else
        {
            if (Tier>Base.Unlocked+1) return FString::Printf(TEXT("Build a %s first"),OrderName(Tier-1));
            if (Tier>Base.Unlocked && Base.Secured<OrderPrice(Tier))
                return FString::Printf(TEXT("Secure %s here"),*CrateCount(OrderPrice(Tier)-Base.Secured));
            if (!Base.HasBerth()) return TEXT("All berths full");
        }
        const int32 Missing=OrderPrice(Tier)-Base.Stock;
        if (Missing>0) return FString::Printf(TEXT("Need %d more supplies"),Missing);
        return {};
    }
}

double AAquilaAtlas::FoundryClock() const
{
#if WITH_DEV_AUTOMATION_TESTS
    if (ReviewClock>0. && FParse::Param(FCommandLine::Get(),TEXT("AgentMode"))) return ReviewClock;
#endif
    const FDateTime Now=FDateTime::UtcNow();
    return Now.ToUnixTimestamp()+Now.GetMillisecond()*.001;
}

bool AAquilaAtlas::FoundryOrder(int32 Key)
{
    using namespace AquilaShipyard;
    // Looking at a model never spends supplies. Every choice, including the
    // highlighted model, starts a new orbit and dismisses any old quote.
    if (Key==FlyPast || (Key>=Catalog && Key<=Catalog+HarvesterTier))
    {
        if (Key!=FlyPast) DisplayTier=Key-Catalog;
        DeskLean=0.;
        QuotedTier=INDEX_NONE;
        Focus=INDEX_NONE;
        SurveyRay=FVector::ZeroVector;
        Notice=0.f;
        bAutoFrame=true;
        LaunchClock=Time;
        HullPass=0.;
        InspectHull(0.f);
        return true;
    }
    if (HullPass>=0.)
    {
        HullPass=1.;
        InspectHull(0.f);
        if (Key!=Consult) return true;
    }
    const auto& Base=Yard.Bases.FindChecked(Region);
    if (Key==Consult || Key==DismissQuote)
    {
        if (Base.OrderTier!=INDEX_NONE) DisplayTier=Base.OrderTier;
        QuotedTier=Key==Consult ? DisplayTier : INDEX_NONE;
        bAutoFrame=true;
        SpeakingUntil=Time+3.4;
        Notice=0.f;
        return true;
    }
    if (Key!=PlaceOrder && Key!=Handover)
    {
        QuotedTier=INDEX_NONE;
        return false;
    }
    bool Ok=false;
    if (Key==PlaceOrder)
    {
        if (QuotedTier!=DisplayTier || Base.OrderTier!=INDEX_NONE) return true;
        Ok=Yard.Commission(Region,DisplayTier,FoundryClock());
    }
    else
    {
        if (Base.OrderTier!=DisplayTier) return true;
        Ok=Yard.CollectOrder(Region,FoundryClock());
    }
    QuotedTier=Ok && Key==PlaceOrder ? DisplayTier : INDEX_NONE;
    Notice=Ok ? 0.f : 3.2f;
    LastDockOrder=Key;
    Feedback=Yard.Status;
    SpeakingUntil=Time+2.6;
    bPortFault=Yard.bFault;
    return true;
}

void AAquilaAtlas::DrawConstruction(const FAquilaBase& Base)
{
    using namespace AquilaOrbitArt;
    using namespace AquilaShipyard;
    const bool Machine=DisplayTier==HarvesterTier;
    const bool Watching=Base.OrderTier==DisplayTier;
    const double Seconds=FMath::Max(0.,double(Base.ReadyAt)-FoundryClock());
    const int32 Remaining=FMath::CeilToInt(FMath::Min(99999.,Seconds));
    const double Progress=Watching ? FMath::Clamp(1.-Seconds/OrderSeconds(DisplayTier),0.,1.) : -1.;
    if (HullPass>=0.)
    {
        DrawShowroom(Base,Remaining,Progress);
        return;
    }

    // Leave clear space beyond the lip. Bring out the comparisons when
    // reading a quote, or if there is an actual build at the mooring.
    if (QuotedTier!=INDEX_NONE || Watching) DrawMooring(Machine,Progress);
    AquilaShipwright::Apron(*Stage,ShopFloor(),YardHeading());
    DrawWorkshop(Base);
    DrawCatalog(Base,Remaining);
    DrawContract(Base,Progress,Remaining);
}

void AAquilaAtlas::DrawMooring(bool Machine,double Progress)
{
    using namespace AquilaOrbitArt;
    const auto View=FoundryView();
    const double Motion=AquilaInspection::ReducedMotion() ? 0. : Time;
    const auto Hull=AquilaShipwright::Slip(Machine ? 0 : DisplayTier,FoundryEye(),View);
    AquilaShipwright::BuildHull(*Stage,Hull,Machine ? 0 : DisplayTier,Motion,Machine ? -1. : Progress);
    const FVector Pad=FoundryEye()+View.RotateVector(FVector(42.,-9.4,4.9));
    AquilaShipwright::ServiceDeck(*Stage,Pad,View,Motion,Machine ? Progress : -1.,Machine);
    const FQuat Sign=View*FRotator(0.,180.,0.).Quaternion();
    WriteAt(Pad+View.RotateVector(FVector(-3.22,.44,-2.65)),Sign,TEXT("5.5 m"),.86,FColor(216,244,255));

    // The survey line is only as long as this hull. Trusses lead into the
    // distance instead of extending one slab across the observation deck.
    const FVector Under=Hull.Center+View.RotateVector(FVector(0.,0.,-FMath::Max(75.,Hull.Length*.169)));
    Stage->Shape(Steel,Under,FVector(7.,Hull.Length,6.),View);
    Stage->Shape(Mint,Under-View.GetForwardVector()*4.,FVector(2.,Hull.Length,2.3),View);
    for (double S : {-1.,1.})
    {
        const FVector End=Under+View.GetRightVector()*(Hull.Length*.5*S);
        Stage->Shape(Alloy,End,FVector(8.,5.,26.),View);
        Stage->Shape(Amber,End+View.GetUpVector()*15.,FVector(7.,7.,5.),View);
    }
    for (int32 I=1;I*50.<Hull.Length;++I)
        Stage->Shape(I%2 ? Steel : Alloy,Under+View.RotateVector(FVector(0.,50.*I-Hull.Length*.5,5.)),
            FVector(5.,2.4,I%2 ? 9. : 16.),View);
    const FVector Plate=Under-View.GetUpVector()*23.+View.GetRightVector()*(Hull.Length>900. ? 138. : 0.);
    Stage->Shape(Slate,Plate,FVector(9.,190.,39.),View);
    WriteAt(Plate-View.GetForwardVector()*5.,Sign,FString::Printf(TEXT("%d m   [F]"),int32(Hull.Length)),
        30.,Focus==FlyPast ? FColor::White : FColor(165,237,255));
    if (Course<=0.f)
        Nodes.Add({FlyPast,Machine ? Pad : Hull.Center,Machine ? 3. : Hull.Length*.5,Machine ? 2. : Hull.Length*.155,{}});
}

void AAquilaAtlas::DrawWorkshop(const FAquilaBase& Base)
{
    using namespace AquilaOrbitArt;
    using namespace AquilaShipyard;
    const FQuat Turn=YardHeading();
    const auto At=[&](FVector P){return ShopFloor()+Turn.RotateVector(P);};
    auto Box=[&](int32 Paint,FVector P,FVector Size)
    {
        Stage->Shape(Paint,At(P),Size,Turn);
    };
    auto Beam=[&](int32 Paint,FVector A,FVector B,double R)
    {
        Stage->Segment(Paint,At(A),At(B),R);
    };
    auto Spot=[&](int32 Key,FVector P,double R,double H)
    {
        if (Course<=0.f && HullPass<0. && Key!=ReadOnly) Nodes.Add({Key,At(P),R,H,{}});
    };
    auto Brand=[&](FVector P,double Yaw,const FString& Text,double Height,FColor Color)
    {
        if (HullPass<0.) FloatType(At(P),Turn*FRotator(0.,180.+Yaw,0.).Quaternion(),Text,Height,Color);
    };
    const FColor Chalk(220,244,255),Honey(255,214,126);
    const double Clock=AquilaInspection::ReducedMotion() ? 0. : Time;
    // Let the loose tools drift aside with the models as the quote arrives.
    const double Aside=FMath::SmoothStep(0.,1.,DeskLean);
    const FVector Pax(4.56,-2.25-.12*Aside,1.63+.054*FMath::Sin(Clock*1.15));
    const bool Hail=Focus==Consult || SpeakingUntil>Time;
    AquilaShipwright::Builder(*Stage,At(Pax),Turn*FRotator(0.,-14.,0.).Quaternion(),2.34,Time,Hail);
    Spot(Consult,Pax,.68,1.18);
    // Pax wears his identifier.
    const FQuat Vest=Turn*FRotator(0.,-30.,0.).Quaternion();
    const FVector Badge=At(Pax)+Vest.RotateVector(FVector(-.334,0.,-.088));
    Stage->Shape(Slate,Badge,FVector(.025,.48,.135),Vest);
    WriteAt(Badge-Vest.GetForwardVector()*.014,Vest*FRotator(0.,180.,0.).Quaternion(),
        TEXT("PAX   [H]"),.101,Focus==Consult ? Honey : Chalk);

    // A floating miniature of the station marks the way back to the port.
    const FVector Hub(6.86,-4.74-1.65*Aside,2.12+.084*FMath::Cos(Clock));
    const FQuat Spin=FRotator(-19.,-24.,Clock*14.).Quaternion();
    auto Ring=[&](int32 J)
    {
        const double Angle=J*UE_TWO_PI/24.;
        return Hub+Spin.RotateVector({0.,.64*FMath::Cos(Angle),.64*FMath::Sin(Angle)});
    };
    for (int32 J=0;J<24;++J)
    {
        Beam(Steel,Ring(J),Ring(J+1),.107);
        Beam(Focus==ExitDeck ? White : Ice,Ring(J)-FVector(.07,0.,0.),Ring(J+1)-FVector(.07,0.,0.),.033);
        if (J%6==0)
        {
            Beam(Alloy,Hub,Ring(J),.06);
            Box(Amber,Ring(J),{.26,.17,.16});
        }
    }
    Box(Slate,Hub,{.61,.31,.31});
    Box(Lamp,Hub-FVector(.315,0.,0.),{.06,.18,.18});
    Brand(Hub-FVector(0.,0.,.94),-27.,TEXT("Station"),.196,Chalk);
    if (HullPass>=0.) Nodes.Add({EndPass,At(Hub),.75,.82,{}});
    else Spot(ExitDeck,Hub,.75,.82);

    const double Bob=.066*FMath::Sin(Clock*.93);
    const FVector Crate(3.86,-2.47-1.49*Aside,.71+Bob);
    Box(Dark,Crate,{.84,1.06,.78});
    Box(Steel,Crate+FVector(0.,0.,.41),{.89,1.11,.10});
    for (double S : {-1.,1.})
    {
        Box(Focus==Shift ? Mint : Amber,Crate+FVector(0.,.414*S,.08),{.93,.077,.68});
        Box(Alloy,Crate+FVector(0.,.414*S,.45),{.93,.12,.065});
    }
    Brand(Crate+FVector(-.443,0.,.165),0.,TEXT("WORK"),.139,Honey);
    Brand(Crate+FVector(-.443,0.,-.012),0.,FString::Printf(TEXT("%d supplies"),Base.Stock),.122,Chalk);
    Spot(Shift,Crate,.53,.48);

    // A loose construction truss with docking collars shows what expansion buys.
    const bool CanGrow=Base.City<3;
    const int32 Signal=Focus==Growth ? Mint : Amber;
    const FVector Kit(7.29,4.64+1.20*Aside,2.21-Bob);
    const FQuat Cant=FRotator(0.,18.,-22.+6.*FMath::Sin(Clock)).Quaternion();
    auto Corner=[&](double Y,double Z){return Kit+Cant.RotateVector({0.,Y,Z});};
    for (double S : {-1.,1.})
    {
        Beam(Alloy,Corner(-.68,S*.164),Corner(.68,S*.164),.075);
        Box(Slate,Corner(S*.58,0.),{.38,.21,.56});
        Box(Signal,Corner(S*.58,0.),{.41,.23,.121});
        Box(Ice,Corner(S*.58,.31),{.08,.17,.06});
    }
    for (int32 J=0;J<4;++J)
    {
        const double Z=J%2 ? -.164 : .164;
        Beam(Amber,Corner(-.5+J*.25,Z),Corner(-.25+J*.25,-Z),.058);
    }
    Brand(Kit-FVector(0.,0.,.72),29.,CanGrow ? TEXT("Expand") : TEXT("Full yard"),.198,Honey);
    Brand(Kit-FVector(0.,0.,.95),29.,CanGrow ? TEXT("10 supplies") : TEXT("Level 3"),.171,Chalk);
    Spot(CanGrow ? Growth : ReadOnly,Kit,.72,.56);

    const bool Vessel=DisplayTier!=HarvesterTier && Base.Fleet[DisplayTier];
    const int32 Key=Vessel ? SelectHull+DisplayTier : Visit+Outfitting;
    const FVector Tool(4.53,2.83+1.2*Aside,1.34+Bob);
    if (Vessel)
    {
        // The wheel selects a ship already at this port.
        for (int32 I=0;I<16;++I)
        {
            auto Rim=[&](int32 J)
            {
                const double Theta=J*UE_TWO_PI/16.;
                return Tool+FVector(0.,.26*FMath::Cos(Theta),.26*FMath::Sin(Theta));
            };
            Beam(Alloy,Rim(I),Rim(I+1),.052);
            if (!(I%4)) Beam(Steel,Tool,Rim(I),.043);
        }
        Box(Focus==Key ? Mint : Amber,Tool,{.10,.14,.14});
    }
    else
    {
        Beam(Alloy,Tool-FVector(0.,.23,.25),Tool+FVector(0.,.08,.13),.105);
        Beam(Steel,Tool+FVector(0.,.17,.05),Tool+FVector(0.,0.,.20),.12);
        Beam(Alloy,Tool+FVector(0.,0.,.20),Tool+FVector(0.,.106,.33),.078);
        Beam(Alloy,Tool+FVector(0.,.17,.05),Tool+FVector(0.,.283,.18),.078);
    }
    Brand(Tool-FVector(0.,0.,.46),26.,Vessel ? (Base.Fit.Tier!=DisplayTier ? TEXT("Select") :
        Base.Fleet[DisplayTier]>1 ? TEXT("Cycle") : TEXT("Active")) : TEXT("Fit ship"),.137,Chalk);
    if (Vessel) Brand(Tool-FVector(0.,0.,.647),26.,FString::Printf(TEXT("#%d   x%d"),Base.Berths[DisplayTier][0],
        Base.Fleet[DisplayTier]),.128,Honey);
    Spot(Key,Tool-FVector(0.,0.,.14),.37,.55);
}

void AAquilaAtlas::DrawContract(const FAquilaBase& Base,double Progress,int32 Remaining)
{
    using namespace AquilaOrbitArt;
    using namespace AquilaShipyard;
    const bool Issued=QuotedTier==DisplayTier;
    const bool Paid=Progress>=0.;
    const bool Ready=Paid && !Remaining;
    const bool Machine=DisplayTier==HarvesterTier;
    const int32 Price=OrderPrice(DisplayTier);
    const auto Block=AquilaFoundry::Blocker(Base,DisplayTier);
    const bool CanBuy=Issued && !Paid && Base.OrderTier==INDEX_NONE && Block.IsEmpty();
    const FQuat Turn=YardHeading();
    const auto At=[&](FVector P){return ShopFloor()+Turn.RotateVector(P);};
    const double Up=FMath::SmoothStep(0.,1.,DeskLean);
    const double Raise=Issued && AquilaInspection::ReducedMotion() ? 1. : Up;
    const FColor Ink(7,21,36);
    const FColor Cream(250,234,178);
    const FQuat Swivel=Turn*FRotator(-23.,-13.,-6.).Quaternion();
    const FQuat Lettering=Swivel*FRotator(0.,180.,0.).Quaternion();

    // Pax sends the slip and loose winch forward to meet the player.
    const FVector Holder=At(FMath::Lerp(FVector(4.16,-1.52,1.31),FVector(3.24,-.43,1.68),Raise));
    auto Paper=[&](double X,double Y,double Z){return Holder+Swivel.RotateVector(FVector(X,Y,Z));};
    if (Issued && Raise>.025)
    {
        Stage->Shape(Slate,Holder,{.066,1.215,.578},Swivel);
        Stage->Shape(Alloy,Paper(-.037,0.,-.019),{.012,1.16,.54},Swivel);
        Stage->Shape(Steel,Paper(-.06,0.,.257),{.091,.42,.071},Swivel);
        for (double S : {-1.,1.})
        {
            Stage->Shape(Amber,Paper(-.095,.17*S,.253),{.041,.038,.068},Swivel);
            for (int32 J=0;J<10;++J)
                Stage->Shape(Dark,Paper(-.044,.55*S,J*.051-.241),{.008,.017,.017},Swivel);
        }
        const auto LineOfType=[&](double Z,const FString& LineText,double Size)
        {
            WriteAt(Paper(-.047,0.,Z),Lettering,LineText,Size,Ink);
        };
        const int32 Crew=FAquilaOrbitBattle::CrewForHull(Machine ? Base.Fit.Tier : DisplayTier,Machine || Base.bHarvester);
        const FString Length=Machine ? TEXT("5.5 m") : FString::Printf(TEXT("%d m"),int32(AquilaDockArt::HullLength(DisplayTier)));
        const FString Status=Paid ? (Ready ? TEXT("READY") : TEXT("PAID")) : CanBuy ? TEXT("QUOTE") : TEXT("LOCKED");
        LineOfType(.152,Status+TEXT("    /    ")+OrderName(DisplayTier),.075);
        const FString Dimensions=Machine ? Length+TEXT("    /    Extra harvester") :
            FString::Printf(TEXT("%s   /   %d bays   /   %d cargo   /   %d %s"),*Length,5+Base.City+DisplayTier,6+DisplayTier*5,Crew,Crew==1 ? TEXT("harvester") : TEXT("harvesters"));
        LineOfType(.058,Dimensions,.052);
        Stage->Shape(Steel,Paper(-.047,0.,.009),{.004,.96,.005},Swivel);
        FString Cost=FString::Printf(TEXT("%d supplies    /    %d s    /    %s"),Price,OrderSeconds(DisplayTier),*Base.StockAfter(Price));
        if (Paid) Cost=Ready ? FString::Printf(TEXT("Ready for pickup    /    %d supplies left"),Base.Stock) :
            FString::Printf(TEXT("%s   /   %d s left   /   %d supplies"),Progress<.33 ? TEXT("Frame") :
                Progress<.77 ? TEXT("Assembly") : TEXT("Final checks"),Remaining,Base.Stock);
        LineOfType(-.052,Cost,.061);
        const FString Detail=Machine ? TEXT("Cutter 1 to 2    /    Corvette and frigate 2 to 3") :
            DisplayTier==3 ? TEXT("Two dropships need four free cargo spaces.") :
            DisplayTier==2 ? TEXT("16 s more before the heavies arrive.") :
            DisplayTier==1 ? TEXT("8 s more before the heavies arrive.") : TEXT("Light hull for short runs.");
        LineOfType(-.14,!Paid && !CanBuy ? Block : Detail,.048);
        LineOfType(-.222,Paid ? (Ready ? TEXT("Take delivery with the handle.") : TEXT("You can leave while I finish.")) :
            CanBuy ? TEXT("Pull the handle to confirm.") : TEXT("Choose another model."),.051);
        const FVector Tab=Paper(-.005,-.43,-.348);
        Stage->Shape(Focus==DismissQuote ? Steel : Slate,Tab,{.06,.35,.124},Swivel);
        WriteAt(Tab-Swivel.GetForwardVector()*.032,Lettering,Paid ? TEXT("Browse") : TEXT("Back"),.064,Cream);
        if (Course<=0.f) Nodes.Add({DismissQuote,Tab,.168,.079,{}});
    }

    // The lever is a pair of rods, a moving cross grip and an advancing row
    // of teeth on a floating winch, visible from behind as well.
    const int32 Key=CanBuy ? PlaceOrder : Ready && Issued ? Handover : ReadOnly;
    const FVector Pivot=At(FMath::Lerp(FVector(4.4,-1.42,1.09),FVector(3.16,.54,1.35),Raise));
    const FQuat Mount=Turn*FRotator(0.,21.,0.).Quaternion();
    auto Local=[&](double X,double Y,double Z){return Pivot+Mount.RotateVector(FVector(X,Y,Z));};
    const int32 Signal=Focus==Key && Key!=ReadOnly ? White : Key==Handover ? Mint : Key==PlaceOrder ? Amber : Steel;
    if (Issued)
    {
        Stage->Shape(Steel,Pivot,{.36,.48,.21},Mount);
        Stage->Shape(Dark,Local(0.,0.,.096),{.265,.38,.077},Mount);
        const double Elapsed=OrderSeconds(DisplayTier)*(1.-Progress);
        const double Pull=Paid && !Ready ? (AquilaInspection::ReducedMotion() ? 1. : FMath::SmoothStep(0.,.25,Elapsed)) : 0.;
        const double Tilt=FMath::Lerp(.24,-.83,Pull);
        const FVector Grip=Local(.42*FMath::Sin(Tilt),0.,.092+.42*FMath::Cos(Tilt));
        for (double S : {-1.,1.})
        {
            const FVector Along=Mount.GetRightVector()*.174*S;
            Stage->Segment(Alloy,Pivot+Along,Grip+Along,.046);
            Stage->Shape(Slate,Pivot+Along*1.33,{.21,.077,.21},Mount);
            Stage->Shape(Signal,Grip+Along*1.19,{.079,.057,.126},Mount);
        }
        Stage->Shape(Signal,Grip,{.093,.408,.088},Mount);
        for (int32 I=-3;I<=3;++I)
            Stage->Shape(Dark,Grip+Mount.GetRightVector()*.04*I,{.095,.014,.09},Mount);

        const FQuat Badge=Mount*FRotator(-25.,0.,0.).Quaternion();
        const FQuat Face=Badge*FRotator(0.,180.,0.).Quaternion();
        const FVector Housing=Local(-.194,0.,.01);
        Stage->Shape(Slate,Housing,{.067,.50,.231},Badge);
        const FString Action=CanBuy ? FString::Printf(TEXT("Build for %d"),Price) : Paid ?
            (Ready ? TEXT("Collect") : TEXT("Building")) : TEXT("Locked");
        WriteAt(Housing+Badge.RotateVector({-.038,0.,.046}),Face,Action,.069,Cream);
        WriteAt(Housing+Badge.RotateVector({-.038,0.,-.04}),Face,Key!=ReadOnly ? TEXT("[Enter]") :
            Paid ? TEXT("Paid") : TEXT("[H]"),.055,FColor(177,235,255));
        for (int32 I=0;I<14;++I)
            Stage->Shape((I+.5)<Progress*14. ? Mint : Steel,Housing+Badge.RotateVector({-.044,(I-6.5)*.031,.128}),
                {.023,.021,.032},Badge);
        if (Key!=ReadOnly && Course<=0.f)
        {
            Nodes.Add({Key,Grip,.233,.112,{}});
            Nodes.Add({Key,Housing,.25,.173,{}});
        }
    }
    if (!Issued && Notice>0.f && !Feedback.IsEmpty())
    {
        const FQuat Board=Turn*FRotator(-26.,0.,0.).Quaternion();
        const FVector Spot=At({3.32,.44,.365});
        FloatType(Spot,Board*FRotator(0.,180.,0.).Quaternion(),
            Feedback,Feedback.Len()>38 ? .061 : .079,Cream);
    }
}
