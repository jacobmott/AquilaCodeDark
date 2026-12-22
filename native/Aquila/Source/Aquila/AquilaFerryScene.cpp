#include "AquilaAtlas.h"
#include "AquilaFerry.h"
#include "AquilaFerryFamily.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"

void AAquilaAtlas::DrawFerry()
{
    using namespace AquilaOrbitArt;
    const bool Relay=Yard.Battle.World.LinkedEnvoy();
    const bool Still=AquilaInspection::ReducedMotion();
    const bool Running=FerryTime>=0.;
    const double T=FerryTime,Clock=Still ? 0. : ShoreTime;
    const int32 Green=Running ? Mint : Amber;
    const int32 Stripe=Relay ? Mint : Ice;
    auto Box=[this](int32 Paint,FVector P,FVector Span,FQuat Q=FQuat::Identity){ Metal(Paint,P,Span,Q); };
    auto Beam=[&](int32 Paint,FVector A,FVector B,double Size)
    {
        const FVector D=B-A;
        Box(Paint,(A+B)*.5,{D.Size(),Size,Size},D.ToOrientationQuat());
    };
    // The landing is level with the floating deck. Recess the rail around the opening.
    Box(Slate,{69.,-63.5,.57},{11.4,5.1,1.68});
    for (int32 I=0;I<14;++I)
        Box(I%4 ? Steel : Alloy,{69.,-61.18-I*.357,1.45},{10.99,.34,.1});
    for (double S:{-1.,1.})
    {
        Box(Amber,{69.+S*3.23,-63.5,1.52},{.13,5.,.044});
        for (int32 I=0;I<3;++I)
        {
            const FVector Post(69.+S*5.35,-61.-I*2.23,2.);
            Box(Dark,Post,{.24,.24,1.27});
            Box(Green,Post+FVector(0.,0.,.68),{.2,.2,.21});
        }
        Box(Alloy,{69.+S*5.35,-63.25,2.45},{.09,4.55,.12});
        Box(Dark,{69.+S*4.38,-66.,.73},{.91,.51,1.39});
        for (int32 I=0;I<5;++I)
        {
            const double Y=-70.-I*12.;
            const FVector P(69.+6.18*S,Y,.23+(Still ? 0. : .07*FMath::Sin(Clock*2.+I)));
            Box(Slate,P,{.95,.95,.46});
            Box(Alloy,P+FVector(0.,0.,.48),{.15,.15,.86});
            Box(Running && (Still || T>.21*I) ? Mint : Amber,P+FVector(0.,0.,1.),{.28,.28,.31});
        }
    }
    const FVector Beacon(64.1,-64.8,1.51);
    for (int32 I=0;I<8;++I)
    {
        const FQuat Q(FVector::UpVector,I*UE_DOUBLE_PI/8.);
        Box(Dark,Beacon+FVector(0.,0.,.22),{1.31,.26,.44},Q);
        Box(Alloy,Beacon+FVector(0.,0.,1.1),{.73,.15,1.87},Q);
        Box(Green,Beacon+FVector(0.,0.,2.43),{.64,.134,.92},Q);
        for (double Z:{2.,2.95}) Box(Slate,Beacon+FVector(0.,0.,Z),{1.1,.23,.19},Q);
    }
    for (int32 I=0;I<3;++I)
        Box(Green,Beacon+FVector(0.,0.,.68+.39*I),{.78,.78,.112},FQuat(FVector::UpVector,UE_DOUBLE_PI*.25));
    for (double S:{-1.,1.})
        Box(Steel,Beacon+FVector(.4*S,0.,2.5),{.09,.1,1.08});
    if (Running)
    {
        const double A=Still ? 0. : Clock*2.3;
        Box(Pearl,Beacon+FVector(.39*FMath::Cos(A),.39*FMath::Sin(A),2.47),
            {.14,.33,.55},FQuat(FVector::UpVector,A));
    }

    AquilaFerry::Families(Box,Relay,T,bFirstCrossing,Still);
    DrawIslands();
    if (!Running) return;
    const double Gate=Passage==EPassage::Exploring ? FMath::SmoothStep(0.,1.,DockTime) :
        Passage==EPassage::Returning ? 1.-FMath::SmoothStep(0.,1.,T) : 0.;
    const FVector Boat=AquilaFerry::Hull(T,Still);
    auto Part=[&](int32 Paint,FVector P,FVector Span,FRotator Tilt=FRotator::ZeroRotator)
    {
        Box(Paint,Boat+P,Span,Tilt.Quaternion());
    };
    // Shallow-draft twin hulls with a clear passenger deck between the wheelhouse and bow.
    Part(Slate,{0.,0.,.95},{9.2,14.,.96});
    Part(Steel,{0.,0.,1.44},{8.96,13.98,.12});
    Part(Dark,{0.,-3.7,2.79},{7.82,5.86,2.62});
    Part(Alloy,{0.,-3.7,4.14},{9.8,6.58,.36});
    Part(Slate,{0.,-3.,4.92},{6.54,3.43,1.62});
    Part(Alloy,{0.,-3.,5.89},{7.22,4.13,.32});
    Part(Stripe,{0.,-.96,5.82},{6.96,.07,.12});
    for (int32 I=-2;I<=2;++I)
    {
        Part(I ? Lamp : Pearl,{I*1.26,-1.244,5.02},{1.04,.099,.8});
        Part(I ? Lamp : Dark,{I*1.33,-.712,2.91},{1.14,.101,1.19});
    }
    Part(Alloy,{0.,-3.3,6.96},{.2,.2,2.04});
    Part(Amber,{0.,-3.3,8.03},FVector(.26));
    Part(Alloy,{0.,-3.3,7.38},{2.32,.24,.17},FRotator(0.,Clock*42.,0.));
    Part(Slate,{0.,-5.72,4.98},{1.54,1.5,1.63});
    Part(Amber,{0.,-5.72,5.54},{1.6,1.54,.17});
    for (double S:{-1.,1.})
    {
        const double X=S*4.14;
        Part(Dark,{X,-.37,.34},{1.61,13.43,1.41});
        Part(Alloy,{X,6.17,.7},{1.54,1.7,1.3},FRotator(0.,0.,-28.));
        Part(Stripe,{4.979*S,-.23,.76},{.08,13.44,.24});
        Part(Alloy,{X,.01,1.34},{1.61,13.9,.37});
        Part(Slate,{X,6.42,1.86},{1.52,1.14,.82});
        Part(Pearl,{X,7.,1.97},{.85,.07,.29});
        Part(S>0. ? Scarlet : Mint,{X,6.37,2.38},{.23,.28,.21});
        Part(Steel,{S*4.03,-3.55,2.63},{.42,6.06,2.28});
        Part(Stripe,{S*4.23,-3.55,2.14},{.15,6.08,.28});
        for (int32 I=0;I<5;++I)
        {
            Part(Lamp,{S*4.26,-5.86+1.14*I,3.09},{.13,.96,.88});
            if (S<0. || I!=2) Part(Alloy,{S*4.19,.7+I*1.4,2.},{.13,.13,1.13});
        }
        if (S<0.) Part(Alloy,{S*4.19,3.54,2.54},{.15,5.91,.15});
        else
        {
            for (double Side:{-1.,1.})
                Part(Alloy,{4.19,3.54+Side*2.17,2.54},{.15,1.57,.15});
            Part(Alloy,{4.19,3.54,2.54-1.22*Gate},{.15,2.77,.15});
            Part(Steel,{3.94+1.83*Gate,3.54,1.42},{2.35,2.54,.18});
        }
        Part(Dark,{S*4.19,.37,3.21},{.24,.24,3.34});
        Part(Stripe,{S*4.19,.37,4.94},FVector(.34));
        for (int32 I=0;I<3;++I)
            Part(Ice,{S*3.31,-4.13+I*1.09,5.11},{.13,.87,.74});
        Beam(Alloy,Boat+FVector(S*4.19,.37,4.59),Boat+FVector(S*3.35,-1.4,5.89),.108);

        // Two diverging fans of foam. Direction changes with the motors and dies away at berth.
        if (!Still)
        {
            const double Speed=FMath::Abs(AquilaFerry::Travel(T+.045)-AquilaFerry::Travel(T-.045))*65.;
            for (int32 I=0;Speed>.06 && I<66;++I)
            {
                const double U=FMath::Frac(T*.52+I*.618034);
                const double Width=4.85+U*(6.7+1.4*FMath::Sin(13.*I));
                const double Y=(T<AquilaFerry::Depart ? -1. : 1.)*(U*23.-3.);
                const double Crest=Speed*(1.-U);
                Part(I%5 ? Ice : Pearl,{S*Width,Y,.13+.08*FMath::Cos(U*15.)},
                    {.18*Crest,1.97*Crest,.12*Crest},FRotator(0.,S*(Y>0. ? -24. : 24.),0.));
            }
        }
    }
    // Slide out from beneath the foredeck and bridge the one metre gap.
    const double Slide=AquilaFerry::Ramp(T);
    Part(Alloy,{0.,5.1+Slide*3.69,1.386},{6.63,3.79,.22});
    for (double S:{-1.,1.}) Part(Lamp,{S*3.18,5.1+Slide*3.69,1.51},{.17,3.78,.049});
}
