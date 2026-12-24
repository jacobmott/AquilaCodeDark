#pragma once

#include "AquilaInspection.h"
#include "AquilaLanding.h"
#include "AquilaOrbitStage.h"

namespace AquilaTimberCover
{
using FPart=TFunctionRef<void(int32,FVector,FVector,FQuat)>;

// The same batched construction as the forester's logs. Six crossing flats
// make a twelve-sided trunk extending along local Y. The ends are inset disks.
inline void Round(FPart Part,int32 Paint,FVector P,FQuat Q,double R,double Length)
{
    for (int32 J=0;J<6;++J)
        Part(Paint,P,{1.93185*R,Length,.51764*R},Q*FQuat(FVector::RightVector,J*UE_DOUBLE_PI/6.));
}

inline void Log(FPart Part,FVector P,FQuat Q,double Length,int32 Row,int32 Broken)
{
    using namespace AquilaOrbitArt;
    Round(Part,Bark,P,Q,.224,Length);
    for (int32 Sign : {-1,1})
    {
        const FVector Axis=Q.RotateVector({0.,double(Sign),0.});
        const FVector End=P+Axis*(Length*.5);
        Round(Part,Sapwood,End,Q,.176,.015);
        if (Broken==Sign || Broken==2)
        {
            // Alternating exposed fibres and shards of bark at the fracture.
            for (int32 K=0;K<7;++K)
            {
                const FQuat Chip=Q*FQuat(FVector::RightVector,K*2.4+Row);
                const double Span=.087+.048*((K+Row)%4);
                Part(K%3 ? Sapwood : Bark,End+Axis*(Span*.38)+Chip.RotateVector({.117,0.,0.}),
                    {.115,Span,.069},Chip*FQuat(FVector::UpVector,Sign*(.19-.05*K)));
            }
        }
        else
        {
            Round(Part,Bark,End+Axis*.009,Q,.113,.008);
            Round(Part,Sapwood,End+Axis*.014,Q,.086,.007);
            Part(Bark,End+Axis*.019+Q.RotateVector({.113,0.,.011}),{.127,.007,.016},Q);
        }
        // Scored grain on both sides. Keep the wide band between the clamps
        // readable to the guard looking over the stockade.
        for (int32 K=0;K<3;++K)
        {
            const FQuat Edge=Q*FQuat(FVector::RightVector,(K-1)*UE_DOUBLE_PI/6.);
            const double Y=.23*Length*((K+Row)%3-1);
            Part(K==1 ? Sapwood : Dark,P+Edge.RotateVector({Sign*.216,Y,0.}),
                {.009,Length*(.14+.03*((K+Row)%3)),K==1 ? .017 : .023},Edge);
        }
    }
}

inline void Strike(FPart Part,FVector Impact,int32 Remaining,bool Broken,bool Still)
{
    using namespace AquilaOrbitArt;
    if (Remaining<=0 || Still) return;
    const double Time=(9.-Remaining)/30.;
    const double Fade=Remaining/9.;
    if (Remaining>=6)
    {
        const double Radius=(Broken ? .54 : .28)*Fade;
        Part(Lamp,Impact,FVector(Radius),FRotator(35.,24.,57.).Quaternion());
        Part(White,Impact+FVector(.085,0.,0.),FVector(Radius*.66),FQuat::Identity);
    }
    // A fan of long splinters kicks back towards the shooter. Lighter
    // chips clear the top and tumble over the guard's side of the wall.
    for (int32 J=0;J<(Broken ? 32 : 17);++J)
    {
        const double A=J*2.4;
        const bool Through=J%3==0;
        const FVector V(Through ? -2.7-.21*(J%5) : 1.74+J%4,
            FMath::Sin(A)*4.8,Through ? 3.8+.25*(J%5) : 1.5+3.1*FMath::Cos(A));
        const FVector P=Impact+V*Time-FVector(0.,0.,4.9*Time*Time);
        if (P.Z<.075) continue;
        const int32 Paint=J%5==1 && Remaining>5 ? Amber : J%3==1 ? Bark : Sapwood;
        Part(Paint,P,FVector(.15+.052*(J%4),.047,.061)*FMath::Sqrt(Fade),
            V.ToOrientationQuat()*FQuat(FVector::RightVector,(7.+J%6)*Time));
    }
}

inline void Wall(FPart Part,const FAquilaLanding& L,int32 Side,bool Still)
{
    using namespace AquilaOrbitArt;
    const FQuat Flat=FQuat::Identity;
    const double Age=Still ? L.CoverRise : L.Tick-L.CoverTick;
    const double Open=FMath::SmoothStep(0.,10.,Age);
    const double Raise=FMath::SmoothStep(8.,double(L.CoverRise),Age);
    const double HP=double(L.CoverHP[Side])/L.CoverMaxHP;
    const int32 Hit=L.CoverHit[Side];
    const bool Down=HP<=0.;
    const double Fall=Down ? (Still ? 1. : FMath::SmoothStep(0.,9.,9.-Hit)) : 0.;
    const double Shove=Still ? 0. : -.062*FMath::Sin(Hit*UE_DOUBLE_PI/9.);
    const double Width=L.CoverWidth;
    const double Half=L.CoverDepth*.5;
    constexpr double Floor=.135;
    const double Lift=(L.CoverHeight-Floor)*Raise;
    const double Pitch=(L.CoverHeight-Floor)/3.;

    // The two runners slide apart over a sunken magazine. Pistons extend
    // with the top timber so the raised lip never crosses the rifle sight.
    Part(Dark,{0.,0.,.054},{1.04,Width,.112},Flat);
    for (double S : {-1.,1.})
    {
        const double X=S*(.135+.245*Open);
        Part(Steel,{X,0.,.107},{.261,Width-.034,.056},Flat);
        for (int32 K=-3;K<=3;++K)
            Part(Down ? Dark : Raise<1. ? Amber : Ice,{X,K*.704,.14},{.056,.487,.015},Flat);
    }
    if (Lift<.004) return;

    for (int32 Row=0;Row<3;++Row)
    {
        const double Z=Floor+Lift-(2.5-Row)*Pitch;
        if (Z+Pitch*.5<=Floor) continue;
        const double X=Shove*(Row+1)/3.;
        const double Span=Width-.06-.031*Row;
        // Peel off the projecting ends first so the centre continues
        // stopping rounds until the final hit breaks the whole stack.
        const bool Frayed=(HP<.67 && Row==2) || (HP<.34 && Row==1);
        const double Length=Span-(Frayed ? .85 : 0.);
        if (!Down)
        {
            Log(Part,{X,0.,Z},FQuat(FVector::RightVector,(1.-Raise)*(Row+1)),Length,Row,Frayed ? 2 : 0);
            const int32 Gouges=FMath::Clamp(FMath::CeilToInt32((1.-HP)*6.)-(2-Row)*2,0,3);
            for (int32 J=0;J<Gouges;++J)
            for (double S : {-1.,1.})
            {
                const double Y=(Side ? 1. : -1.)*(.29*(Row-2)+(J==2 ? -.69 : .62*J));
                const FQuat Split(FVector::ForwardVector,(J%2 ? -.16 : .13));
                Part(Sapwood,{X+S*.219,Y,Z},{.018,.49,.087},Split);
                Part(Slate,{X+S*.231,Y+.02,Z+.015},{.014,.32,.055},Split);
            }
        }
        else for (int32 S : {-1,1})
        {
            // Ruptured bindings release the two halves. Splay the broken
            // sections onto the road, leaving a clear gap ahead of the guard.
            const double Piece=Length*.5-.16-(.32+.13*Row)*Fall;
            const FVector P(X+Fall*(Row-1)*.53,S*(Length*.25+.11+.56*Fall),
                FMath::Lerp(Z,.31+.022*Row,Fall*Fall));
            Log(Part,P,FQuat(FVector::UpVector,S*Fall*(.21-.13*Row)),Piece,Row,-S);
        }
    }

    const double Top=Floor+Lift*(1.-.91*Fall);
    for (double S : {-1.,1.})
    {
        const double Y=S*1.65;
        const FVector Foot(-.68,Y,.118),Pin(Shove-Half,Y,Floor+.77*(Top-Floor));
        const FVector Arm=Pin-Foot;
        Part(Slate,Foot,{.31,.36,.19},Flat);
        Part(Alloy,(Foot+Pin)*.5,{Arm.Size(),.082,.082},Arm.ToOrientationQuat());
        Part(Steel,Foot+Arm*.26,{Arm.Size()*.54,.161,.161},Arm.ToOrientationQuat());
        Part(Steel,{Shove,Y,Top-.074},{.54,.232,.128},Flat);
        const int32 Light=Down ? Dark : (Hit && !Still) ? Lamp : (Raise<1. || HP<.34) ? Amber : Ice;
        Part(Light,{Shove,Y,Top-.004},{.323,.113,.011},Flat);
        for (double Face : {-1.,1.})
        {
            const double X=Face*Half+Shove;
            Part(Slate,{X,Y,(Floor+Top)*.5},{.092,.225,Top-Floor},Flat);
            Part(Alloy,{X+.049*Face,Y,(Floor+Top)*.5},{.023,.139,Top-Floor},Flat);
            for (int32 K=0;K<3;++K)
            {
                const double Z=Top-(K+.5)*Pitch;
                if (Z<Floor+.1) continue;
                Part(Slate,{X+.063*Face,Y,Z},{.056,.237,.213},Flat);
                Part(HP>(2-K)/3. ? Light : Dark,{X+.096*Face,Y,Z},{.022,.149,.107},Flat);
            }
        }
    }
    Strike(Part,L.CoverImpact[Side]-L.CoverBase(Side),Hit,Down,Still);
}

inline void Draw(FPart Box,const FAquilaLanding& L)
{
    if (L.CoverTick<=0 || L.Tick<L.CoverTick) return;
    const bool Still=AquilaInspection::ReducedMotion();
    for (int32 Side=0;Side<2;++Side)
    {
        const FVector Origin=L.CoverBase(Side);
        Wall([&](int32 Paint,FVector P,FVector Size,FQuat Q)
        {
            Box(Paint,Origin+P,Size,Q);
        },L,Side,Still);
    }
}
}
