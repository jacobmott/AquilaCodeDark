#pragma once
#include "AquilaTune.h"

#include "AquilaInspection.h"
#include "AquilaLanding.h"
#include "AquilaLandingCraft.h"
#include "AquilaOrbitStage.h"

// Metres, in the frame of the landing pad. The battle clock drives every
// moving part so a save, a camera switch and a replay all see the same hit.
namespace AquilaStronghold
{
using FPart=TFunctionRef<void(int32,FVector,FVector,FQuat)>;

inline void Beam(FPart Part,int32 Paint,FVector A,FVector B,double Width,double Depth)
{
    const FVector Span=B-A;
    Part(Paint,(A+B)*.5,{Span.Size(),Width,Depth},Span.ToOrientationQuat());
}

inline void Gate(FPart Part,const FAquilaLanding& L,bool Still)
{
    using namespace AquilaOrbitArt;
    const int32 Tier=FMath::Clamp(L.Difficulty,1,5);
    const int32 Age=L.Tick-L.LastWaveTick;
    const bool Alert=L.Wave>0 && Age>=0 && Age<75 && L.AnyExposed();
    // Read the same lead as the crew view. The scheduled tick includes
    // mine cover delay and disappears when the final lift is clear.
    const int32 Lead=L.Practice.bActive ? L.Practice.Warning : AquilaTune::AlarmTicks();
    const int32 Left=Lead>0 ? L.NextWaveTick()-L.Tick : 0;
    const bool Pending=Left>0 && Left<=Lead;
    const double Clock=Still ? 0. : L.Tick/30.;
    const int32 Signal=Alert ? Amber : Scarlet;
    const FQuat Flat=FQuat::Identity;

    // Clear span over all six sortie lanes. The black lintel carries a
    // red split arrow visible above the smoke from halfway down the road.
    Part(Slate,{65.,0.,21.6},{6.4,35.,3.2},Flat);
    Part(Steel,{65.,0.,23.26},{6.86,34.,.29},Flat);
    Part(Dark,{61.71,0.,21.61},{.42,32.,2.48},Flat);
    Part(Slate,{61.26,0.,21.9},{1.,5.7,5.3},FRotator(0.,0.,45.).Quaternion());
    for (double S : {-1.,1.})
    {
        const auto Wall=[&](int32 Paint,double X,double Y,double Z,FVector Size)
        {
            Part(Paint,{X,S*Y,Z},Size,Flat);
        };
        const auto Brace=[&](int32 Paint,FVector A,FVector B,double Gauge)
        {
            A.Y*=S;
            B.Y*=S;
            Beam(Part,Paint,A,B,Gauge,Gauge);
        };
        for (double Z : {21.5,23.2})
            Brace(Scarlet,{60.61,.02,Z-1.13},{60.61,1.93,Z+.32},.43);
        if (Pending)
        {
            // Charge towards the centre before the doors open. The existing
            // white chase below runs outwards only once the wave arrives.
            const int32 Count=Still ? 6 : 1+6*(Lead-Left)/Lead;
            Wall(Dark,62.,9.9,24.99,{2.,13.1,2.9});
            for (int32 I=0;I<6;++I)
            {
                const int32 Paint=I<Count ? Amber : Steel;
                const double Y=14.7-1.95*I;
                for (double Z : {-1.,1.})
                    Brace(Paint,{60.84,Y+.58,25.+Z*.96},{60.84,Y-.51,25.},.48);
            }
        }
        Wall(Steel,61.39,10.,20.54,{.56,12.,.35});
        Wall(Signal,61.14,10.,21.08,{.17,11.87,.21});
        for (int32 I=0;I<6;++I)
        {
            const double Y=4.4+1.97*I;
            const bool Lit=Alert && (Still || I==(Age/5)%6);
            Wall(Lit ? White : Steel,61.33,Y,22.09,{.51,1.43,.53});
            Wall(Scarlet,64.6,Y,19.94,{1.35,.72,.16});
        }

        // Paired armoured piers. Leave the gates open all the way to the
        // verge rather than letting a tower clip a walker or its wing pack.
        const double Top=23.+1.34*Tier;
        Wall(Slate,65.,20.4,1.21,{15.6,11.6,2.42});
        Wall(Dark,65.,20.4,Top*.5,{11.2,9.1,Top});
        Wall(Steel,66.7,20.4,10.,{10.5,9.9,17.6});
        Wall(Slate,64.,20.4,10.,{11.1,8.72,17.2});
        for (double Y : {16.9,23.9})
        {
            Brace(Steel,{56.,Y,.83},{59.,Y,12.8},1.71);
            Brace(Alloy,{55.03,Y,1.27},{57.58,Y,11.49},.35);
            Wall(Steel,59.7,Y,17.63,{2.13,1.56,10.32});
            Wall(Pending ? White : Scarlet,58.53,Y,17.63,{.24,Pending ? .66 : .21,9.2});
        }
        for (int32 I=0;I<5;++I)
        {
            const double Z=3.26+1.93*I;
            Wall(Dark,58.21,20.4,Z,{1.,4.79,1.7});
            Wall(Steel,57.59,20.4,Z+.29,{.32,4.21,.72});
            Wall(I<Tier ? Scarlet : Slate,57.59,20.4,Z-.42,{.32,3.77,.28});
        }
        Wall(Steel,58.94,20.4,14.91,{2.46,6.11,3.84});
        Wall(Slate,57.56,20.4,15.53,{.42,5.76,1.06});
        Wall(Signal,57.25,20.4,15.53,{.25,5.22,.41});
        Wall(Dark,59.34,20.4,18.27,{5.91,9.2,.79});
        for (double X : {61.,65.,69.})
        {
            Wall(Slate,X,25.48,10.,{2.3,1.31,16.4});
            Wall(Scarlet,X,26.19,11.43,{.31,.19,12.37});
            Wall(Steel,X,15.24,10.,{2.26,.74,16.2});
            Wall(Signal,X,14.81,10.,{1.27,.21,14.78});
        }
        // Octagonal watch post, split horns and a revolving rangefinder.
        const FVector Watch(64.,20.4*S,Top);
        for (int32 I=0;I<4;++I)
        {
            const FQuat Spin(FVector::UpVector,I*UE_DOUBLE_PI*.25);
            Part(Steel,Watch-FVector(0.,0.,.92),{10.3,4.27,2.33},Spin);
            Part(Slate,Watch+FVector(0.,0.,.74),{8.3,3.44,1.27},Spin);
            Part(Signal,Watch+FVector(0.,0.,.77),{8.47,3.51,.27},Spin);
        }
        for (double D : {-1.,1.})
        {
            const FVector Foot(65.6,20.4+D*2.64,Top+.71);
            const FVector Tip(67.8,20.4+D*3.66,Top+5.12+Tier*.43);
            Brace(Dark,Foot,Tip,1.27);
            Brace(Scarlet,Tip,Tip+FVector(.23,0.,.64),1.01);
        }
        const FQuat Scan=FRotator(0.,180.+S*26.*FMath::Sin(1.3*Clock),0.).Quaternion();
        const FVector Post=Watch+FVector(-1.5,0.,2.81);
        Part(Dark,Post-FVector(0.,0.,.97),{1.21,1.18,1.73},Flat);
        Part(Steel,Post,{1.6,5.7,1.63},Scan);
        Part(Slate,Post+Scan.GetForwardVector()*.89,{.31,5.41,1.28},Scan);
        Part(Signal,Post+Scan.GetForwardVector()*1.08,{.15,4.89,.51},Scan);

        // The wave signal travels from the tower down the shoulders.
        for (int32 I=0;I<10;++I)
        {
            const bool Hot=Alert && (Still || FMath::Abs(I-(Age/3)%13)<=1);
            Wall(Slate,68.-I*2.19,13.92,.29,{1.9,.48,.57});
            Wall(Hot ? White : Signal,68.-I*2.19,13.92,.63,{1.52,.32,.14});
        }
    }
}

inline void Breach(FPart Part,const FAquilaLanding& L,bool Still)
{
    using namespace AquilaOrbitArt;
    // Mark a real target lock once even if several guards track this drone.
    // Four corners stay legible both from the road and from overhead.
    if (!L.Practice.bActive || L.Practice.Threat>0)
    {
        for (int32 I=0;I<L.Units.Num();++I)
        {
            const auto& Drone=L.Units[I];
            if (!Drone.bBreach || !Drone.bVisible || !Drone.HP || Drone.Role!=EAquilaGroundRole::Drone) continue;
            if (!L.Units.ContainsByPredicate([I](const FAquilaGroundUnit& Gun)
                { return !Gun.bEnemy && Gun.bVisible && Gun.HP>0 && Gun.Target==I; })) continue;
            const FVector Mark=Drone.At+FVector(0.,0.,3.4);
            for (double X : {-1.,1.})
            for (double Y : {-1.,1.})
            {
                const FVector Tip=Mark+FVector(X*1.7,Y*1.7,0.);
                Beam(Part,Mint,Tip,Tip-FVector(X,0.,.55),.16,.16);
                Beam(Part,Mint,Tip,Tip-FVector(0.,Y,.55),.16,.16);
            }
        }
    }
    for (const auto& U : L.Units)
    {
        if (!U.bBreach || !U.HP || U.Flash<=0 || !U.bVisible) continue;
        const FVector Gun=U.Muzzle(),Hit=U.Impact;
        const double Phase=Still ? .83 : 1.-FMath::Clamp((U.Flash-1)/6.,0.,1.);
        const FVector Nose=FMath::Lerp(Gun,Hit,Phase);
        Beam(Part,Scarlet,Gun,Hit,.094,.094);
        Beam(Part,White,FMath::Lerp(Gun,Hit,FMath::Max(0.,Phase-.19)),Nose,.19,.19);
        Part(Amber,Nose,FVector(.49),FQuat::Identity);
    }
}

inline void Impact(FPart Part,const FAquilaLift& L,bool Still)
{
    using namespace AquilaOrbitArt;
    if (L.TransportHit<=0 || L.bTransportLost) return;
    const double U=Still ? .42 : FMath::Clamp(1.-L.TransportHit/10.,0.,1.);
    const double Heat=1.-U;
    const FVector Hit=L.TransportImpact;
    Part(White,Hit,FVector(2.47*Heat),FRotator(20.,34.,22.).Quaternion());
    if (Still) return;
    for (int32 I=0;I<16;++I)
    {
        const double A=I*2.4;
        const FVector Spark(.71+.53*FMath::Cos(A*3.),FMath::Sin(A),FMath::Cos(A)+.32);
        Part(I%3 ? Amber : White,Hit+Spark*5.2*U,FVector(1.53,.12,.12)*Heat,Spark.ToOrientationQuat());
    }
}

// The impact clock belongs to the contact, not to the camera. Wood chips
// tumble out of the barricade. Hot metal sparks off the struck hull.
inline void Fragments(FPart Part,FVector At,int32 Hit,int32 Strength,bool Wood)
{
    using namespace AquilaOrbitArt;
    if (Hit<=0) return;
    const double Time=(10.-Hit)/30.;
    const double Fade=FMath::Sqrt(Hit/9.);
    const int32 Count=FMath::Clamp((Strength+9)/10,1,30);
    for (int32 I=0;I<Count;++I)
    {
        const double A=I*2.4;
        const FVector V=FVector(3.6+.75*(I%4),5.1*FMath::Sin(A),2.4+4.3*FMath::Cos(A))*(Wood ? 1. : 3.2);
        const FVector P=At+V*Time-FVector(0.,0.,4.905*Time*Time);
        if (P.Z<.16) continue;
        const FQuat Turn=(V-FVector(0.,0.,9.81*Time)).ToOrientationQuat();
        if (Wood)
            Part(I%2 ? Sapwood : Bark,P,FVector(.39,.08,.12)*Fade,
                Turn*FQuat(FVector::RightVector,(12.+I%5)*Time));
        else
            Part(I%4 ? Lamp : White,P,FVector(1.1,.1,.1)*Fade,Turn);
    }
}

inline void Wreckage(FPart Part,const FAquilaLanding& L,int32 Side,bool Still)
{
    using namespace AquilaOrbitArt;
    constexpr double Scale=AquilaLandingArt::TransportScale;
    const auto& Craft=L.Lift(Side);
    const double Shift=.5*AquilaLandingArt::BayPitch*(Craft.Harvesters-1);
    const double Width=8.+Shift;
    const FVector Centre=L.Ship(Side)-FVector(0.,Shift,0.);
    const double Time=Still ? 2.55 : FMath::Max(0,L.Tick-Craft.TransportLostTick)/30.;
    const double Crush=FMath::Min(1.,4.905*Time*Time/6.9);
    const double Split=FMath::SmoothStep(0.,.66,Time);

    // Keep the actual stern, four turbine housings and landing feet.
    // With the centre span blown out, each wall falls about its sill.
    const auto Broken=[&](int32 Paint,FVector At,FVector Size,FQuat Q)
    {
        const FVector P=At*Scale+FVector(0.,Shift,0.);
        if (P.X>-11. && P.Z>7.9 && FMath::Abs(P.Y)<Width+.12) return;
        const bool Rear=P.X<-11.;
        const double S=P.Y>0. ? 1. : -1.;
        const FVector Pivot=Rear ? FVector(-14.,0.,0.) : FVector(0.,S*Width,0.);
        const FQuat Bend=Rear ? FQuat(FVector::RightVector,.17*Crush) :
            FQuat(FVector::ForwardVector,-S*Crush*(S>0. ? .56 : .33));
        const bool Move=Rear || FMath::Abs(P.Y)>Width-.2;
        const int32 Burnt=Paint==Steel || Paint==Alloy ? Dark : Slate;
        Part(Burnt,Centre+(Move ? Pivot+Bend.RotateVector(P-Pivot) : P),Size*Scale,Move ? Bend*Q : Q);
    };
    AquilaLandingArt::Lander(Broken,Craft.TransportLostTick/30.,L.Ramp(Side),0.,Craft.Harvesters);
    for (double S : {-1.,1.})
    {
        const FVector Edge=Centre+FVector(-1.,S*(Width+3.1*Crush),10.1-2.8*Crush);
        for (int32 I=0;I<4;++I)
        {
            const double Length=Width-1.1-(I%3)*1.24;
            const FQuat Tear=FRotator((I-1.5)*7.*Split,4.*Split*S,
                -S*(22.+I*4.)*Crush).Quaternion();
            const FVector Root=Edge+FVector(-8.6+5.83*I,0.,.3*I);
            auto Panel=[&](int32 Paint,FVector P,FVector Size)
            {
                Part(Paint,Root+Tear.RotateVector(P),Size,Tear);
            };
            Panel(I%2 ? Dark : Slate,{0.,-S*Length*.5,0.},{5.73,Length,1.04});
            Panel(Steel,{-2.24,-S*Length*.5,.65},{.34,Length,.29});
            Panel(I%2 ? Scarlet : Amber,{0.,-S*Length,.12},{4.86,.22,.59});
        }
    }

    const FVector Blast=Centre+FVector(6.,0.,8.6);
    if (!Still && Time<1.36)
    {
        // A shock front races across the apron ahead of the fragments.
        const double Front=Time/1.36;
        const double Radius=3.+26.*Front*(1.53-.53*Front);
        for (int32 I=0;I<44;++I)
        {
            const double A=I*UE_DOUBLE_TWO_PI/44.;
            const FVector Radial(FMath::Cos(A),FMath::Sin(A),0.);
            Part(Front<.25 ? Lamp : Steel,Centre+Radial*Radius+FVector(0.,0.,.31+Front),
                 FVector(2.14*(1.-Front),Radius*.13,.61*(1.-Front)),Radial.ToOrientationQuat());
        }
        const double Pulse=FMath::Sin(UE_DOUBLE_PI*FMath::Sqrt(.023+.97*Front));
        for (int32 I=0;I<13;++I)
        {
            const double A=I*2.399;
            const FVector P=FVector(7.*FMath::Cos(A),Width*.69*FMath::Sin(A),I*.79)*Pulse;
            Part(I%3 ? Amber : White,Blast+P,FVector(9.,8.,10.)*Pulse,
                FRotator(90.*Front+I*21.,I*42.,81.*Front).Quaternion());
        }
    }
    // Plates and hot splinters follow ballistic arcs. Freeze each piece
    // of metal at its first impact instead of spinning it through the ground.
    for (int32 I=0;I<76;++I)
    {
        const bool Plate=I%4==0;
        if (!Plate && (Still || Time>1.7)) continue;
        const double A=I*2.399,Speed=Plate ? 6.+I%5 : 14.+I%15;
        const FVector V(Speed*FMath::Cos(A),Speed*FMath::Sin(A),Plate ? 2.+I%7 : 6.+I%16);
        const double Stop=(V.Z+FMath::Sqrt(V.Z*V.Z+19.62*(Blast.Z-.34)))/9.81;
        const double T=FMath::Min(Time,Stop);
        const FVector P=Blast+V*T-FVector(0.,0.,4.905*T*T);
        if (Plate)
        {
            const double Tilt=1.-FMath::SmoothStep(Stop-.18,Stop,T);
            Part(I%3 ? Steel : Slate,P,{1.42+I%3,.62,.36},
                FRotator(T*151.*Tilt,39.*I+T*61.,T*96.*Tilt).Quaternion());
        }
        else if (T<Stop)
        {
            Part(I%3 ? Amber : White,P,FVector(2.61,.14,.14)*(1.-T/1.8),
                (V-FVector(0.,0.,9.81*T)).ToOrientationQuat());
        }
    }
    // Secondary fires climb the torn seams. Smoke rises and drifts
    // downwind, with the oldest billows pulled clear of the broken roof.
    for (int32 I=0;I<5;++I)
    {
        const FVector Vent=Centre+FVector(-8.+4.61*I,(I%2 ? 1. : -1.)*Width*.28,5.8-2.*Crush);
        const double Stage=Time-.053*I;
        if (Stage<0.) continue;
        for (int32 J=0;J<18;++J)
        {
            const double Age=Stage-J*.132;
            if (Age<0. || Age>=3.4) continue;
            const double A=I*7.4+J*2.4;
            const double H=1.+Age*9.3;
            const FVector P=Vent+FVector(1.37*FMath::Cos(A)-Age*Age*1.63,
                (1.41+.86*Age)*FMath::Sin(A)-Age*.87,H);
            const double Size=(2.75+1.37*Age)*(1.-FMath::SmoothStep(1.9,3.4,Age));
            const int32 Paint=Age<.29 ? (J%2 ? Amber : Lamp) : Age<.67 ? Scarlet : J%4 ? Slate : Dark;
            Part(Paint,P,FVector(.93,1.16,1.29)*Size,FRotator(I*31.+Age*64.,J*39.,A*61.).Quaternion());
        }
    }
}

template<typename T>
inline void Draw(T&& Box,const FAquilaLanding& L)
{
    if (!L.Defended()) return;
    const bool Still=AquilaInspection::ReducedMotion();
    const int32 Strength=Still ? 0 : (L.Practice.bActive ? L.Practice.Effects : int32(AquilaTune::Get(AquilaTune::GroundImpact)));
    Gate(Box,L,Still);
    if (!L.bTransportLost || L.Fleet()) Breach(Box,L,Still);
    for (int32 Side=0;Side<(L.Fleet() ? 2 : 1);++Side)
    {
        const auto& Craft=L.Lift(Side);
        if (Craft.bTransportLost) Wreckage(Box,L,Side,Still);
        else Impact(Box,Craft,Still);
        if (Strength>0) Fragments(Box,Craft.TransportImpact,Craft.TransportHit,Strength,false);
    }
    // A single lift can still have two barricades.
    if (Strength>0 && L.CoverTick)
    {
        for (int32 Side=0;Side<2;++Side)
            Fragments(Box,L.CoverImpact[Side],L.CoverHit[Side],Strength,true);
    }
}
}
