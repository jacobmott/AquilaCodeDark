#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"

void AAquilaAtlas::DrawIslands()
{
    using namespace AquilaOrbitArt;
    const bool Still=AquilaInspection::ReducedMotion();
    const double Clock=Still ? 0. : ShoreTime;
    const int32 Glow=Yard.Battle.World.LinkedEnvoy() ? Mint : Ice;
    const double Since=ShoreTime-BellTime;
    const bool Joined=Chimes==3;
    if (HatchAt>=0.) DrawHatch();
    auto Beam=[this](int32 Paint,FVector A,FVector B,double Size)
    {
        const FVector D=B-A;
        Metal(Paint,(A+B)*.5,{D.Size(),Size,Size},D.ToOrientationQuat());
    };
    auto Drum=[this](int32 Paint,FVector P,double R,double Height)
    {
        for (int32 I=0;I<8;++I)
            Metal(Paint,P,{R*2.,R*.395,Height},FQuat(FVector::UpVector,I*UE_DOUBLE_PI/8.));
    };
    // Basalt below the high tide line. Leave the inside faces open for the two paths.
    FRandomStream Random(113);
    for (double Centre:{29.,109.})
    for (int32 I=0;I<56;++I)
    {
        const double A=I*UE_DOUBLE_TWO_PI/56.;
        const FVector Out(FMath::Cos(A),FMath::Sin(A)*.9,0.);
        if ((Centre-69.)*Out.X<0. && FMath::Abs(Out.Y)<.73) continue;
        const FVector P=FVector(Centre,-176.,0.)+Out*Random.FRandRange(19.f,26.f);
        const double H=Random.FRandRange(1.4f,6.9f);
        Metal(I%4 ? Slate : Steel,P+FVector(0.,0.,H*.37),{4.3,4.1,H},FRotator(13.,A*57.296,-8.).Quaternion());
        Metal(Dark,P+Out*3.,{3.4,4.9,H*.3},FQuat(FVector::UpVector,A));
        for (int32 J=0;J<3;++J)
        {
            const FVector Root=P+FVector(0.,0.,H*.71);
            const FVector Tip=Root+Out*(J-1)*1.8+FVector(0.,0.,1.5+Random.FRand()*3.3);
            Beam(Alloy,Root,Tip,.25);
            Metal(I%3 ? Glow : Lamp,Tip,{.34,.34,.7},FQuat(FVector::UpVector,A));
        }
    }
    // Landing and stepped path to the foot of the tower.
    Metal(Slate,{86.,-160.46,.63},{21.,5.2,1.51});
    for (int32 I=0;I<35;++I)
    {
        const double X=75.5+.6*I;
        Metal(I%3 ? Steel : Alloy,{X,-160.46,1.43},{.575,5.,.14});
        for (double S:{-1.,1.})
        {
            Metal(I%5 ? Lamp : Glow,{X,-160.46+S*1.42,1.53},{.55,.13,.06});
            if (I%5) continue;
            Metal(Dark,{X,-160.46+S*2.32,1.8},{.3,.3,1.76});
            Metal(Amber,{X,-160.46+S*2.32,2.74},{.21,.21,.3});
        }
    }
    for (int32 I=0;I<22;++I)
    {
        const double H=1.5+I*.1;
        Metal(I%2 ? Steel : Slate,{94.,-163.4-I*.92,H*.5},{5.1,.93,H});
        Metal(Amber,{94.,-163.-I*.92,H},{4.8,.08,.055});
    }
    // Tapered lighthouse, window gallery and rotating lens.
    const FVector Tower(109.,-179.,0.);
    auto Band=[&](int32 Paint,double Z,double R,double H){ Drum(Paint,Tower+FVector(0.,0.,Z),R,H); };
    Band(Slate,1.8,11.2,3.6);
    Band(Alloy,3.55,11.4,.24);
    Band(Dark,3.7,8.5,.2);
    Band(Alloy,3.82,7.6,.14);
    Band(Slate,4.,6.,.28);
    for (int32 I=0;I<32;++I)
    {
        const double A=I*UE_DOUBLE_TWO_PI/32.;
        const FVector U(FMath::Cos(A),FMath::Sin(A),0.);
        Metal(Amber,Tower+U*10.4+FVector(0.,0.,3.7),{1.12,.22,.1},FQuat(FVector::UpVector,A));
    }
    // A bronze harbour bell hangs beside the steps on the near side of the gallery.
    const FVector Frame(105.,-171.,3.7);
    for (double S:{-1.,1.})
    {
        Metal(Dark,Frame+FVector(S*2.25,0.,3.4),{.54,.54,6.8});
        Metal(Amber,Frame+FVector(S*2.25,0.,6.2),{.61,.61,.34});
    }
    Metal(Slate,Frame+FVector(0.,0.,6.8),{6.,.86,.52});
    const double Swing=Still || LastChime!=1 ? 0. : .8*FMath::Sin(5.*Since)*FMath::Exp(-Since*.78);
    for (int32 I=0;I<6;++I)
        Drum(I==5 ? Amber : Steel,Frame+FVector(0.,0.,6.33-.45*I),.5+.17*I,.47);
    Beam(Alloy,Frame+FVector(0.,0.,4.),Frame+FVector(Swing,0.,3.1),.16);
    Metal(Chimes&1 ? Glow : Lamp,Frame+FVector(Swing,0.,3.1),FVector(.57));
    Metal(Steel,{97.,-183.,1.81},{7.,5.,3.62});
    for (int32 I=0;I<7;++I)
    {
        Band(I%2 ? Dark : Alloy,5.+I*2.6,5.-.37*I,2.62);
        Band(I%2 ? Amber : Steel,6.21+I*2.6,5.05-.37*I,.2);
    }
    Band(Dark,22.3,4.72,1.1);
    Band(Chimes&1 ? Glow : Lamp,22.8,4.79,.24);
    Band(Lamp,25.,1.68,4.);
    Band(Slate,27.2,4.35,.6);
    for (int32 I=0;I<6;++I) Band(Steel,27.78+I*.45,3.83-.57*I,.48);
    Band(Amber,31.,.18,2.);
    for (int32 I=0;I<12;++I)
    {
        const double A=I*UE_DOUBLE_TWO_PI/12.;
        const FVector U(FMath::Cos(A),FMath::Sin(A),0.);
        Metal(Alloy,Tower+U*3.5+FVector(0.,0.,25.),{.24,.24,4.});
        Metal(Lamp,Tower+U*3.99+FVector(0.,0.,12.7),{.25,.53,1.16},FQuat(FVector::UpVector,A));
        const double B=A+Clock*.83;
        if (I%6==0) Metal(Pearl,Tower+FVector(2.32*FMath::Cos(B),2.32*FMath::Sin(B),25.),
            {.84,2.6,2.43},FQuat(FVector::UpVector,B));
    }

    // Two cable spans carry streaks of light from the answering bell.
    Metal(Dark,{69.,-183.,3.1},{50.,5.4,.79});
    for (int32 I=0;I<=50;++I)
    {
        const double X=44.+I;
        Metal(I%4 ? Steel : Alloy,{X,-183.,3.55},{.976,5.44,.16});
        for (double S:{-1.,1.})
        {
            const double Y=-183.+2.5*S;
            const bool Lit=Joined && (Still || Since*16.>FMath::Abs(X-(LastChime==1 ? 94. : 44.)));
            Metal(Lit ? Glow : Lamp,{X,Y,4.71},{.97,.13,.13});
            Metal(Lit ? Mint : Amber,{X,Y-S*.46,3.68},{.89,.12,.07});
            if (I%2==0) Metal(Alloy,{X,Y,4.16},{.1,.1,1.11});
            if (I==9 || I==41)
            {
                Metal(Slate,{X,Y,6.86},{1.1,1.4,14.});
                Metal(Glow,{X,Y,13.95},{.82,.91,.53});
            }
            auto Cable=[Y](double At)
            {
                const double U=FMath::Min(1.,FMath::Abs(At-69.)/16.);
                return FVector(At,Y,6.25+7.1*U*U-FMath::Max(0.,FMath::Abs(At-69.)-16.)*.98);
            };
            if (I<50) Beam(Alloy,Cable(X),Cable(X+1.),.14);
            if (I%3==0) Beam(Dark,{X,Y,3.6},Cable(X),.088);
            if (Lit && I>=6 && I<=44)
            {
                for (int32 J=0;J<4;++J)
                {
                    const double U=FMath::Frac(Clock*.21+J*.25+.13*FMath::Sin(I*.58));
                    Metal(J%2 ? Mint : Ice,{X,Y+S*(1.+U*17.),.12+.1*FMath::Sin(I+Clock)},
                        {.96,.12+.58*(1.-U),.09},FQuat(FVector::UpVector,.22*FMath::Sin(I*.58)));
                }
            }
        }
    }
    // Suspended pipes follow the inner curve of the arch. A strike swings the clappers.
    Drum(Slate,{32.,-179.,1.77},13.,3.54);
    Drum(Alloy,{32.,-179.,3.53},13.15,.2);
    for (int32 I=0;I<48;++I)
    {
        const double A=I*UE_DOUBLE_TWO_PI/48.;
        const FVector P(32.+9.4*FMath::Cos(A),-179.+9.4*FMath::Sin(A),3.65);
        Metal(I%4 ? Slate : Glow,P,{I%4 ? 1.1 : 2.2,.34,.04},FQuat(FVector::UpVector,A));
    }
    Metal(Steel,{44.,-183.,1.81},{7.,5.,3.62});
    const FVector Centre(32.,-179.,3.65),Axis(-.5,.866,0.);
    auto Arch=[&](double A,double R){ return Centre+Axis*(R*FMath::Cos(A))+FVector(0.,0.,R*FMath::Sin(A)); };
    for (int32 I=0;I<32;++I)
    {
        const double A=I*UE_DOUBLE_PI/32.,B=(I+1)*UE_DOUBLE_PI/32.;
        Beam(Slate,Arch(A,11.),Arch(B,11.),1.5);
        Beam(I%4 ? Glow : Pearl,Arch(A,10.16),Arch(B,10.16),.17);
        Beam(Alloy,Arch(A,11.86),Arch(B,11.86),.32);
        if (I<6 || I>26 || I%2) continue;
        const FVector Top=Arch(A,10.);
        const double Sway=Still || !(Chimes&2) ? 0. : .6*FMath::Sin(5.*Since+I)*FMath::Exp(-Since*.62);
        const FVector End=Top+Axis*Sway-FVector(0.,0.,2.5+FMath::Sin(A)*3.+FMath::Cos(A*6.));
        Beam(Steel,Top,End,.53);
        Beam(Chimes&2 ? Mint : Lamp,End,End+FVector(0.,0.,1.5),.62);
        Metal(Amber,End-FVector(0.,0.,.5),FVector(.43),FQuat(Axis,Clock*.42+I));
    }
}
