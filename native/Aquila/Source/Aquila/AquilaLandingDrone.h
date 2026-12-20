#pragma once

#include "AquilaOrbitStage.h"

namespace AquilaLandingArt
{
// Local metres above the ramp or the flying unit's altitude. The airframe
// rolls around the optical axis. The gun is stabilised in the unbanked frame.
template<typename T>
void Drone(T&& Part,bool Enemy,double Time,double Bank,double AimPitch,int32 Flash,int32 Hit,bool Fallen)
{
    using namespace AquilaOrbitArt;
    const bool Struck=Hit>0 && !Fallen;
    const int32 Skin=Fallen ? Dark : Enemy ? Dark : Alloy;
    const int32 Rim=Fallen ? Slate : Enemy ? Steel : Dark;
    const int32 Signal=Fallen ? Slate : Struck ? White : Enemy ? Scarlet : Ice;
    const int32 Stripe=Fallen ? Dark : Enemy ? Amber : Mint;
    const int32 Jet=Enemy ? Scarlet : Blue;
    const double Tumble=Fallen ? 24. : FMath::Clamp(Bank,-20.,20.);
    const FQuat Frame=FRotator(Fallen ? -11. : 0.,Fallen ? -16. : 0.,Tumble).Quaternion();
    const FVector Hub(0.,0.,Fallen ? .475 : 1.23);
    auto Body=[&](int32 Paint,FVector P,FVector Size,FRotator Tilt=FRotator::ZeroRotator)
    {
        Part(Paint,Hub+Frame.RotateVector(P),Size,Frame*Tilt.Quaternion());
    };
    // Narrow, stepped keel with an armoured brow. All lenses end aft of
    // the camera at (.95,0,1.23). The two nav bars remain visible from behind.
    Body(Slate,{-.19,0.,.011},{1.57,.61,.42});
    Body(Skin,{-.28,0.,.192},{1.33,.72,.21});
    Body(Skin,{.55,0.,.167},{.49,.59,.18},FRotator(-11.,0.,0.));
    Body(Rim,{.631,0.,.026},{.423,.55,.194});
    Body(Slate,{.838,0.,.016},{.127,.41,.147});
    Body(Signal,{.901,0.,.012},{.024,.307,.064});
    for (double R : {0.,45.})
    {
        Body(Rim,{.898,0.,0.},{.054,.153,.153},FRotator(0.,0.,R));
        Body(Signal,{.928,0.,0.},{.015,.112,.112},FRotator(0.,0.,R));
    }
    if (!Fallen) Body(White,{.939,0.,0.},{.008,.051,.051});
    Body(Rim,{-.923,0.,.051},{.34,.546,.33},FRotator(-11.,0.,0.));
    Body(Slate,{-1.088,0.,.086},{.043,.476,.248},FRotator(-11.,0.,0.));
    Body(Signal,{-1.117,0.,.147},{.024,.377,.048},FRotator(-11.,0.,0.));
    Body(Stripe,{-1.102,0.,.046},{.026,.201,.033},FRotator(-11.,0.,0.));
    for (int32 I=0;I<5;++I)
        Body(Rim,{-.74+.126*I,0.,.303},{.062,.39,.042},FRotator(-18.,0.,0.));

    for (double S : {-1.,1.})
    {
        Body(Skin,{.037,S*.33,.032},{1.23,.205,.28},FRotator(0.,-S*8.,0.));
        Body(Signal,{.399,S*.371,.062},{.414,.027,.043},FRotator(0.,-S*8.,0.));
        // The red machines have a forward fork.
        if (Enemy)
        {
            Body(Steel,{.722,S*.356,-.024},{.82,.128,.133},FRotator(-8.,S*12.,0.));
            Body(Signal,{1.119,S*.441,-.082},{.05,.129,.076},FRotator(-8.,S*12.,0.));
        }
        // The split rudders flare differentially as the hull rolls. Their
        // leading edges share the exact hinge transform of the wing panels.
        const FVector Hinge(-.74,S*.316,.166);
        const double Cant=Fallen ? S*71. : S*(Enemy ? 37. : 24.)+.68*Tumble+S*4.*FMath::Sin(Time*2.2);
        const FQuat Rudder=FRotator(Enemy ? 13. : -9.,-S*14.,Cant).Quaternion();
        auto Fin=[&](int32 Paint,FVector P,FVector Size)
        {
            Part(Paint,Hub+Frame.RotateVector(Hinge+Rudder.RotateVector(P)),Size,Frame*Rudder);
        };
        Body(Steel,Hinge,{.347,.266,.223});
        Fin(Skin,{-.183,0.,.213},{.62,.083,.465});
        Fin(Skin,{-.377,0.,.495},{.394,.086,.219});
        Fin(Stripe,{-.383,0.,.596},{.391,.099,.055});
        Fin(Signal,{-.504,0.,.234},{.037,.096,.352});

        // Counter-rotating lift fans. The ducts hang on universal joints,
        // keeping the thrust vectors closer to vertical than the fuselage.
        Body(Rim,{-.016,S*.549,.028},{.536,.527,.196},FRotator(0.,-S*13.,0.));
        Body(Skin,{.098,S*.525,.129},{.35,.461,.074},FRotator(0.,-S*13.,0.));
        Body(Signal,{.237,S*.522,.167},{.06,.347,.018},FRotator(0.,-S*13.,0.));
        const FVector Duct=Fallen ? FVector(-.178,S*1.101,S<0. ? .396 : .133) :
            Hub+Frame.RotateVector({-.097,1.145*S,.037});
        const FQuat Axis=Fallen ? FRotator(-8.,31.*S,S<0. ? 33. : -3.).Quaternion() :
            FRotator(4.*FMath::Sin(1.83*Time),0.,.23*Tumble).Quaternion();
        auto Fan=[&](int32 Paint,FVector P,FVector Size,FQuat Turn=FQuat::Identity)
        {
            Part(Paint,Duct+Axis.RotateVector(P),Size,Axis*Turn);
        };
        for (int32 I=0;I<12;++I)
        {
            if (Fallen && S<0. && (I==7 || I==8)) continue;
            const FQuat Turn(FVector::UpVector,UE_DOUBLE_TWO_PI*I/12.);
            Fan(I%3 ? Skin : Rim,Turn.RotateVector({.503,0.,0.}),{.136,.276,.251},Turn);
            Fan(I%3 ? Signal : Stripe,Turn.RotateVector({.559,0.,.078}),{.031,.264,.049},Turn);
            if (I%3==0)
                Fan(Rim,Turn.RotateVector({.274,0.,-.089}),{.402,.064,.067},Turn);
        }
        Fan(Slate,{0.,0.,-.027},{.266,.266,.251});
        Fan(Skin,{0.,0.,.098},{.197,.197,.082});
        Fan(Signal,{0.,0.,.148},{.093,.093,.027});
        for (int32 I=0;I<6;++I)
        {
            const FQuat Spin(FVector::UpVector,UE_DOUBLE_TWO_PI*I/6.+S*(Fallen ? .718 : Time*14.8));
            Fan(Steel,Spin.RotateVector({.272,.027*S,.031}),{.312,.109,.029},
                Spin*FRotator(0.,15.*S,-14.*S).Quaternion());
        }
        if (Fallen) continue;
        const double Throttle=.5+.5*FMath::Sin(24.*Time+S);
        const double Plume=.231+.133*Throttle+.078*FMath::Abs(Tumble/20.);
        for (int32 I=0;I<4;++I)
        {
            const FQuat Turn(FVector::UpVector,I*UE_DOUBLE_PI*.5);
            Fan(Jet,Turn.RotateVector({.256,0.,-.128-.5*Plume}),{.058,.09,Plume},
                Turn*FRotator(13.,0.,0.).Quaternion());
        }
        Fan(Signal,{0.,0.,-.21},{.178,.178,.157});
        Fan(White,{0.,0.,-.261-.5*Plume},{.071,.071,Plume});
    }

    // The breech sits on a belly trunnion. Only the recoil sleeve slides.
    // The flash and shot share the muzzle at the end of the 1.65 m barrel.
    const FVector Pivot(0.,0.,Fallen ? .143 : .77);
    const FQuat Pitch=FRotator(Fallen ? -5. : AimPitch,Fallen ? -31. : 0.,0.).Quaternion();
    auto Gun=[&](int32 Paint,FVector P,FVector Size,double Angle=0.)
    {
        Part(Paint,Pivot+Pitch.RotateVector(P),Size,Pitch*FQuat(FVector::ForwardVector,Angle));
    };
    Part(Dark,Pivot+FVector(0.,0.,.191),{.291,.269,.394},FQuat::Identity);
    for (double S : {-1.,1.})
    {
        Part(Skin,Pivot+FVector(0.,S*.175,.089),{.252,.093,.4},FQuat::Identity);
        Part(Signal,Pivot+FVector(0.,S*.226,0.),{.11,.017,.11},FQuat::Identity);
    }
    const bool Live=Flash>0 && !Fallen;
    const double Charge=Live ? Flash/6. : 0.;
    Gun(Slate,{.148,0.,0.},{.69,.253,.218});
    Gun(Steel,{.513-.092*Charge,0.,0.},{.287,.171,.162});
    Gun(Rim,{1.05,0.,0.},{1.165,.089,.089});
    for (double S : {-1.,1.})
        Gun(Signal,{1.001,S*.05,0.},{.95,.019,.041});
    Gun(Steel,{1.509,0.,0.},{.243,.141,.141},UE_DOUBLE_PI*.25);
    Gun(Slate,{1.619,0.,0.},{.062,.124,.124});
    if (Live)
    {
        const double Length=.173+.648*Charge;
        Gun(White,{1.65+Length*.5,0.,0.},{Length,.093,.093});
        for (int32 I=0;I<4;++I)
        {
            const FQuat Flare=Pitch*FQuat(FVector::ForwardVector,UE_DOUBLE_PI*(I*.5+.25));
            Part(Enemy ? Amber : Ice,Pivot+Flare.RotateVector({1.65+Length*.29,0.,Length*.11}),
                 {Length*.62,.044,.058},Flare*FRotator(23.,0.,0.).Quaternion());
        }
    }
    if (Struck)
    {
        // A short burst throws sparks from the central casing. Leave both
        // the optic and the flight camera free of full-screen flashes.
        const double Age=1.-Hit/9.;
        for (int32 I=0;I<7;++I)
        {
            const FQuat Burst=FRotator(32.+6.*I,I*137.,0.).Quaternion();
            const FVector Start(-.32,0.,.31);
            Part(I%3 ? Amber : Pearl,Hub+Frame.RotateVector(Start+Burst.GetForwardVector()*(.21+Age*.94)),
                 {.29-.18*Age,.036,.036},Frame*Burst);
        }
    }
}
}
