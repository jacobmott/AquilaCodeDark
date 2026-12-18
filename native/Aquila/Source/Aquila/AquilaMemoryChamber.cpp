#include "AquilaBoardingBay.h"

void AAquilaBoardingBay::BuildMemoryChamber()
{
    const FColor Blue(171,226,255), Gold(255,204,134);
    // One continuous walking surface. Inlays, light pipes and joints never catch the walker.
    Part({-.69,0,-.15},{16.42,15.06,.30},Deck);
    Part({-.69,0,6.45},{16.42,15.06,.30},Spine);
    Part({7.4,0,3.15},{.24,15.06,6.3},Inset);
    Part({-8.9,0,4.95},{.24,3.5,2.7},Spine);
    Part({-8.61,0,4.1},{.42,4.42,.96},Graphite,false);
    Part({-8.38,0,4.1},{.05,3.98,.72},Window,false);
    Sign(TEXT("AI CORE"),{-8.33,0,4.1},.38,Gold,0.);

    // Recessed lintel, with the bottom rail below the picture and clear of its trim.
    Part({6.88,0,5.83},{.97,8.44,.74},Graphite,false);
    Part({6.36,0,5.81},{.08,8.22,.62},Window,false);
    Sign(TEXT("MEMORY ROOM"),{6.3,0,5.81},.46,Blue,180.);
    Part({6.89,0,.29},{1.04,8.2,.58},Spine);
    Part({6.32,0,.34},{.11,8.08,.29},Inset,false);
    for (int32 I=-23; I<=23; ++I)
        Part({6.252,.16*I,.34},{.03,.078,.18},Window,false);

    for (double S : {-1.,1.})
    {
        Part({-.75,7.4*S,3.15},{16.3,.24,6.3},Spine);
        Part({-8.9,4.625*S,3.15},{.24,5.75,6.3},Spine);
        // The inner edges of the jambs leave 3.50 m between them, clear to 3.60 m.
        Part({-8.61,1.98*S,1.8},{.42,.46,3.6},Graphite);
        Part({-8.38,1.84*S,1.8},{.04,.045,3.52},Amber,false);
        Part({-8.38,2.09*S,1.8},{.04,.09,3.52},Trim,false);
        Part({-8.34,1.47*S,4.1},{.035,.66,.025},Amber,false);
        Part({-8.68,4.68*S,2.82},{.19,4.5,4.6},Inset,false);
        Part({-8.56,4.68*S,2.82},{.08,4.18,4.27},Window,false);
        for (int32 I=0; I<7; ++I)
            Part({-8.46,(2.94+.58*I)*S,2.82},{.16,.11,4.13},Trim,false);
        Part({-8.42,4.68*S,4.98},{.04,4.18,.045},Ice,false);
        Part({6.3,3.29*S,5.81},{.03,1.28,.026},Ice,false);
        Part({6.3,2.48*S,5.81},{.03,.15,.026},Amber,false);
        Part({6.27,3.95*S,.34},{.035,.046,.19},Ice,false);

        // Five banks of paired removable cartridges. Terminate the structural
        // ribs behind the nearest corners of the two angled screens.
        constexpr double Pitch=2.15;
        constexpr double First=-8.33;
        Part({-2.955,6.99*S,2.34},{10.75,.68,4.68},Inset);
        Part({-2.955,6.57*S,.35},{10.75,.22,.55},Graphite,false);
        Part({-2.955,6.43*S,.21},{10.75,.07,.037},Ice,false);
        Part({-2.955,6.63*S,4.49},{10.75,.56,.35},Trim,false);
        for (int32 Bay=0; Bay<=5; ++Bay)
        {
            const double X=First+Pitch*Bay;
            Part({X,6.54*S,2.24},{.22,.39,4.48},Trim);
            Part({X,6.325*S,2.43},{.08,.052,3.75},Window,false);
            Part({X,6.284*S,3.82},{.045,.033,.64},Ice,false);
            Part({X,6.31*S,.69},{.28,.12,.13},Bronze,false);
            Beam({X,6.56*S,4.29},{X,5.35*S,5.73},.23,.23,Trim,false);
            Beam({X,6.39*S,4.37},{X,5.31*S,5.65},.057,.04,Ice,false);
            Beam({X,5.35*S,5.73},{X,3.59*S,6.19},.23,.22,Trim,false);
            if (Bay==5) continue;
            const double Center=X+Pitch*.5;
            Part({Center,6.61*S,2.45},{1.84,.12,3.46},Window,false);
            Part({Center,6.495*S,2.45},{.054,.135,3.5},Trim,false);
            for (int32 Row=0; Row<7; ++Row)
            {
                const double Z=1.03+.47*Row;
                for (int32 Slot=0; Slot<2; ++Slot)
                {
                    const double Socket=Center+(Slot ? .455 : -.455);
                    const int32 Key=Bay*7+Row*3+Slot+(S>0 ? 1 : 0);
                    Part({Socket,6.50*S,Z},{.78,.165,.36},Spine,false);
                    Part({Socket,6.396*S,Z+.018},{.69,.05,.22},Inset,false);
                    Part({Socket-.113,6.351*S,Z+.018},{.32,.047,.053},Trim,false);
                    Part({Socket+.236,6.36*S,Z+.018},{.074,.038,.039},
                        Key%13==0 ? Amber : Key%3==0 ? Ice : Window,false);
                }
            }
        }

        // Shadow wells beside the overhead arch. The long inner light runs
        // break at the center canopy, then meet the front header above the film.
        Part({-2.955,6.98*S,5.41},{10.75,.94,1.36},Window,false);
        Part({-1.3,5.26*S,5.83},{14.18,.33,.29},Graphite,false);
        Part({-1.3,5.10*S,5.73},{14.12,.054,.055},Ice,false);
        Part({-1.3,3.58*S,6.19},{14.18,.44,.21},Inset,false);
        Part({-1.3,3.58*S,6.064},{14.12,.092,.048},Ice,false);
        for (double X : {-6.45,2.98})
        {
            const double Span=X<0 ? 3.80 : 5.55;
            Part({X,1.30*S,6.22},{Span,.33,.18},Graphite,false);
            Part({X,1.30*S,6.105},{Span-.1,.067,.048},Ice,false);
        }
        for (int32 I=0; I<7; ++I)
        {
            const double X=-7.64+2.1*I;
            Part({X,4.95*S,.005},{.034,2.81,.010},Window,false);
            Part({X,4.45*S,6.28},{.06,1.26,.055},Graphite,false);
            Part({X,5.10*S,5.72},{.14,.13,.092},Trim,false);
        }
        Part({-1.,3.68*S,.006},{14.85,.116,.012},Inset,false);
        Part({-1.,3.68*S,.016},{14.82,.021,.009},Ice,false);
        for (double End : {-1.,1.})
        {
            const double Length=End<0 ? 4.15 : 4.53;
            const double X=-1.6+End*(3.12+.5*Length);
            Part({X,1.3*S,.006},{Length,.184,.012},Window,false);
            Part({X,1.3*S,.016},{Length,.039,.009},Ice,false);
            for (int32 I=0; I<3; ++I)
                Part({X+End*(Length*.5-.2-I*.12),1.3*S,.023},{.055,.184,.008},Trim,false);
        }
        Lamp({-4.32,5.28*S,4.02},FColor(82,160,239),620,7.1f);
        Lamp({2.08,4.95*S,4.61},FColor(114,186,245),730,8.6f);
    }

    // Match the console's inlaid floor dial to a recessed overhead reflector.
    const FRotator Flat=FRotator::ZeroRotator;
    Part({-1.6,0,.007},{6.75,6.75,.014},Inset,false,Flat,CylinderShape);
    Part({-1.6,0,.017},{6.23,6.23,.012},Deck,false,Flat,CylinderShape);
    Part({-1.6,0,6.19},{6.53,6.53,.20},Graphite,false,Flat,CylinderShape);
    Part({-1.6,0,6.06},{5.94,5.94,.10},Window,false,Flat,CylinderShape);
    Part({-1.6,0,6.0},{4.89,4.89,.12},Spine,false,Flat,CylinderShape);
    for (int32 I=0; I<64; ++I)
    {
        auto Rim=[I](double Offset,double Radius,double Z)
        {
            const double Angle=UE_TWO_PI*(I+Offset)/64.;
            return FVector(-1.6+Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle),Z);
        };
        Beam(Rim(0.,3.30,.022),Rim(1.,3.30,.022),.028,.012,Trim,false);
        Beam(Rim(.035,3.13,.029),Rim(.965,3.13,.029),.034,.013,I%16==0 ? Amber : Ice,false);
        Beam(Rim(0.,2.96,.029),Rim(1.,2.96,.029),.053,.012,Graphite,false);
        Beam(Rim(.5,3.21,.023),Rim(.5,3.26,.023),I%4==0 ? .08 : .022,.012,I%4==0 ? Bronze : Trim,false);
        Beam(Rim(.01,2.73,6.),Rim(.99,2.73,6.),.073,.048,I%8==0 ? Trim : Ice,false);
    }
    Lamp({-1.6,0,5.64},Blue,1320,11.f);
    Lamp({-7.29,0,3.95},Gold,420,5.9f);
}
