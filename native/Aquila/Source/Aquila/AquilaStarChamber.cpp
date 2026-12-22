#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"

void AAquilaAtlas::DrawHatch()
{
    using namespace AquilaOrbitArt;
    const bool Still=AquilaInspection::ReducedMotion();
    const double T=ShoreTime-HatchAt;
    const double Rise=Still ? 1. : FMath::SmoothStep(.65,3.5,T);
    if (Rise<=0.) return;
    const double Open=Still ? 1. : FMath::SmoothStep(3.4,6.,T);
    const FVector Base(69.,-195.,-1.3+Rise*2.6);
    for (int32 I=0;I<32;++I)
    {
        const double A=I*UE_DOUBLE_TWO_PI/32.;
        const FVector U(FMath::Cos(A),FMath::Sin(A),0.);
        const FQuat Q(FVector::UpVector,A);
        Metal(Slate,Base+U*4.52-FVector(0.,0.,1.4),{1.64,.98,2.84},Q);
        Metal(Alloy,Base+U*4.55,{1.47,.95,.24},Q);
        Metal(I%4 ? Ice : Amber,Base+U*5.34-FVector(0.,0.,.25),{.1,1.,.21},Q);
        Metal(Open==1. ? Mint : Lamp,Base+U*3.84+FVector(0.,0.,.15),{.12,.76,.15},Q);
        // Four tapering strips form each hinged leaf. The free ends fold back out of the opening.
        if (I%2) continue;
        // Recess the leaf facing the stair, away from the landing.
        const FQuat Hinge=Q*FRotator(Open*(I==8 ? 180. : -132.),0.,0.).Quaternion();
        const FVector Pivot=Base+U*3.77+FVector(0.,0.,.12-(I==8 ? 1.7*Open : 0.));
        for (int32 K=0;K<4;++K)
        {
            const FVector P=Pivot+Hinge.RotateVector({-.46-.93*K,0.,0.});
            Metal(I%4 ? Steel : Dark,P,{.96,1.41-.357*K,.21},Hinge);
            Metal(I%4 ? Mint : Amber,P+Hinge.RotateVector({0.,0.,.12}),{.85,.07,.055},Hinge);
        }
    }
    // A lit throat marks the passage through the surface.
    Metal(Canopy,Base-FVector(0.,0.,1.06),{7.9,7.9,.14});
    for (int32 J=0;J<4;++J)
    {
        const double Z=Base.Z-.06-.26*J;
        for (int32 I=0;I<24;++I)
        {
            const double A=I*UE_DOUBLE_TWO_PI/24.+J*.03;
            const double R=3.65-J*.78;
            Metal(J%2 ? Ice : Blue,{69.+R*FMath::Cos(A),-195.+R*FMath::Sin(A),Z},
                {.085,R*.22,.07},FQuat(FVector::UpVector,A));
        }
    }
    for (int32 I=0;I<8;++I)
    {
        const double Y=-185.9-I*.62,Z=3.41-(3.41-Base.Z)*I/7.;
        Metal(Steel,{69.,Y,Z},{3.1,.65,.28});
        Metal(Amber,{69.,Y+.29,Z+.14},{2.9,.06,.04});
    }
}

