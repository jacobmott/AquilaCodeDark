#include "AquilaBoardingBay.h"
#include "AquilaBridgeLayout.h"
#include "Components/SceneComponent.h"

namespace
{
FVector CoreCenter(bool Delta)
{
    // Delta's command deck has a 16.35 m deep underside. Keep the occupied room below it.
    return Delta ? AquilaBridge::Center+FVector(0,0,-23.) : FVector(0,0,-12.);
}
}

FTransform AAquilaBoardingBay::CoreArrival() const
{
    const FVector Local=(CoreCenter(bDeltaTree)+FVector(-5.5,0,.96))*100.;
    return FTransform(GetActorQuat(),GetActorTransform().TransformPosition(Local));
}

void AAquilaBoardingBay::BuildAICore()
{
    const auto Flat=FRotator::ZeroRotator;
    auto* Room=BridgeFrame(RootComponent,bMemoryDeck ? FVector(-17.8,0.,0.) : CoreCenter(bDeltaTree));
    if (bMemoryDeck) Room->SetRelativeRotation(FRotator(0,180,0));
    const auto Metal=bDeltaTree ? Bronze : Trim, Pulse=bDeltaTree ? Amber : Ice;
    const FColor Ink=bDeltaTree ? FColor(255,211,149) : FColor(177,228,255);
    Part({0,0,-.15},{18.,15.,.3},Deck,true,Flat,BoxShape,Room);
    Part({0,0,5.05},{18.,15.,.3},Graphite,true,Flat,BoxShape,Room);
    for (double End : {-1.,1.})
    {
        // The archive deck shares its aft doorway with the existing core.
        if (!bMemoryDeck || End>0.)
            Part({8.9*End,0,2.5},{.24,15.,5.},Spine,true,Flat,BoxShape,Room);
        Part({0,7.4*End,2.5},{18.,.24,5.},Spine,true,Flat,BoxShape,Room);
        Part({0,7.21*End,1.05},{17.8,.14,.17},Metal,false,Flat,BoxShape,Room);
        for (double X : {-6.8,-3.4,0.,3.4,6.8})
        {
            Beam({X,7.22*End,.03},{X+.6,7.14*End,4.72},.14,.24,Metal,false,Room);
            Beam({X,6.98*End,4.68},{X,3.7*End,4.92},.12,.08,Pulse,false,Room);
        }
    }
    const FVector Emitter(2.5,0,0);
    Part(Emitter+FVector(0,0,.18),{3.1,3.1,.36},Metal,true,Flat,CylinderShape,Room);
    Part(Emitter+FVector(0,0,.46),{2.55,2.55,.25},Graphite,true,Flat,CylinderShape,Room);
    Part(Emitter+FVector(0,0,.60),{1.87,1.87,.065},Pulse,false,Flat,CylinderShape,Room);
    CoreFigure=BridgeFrame(Room,Emitter);
    Part({0,0,1.93},{.41,.71,.70},Window,false,Flat,OvalShape,CoreFigure);
    Part({0,0,2.71},{.34,.43,.42},Window,false,Flat,OvalShape,CoreFigure);
    // Separated luminous contours leave open space inside the projected figure.
    const double Widths[]={.25,.31,.36,.41,.37,.30,.36,.48,.59,.54,.27,.17,.22,.26,.24,.17};
    for (int32 I=0; I<UE_ARRAY_COUNT(Widths); ++I)
    {
        const double W=Widths[I]*(bDeltaTree ? 1.12 : .90);
        const double Z=.92+I*.135;
        for (int32 J=0;J<12;++J)
        {
            auto Point=[&](int32 K) { const double A=K*UE_TWO_PI/12.; return FVector(W*.72*FMath::Cos(A),W*FMath::Sin(A),Z); };
            Beam(Point(J),Point(J+1),.027,.026,Pulse,false,CoreFigure);
        }
    }
    for (double S : {-1.,1.})
    {
        const FVector Shoulder(0,.48*S,2.09), Elbow(-.12,.65*S,1.73);
        const FVector Palm(bDeltaTree ? -.48 : -.29, (bDeltaTree && S<0. ? .82 : .28)*S,bDeltaTree && S<0. ? 2.0 : 1.61);
        Beam(Shoulder,Elbow,.08,.07,Pulse,false,CoreFigure);
        Beam(Elbow,Palm,.055,.055,Pulse,false,CoreFigure);
        Part(Palm,{.10,.11,.075},Star,false,Flat,OvalShape,CoreFigure);
        Part({-.195,.105*S,2.75},{.045,.090,.043},Star,false,Flat,OvalShape,CoreFigure);
    }
    Sign(bDeltaTree ? TEXT("DELTA TREE") : TEXT("GLACIER TONGUE"),{8.62,0,4.46},.44,Ink,180,Room);
    Sign(TEXT("AI CORE"),{8.62,0,4.07},.21,Ink,180,Room);
    for (double Side : {-1.,1.})
    {
        const FVector Desk(3.9,4.4*Side,0);
        Part(Desk+FVector(0,0,.55),{1.25,2.65,1.10},Metal,true,Flat,BoxShape,Room);
        Part(Desk+FVector(-.08,0,1.12),{1.48,3.12,.14},Inset,true,Flat,BoxShape,Room);
        if (Side<0)
        {
            for (int32 I=0;I<4;++I)
            {
                const FVector Socket=Desk+FVector(-.15,(I-1.5)*.56,1.21);
                Part(Socket,{.77,.39,.07},Window,false,Flat,BoxShape,Room);
                if (I<3) Part(Socket+FVector(0,0,.11),{.62,.19,.22},Pulse,false,Flat,BoxShape,Room);
            }
        }
        else
        {
            Part(Desk+FVector(0,0,1.36),{.47,1.68,.17},Pulse,false,Flat,OvalShape,Room);
            Part(Desk+FVector(0,0,1.51),{.26,.68,.17},Star,false,Flat,OvalShape,Room);
        }
        Sign(Side<0 ? TEXT("LOGIC RACK") : TEXT("WEAPONS TABLE"),Desk+FVector(-.77,0,2.08),.27,Ink,180,Room);
        Sign(Side<0 ? TEXT("3 INSTALLED   /   1 OPEN") : bMemoryDeck ? TEXT("STANDBY") : TEXT("F   OPEN FITTINGS"),Desk+FVector(-.77,0,1.77),.15,Ink,180,Room);
        Lamp(Desk+FVector(-1,0,3.9),Ink,850,9.,Room);
    }
    if (bMemoryDeck) Sign(TEXT("MEMORY ROOM"),{-8.65,0,4.06},.34,Ink,0,Room);
    else
    {
        Part({-8.71,0,1.65},{.1,2.3,3.27},Metal,false,Flat,BoxShape,Room);
        Sign(TEXT("K   COMMAND DECK"),{-8.60,0,2.1},.21,Ink,0,Room);
    }
    Lamp({-4.6,0,4.2},FColor(211,222,226),1500,15.,Room);
}

void AAquilaBoardingBay::AnimateCore(double Clock,bool Speaking)
{
    if (!CoreFigure) return;
    const double Rise=(Speaking ? 5. : 2.)*FMath::Sin(Clock*(Speaking ? 3.5 : 1.35));
    CoreFigure->SetRelativeLocation(FVector(250,0,Rise));
    CoreFigure->SetRelativeRotation(FRotator(0,5.*FMath::Sin(Clock*.6),0));
}
