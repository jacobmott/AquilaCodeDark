#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "AquilaLandingCraft.h"

void AAquilaAtlas::DrawPier()
{
    using namespace AquilaOrbitArt;
    const bool Relay=Yard.Battle.World.LinkedEnvoy();
    const double T=AquilaInspection::ReducedMotion() ? 0. : ShoreTime;
    const double Power=LiftTime>=0. ? FMath::SmoothStep(.4,1.8,LiftTime) :
        1.-FMath::SmoothStep(6.3,7.55,ShoreTime);
    const double Ramp=LiftTime>=0. ? 1.-FMath::SmoothStep(0.,.82,LiftTime) :
        FMath::SmoothStep(7.5,8.8,ShoreTime);
    const FVector Craft=Shuttle();
    auto Part=[&](int32 Paint,FVector P,FVector Size,FQuat Q){ Metal(Paint,Craft+P*.64,Size*.64,Q); };
    AquilaLandingArt::Lander(Part,T,Ramp,Power);

    // A single line of amber lamps runs from the water to the disembarkation ramp.
    for (double S:{-1.,1.})
    {
        for (int32 I=0;I<7;++I)
        {
            const double X=33.-6.*I;
            Metal(Slate,{X,-58.+7.*S,.28},{.83,.83,.56});
            Metal(Lamp,{X,-58.+7.*S,.64},{.38,.38,.24});
        }
        for (int32 I=0;I<12;++I)
        {
            const double X=36.+I*2.;
            Metal(Steel,{X,-58.+8.6*S,.6},{1.42,1.4,1.72});
            Metal(I%3 ? Ice : Amber,{X,-58.+8.6*S,1.55},{1.24,.27,.15});
        }
        for (int32 I=0;I<5;++I)
            Metal(Alloy,{55.+I*1.8,-58.+2.4*S,1.51},{1.12,.17,.04});
    }
    Metal(Slate,{47.,-58.,.67},{23.,17.,1.54});
    for (int32 I=0;I<23;++I)
        Metal(I%4 ? Dark : Steel,{36.+I,-58.,1.45},{.976,16.97,.094});
    for (int32 I=0;I<32;++I)
    {
        const FQuat Q(FVector::UpVector,I*UE_DOUBLE_TWO_PI/32.);
        Metal(I%4 ? Alloy : Lamp,FVector(47.,-58.,1.52)+Q.RotateVector({7.5,0.,0.}),{.18,1.35,.035},Q);
    }
    Metal(Dark,{69.5,-58.,.65},{22.,6.,1.7});
    Metal(Steel,{60.7,-52.,.65},{4.4,6.,1.7});
    for (int32 I=0;I<8;++I)
    {
        const double X=63.3+I*.8,H=1.7+.22*I;
        Metal(Slate,{X,-51.,H*.5},{.8,10.,H});
        Metal(Alloy,{X,-51.,H},{.78,10.,.08});
        Metal(I%2 ? Lamp : Ice,{X-.41,-51.,H-.09},{.04,9.8,.068});
    }
    Metal(Steel,{75.,-51.,1.56},{11.4,10.,3.12});
    for (int32 I:{0,1,4,5})
    {
        const double X=60.+I*3.8;
        Metal(Slate,{X,-61.,1.93},{.21,.23,1.48});
        Metal(Lamp,{X,-61.,2.78},{.18,.21,.24});
    }
    for (double X:{61.9,77.1}) Metal(Alloy,{X,-61.,2.41},{3.8,.11,.11});
    DrawFerry();

    // Break up the reflections toward the gate. Each crest rises and falls in place.
    for (int32 I=0;I<176;++I)
    {
        const double X=36.+37.*FMath::Frac(.75488*I);
        const double Y=-45.+29.*FMath::Frac(.56984*I);
        const double Phase=T*1.8-X*.64+Y*.13;
        const double Glint=FMath::Square(.5+.5*FMath::Sin(Phase));
        Metal(I%9 ? Ice : Lamp,{X+.35*FMath::Cos(Phase),Y,.06+.09*Glint},{.08,1.6*Glint+.12,.037});
    }
    // Neighbours on the steps. The singers open their fans in time with the bells.
    // The relay crew wear paired receivers, each with an independent light.
    for (int32 I=0;I<5;++I)
    {
        const int32 Step=I%2 ? 6 : I==2 ? 1 : 3;
        const FVector Feet(63.3+.8*Step,-51.+1.8*(I-2),1.74+.22*Step);
        const double Beat=T*UE_DOUBLE_TWO_PI/4.+I*.43;
        const double Scale=I==1 || I==4 ? .84 : 1.;
        const FQuat Face=FRotator(0.,198.+(I-2)*5.+4.*FMath::Sin(Beat),0.).Quaternion();
        auto Suit=[&](int32 Paint,FVector P,FVector Size,FRotator Tilt=FRotator::ZeroRotator)
        {
            Metal(Paint,Feet+Face.RotateVector(P*Scale),Size*Scale,Face*Tilt.Quaternion());
        };
        const double Z=1.54+.044*FMath::Sin(Beat);
        const int32 Trim=Relay ? Mint : I%2 ? Lamp : Ice;
        for (double S:{-1.,1.})
        {
            Suit(Dark,{.02,.14*S,.35},{.23,.18,.69});
            Suit(Steel,{.06,.14*S,.096},{.38,.22,.19});
        }
        Suit(Relay ? Slate : Steel,{0.,0.,Z-.54},{.43,.58,.78});
        Suit(Alloy,{.21,0.,Z-.49},{.09,.54,.51});
        Suit(Trim,{.26,0.,Z-.44},{.03,.34,.09});
        Suit(Relay ? Dark : Alloy,{0.,0.,Z},{.51,.55,.48});
        Suit(Canopy,{.22,0.,Z},{.28,.58,.39});
        for (double S:{-1.,1.})
        {
            Suit(Trim,{.36,.105*S,Z+.016},{.04,.087,.096});
            const double Wave=S>0. && I%2==0 ? .9+.26*FMath::Sin(Beat*2.) : -.42;
            Suit(Steel,{.02,.37*S,Z-.52},{.21,.17,.49},FRotator(0.,0.,14.*S));
            const FVector Elbow(.07,.43*S,Z-.72);
            const FVector Wrist=Elbow+FVector(.24,.31*S*FMath::Cos(Wave),.53*FMath::Sin(Wave));
            const FVector ArmSpan=Wrist-Elbow;
            Suit(Alloy,(Wrist+Elbow)*.5,{ArmSpan.Size(),.16,.16},ArmSpan.Rotation());
            Suit(Trim,Wrist,{.17,.16,.17});
            if (Relay)
            {
                Suit(Steel,{0.,.31*S,Z+.16},{.19,.13,.59});
                Suit(S>0. ? Mint : Lamp,{0.,.31*S,Z+.51},{.11,.13,.14});
            }
            else for (int32 J=0;J<4;++J)
            {
                const double A=.31*J+.18+.09*FMath::Sin(Beat);
                Suit(J%2 ? Trim : Alloy,{-.19,.47*S*FMath::Sin(A),Z+.47*FMath::Cos(A)-.08},
                    {.12,.119,.57},FRotator(0.,0.,S*FMath::RadiansToDegrees(A)));
            }
        }
    }
}
