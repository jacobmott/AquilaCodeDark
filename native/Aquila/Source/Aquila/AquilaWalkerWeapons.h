#pragma once

#include "AquilaHeavyWalker.h"
#include "AquilaOrbitStage.h"

namespace AquilaLandingArt
{
// Sockets are in metres in the walker's yaw frame. Use the same collapse as
// the torso so a disabled machine takes its guns down with it.
template<typename T>
void WalkerWeapons(T&& Part,bool Siege,bool Enemy,double Time,double Pitch,int32 Flash,
                   int32 FallenTicks,int32 Swing,double Flight)
{
    using namespace AquilaOrbitArt;
    const bool Down=FallenTicks>0;
    const FTransform Fall=Down ? WalkerFall(Siege ? 8. : 6.2,FallenTicks) : FTransform::Identity;
    const int32 Skin=Down ? Dark : Enemy ? Slate : Alloy;
    const int32 Edge=Down ? Slate : Enemy ? Steel : Dark;
    const int32 Glow=Down ? Slate : Enemy ? Scarlet : Ice;
    const int32 Trim=Down ? Dark : Enemy ? Amber : Mint;
    const double Shot=Down ? 0. : FMath::Clamp(Flash/6.,0.,1.);
    const double Fold=Down ? 0. : FMath::Clamp(Flight,0.,1.);
    auto Draw=[&](int32 Paint,FVector Center,FVector Size,FQuat Turn)
    {
        Part(Paint,Fall.TransformPosition(Center),Size,Fall.GetRotation()*Turn);
    };
    const FVector Pivot=Siege ? FVector(0.,1.46,6.55) : FVector(.48,1.5,3.85);
    const FQuat Aim=FRotator(Down ? -6. : Pitch,0.,0.).Quaternion();
    auto Gun=[&](int32 Paint,FVector Center,FVector Size,FQuat Turn=FQuat::Identity)
    {
        Draw(Paint,Pivot+Aim.RotateVector(Center),Size,Aim*Turn);
    };
    const FQuat Bevel(FVector::ForwardVector,UE_DOUBLE_PI*.25);
    const double Kick=Siege ? .53*FMath::Sin(UE_DOUBLE_PI*Shot)*FMath::Sqrt(Shot) : 0.;
    if (Siege)
    {
        // The barrel jacket slides back between two stationary hydraulic
        // buffers. The last muzzle ring remains at 4.7 m in the firing frame.
        Gun(Slate,{.143,0.,.085},{1.473,.969,.804});
        Gun(Skin,{.065,0.,.405},{1.338,1.146,.312});
        Gun(Edge,{-.577,0.,.09},{.248,.839,.792});
        Gun(Glow,{-.708,0.,.171},{.031,.617,.123});
        Gun(Trim,{-.708,0.,-.046},{.031,.331,.064});
        for (int32 I=0;I<5;++I)
            Gun(Edge,{-.448+.207*I,0.,.574},{.097,.802,.066},FRotator(18.,0.,0.).Quaternion());
        for (double S : {-1.,1.})
        {
            Gun(Steel,{.774,.461*S,.054},{1.64,.233,.321});
            Gun(Skin,{.543,.481*S,.121},{1.17,.267,.502});
            Gun(Glow,{.507,.621*S,.177},{.797,.041,.066});
            Gun(Edge,{1.57,.443*S,.055},{.93,.149,.157});
            Gun(Alloy,{1.863-Kick,.422*S,.067},{.591,.25,.276});
            Gun(Trim,{1.972-Kick,.422*S,.079},{.071,.261,.292});
            Gun(Steel,{2.94-Kick,.254*S,.026},{1.72,.124,.137});
            Gun(Glow,{2.99-Kick,.32*S,.059},{1.49,.043,.068});
        }
        auto Sleeve=[&](int32 Paint,double X,double Length,double Radius)
        {
            for (int32 I=0;I<4;++I)
                Gun(Paint,{X-Kick,0.,0.},{Length,Radius*2.,Radius*.828},
                    FQuat(FVector::ForwardVector,UE_DOUBLE_PI*.25*I));
        };
        Sleeve(Dark,2.634,3.632,.24);
        Sleeve(Steel,1.361,1.201,.382);
        Sleeve(Edge,2.038,.323,.385);
        Sleeve(Trim,2.216,.044,.318);
        Sleeve(Skin,3.973,.515,.386);
        Sleeve(Slate,4.339,.341,.435);
        Sleeve(Steel,4.539,.149,.448);
        Sleeve(Edge,4.629,.123,.361);
        Sleeve(Shot>0. ? White : Dark,4.684,.032,.217);
        for (int32 I=0;I<4;++I)
        {
            const FQuat Turn(FVector::ForwardVector,UE_DOUBLE_PI*I*.5);
            Gun(Shot>0. ? Amber : Glow,Turn.RotateVector({4.336-Kick,0.,.439}),{.205,.128,.036},Turn);
        }
    }
    else
    {
        // Six driven barrels around a fixed central spindle. Stagger the
        // index stripes so rotation stays legible in the side camera.
        const FQuat Spin(FVector::ForwardVector,Down ? 0. : Time*5.8+.47*Shot);
        Gun(Slate,{.018,0.,0.},{.767,.793,.791});
        Gun(Skin,{.181,0.,.028},{.694,.878,.478});
        Gun(Steel,{.176,0.,-.03},{.625,.802,.552},Bevel);
        Gun(Glow,{.163,.455,.06},{.432,.051,.107});
        Gun(Dark,{1.302,0.,0.},{1.742,.229,.229},Spin);
        for (int32 I=0;I<6;++I)
        {
            const FQuat Turn=Spin*FQuat(FVector::ForwardVector,UE_DOUBLE_TWO_PI*I/6.);
            auto Barrel=[&](int32 Paint,double X,double R,FVector Size)
            {
                Gun(Paint,Turn.RotateVector({X,0.,R}),Size,Turn);
            };
            Barrel(Steel,1.313,.244,{1.764,.124,.141});
            Barrel(Skin,.634,.263,{.353,.283,.208});
            Barrel(I%3 ? Edge : Trim,.785,.37,{.098,.268,.044});
            Barrel(Edge,1.646-.14*Shot,.251,{.232,.275,.261});
            Barrel(Glow,1.621-.14*Shot,.387,{.092,.216,.038});
            Barrel(Slate,2.083,.233,{.283,.272,.245});
            Barrel(Steel,2.228,.236,{.183,.163,.157});
            Barrel(Shot>0. ? White : Dark,2.316,.236,{.008,.101,.108});
        }
    }
    if (Shot>0.)
    {
        const double Muzzle=Siege ? 4.7-Kick : 2.32;
        const double Width=Siege ? .461 : .238;
        const double Reach=(Siege ? 2.71 : 1.22)*Shot;
        Gun(White,{Muzzle+Reach*.5,0.,0.},{Reach,Width,Width},Bevel);
        for (int32 I=0;I<6;++I)
        {
            const FQuat Turn(FVector::ForwardVector,UE_DOUBLE_TWO_PI*I/6.);
            const double Span=Reach*(I%2 ? .48 : .77);
            Gun(I%2 ? Glow : Amber,Turn.RotateVector({Muzzle+.42*Span,0.,Width*.68+.21*Span}),
                {Span,.42*Width,.34*Width},Turn*FRotator(26.,0.,0.).Quaternion());
        }
    }
    if (Siege) return;

    // Upper arm, forearm and haft keep their lengths throughout a strike.
    // The windup opens the elbow. The wrist accelerates through the last
    // four frames, follows through after impact and returns under load.
    const double Frame=Down ? 0. : FMath::Clamp(double(Swing),0.,36.);
    const double Raise=FMath::SmoothStep(0.,12.,Frame);
    const double Strike=FMath::Square(FMath::Clamp((Frame-12.)/4.,0.,1.));
    const double Follow=1.-FMath::Square(1.-FMath::Clamp((Frame-16.)/3.,0.,1.));
    const double Settle=FMath::SmoothStep(19.,36.,Frame);
    auto Angle=[&](double Idle,double Lift,double Contact,double Past,double Folded)
    {
        const double Arc=Idle+(Lift-Idle)*Raise+(Contact-Lift)*Strike+(Past-Contact)*Follow+(Idle-Past)*Settle;
        return FMath::Lerp(Arc,Folded,Fold);
    };
    const double Yaw=Angle(-2.,-9.,8.09445,11.,-4.);
    const FQuat Upper=FRotator(Angle(-96.,-34.,-30.,-31.,-43.),Yaw,0.).Quaternion();
    const FQuat Fore=FRotator(Angle(-1.,64.,9.5,-7.,14.),Yaw,0.).Quaternion();
    const FQuat Handle=FRotator(Angle(59.,88.,-11.30747,-25.,2.),Yaw,0.).Quaternion();
    const FVector Shoulder(0.,-1.44,4.64);
    const FVector Elbow=Shoulder+Upper.GetForwardVector()*1.33;
    const FVector Wrist=Elbow+Fore.GetForwardVector()*1.39;
    const double Length=2.06257;
    // At frame 16 the striking block is centred on (4.50,-.80,3.80).
    const FVector Head=Wrist+Handle.GetForwardVector()*Length;
    const int32 Hot=Frame>=13. && Frame<=17. ? White : Glow;
    auto Joint=[&](FVector Center,double Radius)
    {
        const FQuat Bearing=FRotator(0.,Yaw,0.).Quaternion();
        for (int32 I=0;I<4;++I)
            Draw(Dark,Center,FVector(Radius*2.,Radius*2.21,Radius*.828),
                 Bearing*FQuat(FVector::RightVector,I*UE_DOUBLE_PI*.25));
        Draw(Alloy,Center-Bearing.GetRightVector()*(Radius*1.11),FVector(Radius*1.37,.084,Radius*1.37),Bearing);
        Draw(Hot,Center-Bearing.GetRightVector()*(Radius*1.28),FVector(Radius*.81,.062,Radius*.81),Bearing);
    };
    Joint(Elbow,.306);
    Joint(Wrist,.362);
    Draw(Slate,Shoulder+Upper.GetForwardVector()*.62,{1.34,.47,.44},Upper);
    Draw(Skin,Shoulder+Upper.GetForwardVector()*.58,{.742,.674,.574},Upper);
    Draw(Trim,Shoulder+Upper.GetForwardVector()*.916,{.062,.701,.602},Upper);
    Draw(Steel,Elbow+Fore.GetForwardVector()*.68,{1.379,.441,.49},Fore);
    Draw(Skin,Elbow+Fore.GetForwardVector()*.755,{.758,.668,.746},Fore);
    Draw(Edge,Elbow+Fore.RotateVector({.697,-.34,0.}),{.641,.082,.506},Fore);
    for (int32 I=0;I<3;++I)
        Draw(Raise-Settle>(I+1)*.26 ? Hot : Edge,Elbow+Fore.RotateVector({.512+.184*I,-.395,0.}),
             {.09,.044,.38},Fore*FRotator(-18.,0.,0.).Quaternion());

    auto Maul=[&](int32 Paint,FVector P,FVector Size,FQuat Turn=FQuat::Identity)
    {
        Draw(Paint,Head+Handle.RotateVector(P),Size,Handle*Turn);
    };
    Maul(Slate,{-1.23,0.,0.},{2.74,.214,.214});
    Maul(Steel,{-1.13,0.,0.},{1.42,.279,.279},Bevel);
    Maul(Edge,{-2.564,0.,0.},{.279,.486,.437});
    Maul(Trim,{-2.692,0.,0.},{.078,.348,.327});
    Maul(Skin,{-.526,0.,0.},{.46,.536,.543});
    Maul(Hot,{-.636,0.,0.},{.096,.574,.574});
    Maul(Slate,{0.,0.,.02},{.838,.781,1.24});
    Maul(Skin,{-.022,0.,.054},{.634,.944,.838});
    for (double S : {-1.,1.})
    {
        Maul(Glow,{-.984,S*.196,0.},{.582,.042,.062});
        Maul(Edge,{0.,S*.474,.074},{.457,.072,.472},FRotator(45.,0.,0.).Quaternion());
        Maul(Hot,{0.,S*.524,.074},{.248,.043,.248},FRotator(45.,0.,0.).Quaternion());
        Maul(Steel,{S*.342,0.,-.445},{.278,.997,.502},FRotator(S*18.,0.,0.).Quaternion());
        Maul(Skin,{S*.272,0.,.522},{.412,.839,.311},FRotator(-S*21.,0.,0.).Quaternion());
    }
    Maul(Edge,{0.,0.,-.647},{1.046,1.082,.236});
    Maul(Hot,{0.,0.,-.771},{1.062,1.088,.126});
    Maul(Slate,{0.,0.,-.889},{.927,.917,.134});
    for (int32 I=-1;I<=1;++I)
        Maul(Hot,{I*.352,0.,-.956},{.163,1.004,.102});
    Maul(Trim,{0.,0.,.682},{.378,.704,.073});
}
}
