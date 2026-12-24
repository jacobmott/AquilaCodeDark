#pragma once

#include "AquilaOrbitStage.h"

// Deck metres. +X forward. Both machines use the stage's existing box batches.
namespace AquilaLandingArt
{
template<typename T>
void Soldier(T&& Part,bool Enemy,double Time,double Pace,double AimPitch,bool Firing,bool Fallen)
{
    using namespace AquilaOrbitArt;
    const int32 ShellPaint=Fallen ? Dark : Enemy ? Slate : Alloy;
    const int32 Plate=Fallen ? Slate : Enemy ? Dark : Steel;
    const int32 LampPaint=Fallen ? Dark : Enemy ? Scarlet : Ice;
    const int32 Trim=Fallen ? Dark : Enemy ? Scarlet : Amber;
    auto Box=[&](int32 Paint,FVector At,FVector Size,FRotator Tilt=FRotator::ZeroRotator)
    {
        Part(Paint,At,Size,Tilt.Quaternion());
    };

    // Individual track shoes run around two half sprockets, linked to signed
    // distance. The contact patch travels backwards relative to the chassis.
    constexpr double Axle=.94,Radius=.31,Arc=Radius*UE_DOUBLE_PI;
    constexpr double Circuit=4.*Axle+2.*Arc;
    const double Step=FMath::Fmod(Pace,Circuit);
    const FQuat Spin(FVector::RightVector,Pace/Radius);
    for (double S : {-1.,1.})
    {
        const double Y=.855*S;
        Box(Dark,{0.,Y,.362},{2.07,.453,.57});
        for (int32 I=0;I<17;++I)
        {
            const double D=FMath::Fmod(Circuit*(1.+I/17.)+Step,Circuit);
            double X=0.,Z=0.,Angle=0.;
            if (D<2.*Axle)
            {
                X=D-Axle;
                Z=Radius;
            }
            else if (D<2.*Axle+Arc)
            {
                Angle=(D-2.*Axle)/Radius;
                X=Axle+Radius*FMath::Sin(Angle);
                Z=Radius*FMath::Cos(Angle);
            }
            else if (D<4.*Axle+Arc)
            {
                X=3.*Axle+Arc-D;
                Z=-Radius;
            }
            else
            {
                Angle=(D-4.*Axle-Arc)/Radius;
                X=-Axle-Radius*FMath::Sin(Angle);
                Z=-Radius*FMath::Cos(Angle);
            }
            const double Floor=.138*FMath::Abs(FMath::Sin(Angle))+.052*FMath::Abs(FMath::Cos(Angle));
            Part(Steel,{X,Y,FMath::Max(Floor,Z+.362)},{.276,.53,.104},FQuat(FVector::RightVector,Angle));
        }
        for (double X : {-Axle,0.,Axle})
        {
            const FVector Hub(X,Y,.362);
            for (double A : {0.,.25*UE_DOUBLE_PI})
                Part(Slate,Hub,{.419,.54,.419},Spin*FQuat(FVector::RightVector,A));
            Part(Steel,Hub+FVector(0.,.282*S,0.),{.246,.055,.246},Spin);
            Part(X==0. ? LampPaint : Plate,Hub+FVector(0.,.312*S,0.),{.149,.02,.042},Spin);
        }
        // The hostile chassis carries swept cutters instead of the two broad guards.
        Box(ShellPaint,{-.12,.849*S,.851},{2.31,.599,.23});
        Box(Plate,{-1.259,.849*S,.786},{.355,.573,.214},FRotator(29.,0.,0.));
        Box(Plate,{1.12,.849*S,.772},{.473,.573,.242},FRotator(-24.,0.,0.));
        Box(LampPaint,{1.336,.849*S,.744},{.044,.327,.077},FRotator(-24.,0.,0.));
        Box(Trim,{-.929,.849*S,.974},{.167,.574,.035});
        if (Enemy)
        {
            Box(Steel,{1.177,.858*S,1.013},{1.156,.217,.203},FRotator(-26.,-13.*S,0.));
            Box(LampPaint,{1.398,.806*S,.948},{.662,.09,.039},FRotator(-26.,-13.*S,0.));
        }
    }
    Box(Dark,{-.065,0.,.648},{2.46,1.52,.575});
    Box(Plate,{-.089,0.,1.029},{2.17,1.446,.464});
    Box(ShellPaint,{1.001,0.,.957},{.35,1.364,.59},FRotator(33.,0.,0.));
    Box(Plate,{-1.163,0.,1.093},{.503,1.192,.549},FRotator(-17.,0.,0.));
    for (int32 I=-2;I<=2;++I)
        Box(Slate,{-1.079,.17*I,1.357},{.497,.097,.04},FRotator(-17.,0.,0.));
    Box(LampPaint,{-1.417,0.,1.133},{.04,.704,.053},FRotator(-17.,0.,0.));
    Box(Slate,{-.179,0.,1.304},{1.115,1.115,.219},FRotator(0.,45.,0.));

    // Keep the sight aperture immediately behind the sensor eye. The barrel
    // pitches independently around (0,0,1.9), with its bore 2.15 m forward.
    const FVector Pivot(0.,0.,Fallen ? 1.626 : 1.9);
    const FQuat Yoke=Fallen ? FRotator(-9.,-23.,22.).Quaternion() : FQuat::Identity;
    auto Turret=[&](int32 Paint,FVector At,FVector Size,FRotator Tilt=FRotator::ZeroRotator)
    {
        Part(Paint,Pivot+Yoke.RotateVector(At),Size,Yoke*Tilt.Quaternion());
    };
    Turret(Plate,{-.17,0.,-.239},{1.331,1.179,.458});
    Turret(Slate,{-.573,0.,.01},{.724,1.058,.471});
    Turret(ShellPaint,{-.522,0.,.233},{.748,1.069,.163});
    Turret(Trim,{-.942,0.,.027},{.023,.713,.065});
    for (double S : {-1.,1.})
    {
        Turret(ShellPaint,{-.071,.573*S,-.053},{1.234,.338,.5},FRotator(0.,0.,S*24.));
        Turret(Plate,{.409,.566*S,-.089},{.464,.353,.451},FRotator(-28.,0.,0.));
        Turret(LampPaint,{.628,.566*S,-.13},{.037,.208,.09},FRotator(-28.,0.,0.));
        if (Enemy)
        {
            Turret(Steel,{-.375,.657*S,.297},{.823,.18,.173},FRotator(-37.,0.,0.));
            Turret(LampPaint,{-.188,.666*S,.254},{.35,.099,.04},FRotator(-37.,0.,0.));
        }
    }
    if (Enemy)
    {
        Turret(Slate,{-.332,0.,.352},{.453,1.04,.224});
        for (double S : {-1.,1.})
            Turret(LampPaint,{-.089,.22*S,.361},{.05,.392,.078},FRotator(0.,0.,-17.*S));
    }
    else
    {
        Turret(ShellPaint,{-.416,0.,.366},{.489,.627,.402});
        Turret(Slate,{-.166,0.,.35},{.114,.518,.289});
        for (double A : {0.,45.})
            Turret(LampPaint,{-.083,0.,.35},{.062,.212,.212},FRotator(0.,0.,A));
        if (!Fallen) Turret(White,{-.041,0.,.35},{.027,.096,.096});
    }
    const FQuat Pitch=Yoke*FRotator(Fallen ? -21. : AimPitch,0.,0.).Quaternion();
    auto Bore=[&](int32 Paint,FVector At,FVector Size,double Roll=0.)
    {
        Part(Paint,Pivot+Pitch.RotateVector(At),Size,Pitch*FQuat(FVector::ForwardVector,Roll));
    };
    const bool Live=Firing && !Fallen;
    Bore(Dark,{1.017,0.,0.},{2.054,.217,.217});
    Bore(Plate,{.829,0.,0.},{1.105,.334,.334},UE_DOUBLE_PI*.25);
    Bore(ShellPaint,{Live ? .903 : 1.066,0.,0.},{.436,.371,.371});
    for (double S : {-1.,1.})
        Bore(LampPaint,{1.38,.122*S,0.},{1.156,.048,.054});
    Bore(Steel,{1.973,0.,0.},{.31,.293,.293},UE_DOUBLE_PI*.25);
    Bore(Dark,{2.112,0.,0.},{.076,.219,.219});
    if (Live)
    {
        const double Flare=.51+.115*FMath::Sin(Time*91.);
        Bore(White,{2.15+.5*Flare,0.,0.},{Flare,.145,.145});
        for (double A : {0.,.5*UE_DOUBLE_PI,UE_DOUBLE_PI,1.5*UE_DOUBLE_PI})
        {
            const FQuat Fan=Pitch*FQuat(FVector::ForwardVector,A);
            Part(Trim,Pivot+Fan.RotateVector({2.37,0.,.123}),{.51,.076,.048},
                 Fan*FRotator(21.,0.,0.).Quaternion());
        }
    }
}

constexpr double TransportScale=1.88, BayPitch=8.;
inline int32 GateLight(int32 Bay)
{
    return Bay==0 ? AquilaOrbitArt::Ice : Bay==1 ? AquilaOrbitArt::Amber : AquilaOrbitArt::Mint;
}

// A deck marshal rides the guard ramp. The combat squad can still be
// fighting outside, so these crew members belong to the ship, not Units.
template<typename T>
void Marshal(T&& Emit,int32 Side,int32 Signal,double Time,int32 Pickup,double Ramp,bool Answer,bool Still)
{
    using namespace AquilaOrbitArt;
    const double Age=double(Pickup)-1010.;
    const double Out=FMath::SmoothStep(460.,528.,Time);
    const double Back=FMath::SmoothStep(3.,27.,Age);
    const double Travel=-6.7+10.6*Out*(1.-Back);
    const double Tilt=Travel>0. ? 90.*(1.-Ramp)*FMath::SmoothStep(0.,1.6,Travel) : 0.;
    const FQuat Track=FRotator(Tilt,0.,0.).Quaternion();
    const double S=Side ? -1. : 1.;
    const FVector Hinge(7.*TransportScale,4.1,.185);
    const FVector Feet=Hinge+FRotator(Travel>0. ? 90.*(1.-Ramp) : 0.,0.,0.).RotateVector({Travel,0.,0.});
    auto Part=[&](int32 Paint,FVector P,FVector Size,FQuat Q=FQuat::Identity)
    {
        Emit(Paint,Feet+Track.RotateVector(P),Size,Track*Q);
    };
    auto Link=[&](int32 Paint,FVector A,FVector B,double D)
    {
        const FVector V=B-A;
        Part(Paint,(A+B)*.5,{V.Size(),D,D},V.ToOrientationQuat());
    };
    const double Raise=Answer ? (Still ? 1. : FMath::SmoothStep(-1.,6.,Age))*(1.-FMath::SmoothStep(20.,33.,Age)) : 0.;
    const double Nod=Still ? 0. : Raise*FMath::Sin(FMath::Clamp(Age/14.,0.,1.)*UE_DOUBLE_PI);
    const int32 Baton=Answer && Age<=28. ? White : Signal;
    for (double Y : {-1.,1.})
    {
        Part(Dark,{0.,Y*.69,.46},{2.13,.52,.89});
        for (int32 I=-1;I<=1;++I)
        {
            const FVector Axle(.7*I,Y*.69,.45);
            const FQuat Wheel(FVector::RightVector,Travel/.4);
            Part(Steel,Axle,{.66,.63,.66},Wheel);
            Part(Alloy,Axle+FVector(0.,Y*.32,0.),{.42,.065,.14},Wheel);
        }
        Part(Alloy,{0.,Y*.68,.98},{2.18,.63,.18});
        Part(Signal,{1.08,Y*.68,1.},{.09,.51,.11});
        const FVector Joint(0.,Y*.8,2.2);
        const FVector Elbow(.32+.31*Raise,Y*(1.02+.52*Raise),1.68+.69*Raise);
        const FVector Tip=Elbow+FVector(.56-.35*Raise,Y*(.19+.25*Raise),.04+1.32*Raise);
        Part(Steel,Joint,{.58,.52,.53});
        Link(Alloy,Joint,Elbow,.28);
        Part(Dark,Elbow,FVector(.39));
        Link(Steel,Elbow,Tip,.26);
        Link(Baton,FMath::Lerp(Elbow,Tip,.25),Tip,.29);
    }
    Part(Slate,{0.,0.,.85},{1.61,1.14,1.13});
    Part(Steel,{0.,0.,1.49},{.74,.85,.65});
    Part(Alloy,{0.,0.,2.02},{1.13,1.39,.96});
    Part(Dark,{.58,0.,2.06},{.07,1.21,.66});
    for (int32 I=0;I<=Side;++I)
        Part(Signal,{.64,(I-.5*Side)*.43,2.06},{.09,.23,.54});
    const FQuat Head=FRotator(-13.*Nod,S*22.*(1.-Raise),0.).Quaternion();
    auto Eye=[&](int32 Paint,FVector At,FVector Size)
    {
        Part(Paint,FVector(.1,0.,2.95)+Head.RotateVector(At),Size,Head);
    };
    Eye(Slate,{0.,0.,0.},{1.24,1.71,.87});
    Eye(Alloy,{0.,0.,.43},{1.33,1.79,.19});
    Eye(Dark,{.63,0.,0.},{.14,1.48,.59});
    Eye(Baton,{.72,0.,.01},{.08,1.21,.28});
}

template<typename T>
void Lander(T&& Emit,double Time,double Ramp,double Thrust,int32 Harvesters=1)
{
    using namespace AquilaOrbitArt;
    const double Power=FMath::Clamp(Thrust,0.,1.);
    // Insert bays on the forest side only. The guard ramp and the road
    // stay aligned even when the port engine beam moves two bays outward.
    constexpr double Pitch=BayPitch/TransportScale;
    const double Extra=(Harvesters-1)*Pitch;
    double OffsetY=0.;
    auto Part=[&](int32 Paint,FVector At,FVector Size,FQuat Q)
    {
        At.Y+=OffsetY;
        Emit(Paint,At,Size,Q);
    };
    auto Box=[&](int32 Paint,FVector At,FVector Size,FRotator Tilt=FRotator::ZeroRotator)
    {
        Part(Paint,At,Size,Tilt.Quaternion());
    };
    auto Spar=[&](int32 Paint,FVector A,FVector B,double Gauge)
    {
        const FVector Span=B-A;
        Part(Paint,(A+B)*.5,FVector(Span.Size(),Gauge,Gauge),Span.ToOrientationQuat());
    };
    // Open-ended hangar. The inner walls stay outside both tracks at y = +/-2.8.
    OffsetY=-Extra*.5;
    Box(Slate,{-.5,0.,.017},{15.,8.54+Extra,.034});
    Box(Dark,{-7.29,0.,2.69},{2.09,9.23+Extra,5.38});
    Box(Steel,{-6.22,0.,2.46},{.25,7.971+Extra,4.49});
    Box(Slate,{-.72,0.,5.172},{15.53,9.88+Extra,.92});
    Box(Steel,{-.82,0.,5.697},{13.56,8.994+Extra,.441});
    Box(Dark,{-.15,0.,5.967},{9.465,2.163,.427});
    for (int32 I=0;I<7;++I)
        Box(Steel,{-4.01+I*.73,0.,6.208},{.424,1.975,.113},FRotator(-12.,0.,0.));
    // A chamfered visor over the open bay.
    Box(Alloy,{6.626,0.,5.45},{1.38,9.33+Extra,.756},FRotator(-24.,0.,0.));
    Box(Slate,{7.246,0.,5.176},{.267,7.913+Extra,.579},FRotator(-24.,0.,0.));
    if (Harvesters==1) Box(Ice,{7.408,0.,5.134},{.069,3.792,.101},FRotator(-24.,0.,0.));
    Box(Dark,{-8.362,0.,2.729},{.276,7.071+Extra,2.749});
    for (double S : {-1.,1.})
    {
        OffsetY=S<0. ? -Extra : 0.;
        Box(Slate,{-8.416,2.68*S,2.7},{.21,2.28,4.18});
        Box(Steel,{-8.536,2.68*S,2.7},{.08,1.94,3.83});
        for (int32 I=0;I<6;++I)
            Box(Dark,{-8.603,2.68*S,1.52+I*.47},{.12,1.76,.29},FRotator(27.,0.,0.));
        Box(Amber,{-8.604,2.68*S,4.38},{.085,1.78,.16});
        Box(Ice,{-8.55,1.09*S,2.76},{.105,.163,1.99});
    }

    // Off-centre sensor bridge. Its long sloping cheek meets the port wing.
    OffsetY=-Extra;
    Box(Slate,{.886,-2.371,6.171},{7.57,2.83,1.022});
    Box(Steel,{3.748,-2.371,6.625},{2.321,2.877,.784},FRotator(-24.,0.,0.));
    Box(Dark,{.816,-2.371,6.987},{4.367,2.647,1.061});
    Box(Alloy,{.537,-2.371,7.596},{4.762,2.968,.306});
    Box(Steel,{-1.702,-2.371,6.954},{.571,2.831,1.561},FRotator(-23.,0.,0.));
    Box(Slate,{2.965,-2.371,7.165},{.564,2.477,.686},FRotator(-25.,0.,0.));
    for (int32 I=0;I<4;++I)
    {
        Box(Ice,{3.243,-3.212+I*.56,7.035},{.092,.451,.191},FRotator(-25.,0.,0.));
        Box(Ice,{1.966-I*.71,-3.707,7.128},{.531,.049,.147});
    }
    Box(Steel,{-1.211,-2.81,8.004},{.53,.524,.781});
    Box(Slate,{-1.211,-2.81,8.739},{.104,.104,1.19});
    Box(Amber,{-1.211,-2.81,9.354},{.147,.147,.094});
    OffsetY=0.;
    Box(Steel,{-2.461,2.509,6.105},{4.661,2.134,.608});
    Box(Dark,{-2.461,2.509,6.461},{1.621,1.621,.314},FRotator(0.,45.,0.));
    const FQuat Sweep=FRotator(0.,Time*26.,0.).Quaternion();
    Part(Alloy,{-2.461,2.509,6.949},{.603,3.328,.559},Sweep);
    Part(Ice,FVector(-2.461,2.509,6.949)+Sweep.RotateVector({.319,0.,0.}),{.039,3.116,.107},Sweep);

    for (double S : {-1.,1.})
    {
        OffsetY=S<0. ? -Extra : 0.;
        Box(Dark,{-.42,4.814*S,2.465},{14.973,1.039,4.862});
        Box(Steel,{-.819,5.221*S,3.137},{15.219,.867,3.557},FRotator(0.,0.,S*8.));
        Box(Steel,{4.16,4.997*S,2.277},{6.331,1.331,3.601});
        Box(Alloy,{6.982,4.951*S,3.614},{2.196,1.319,1.627},FRotator(-36.,0.,0.));
        Box(Slate,{7.681,4.975*S,2.478},{1.592,1.436,1.218});
        Box(Steel,{7.471,4.975*S,1.481},{1.337,1.389,1.23},FRotator(24.,0.,0.));
        Box(Dark,{8.43,4.975*S,2.421},{.071,1.261,.706});
        for (int32 J=-1;J<=1;++J)
            Box(J==0 ? White : Ice,{8.476,4.975*S,2.422+.203*J},{.046,.973,.093});
        Box(Amber,{7.388,4.27*S,2.517},{1.127,.037,.107});
        // The hold has continuous approach lights and individual roof ribs.
        Box(Steel,{-6.059,2.713*S,2.247},{.324,2.315,3.384});
        Box(Ice,{-5.883,2.713*S,3.482},{.05,1.915,.125});
        Box(Ice,{.411,4.272*S,.415},{12.94,.067,.091});
        Box(Steel,{.412,1.493*S,.037},{13.115,.233,.011});
        for (int32 I=0;I<5;++I)
        {
            const double X=-5.36+2.717*I;
            Box(Steel,{X,4.416*S,2.482},{.233,.324,4.351});
            Box(Steel,{X,2.125*S,4.531},{.269,4.243,.402});
            Box(White,{X,2.147*S,4.319},{.127,1.296,.033});
            Spar(Alloy,{X,4.32*S,3.452},{X,3.21*S,4.563},.273);
            Box(Slate,{X,5.651*S,2.483},{1.73,.241,1.478});
        }
        // Offset rear stabilisers and twin stern apertures.
        Box(Alloy,{-6.181,4.452*S,6.249},{1.955,.414,3.284},FRotator(31.,0.,S*6.));
        Box(Slate,{-6.563,4.452*S,6.924},{1.932,.449,.476},FRotator(31.,0.,S*6.));
        Box(Ice,{-8.432,2.263*S,2.63},{.081,1.529,.511});
        Box(Steel,{-8.281,2.263*S,3.246},{.396,2.527,.507});
        Box(Steel,{-8.281,2.263*S,2.013},{.396,2.527,.507});

        // Swept lateral booms tie the four lift turbines into a continuous spine.
        Box(Slate,{-.47,6.374*S,3.729},{13.486,1.548,1.452});
        Box(Alloy,{-.922,6.124*S,4.743},{10.632,2.294,.57},FRotator(0.,0.,S*16.));
        Box(Steel,{-.988,7.329*S,3.592},{4.754,.562,1.478});
        Box(Dark,{-.988,7.634*S,3.733},{4.603,.093,.742});
        for (int32 J=-2;J<=2;++J)
            Box(Steel,{-.988+J*.781,7.707*S,3.738},{.308,.108,.743},FRotator(22.,0.,0.));
        for (double End : {-1.,1.})
        {
            const double X=4.92*End-.38;
            const FVector Axis(X,6.447*S,0.);
            auto Engine=[&](int32 Paint,FVector Offset,FVector Size,double Angle=0.)
            {
                Part(Paint,Axis+Offset,Size,FQuat(FVector::UpVector,Angle));
            };
            Engine(Slate,{0.,0.,3.409},{2.836,2.024,3.153});
            Engine(Steel,{0.,0.,3.79},{2.132,2.732,2.482});
            Engine(Alloy,{0.,0.,4.959},{2.061,2.061,.542},UE_DOUBLE_PI*.25);
            Engine(Dark,{0.,0.,5.252},{2.096,2.096,.137});
            Engine(Steel,{0.,0.,5.37},{.512,.512,.186});
            for (int32 I=0;I<5;++I)
                Engine(Slate,{0.,0.,5.366},{1.873,.083,.087},I*UE_DOUBLE_PI/5.+Time*(.659+Power*3.));
            Engine(Dark,{0.,1.378*S,3.796},{1.385,.154,1.049});
            Engine(Ice,{0.,1.457*S,3.845},{1.113,.048,.128});
            Engine(Steel,{0.,0.,2.072},{1.942,1.942,.645},UE_DOUBLE_PI*.25);
            Engine(Slate,{0.,0.,1.591},{1.776,1.776,.43});
            Engine(Amber,{0.,0.,1.378},{1.592,1.592,.113});
            Engine(Dark,{0.,0.,1.332},{1.321,1.321,.16});
            if (Power>.005)
            {
                const double Length=Power*(4.171+.19*FMath::Sin(33.*Time+S+End*3.));
                // Four narrowing sections share a vertical axis. The white core
                // reaches the apron, the amber tail flickers as the ship lifts.
                for (int32 I=0;I<4;++I)
                {
                    const double W=1.162-.24*I;
                    Engine(I ? Amber : White,{0.,0.,1.264-Length*(.125+.25*I)},
                           {W,W,Length*.261},.25*I*UE_DOUBLE_PI);
                }
            }
            // Footpads are inboard of the exhaust and clear of the vehicle lane.
            const double Foot=4.947*S;
            Box(Slate,{X,Foot,.177},{2.225,1.064,.354});
            Box(Steel,{X,Foot,.422},{1.483,.794,.223});
            Spar(Steel,{X,Foot,.524},{X+.929*End,Foot,1.748},.339);
            Spar(Alloy,{X,Foot,.649},{X-.71*End,Foot,1.716},.173);
            Box(Amber,{X,.559*S+Foot,.211},{1.816,.075,.068});
        }
    }

    // The front door becomes a five metre runway. The inside face rotates up
    // to meet the wheels. Keep the piston anchors outboard of both lanes.
    const FQuat Hinge=FRotator(90.*(1.-FMath::Clamp(Ramp,0.,1.)),0.,0.).Quaternion();
    auto Point=[&](FVector P){return FVector(7.,0.,.031)+Hinge.RotateVector(P);};
    auto Door=[&](int32 Paint,FVector P,FVector Size)
    {
        Part(Paint,Point(P),Size,Hinge);
    };
    if (Harvesters>1)
    {
        // A single clear hold with a separate folding gate per loading
        // lane. The positive-Y gate is for the guards. Keep all supports
        // at the thresholds so the full bank of racks is visible inside.
        for (int32 I=-1;I<Harvesters;++I)
        {
            OffsetY=-(I+.5)*Pitch;
            const int32 Signal=I<0 ? White : GateLight(I);
            Box(Signal,{7.408,0.,5.134},{.069,2.68,.101},FRotator(-24.,0.,0.));
            Box(Steel,{-6.037,0.,2.48},{.22,2.91,2.98});
            Box(Signal,{-5.906,0.,3.62},{.053,1.81,.089});
            for (int32 J=0;J<5;++J)
            {
                const double X=-5.36+2.717*J;
                if (I>=0 && I<Harvesters-1)
                {
                    Box(Steel,{X,0.,4.531},{.269,Pitch,.402});
                    Box(White,{X,0.,4.319},{.127,1.296,.033});
                }
                if (I>=0) Box(Signal,{X,1.77,.041},{1.91,.069,.012});
            }
            if (Harvesters==3 && I>=0 && I<Harvesters-1)
            {
                // Ribbed service panels over the extra hold space.
                const double Y=I ? -.25 : .25;
                Box(Slate,{.25,Y,5.956},{9.78,2.14,.142});
                for (int32 J=0;J<8;++J)
                    Box(Alloy,{-3.9+J*1.16,Y,6.052},{.317,1.86,.115},FRotator(-9.,0.,0.));
            }
            Door(Steel,{2.5,0.,0.},{5.,Pitch-.061,.046});
            Door(Dark,{2.5,0.,.026},{4.943,3.39,.009});
            Door(Slate,{2.5,0.,-.026},{4.745,3.68,.008});
            for (double S : {-1.,1.})
            {
                Door(Signal,{2.5,S*1.864,.031},{4.96,.077,.011});
                Door(Amber,{2.5,S*1.864,-.031},{4.96,.078,.011});
                for (int32 J=0;J<7;++J)
                {
                    Door(Slate,{.411+.69*J,.91*S,.036},{.111,1.36,.011});
                    Door(Steel,{.411+.69*J,1.11*S,-.033},{.145,1.072,.006});
                }
                // One hinge drive per seam, shared by adjacent doors.
                if (S<0. && I<Harvesters-1) continue;
                const double Y=Pitch*.5*S;
                Box(Steel,{6.72,Y,3.93},{.293,.204,1.63});
                const FVector Pin=Point({2.726,Y,.087});
                const FVector Link(6.763,Y,3.296);
                Spar(Alloy,Link,Pin,.119);
                Spar(Slate,Link,FMath::Lerp(Link,Pin,.474),.222);
            }
        }
        return;
    }
    Door(Steel,{2.5,0.,0.},{5.,8.49,.046});
    for (double S : {-1.,1.})
    {
        Door(Dark,{2.5,2.631*S,.026},{4.943,2.951,.009});
        Door(Ice,{2.5,4.175*S,.031},{4.956,.082,.013});
        Door(Slate,{2.5,2.175*S,-.026},{4.745,3.681,.008});
        Door(Amber,{2.5,3.807*S,-.03},{3.676,.072,.002});
        for (int32 I=0;I<7;++I)
        {
            Door(Slate,{.411+.69*I,2.671*S,.036},{.111,2.721,.01});
            Door(Ice,{.411+.69*I,1.059*S,.031},{.226,.163,.013});
            Door(Steel,{.411+.69*I,2.122*S,-.03},{.153,2.813,.002});
        }
        const FVector Pin=Point({2.726,4.205*S,.087});
        const FVector Link(6.763,4.355*S,3.296);
        Spar(Alloy,Link,Pin,.119);
        Spar(Slate,Link,FMath::Lerp(Link,Pin,.474),.222);
    }
}
}
