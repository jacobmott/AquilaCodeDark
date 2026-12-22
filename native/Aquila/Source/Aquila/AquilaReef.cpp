#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"

void AAquilaAtlas::DrawReef()
{
    using namespace AquilaOrbitArt;
    const double T=AquilaInspection::ReducedMotion() ? 0. : ShoreTime;
    const FVector Base(73.,-195.,-32.);
    const int32 Glow=Yard.Battle.World.LinkedEnvoy() ? Mint : Ice;
    FRandomStream Bed(114);
    auto Stem=[this](int32 Paint,FVector A,FVector B,double W)
    {
        const FVector D=B-A;
        Metal(Paint,(A+B)*.5,{D.Size(),W,W},D.ToOrientationQuat());
    };
    // The warm colours thin out beyond the foreground reef.
    for (int32 I=0;I<100;++I)
    {
        const double A=I*2.39996;
        const double R=Bed.FRandRange(15.f,52.f);
        const FVector U(FMath::Cos(A),FMath::Sin(A),0.);
        const FVector P=Base+U*R;
        const double H=Bed.FRandRange(2.f,8.f)+(R>30. ? 4.+3.*FMath::Sin(3.*A) : 0.);
        const FVector Root=P+FVector(0.,0.,H*.84);
        const FQuat Tilt=FRotator(-12.,A*57.,9.).Quaternion();
        Metal(I%3 ? Slate : Dark,P+FVector(0.,0.,H*.29),{5.2,4.7,H*1.2},Tilt);
        for (int32 J=0;J<3;++J)
        {
            const double Z=H*(.39+.125*J);
            Metal(J==1 ? Dark : Slate,P+FVector(0.,0.,Z),{6.7-J*.53,6.55-J*.44,.89},Tilt);
            const double Light=.5+.5*FMath::Sin(I*.49+T*.7+J);
            Metal(Glow,P+Tilt.RotateVector({-3.34+J*.26,.78*Light,Z-H*.5})+FVector(0.,0.,H*.5),
                {.065,1.+1.2*Light,.067},Tilt);
        }
        Metal(Canopy,P+U*3.2,{7.,9.,H},FQuat(FVector::UpVector,A));
        const int32 Tip=R>30. ? Ice : I%5==0 ? Lamp : I%3 ? Mint : Violet;
        for (int32 J=-2;J<=2;++J)
        {
            const double W=J*.87;
            const FVector D=Root+U*W+FVector(0.,0.,Bed.FRandRange(1.1f,3.5f));
            const FVector Branch=D+U*(.66*W+.25*FMath::Sin(T*.9+A))+FVector(0.,0.,2.1-.42*FMath::Abs(W));
            Stem(Steel,Root,D,.27);
            Stem(I%2 ? Glow : Steel,D,Branch,.14);
            Metal(Canopy,Branch,{.67,.67,1.2});
            Metal(Tip,Branch+FVector(0.,0.,.56),{.26,.26,.54});
        }
    }
    // Many small drifting points give the chamber a scale even in the open water.
    for (int32 I=0;I<280;++I)
    {
        const FVector P=Base+FVector(Bed.FRandRange(-28.f,28.f),Bed.FRandRange(-28.f,28.f),
            FMath::Fmod(I*4.31+T*(.22+.48*Bed.FRand()),31.));
        Metal(I%6 ? Ice : Mint,P,FVector(.014+.044*Bed.FRand()));
    }
    // Each shoal follows a curved current. Tails beat around a joint and the fins bank in the turn.
    for (int32 I=0;I<48;++I)
    {
        const int32 Group=I/8;
        const double Phase=I*2.399;
        const double Angle=Group*UE_DOUBLE_TWO_PI/6.+T*.115+.34*FMath::Sin(Phase);
        const double R=20.+2.7*FMath::Cos(I*1.67);
        const FVector Pos=Base+FVector(R*FMath::Cos(Angle),R*FMath::Sin(Angle),
            15.+2.3*FMath::Sin(Phase*2.)+.91*FMath::Sin(Phase+T*.69));
        const double Beat=FMath::Sin(T*6.2+Phase);
        const double Scale=I%8==0 ? 1.6 : .85+.22*FMath::Cos(Phase);
        const FQuat Q=FRotator(5.*FMath::Cos(Phase+T*.69),90.+Angle*57.296,9.*Beat).Quaternion();
        auto Body=[&](int32 Paint,FVector Offset,FVector Span,FQuat Rot=FQuat::Identity)
        {
            Metal(Paint,Pos+Q.RotateVector(Offset*Scale),Span*Scale,Q*Rot);
        };
        Body(Canopy,{0.,0.,0.},{2.06,.62,.83});
        const int32 Stripe=I%3 ? Glow : Amber;
        for (double S:{-1.,1.})
        {
            Body(Pearl,{.67,.21*S,.07},FVector(.094));
            Body(Stripe,{.02,.30*S,.042},{1.04,.052,.075});
            Body(Canopy,{-.2,.44*S,-.17},{.58,.61,.086},FRotator(0.,S*26.,S*Beat*21.).Quaternion());
            Body(Stripe,{-.37,.58*S,-.16},{.22,.096,.066},FRotator(0.,S*26.,S*Beat*21.).Quaternion());
            const FQuat Tail=FRotator(0.,Beat*26.,0.).Quaternion();
            Body(Stripe,FVector(-.83,0.,0.)+Tail.RotateVector({-.28,0.,S*.19}),
                {.74,.095,.2},Tail*FRotator(-S*29.,0.,0.).Quaternion());
        }
    }
}
