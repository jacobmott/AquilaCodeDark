#pragma once

#include "AquilaHeavyWalker.h"
#include "AquilaLanding.h"

namespace AquilaLandingArt
{
template<typename T>
void WingPack(T&& Part,const FAquilaGroundUnit& U,double Time)
{
    using namespace AquilaOrbitArt;
    const bool Down=!U.HP;
    const double Lift=Down ? 0. : FMath::SmoothStep(0.,.8,U.Flight);
    const double Z=U.bSiege ? 5.59 : 4.38;
    const FTransform Fall=WalkerFall(U.bSiege ? 8. : 6.2,U.FallenTicks);
    const int32 Skin=U.bEnemy || Down ? Dark : Alloy;
    const int32 Light=Down ? Slate : U.bEnemy ? Scarlet : Ice;
    auto Block=[&](int32 Paint,FVector P,FVector Span,FQuat Q=FQuat::Identity)
    {
        Part(Paint,Fall.TransformPosition(P),Span,Fall.GetRotation()*Q);
    };
    Block(Slate,{-1.21,0.,Z+.49},{.26,1.5,.91});
    for (double S : {-1.,1.})
    {
        // The scout mounts between two hinges. Both wings unfold from the back.
        Block(Dark,{-1.53,S*.55,Z+.49},{.53,.16,.64});
        Block(U.Scout.Mode==EAquilaScoutMode::Spent ? Slate : Light,{-1.81,S*.55,Z+.49},{.1,.08,.43});
        const FVector Root(-1.34,S*.95,Z);
        const FQuat Q=FRotator(0.,S*14.*Lift,S*(84.-90.*Lift)).Quaternion();
        auto Wing=[&](int32 Paint,FVector P,FVector Size)
        {
            P.Y*=S;
            Block(Paint,Root+Q.RotateVector(P),Size,Q);
        };
        Wing(Slate,{0.,1.91,0.},{.68,4.0,.35});
        Wing(Skin,{.05,1.29,.11},{.83,2.38,.28});
        Wing(Steel,{-.08,3.13,.03},{.62,1.42,.24});
        Wing(Light,{-.36,2.78,.04},{.13,2.32,.14});
        Wing(Light,{.045,3.97,0.},{.6,.12,.27});
        Wing(Skin,{-.32,3.86,.24},{.48,.17,.55});
        for (int32 I=0;I<4;++I)
            Wing(Steel,{-.36,.6+I*.51,.02},{.35,.32,.23});
        const FVector Hub=Root+Q.RotateVector({-.35,2.48*S,0.});
        const FQuat Thrust=FRotator(0.,0.,S*7.*Lift).Quaternion();
        for (int32 I=0;I<2;++I)
        {
            const FQuat Turn=Thrust*FRotator(0.,I*45.,0.).Quaternion();
            Block(Slate,Hub,{.98,.45,1.4},Turn);
            Block(Skin,Hub+FVector(0.,0.,.22),{1.08,.46,.72},Turn);
            Block(Light,Hub+FVector(0.,0.,-.51),{1.04,.48,.16},Turn);
        }
        if (Lift>.01)
        {
            const double Jet=Lift*(1.95+.22*FMath::Sin(41.*Time+S));
            for (int32 I=0;I<5;++I)
            {
                const double W=.81-.136*I;
                Block(I ? Light : White,Hub+Thrust.RotateVector({0.,0.,-.68-Jet*(.1+.2*I)}),{W,W,.22*Jet},Thrust);
            }
        }
    }
    if (U.ModeTicks>0)
    {
        const double A=(20.-U.ModeTicks)*.05;
        for (int32 I=0;I<12;++I)
        {
            const FQuat Q=FRotator(0.,I*30.+A*120.,0.).Quaternion();
            Block(Light,Q.RotateVector({2.1,0.,1.+A*5.}),{.13,.93,.14},Q);
        }
    }
}

template<typename T>
void Scout(T&& Part,const FAquilaGroundUnit& U,double Time)
{
    using namespace AquilaOrbitArt;
    using State=EAquilaScoutMode;
    const auto& P=U.Scout;
    const bool Docked=P.Mode==State::Docked;
    if (P.Mode==State::Spent)
    {
        if (P.Flash>0) for (int32 I=0;I<20;++I)
        {
            const FVector V=FRotator(I*53.,I*137.,0.).Vector();
            Part(I%2 ? Amber : White,P.Impact+V*(.42*(10-P.Flash)),FVector(.23*P.Flash,.18,.18),V.ToOrientationQuat());
        }
        return;
    }
    const int32 Glow=P.Mode==State::Dive ? Amber : U.bEnemy ? Scarlet : Mint;
    const FQuat Facing=FRotator(0.,U.Yaw,0.).Quaternion();
    const FVector Pin=Docked ? U.Dock() : P.At;
    const double W=(Docked ? .73*U.Size : 1.)*(U.Heavy() ? 1. : .48);
    auto Add=[&](int32 Paint,FVector V,FVector Span,FQuat Q=FQuat::Identity)
    {
        Part(Paint,Pin+Facing.RotateVector(V*W),Span*W,Facing*Q);
    };
    Add(Slate,{0.,0.,0.},{.99,.61,.42});
    Add(U.bEnemy ? Steel : Alloy,{-.08,0.,.19},{.83,.51,.23});
    Add(Glow,{.49,0.,.04},{.12,.5,.14});
    Add(Glow,{-.53,0.,0.},{.09,.34,.23});
    for (double S : {-1.,1.})
    {
        const double Y=S*(Docked ? .38 : .72);
        Add(Dark,{-.12,Y*.57,0.},{.17,.68,.15});
        Add(Steel,{-.11,Y,0.},{.71,.31,.31});
        Add(Glow,{-.1,Y,-.19},{.52,.29,.09});
        if (!Docked)
        {
            Add(White,{-.12,Y,-.31},{.15,.15,.31});
            Add(Dark,{-.12,Y,.19},{.92,.09,.06},FRotator(0.,S*Time*1440.,0.).Quaternion());
        }
    }
}
}
