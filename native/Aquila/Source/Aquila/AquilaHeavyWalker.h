#pragma once

#include "AquilaOrbitStage.h"

namespace AquilaLandingArt
{
// Metres, +X forward. Weapons, wings and the scout cradle share the
// torso transform. Compress the knee struts before tipping onto the pack.
inline FTransform WalkerFall(double H,int32 FallenTicks)
{
    if (FallenTicks<=0) return FTransform::Identity;
    const double Sink=FMath::SmoothStep(0.,14.,double(FallenTicks));
    const double Tilt=FMath::SmoothStep(9.,30.,double(FallenTicks));
    const FVector Hinge(0.,0.,.463*H);
    const FVector Seat(-H*(.061*Sink+.144*Tilt),0.,FMath::Lerp(H*(.463-.162*Sink),1.30,Tilt));
    const FQuat Rotation=FRotator(90.*Tilt,0.,0.).Quaternion();
    return FTransform(Rotation,Seat-Rotation.RotateVector(Hinge));
}

template<typename T>
void Walker(T&& Part,bool Siege,bool Enemy,double Time,double Pace,double Run,
            int32 FlashTicks,int32 Hit,int32 FallenTicks,int32 Swing,double Flight)
{
    using namespace AquilaOrbitArt;
    const bool Fallen=FallenTicks>0;
    const double H=Siege ? 8. : 6.2;
    const double Scale=H/8.;
    const FTransform Fall=WalkerFall(H,FallenTicks);
    const double Down=FMath::SmoothStep(0.,27.,double(FallenTicks));
    const double Fold=FMath::Clamp(Flight,0.,1.)*(1.-Down);
    const double Drive=FMath::Clamp(Run,0.,1.)*(1.-Down)*(1.-Fold);
    const double Kick=Fallen ? 0. : FMath::Clamp(FlashTicks/6.,0.,1.);
    const double Flinch=Fallen ? 0. : FMath::Clamp(Hit/9.,0.,1.);
    const double Clock=Siege || Fallen ? 0. : double(Swing);
    const double Brace=FMath::SmoothStep(0.,12.,Clock)-FMath::SmoothStep(12.,16.,Clock);
    const double Strike=FMath::SmoothStep(12.,16.,Clock)-FMath::SmoothStep(16.,36.,Clock);
    const int32 Armor=Fallen ? Slate : Enemy ? Steel : Alloy;
    const int32 Plate=Fallen || Enemy ? Dark : Steel;
    const int32 Optic=Fallen ? Dark : Enemy ? Scarlet : Ice;
    const int32 Accent=Fallen ? Dark : Enemy ? Scarlet : Amber;
    const int32 Hot=Fallen ? Dark : White;
    auto Bar=[&](int32 Paint,FVector A,FVector B,double Width,double Depth)
    {
        Part(Paint,(A+B)*.5,{(B-A).Size(),Width,Depth},(B-A).ToOrientationQuat());
    };
    auto Box=[&](int32 Paint,FVector P,FVector Size,FRotator Angle=FRotator::ZeroRotator)
    {
        Part(Paint,Fall.TransformPosition(P),Size,Fall.GetRotation()*Angle.Quaternion());
    };
    auto Spar=[&](int32 Paint,FVector A,FVector B,double Width,double Depth)
    {
        Bar(Paint,Fall.TransformPosition(A),Fall.TransformPosition(B),Width,Depth);
    };

    // The carriage moves beneath a stabilized shoulder beam. The telescoping
    // waist and paired tension rods take the recoil and the melee windup.
    constexpr double Stance=.49;
    const double Stride=.795*H;
    const double Phase=FMath::Frac(Pace/Stride);
    const double Wave=(Phase-.5*Stance)*2.*UE_DOUBLE_PI;
    const double Sway=FMath::Cos(Wave)*Drive;
    const double Bob=-FMath::Cos(2.*Wave)*Drive;
    const FVector Axle(-.023*H*Drive-.13*Kick-.16*Brace+.12*Strike,
                       -.166*Sway+.129*Brace-.116*Strike,
                       H*(.463-.018*Drive+.018*Bob)-.124*Flinch-.106*Kick-.13*Brace);
    const double Beam=Siege ? 5.59 : 4.38;
    Box(Slate,Axle,FVector(1.17,2.22,.791)*Scale);
    Box(Plate,Axle+FVector(.48,0.,.01)*Scale,FVector(.532,1.29,.758)*Scale,FRotator(-17.,0.,0.));
    Box(Armor,Axle+FVector(.681,0.,.086)*Scale,FVector(.218,1.11,.467)*Scale,FRotator(-17.,0.,0.));
    Spar(Dark,Axle,{0.,0.,Beam-.29},.964*Scale,.933*Scale);
    Spar(Steel,Axle+FVector(0.,0.,.29),{0.,0.,Beam-.352},1.229*Scale,1.028*Scale);

    for (double S : {-1.,1.})
    {
        const FVector Out(0.,S,0.);
        const FVector Hip=Fall.TransformPosition(Axle+Out*(.106*H));
        Spar(Steel,Axle+FVector(.287,.635*S,.08),{.172,.856*S,Beam-.16},.187,.18);
        Spar(Plate,Axle+FVector(-.289,.518*S,.026),{-.45,.786*S,Beam-.086},.246,.245);

        // Constant ground velocity on the planted half of the cycle. The
        // return curve has matching endpoint velocities and a toe-off arc.
        const double Cycle=FMath::Frac(Phase+(S>0. ? .5 : 0.));
        const double U=FMath::Clamp((Cycle-Stance)/(1.-Stance),0.,1.);
        const double Lift=FMath::Square(FMath::Sin(UE_DOUBLE_PI*U))*Drive;
        const double Sweep=Stride*(.5*Stance-Cycle+U*U*(3.-2.*U));
        const double Pitch=-22.*FMath::Sin(2.*UE_DOUBLE_PI*U)*Lift;
        const FVector Step(FMath::Lerp(-.056*H*S,Sweep-.023*H,Drive),
                           S*(.123*H-.063*Drive),H*(.064+.108*Lift));
        const FVector Tucked(-.174*H,.083*H*S,.348*H);
        const FVector Wreck((.166+.032*S)*H,.17*H*S,.064*H);
        FVector Ankle=FMath::Lerp(FMath::Lerp(Step,Tucked,Fold),Wreck,Down);
        const double Toe=FMath::Lerp(FMath::Lerp(Pitch,-65.,Fold),56.,Down);
        // During collapse the heel rolls along the deck. Use the minimum
        // height of the two sole endpoints instead of burying the heel.
        const double Radians=FMath::DegreesToRadians(Toe);
        const double Floor=.512*FMath::Cos(Radians)+(Toe>0. ? .728 : -1.176)*FMath::Sin(Radians);
        Ankle.Z=FMath::Max(Ankle.Z,Scale*Floor);
        const FQuat Shoe=FRotator(Toe,S*(4.+Down*21.),0.).Quaternion();
        auto Boot=[&](int32 Paint,FVector P,FVector Size,double Angle=0.)
        {
            Part(Paint,Ankle+Shoe.RotateVector(P*Scale),Size*Scale,Shoe*FRotator(Angle,0.,0.).Quaternion());
        };
        Boot(Slate,{0.,0.,-.073},{1.192,.918,.584});
        Boot(Dark,{.224,0.,-.411},{1.904,1.077,.202});
        Boot(Plate,{-.511,0.,-.162},{.397,1.024,.441});
        for (double Edge : {-1.,1.})
        {
            Boot(Armor,{.766,.271*Edge,-.176},{.774,.445,.304},-14.);
            Boot(Accent,{1.137,.271*Edge,-.241},{.063,.309,.078},-14.);
        }
        Boot(Steel,{.02,.487*S,-.015},{.559,.087,.439},45.);

        // Equal-length links bend toward the toe even as the body rolls
        // back. A second exposed piston tracks the outside of each shin.
        const FVector Axis=Hip-Ankle;
        const FVector Bend=(FVector::RightVector^Axis).GetSafeNormal();
        const double Reach=FMath::Sqrt(FMath::Max(0.,FMath::Square(H*.235)-.25*Axis.SizeSquared()));
        const FVector Knee=(Hip+Ankle)*.5+Bend*Reach;
        const FVector Shin=(FVector::RightVector^(Knee-Ankle)).GetSafeNormal();
        auto Pin=[&](FVector Center,double Radius)
        {
            const double R=Radius*Scale;
            for (double A : {0.,45.})
                Part(Slate,Center,{R,1.23*R,R},FRotator(A,0.,0.).Quaternion());
            Part(Plate,Center+Out*(.626*R),{.852*R,.099*R,.852*R},FRotator(45.,0.,0.).Quaternion());
            Part(Steel,Center+Out*(.69*R),{.648*R,.059*R,.648*R},FQuat::Identity);
            Part(Accent,Center+Out*(.726*R),{.448*R,.039*R,.112*R},FQuat::Identity);
        };
        Pin(Hip,.872);
        Pin(Knee,.728);
        Bar(Dark,Hip,Knee,.799*Scale,.805*Scale);
        Bar(Armor,FMath::Lerp(Hip,Knee,.183),FMath::Lerp(Hip,Knee,.642),.894*Scale,.965*Scale);
        Bar(Plate,Hip+Out*(.412*Scale),FMath::Lerp(Hip,Knee,.528)+Out*(.412*Scale),.257*Scale,.622*Scale);
        Bar(Slate,Knee,Ankle,.628*Scale,.674*Scale);
        const FVector Sleeve=Knee+Out*(.359*Scale)-Shin*(.108*Scale);
        const FVector Shaft=Ankle+Out*(.367*Scale)-Shin*(.224*Scale);
        Bar(Steel,Sleeve,Shaft,.121*Scale,.129*Scale);
        Bar(Plate,Sleeve,FMath::Lerp(Sleeve,Shaft,.513),.185*Scale,.189*Scale);
        const FVector Cap=Knee+Shin*(.307*Scale);
        const FVector Lower=FMath::Lerp(Knee,Ankle,.757)+Shin*(.222*Scale);
        Bar(Armor,Cap,Lower,.877*Scale,.316*Scale);
        Bar(Plate,Cap+Shin*(.096*Scale),FMath::Lerp(Cap,Lower,.32)+Shin*(.089*Scale),
            .946*Scale,.339*Scale);
        Bar(Optic,Cap+Shin*(.274*Scale),FMath::Lerp(Cap,Lower,.218)+Shin*(.268*Scale),
            .149*Scale,.037*Scale);
    }

    // Broad engine block. The dorsal rail ends at x=-1.16 and the wing
    // bearings are centred at (-1.03,+/-.88,Beam) in both configurations.
    const double Rail=Siege ? 6.08 : 4.85;
    Box(Dark,{-.132,0.,Beam},{1.426,2.413,1.379});
    Box(Slate,{-.636,0.,Beam+.187},{.692,1.917,1.642});
    Box(Steel,{-1.031,0.,Rail},{.258,1.219,.794});
    Box(Plate,{-1.038,0.,Beam-.356},{.264,1.149,.829});
    for (int32 I=0;I<4;++I)
        Box(I==3 ? Accent : Steel,{-1.173,0.,Beam-.652+.172*I},{.09,.881,.077},
            FRotator(Fallen ? 0. : 27.+Kick*18.+Fold*14.,0.,0.));
    Box(Steel,{.036,0.,Beam-.42},{1.32,1.963,.782},FRotator(-17.,0.,0.));
    Box(Plate,{.632,0.,Beam-.442},{.298,1.534,.619},FRotator(-21.,0.,0.));
    const double Retreat=.056*Flinch+.052*Kick+.064*Brace;
    for (double S : {-1.,1.})
    {
        Box(Slate,{-1.023,.881*S,Beam},{.301,.54,1.261});
        Box(Armor,{-.821,.864*S,Beam+.595},{.621,.688,.312});
        Box(Optic,{-1.176,.881*S,Beam+.21},{.036,.266,.463});
        Box(Armor,{.387-Retreat,.72*S,Beam+.104},{.834,1.192,1.121},
            FRotator(16.,-13.*S,(Siege ? -8. : -22.)*S));
        Box(Plate,{.821-Retreat,.71*S,Beam+.164},{.197,.911,.337},FRotator(16.,-13.*S,-19.*S));
        Box(Optic,{.923-Retreat,.701*S,Beam+.198},{.066,.734,.091},FRotator(16.,-13.*S,-19.*S));
        Box(Accent,{.717-Retreat,.942*S,Beam-.383},{.081,.304,.167},FRotator(-17.,-13.*S,-19.*S));
        // Sloping hip guards close over the piston housings in flight.
        Box(Plate,{-.05,(1.073-.196*Fold)*S,Beam-.804},{.971,.337,.996},
            FRotator(12.+44.*Fold,0.,(17.-13.*Fold)*S));
    }
    for (double A : {0.,45.})
        Box(Slate,{.841,0.,Beam+.027},{.348,.559,.559},FRotator(0.,0.,A));
    Box(Steel,{1.019,0.,Beam+.027},{.062,.518,.518},FRotator(0.,0.,45.));
    Box(Dark,{1.063,0.,Beam+.027},{.041,.421,.421},FRotator(0.,0.,45.));
    Box(Optic,{1.092,0.,Beam+.027},{.036,.267,.267},FRotator(0.,0.,45.));
    Box(Hot,{1.113,0.,Beam+.027},{.024,.118,.118},FRotator(0.,0.,45.));

    // The siege chassis has a raised rangefinder and a heavy counterweight
    // opposite the gun. The striker's split jaw sits low between two ridges.
    const double Eye=Siege ? 7.43 : 5.69;
    const double Face=Siege ? .83 : .757;
    Box(Plate,{-.183,0.,(Beam+Eye)*.5},{1.212,1.132,Eye-Beam});
    Box(Steel,{-.162,0.,Eye-.436},{1.319,1.291,.356});
    Box(Armor,{-.052,0.,Eye+.029},{1.201,1.131,.837});
    Box(Plate,{-.635,0.,Eye-.015},{.166,.916,.638});
    Box(Optic,{-.724,0.,Eye+.022},{.036,.637,.113});
    Box(Dark,{Face-.232,0.,Eye},{.442,1.119,.546});
    Box(Armor,{Face-.291,0.,Eye+.281},{.611,1.176,.184},FRotator(-12.,0.,0.));
    Box(Plate,{Face-.163,0.,Eye-.222},{.376,.78,.216},FRotator(22.,0.,0.));
    if (Siege)
    {
        Box(Plate,{-.041,0.,Eye+.456},{.817,.641,.177});
        Box(Accent,{.346,0.,Eye+.469},{.083,.489,.063});
        Box(Optic,{Face,0.,Eye},{.055,1.064,.122});
        Box(Hot,{Face+.031,Fallen ? 0. : .308*FMath::Sin(Time*1.91),Eye},{.026,.219,.095});
        Box(Armor,{-.31,-1.47,6.422},{1.56,1.301,.941});
        Box(Plate,{-.684,-1.47,6.884},{.711,1.188,.325},FRotator(-17.,0.,0.));
        Box(Slate,{.488,-1.47,6.402},{.113,1.094,.707});
        for (int32 I=-1;I<=1;++I)
        {
            Box(Steel,{.549,-1.47+.321*I,6.408},{.132,.236,.514},FRotator(-12.,0.,0.));
            Box(Accent,{.626,-1.47+.321*I,6.527},{.048,.166,.129},FRotator(-12.,0.,0.));
        }
        Box(Steel,{-.139,1.46,6.044},{.91,.986,.278});
        Box(Slate,{0.,1.46,6.293},{.42,.527,.51});
    }
    for (double S : {-1.,1.})
    {
        Box(Steel,{.103,.582*S,Eye-.035},{.566,.176,.566},FRotator(45.,0.,0.));
        Box(Accent,{.153,.68*S,Eye-.045},{.218,.041,.105});
        if (!Siege)
        {
            Box(Optic,{Face,.237*S,Eye},{.084,.503,.101},FRotator(0.,0.,-19.*S));
            Box(Armor,{.512,.469*S,Eye-.228},{.553,.189,.347},FRotator(0.,0.,-22.*S));
            Box(Plate,{-.344,.925*S,Eye-.308},{1.427,.422,.374},FRotator(-22.,0.,0.));
            Box(Accent,{-.349,.928*S,Eye-.112},{1.239,.105,.062},FRotator(-22.,0.,0.));
        }

        const FVector Shoulder(0.,S*(Siege ? 1.637 : 1.44),Siege ? 5.577 : 4.64);
        const double Inset=.164*Fold;
        Box(Slate,Shoulder,{.893,.993,.907},FRotator(45.,0.,0.));
        Box(Armor,Shoulder+FVector(-.22,(.263-Inset)*S,.086),{1.149,.748,.921},
            FRotator(-13.+22.*Fold,0.,(Siege ? 8. : -17.)*S));
        Box(Plate,Shoulder+FVector(-.173,(.599-Inset)*S,.073),{.784,.176,.784},FRotator(45.,0.,0.));
        Box(Accent,Shoulder+FVector(-.173,(.704-Inset)*S,.073),{.49,.069,.109});
        if (!Siege)
        {
            // The separate melee assembly starts at the left shoulder.
            // The rotary cannon attaches to this fixed right elbow.
            if (S>0.)
            {
                const FVector Elbow(.48,1.50,3.85);
                Spar(Slate,Shoulder,Elbow,.661,.628);
                Spar(Armor,Shoulder+FVector(.13,.211,-.053),Elbow+FVector(-.094,.211,.123),.496,.729);
                Box(Plate,Elbow,{.623,.781,.623},FRotator(45.,0.,0.));
                Box(Steel,Elbow+FVector(0.,.403,0.),{.473,.124,.473},FRotator(45.,0.,0.));
                Box(Optic,Elbow+FVector(0.,.477,0.),{.287,.043,.102});
            }
            continue;
        }

        // Two counter-swinging grapples stow against the lower chest. The
        // near jaw opens during recoil and locks against its mate in flight.
        const double Rock=.309*S*Sway-.137*Kick;
        const FVector Elbow(-.278+Rock,(1.868-.145*Fold)*S,4.169+.383*Fold);
        const FVector Wrist(.847+Rock-.242*Fold,(1.794-.363*Fold)*S,3.441+.786*Fold);
        Spar(Dark,Shoulder,Elbow,.592,.591);
        Spar(Plate,FMath::Lerp(Shoulder,Elbow,.207),FMath::Lerp(Shoulder,Elbow,.824),.795,.837);
        Box(Steel,Elbow,{.691,.929,.691},FRotator(45.,0.,0.));
        Box(Accent,Elbow+FVector(0.,.481*S,0.),{.328,.059,.328},FRotator(45.,0.,0.));
        Spar(Slate,Elbow,Wrist,.672,.674);
        Spar(Armor,FMath::Lerp(Elbow,Wrist,.147),FMath::Lerp(Elbow,Wrist,.825),.819,.887);
        Spar(Plate,FMath::Lerp(Elbow,Wrist,.615),FMath::Lerp(Elbow,Wrist,.763),.848,.934);
        Box(Plate,Wrist,{.449,.641,.468},FRotator(-31.,0.,0.));
        for (double Jaw : {-1.,1.})
        {
            const FVector Knuckle=Wrist+FVector(.346,.139*Jaw,-.251+(.313+.073*Kick-.114*Fold)*Jaw);
            const FVector Tip=Wrist+FVector(.638,.107*Jaw,-.43+.124*Jaw+.15*Fold);
            Spar(Steel,Wrist,Knuckle,.268,.234);
            Spar(Armor,Knuckle,Tip,.226,.189);
        }
    }
}
}