void AAquilaAtlas::DrawObservatory()
{
    using namespace AquilaOrbitArt;
    const bool Still=AquilaInspection::ReducedMotion();
    const double T=Still ? 0. : ShoreTime;
    const auto& World=Yard.Battle.World;
    const int32 Light=World.LinkedEnvoy() ? Mint : Ice;
    const FVector Shaft(69.,-195.,0.);
    const FVector Hub=Shaft+FVector(6.,0.,-21.);
    const FVector Up=FVector::UpVector;
    auto Beam=[this](int32 Paint,FVector A,FVector B,double R)
    {
        const FVector D=B-A;
        Metal(Paint,(A+B)*.5,{D.Size()+.01,R,R},D.ToOrientationQuat());
    };
    auto Arc=[&](int32 Paint,FVector P,double R,FQuat Q,double Size,int32 Count=64)
    {
        auto Point=[&](double A){ return P+Q.RotateVector({R*FMath::Cos(A),R*FMath::Sin(A),0.}); };
        for (int32 I=0;I<Count;++I)
            Beam(Paint,Point(I*UE_DOUBLE_TWO_PI/Count),Point((I+1)*UE_DOUBLE_TWO_PI/Count),Size);
    };
    auto Flat=[&](int32 Paint,FVector P,double R,double Depth)
    {
        for (int32 I=0;I<16;++I)
            Metal(Paint,P,{2.*R,.197*R,Depth},FQuat(Up,I*UE_DOUBLE_PI/16.));
    };
    // Descent hoops lead to a low platform in an open flooded gallery.
    for (int32 J=0;J<4;++J)
    {
        Arc(Dark,Shaft-Up*(1.+J*3.6),4.1,FQuat::Identity,.48,32);
        Arc(J%2 ? Light : Lamp,Shaft-Up*(1.26+J*3.6),4.03,FQuat::Identity,.083,32);
    }
    for (int32 I=0;I<4;++I)
    {
        const double A=I*UE_DOUBLE_PI*.5+.785;
        const FVector U(FMath::Cos(A),FMath::Sin(A),0.);
        Metal(Steel,Shaft+U*4.15-Up*6.1,{.33,.33,12.4});
        Metal(Light,Shaft+U*3.96-Up*6.1,{.12,.12,12.4});
    }
    Flat(Slate,Hub-Up*7.7,10.2,5.93);
    Flat(Steel,Hub-Up*4.7,10.8,.24);
    for (int32 J=0;J<3;++J)
        Arc(J==1 ? Lamp : Light,Hub-Up*4.55,8.6+J*.75,FQuat::Identity,.074);
    for (int32 I=0;I<36;++I)
    {
        const double A=I*UE_DOUBLE_TWO_PI/36.;
        const FVector U(FMath::Cos(A),FMath::Sin(A),0.);
        Metal(I%3 ? Slate : Amber,Hub+U*7.89-Up*4.53,{I%3 ? .64 : 1.4,.12,.044},FQuat(Up,A));
        if (I%6) continue;
        Metal(Dark,Hub+U*10.12-Up*5.52,{1.35,1.2,9.74},FQuat(Up,A));
        Metal(Light,Hub+U*10.12-Up*.52,{1.28,1.12,.22},FQuat(Up,A));
    }
    // The mechanical iris opens around a projector. The orbit of the current planet gets a pale halo.
    const double Age=ChartAt<0. ? -1. : ShoreTime-ChartAt;
    const double Bloom=Age<0. ? 0. : Still ? 1. : FMath::SmoothStep(0.,2.,Age);
    Flat(Dark,Hub-Up*4.2,4.,.93);
    Flat(Alloy,Hub-Up*3.42,3.3,.74);
    Flat(Slate,Hub-Up*2.89,2.7,.34);
    Arc(Amber,Hub-Up*2.65,2.5,FQuat::Identity,.11);
    Metal(Canopy,Hub-Up*2.62,{4.6,4.6,1.36});
    for (int32 I=0;I<12;++I)
    {
        const double A=I*UE_DOUBLE_TWO_PI/12.;
        const FVector U(FMath::Cos(A),FMath::Sin(A),0.);
        const FVector P=Hub+U*2.73-Up*2.69;
        const FQuat Q=FQuat(Up,A)*FRotator(-72.+Bloom*128.,0.,0.).Quaternion();
        Metal(Steel,P+Q.RotateVector({-1.27,0.,0.}),{2.55,.62,.43},Q);
        Metal(I%2 ? Light : Lamp,P+Q.RotateVector({-2.52,0.,0.}),{.18,.62,.42},Q);
        Metal(Dark,P,{.56,.56,.56});
    }
    const FVector Lens=Hub+Up*(.1+1.6*Bloom);
    const double Tilt=1.-.78*Bloom;
    for (int32 I=0;I<3;++I)
    {
        const FQuat Q=FQuat(Up,I*1.1+T*.12)*FQuat(FVector::ForwardVector,Tilt*(1.+I*.41));
        Arc(I==1 ? Steel : Alloy,Lens,2.46+I*.36+Bloom*2.8,Q,.108);
        Arc(I==1 ? Amber : Light,Lens,2.34+I*.36+Bloom*2.8,Q,.041);
    }
    const double Size=1.13+.07*FMath::Sin(T*2.);
    Metal(Canopy,Lens,FVector(Size*1.48));
    for (int32 I=0;I<8;++I)
    {
        const FQuat Q=FRotator(I*36.,I*22.5,I*41.).Quaternion();
        Arc(Bloom>0. ? Amber : Light,Lens,Size*.79,Q,.061,24);
    }
    if (Age>=0.)
    {
        const FQuat PlaneTilt=FRotator(9.,16.,-14.).Quaternion();
        for (int32 I=0;I<AquilaAtlas::Planets;++I)
        {
            const double K=Still ? 1. : FMath::SmoothStep(I*.39,I*.39+1.36,Age);
            if (K<.01) continue;
            const double R=(1.65+.71*I)*K;
            const double A=I*2.399+T*(.48-.053*I)+World.System*.03;
            const FVector P=Lens+PlaneTilt.RotateVector({R*FMath::Cos(A),R*FMath::Sin(A),0.});
            const bool Home=I==World.Planet;
            Arc(Home ? Mint : Ice,Lens,R,PlaneTilt,.026);
            const double Radius=Home ? .45 : .21+.05*(I%3);
            Metal(Canopy,P,FVector(2.*Radius));
            for (int32 J=0;J<4;++J)
                Arc(Home ? Mint : I%2 ? Lamp : Violet,P,Radius,FRotator(J*43.,J*82.,J*27.).Quaternion(),.048,16);
            if (Home) Arc(Pearl,P,.77,FRotator(54.,12.,20.).Quaternion(),.049,32);
        }
        FRandomStream Points(World.System+113);
        for (int32 I=0;I<250*Bloom;++I)
        {
            const FVector Dir=Points.VRand();
            const FVector P=Lens+Dir*Points.FRandRange(7.f,10.f);
            if (Dir.Z>-.47) Metal(I%6 ? Pearl : Light,P,FVector(.032+.034*Points.FRand()));
        }
    }
    DrawReef();
}
