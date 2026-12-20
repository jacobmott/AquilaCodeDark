#pragma once

#include "AquilaOrbitStage.h"

namespace AquilaLandingArt
{
// Salt Reach gun emplacement. The local X axis passes through the bore.
// Hit and Flash count down in simulation ticks, including during replay.
template<typename T>
void Battery(T&& Part,bool Enemy,double Time,int32 HP,int32 Hit,int32 Flash)
{
    using namespace AquilaOrbitArt;
    const bool Ruin=HP<=0;
    const int32 Skin=Enemy ? Dark : Alloy;
    const int32 Edge=Enemy ? Steel : Dark;
    const int32 Strip=Enemy ? Scarlet : Blue;
    const int32 Hot=Enemy ? Amber : Pearl;
    auto Box=[&](int32 Paint,FVector At,FVector Size,FRotator Turn=FRotator::ZeroRotator)
    {
        Part(Paint,At,Size,Turn.Quaternion());
    };
    auto Drum=[&](int32 Paint,double Z,double Width,double Height)
    {
        for (int32 I=0;I<4;++I)
            Box(Paint,{0.,0.,Z},{Width,.4142*Width,Height},FRotator(0.,45.*I,0.));
    };

    // Octagonal footing. The four thrust blocks stay bolted down after a breach.
    Drum(Slate,.15,8.12,.3);
    Drum(Steel,.39,7.65,.22);
    Drum(Dark,.68,6.82,.4);
    for (int32 I=0;I<4;++I)
    {
        const FQuat Q(FVector::UpVector,UE_DOUBLE_PI*(.25+.5*I));
        Part(Slate,Q.RotateVector({3.36,0.,.6}),{1.11,1.69,1.02},Q);
        Part(Steel,Q.RotateVector({3.29,0.,1.04}),{1.28,1.34,.46},Q*FRotator(-19.,0.,0.).Quaternion());
        for (double S : {-1.,1.})
            Part(Alloy,Q.RotateVector({3.66,.49*S,1.204}),{.2,.2,.12},Q);
    }

    // Two sacrificial side walls. Losing one exposes its buckled braces,
    // incandescent feed lines and a slab pitched down against the footing.
    for (double S : {-1.,1.})
    {
        const bool Intact=HP>=(S>0. ? 3 : 2);
        Box(Slate,{-.18,S*2.39,1.06},{4.12,1.13,.87});
        if (Intact)
        {
            Box(Edge,{-.16,S*2.23,2.48},{3.92,1.1,2.66});
            Box(Skin,{-.15,S*2.84,2.4},{3.53,.67,2.86},FRotator(0.,0.,-12.*S));
            Box(Edge,{-.15,S*3.18,2.39},{3.62,.11,.64},FRotator(0.,0.,-12.*S));
            Box(Strip,{-.15,S*3.25,2.4},{3.44,.065,.23},FRotator(0.,0.,-12.*S));
            Box(Skin,{-.13,S*2.26,3.94},{3.99,1.34,.51});
            Box(Strip,{-.14,S*2.27,4.21},{3.18,.38,.07});
            for (double D : {-1.,1.})
            {
                Box(Skin,{1.99*D-.16,S*2.26,2.53},{.48,1.25,2.76},FRotator(11.*D,0.,0.));
                Box(Strip,{2.25*D-.16,S*2.27,2.55},{.08,.54,1.77},FRotator(11.*D,0.,0.));
            }
        }
        else
        {
            Box(Dark,{-.49,S*2.75,1.67},{2.73,.72,.62},FRotator(-13.,-8.*S,-29.*S));
            Box(Steel,{.43,S*3.16,1.15},{2.19,.73,.26},FRotator(-19.,-8.*S,-32.*S));
            for (int32 I=0;I<4;++I)
            {
                const double X=I*.83-1.41;
                const double H=.63+.54*FMath::Sin(I*2.14+S);
                Box(Slate,{X,S*2.14,1.39+H*.5},{.34,.69,H+.22},FRotator(-23.+14.*I,0.,S*17.));
                Box(I%2 ? Amber : Scarlet,{X,S*2.54,1.46+H*.45},{.14,.12,H},FRotator(-23.+14.*I,0.,S*19.));
            }
        }
    }

    if (!Ruin)
    {
        Drum(Slate,2.04,4.29,2.62);
        Drum(Steel,3.46,4.63,.42);
        Drum(Edge,3.82,3.88,.33);
        Drum(Strip,4.02,3.72,.12);
        Drum(Steel,4.25,3.92,.38);
        // Three recessed charge windows on both faces mirror the remaining armor.
        for (double D : {-1.,1.})
        {
            Box(Skin,{D*2.15,0.,2.01},{.58,2.71,2.33},FRotator(10.*D,0.,0.));
            Box(Slate,{D*2.45,0.,2.1},{.11,2.16,1.32},FRotator(10.*D,0.,0.));
            for (int32 I=0;I<3;++I)
                Box(I<HP ? Strip : Dark,{D*2.54,(I-1)*.65,2.12},{.08,.44,.99},FRotator(10.*D,0.,0.));
        }

        // Trunnions, feed housing and independent recoil sleeve. The muzzle
        // stays fixed 3.5 metres forward of the pivot as the sleeve retracts.
        const FVector Pivot(0.,0.,5.3);
        const double Kick=.34*FMath::Sin(UE_DOUBLE_PI*Flash/7.);
        Box(Slate,{-.54,0.,5.21},{3.13,2.22,1.72});
        Box(Skin,{-.72,0.,6.05},{2.84,2.43,.48});
        Box(Edge,{-2.09,0.,5.26},{.55,2.44,1.4},FRotator(-12.,0.,0.));
        for (int32 I=-2;I<=2;++I)
            Box(Steel,{-2.38,I*.37,5.25},{.14,.21,1.03},FRotator(-12.,0.,0.));
        for (double S : {-1.,1.})
        {
            Box(Skin,{-.55,1.22*S,5.27},{2.81,.69,1.55},FRotator(0.,0.,-13.*S));
            Box(Edge,{.86,1.09*S,5.27},{.68,.98,1.52},FRotator(21.,0.,0.));
            Box(Strip,{1.18,1.08*S,5.47},{.16,.76,.24},FRotator(21.,0.,0.));
            for (int32 I=0;I<4;++I)
                Box(Edge,{0.,S*1.57,5.3},{1.2,.32,.5},FRotator(I*45.,0.,0.));
            Box(Strip,{0.,S*1.74,5.3},{.53,.08,.53},FRotator(45.,0.,0.));
            Box(Steel,{1.43,S*.57,5.32},{1.59,.25,.36});
            Box(Hot,{1.72,S*.713,5.32},{.82,.045,.09});
        }
        auto Bore=[&](int32 Paint,double X,double Length,double Width)
        {
            for (int32 I=0;I<4;++I)
                Box(Paint,Pivot+FVector(X,0.,0.),{Length,Width,.4142*Width},FRotator(0.,0.,I*45.));
        };
        Bore(Dark,2.12,2.66,.69);
        Bore(Steel,1.86-Kick,1.28,1.04);
        Bore(Strip,2.34-Kick,.15,1.09);
        Bore(Edge,3.17,.66,.92);
        Bore(Steel,3.39,.15,.98);
        Box(Flash ? White : Slate,Pivot+FVector(3.503,0.,0.),{.018,.49,.49});

        // Sweeping rangefinder on the breech roof.
        const FVector Post(-1.19,0.,6.91);
        const FQuat Sweep(FVector::UpVector,.88*FMath::Sin(1.63*Time));
        Box(Dark,{-1.19,0.,6.49},{.46,.48,.56});
        Part(Skin,Post,{.59,1.63,.52},Sweep);
        Part(Slate,Post+Sweep.RotateVector({.3,0.,0.}),{.08,1.47,.37},Sweep);
        Part(Hot,Post+Sweep.RotateVector({.35,0.,0.}),{.045,1.22,.15},Sweep);

        if (Flash>0)
        {
            const double Force=Flash/6.;
            const FVector Mouth=Pivot+FVector(3.5,0.,0.);
            Box(White,Mouth+FVector(.41*Force,0.,0.),FVector(.82,.58,.58)*Force);
            for (int32 I=0;I<8;++I)
            {
                const FQuat Spin(FVector::ForwardVector,I*UE_DOUBLE_PI*.25);
                Part(I%2 ? Strip : Hot,Mouth+Spin.RotateVector({.28*Force,.52*Force,0.}),
                     FVector(1.12,.135,.135)*Force,Spin*FRotator(0.,61.,0.).Quaternion());
            }
        }
    }
    else
    {
        // The gun falls into the open magazine. A torn end of the barrel
        // remains visible across the crushed top after the flash is gone.
        Drum(Slate,1.08,4.2,.8);
        Drum(Scarlet,1.48,2.82,.15);
        Box(Dark,{-.69,-.15,1.91},{2.74,2.57,1.32},FRotator(-18.,13.,24.));
        Box(Steel,{-1.29,-.26,2.61},{1.53,2.31,.35},FRotator(-22.,18.,21.));
        const FQuat Fallen=FRotator(-21.,-15.,9.).Quaternion();
        const FVector Breech(.11,.02,1.92);
        Part(Slate,Breech+Fallen.RotateVector({1.44,0.,0.}),{3.11,.71,.71},Fallen);
        Part(Steel,Breech+Fallen.RotateVector({2.71,0.,0.}),{.52,.97,.97},Fallen);
        for (int32 I=0;I<10;++I)
        {
            const double A=FMath::Frac(.47*Time+I*.1);
            const double Size=.18+.77*FMath::Sin(UE_DOUBLE_PI*A);
            Box(A<.23 ? Amber : I%3 ? Dark : Slate,
                {-.07-1.84*A*A,.33+.53*FMath::Sin(I*2.3+Time),1.94+4.96*A},
                FVector(Size),FRotator(170.*A,I*51.,36.));
        }
    }

    if (Hit>0)
    {
        const double Age=(15.-Hit)/15.;
        const double Life=1.-Age;
        const FVector Center(Ruin ? .43 : 2.29,0.,3.3);
        const double Fire=(Ruin ? 2.78 : 1.55)*FMath::Sin(UE_DOUBLE_PI*FMath::Sqrt(Age));
        Box(White,Center,FVector(Fire),FRotator(21.,Time*127.,15.));
        Box(Amber,Center,FVector(Fire*.93,Fire*1.45,Fire*1.17),FRotator(44.,0.,Time*173.));
        for (int32 I=0;I<(Ruin ? 32 : 19);++I)
        {
            const double A=I*2.4;
            const FVector Out=FVector(.35+.34*FMath::Sin(3.*A),FMath::Cos(A),FMath::Sin(A)).GetSafeNormal();
            const double Reach=(Ruin ? 3.74 : 2.88)*Age*(.8+.19*FMath::Cos(A*7.));
            const FVector P=Center+Out*Reach+FVector(0.,0.,Age*(1.28-.94*Age));
            if (I%4)
                Part(I%3 ? Amber : White,P,FVector(1.13,.094,.094)*Life,Out.ToOrientationQuat());
            else
                Box(I%8 ? Steel : Dark,P,FVector(.51,.46,.24)*Life,FRotator(A*54.,211.*Age,37.*I));
        }
    }
}

template<typename T>
void ShellTrail(T&& Part,FVector Tip,FVector Velocity,bool Enemy)
{
    using namespace AquilaOrbitArt;
    if (Velocity.IsNearlyZero()) return;
    const FQuat Axis=Velocity.ToOrientationQuat();
    const int32 Tracer=Enemy ? Amber : Blue;
    auto Jacket=[&](int32 Paint,double Back,double Length,double Width)
    {
        const FVector At=Tip-Axis.GetForwardVector()*Back;
        for (int32 I=0;I<2;++I)
            Part(Paint,At,{Length,Width,Width},Axis*FQuat(FVector::ForwardVector,I*UE_DOUBLE_PI*.25));
    };
    Jacket(White,.105,.21,.19);
    Jacket(Tracer,.37,.36,.32);
    Jacket(Steel,.6,.14,.33);
    Jacket(Tracer,.81,.31,.37);
    Jacket(White,.994,.09,.29);

    // Sample back along the flight path. Increasing gaps break up the
    // cooling tail and leave the projectile's nose exactly at Tip.
    const FVector Base=Tip-Axis.GetForwardVector()*1.04;
    const double Span=FMath::Clamp(Velocity.Size()*.16,2.4,7.4)/Velocity.Size();
    auto Past=[&](double T){return Base-Velocity*T-FVector(0.,0.,4.905*T*T);};
    for (int32 I=0;I<7;++I)
    {
        const double Scale=1.-I/7.;
        const FVector A=Past(Span*I/7.), B=Past(Span*(I+.57+.43*Scale)/7.);
        Part(I<4 ? Tracer : Enemy ? Scarlet : Ice,(A+B)*.5,
            FVector((A-B).Size(),.24*Scale,.24*Scale),(A-B).ToOrientationQuat());
    }
}
}
