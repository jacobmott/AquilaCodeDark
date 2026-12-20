#pragma once

#include "AquilaOrbitStage.h"

namespace AquilaLandingArt
{
// Ground metres, +X forward. The rifle and visor share the simulation's
// sight lines while the hips and shoulders absorb the footfalls.
template<typename T>
void Infantry(T&& Part,bool Enemy,double Time,double Pace,double Run,double AimPitch,
              int32 FlashTicks,int32 Hit,bool Fallen)
{
    using namespace AquilaOrbitArt;
    const int32 Armor=Fallen ? Slate : Enemy ? Steel : Alloy;
    const int32 Panel=Fallen || Enemy ? Dark : Steel;
    const int32 Signal=Fallen ? Dark : Enemy ? Scarlet : Ice;
    const int32 Trim=Fallen ? Dark : Enemy ? Scarlet : Amber;
    const double Speed=Fallen ? 0. : FMath::Clamp(Run,0.,1.);
    const double Kick=Fallen ? 0. : FMath::Clamp(FlashTicks/6.,0.,1.);
    const double Hurt=Fallen ? 0. : FMath::Clamp(Hit/9.,0.,1.);
    constexpr double Stride=3.55,Stance=.32;
    const double Phase=FMath::Frac(Pace/Stride);
    const double Swing=FMath::Cos(2.*UE_DOUBLE_PI*(Phase-.5*Stance))*Speed;
    const double Bounce=-FMath::Cos(4.*UE_DOUBLE_PI*(Phase-.5*Stance))*Speed;
    const FVector Pelvis=Fallen ? FVector(0.,0.,.228) :
        FVector(-.11*Speed,-.044*Swing,1.265-.107*Speed+.051*Bounce-.048*Hurt);
    auto Block=[&](int32 Paint,FVector P,FVector Size,FRotator Tilt=FRotator::ZeroRotator)
    {
        Part(Paint,P,Size,Tilt.Quaternion());
    };
    auto Rod=[&](int32 Paint,FVector A,FVector B,double Width,double Depth)
    {
        Part(Paint,(A+B)*.5,FVector((B-A).Size(),Width,Depth),(B-A).ToOrientationQuat());
    };
    // Two equal links, with the hinge bending toward the projected pole.
    auto Joint=[](FVector A,FVector B,FVector Pole,double Length)
    {
        const FVector Axis=(B-A).GetSafeNormal();
        const FVector Bend=(Pole-Axis*(Axis|Pole)).GetSafeNormal();
        return (A+B)*.5+Bend*FMath::Sqrt(FMath::Max(0.,Length*Length-.25*(B-A).SizeSquared()));
    };
    Block(Slate,Pelvis,{.355,.492,.291});
    Block(Panel,Pelvis+FVector(.135,0.,.036),{.129,.386,.199},FRotator(-18.,0.,0.));
    for (double S : {-1.,1.})
    {
        // The loaded sole travels back exactly one metre per metre of
        // forward travel. Swing returns it at matching velocity at both ends.
        const double Cycle=FMath::Frac(Phase+(S>0. ? .5 : 0.));
        const double U=FMath::Clamp((Cycle-Stance)/(1.-Stance),0.,1.);
        const double Lift=FMath::Sin(UE_DOUBLE_PI*U);
        const double Sweep=Stride*(.5*Stance-Cycle+U*U*(3.-2.*U));
        const double Roll=-39.*FMath::Sin(2.*UE_DOUBLE_PI*U)*Lift*Speed;
        const FVector Hip=Pelvis+FVector(0.,S*.204,0.);
        const FVector Ankle=Fallen ? FVector(1.02+.115*S,.432*S,.224) :
            FVector(FMath::Lerp(-.158*S,Sweep-.11,Speed),S*(.289-.091*Speed),
                    .177+.457*Lift*Lift*Speed);
        const FVector Knee=Joint(Hip,Ankle,Fallen ? FVector::UpVector : FVector(1.,.119*S,0.),.616);
        const FVector Outside(0.,S,0.);
        const FVector Front=Fallen ? FVector::UpVector :
            (FVector::RightVector^(Knee-Ankle)).GetSafeNormal();
        Block(Dark,Hip,{.26,.218,.25});
        Rod(Slate,Hip,Knee,.208,.212);
        Rod(Armor,FMath::Lerp(Hip,Knee,.107),FMath::Lerp(Hip,Knee,.716),.259,.275);
        Rod(Panel,Hip+Outside*.126,FMath::Lerp(Hip,Knee,.464)+Outside*.126,.073,.206);
        Block(Steel,Knee,{.221,.282,.229},FRotator(45.,0.,0.));
        Block(Dark,Knee+Outside*.15,{.15,.038,.15},FRotator(45.,0.,0.));
        Block(Trim,Knee+Outside*.173,{.097,.017,.042});
        Rod(Slate,Knee,Ankle,.161,.176);
        Rod(Steel,Knee+Outside*.091,Ankle+Outside*.091,.048,.062);
        Rod(Armor,Knee+Front*.105,FMath::Lerp(Knee,Ankle,.713)+Front*.068,.213,.149);
        Rod(Panel,Knee+Front*.163,FMath::Lerp(Knee,Ankle,.234)+Front*.148,.227,.093);
        const FQuat Boot=FRotator(Fallen ? 56. : Roll,Fallen ? S*26. : S*4.,0.).Quaternion();
        auto Foot=[&](int32 Paint,FVector Offset,FVector Size)
        {
            Part(Paint,Ankle+Boot.RotateVector(Offset),Size,Boot);
        };
        Foot(Steel,{0.,0.,-.021},{.224,.227,.171});
        Foot(Dark,{.072,0.,-.139},{.442,.255,.076});
        Foot(Panel,{.174,0.,-.065},{.229,.247,.116});
        Foot(Armor,{.219,0.,-.025},{.116,.235,.083});
    }

    // The torso turns the support shoulder into the shot. Back heat sinks
    // and the two signal bars are visible from the squad follow camera.
    const FVector Chest=Fallen ? FVector(-.614,0.,.445) :
        FVector(-.015-.043*Kick-.083*Hurt,-.019*Swing,1.903+.023*Bounce-.038*Hurt+.009*FMath::Sin(Time*2.));
    const FQuat Spine=Fallen ? FRotator(90.,0.,0.).Quaternion() :
        FRotator(-4.-7.*Speed+5.*Kick+12.*Hurt,15.+Swing*5.,3.*Swing-10.*Hurt).Quaternion();
    auto Point=[&](FVector Offset){return Chest+Spine.RotateVector(Offset);};
    auto Suit=[&](int32 Paint,FVector Offset,FVector Size,FRotator Tilt=FRotator::ZeroRotator)
    {
        Part(Paint,Point(Offset),Size,Spine*Tilt.Quaternion());
    };
    Rod(Dark,Pelvis,Point({0.,0.,-.146}),.313,.248);
    Rod(Steel,FMath::Lerp(Pelvis,Chest,.225),Point({0.,0.,-.246}),.382,.295);
    Suit(Slate,{0.,0.,-.057},{.381,.615,.463});
    Suit(Armor,{.148,0.,.034},{.181,.697,.269},FRotator(13.,0.,0.));
    Suit(Panel,{.167,0.,-.146},{.133,.517,.175},FRotator(-19.,0.,0.));
    Suit(Dark,{.243,0.,.043},{.057,.142,.142},FRotator(0.,0.,45.));
    Suit(Signal,{.277,0.,.043},{.019,.089,.089},FRotator(0.,0.,45.));
    Suit(Dark,{-.266,0.,-.027},{.22,.481,.495});
    for (int32 I=-1;I<=1;++I)
        Suit(Steel,{-.375,0.,-.043+I*.09},{.072,.267,.044},FRotator(-21.,0.,0.));
    for (double S : {-1.,1.})
    {
        Suit(Panel,{-.301,.227*S,.014},{.231,.136,.492});
        Suit(Signal,{-.422,.227*S,.073},{.022,.063,.243});
        Suit(Trim,{-.424,.227*S,-.104},{.02,.078,.052});
        Suit(Armor,{-.281,.227*S,.217},{.246,.148,.116});
        Suit(Panel,{.239,.172*S,.056},{.035,.204,.077},FRotator(0.,0.,-21.*S));
        Suit(Signal,{.259,.172*S,.057},{.019,.171,.023},FRotator(0.,0.,-21.*S));
    }

    // A recessed full-width visor for the guards, a split V and swept
    // cheek fins for raiders. The eye sits outside the brow at x=.38.
    const FVector Head=Fallen ? FVector(-1.096,.058,.273) : FVector(.095,0.,2.39);
    const FQuat Look=Fallen ? FRotator(64.,33.,-25.).Quaternion() :
        FRotator(AimPitch*.48,0.,-7.*Hurt).Quaternion();
    auto Mask=[&](int32 Paint,FVector Offset,FVector Size,FRotator Tilt=FRotator::ZeroRotator)
    {
        Part(Paint,Head+Look.RotateVector(Offset),Size,Look*Tilt.Quaternion());
    };
    Rod(Steel,Point({0.,0.,.158}),Head,.184,.176);
    Mask(Dark,{0.,0.,0.},{.347,.336,.343});
    Mask(Armor,{-.014,0.,.164},{.402,.383,.107});
    Mask(Panel,{.161,0.,.115},{.136,.423,.088},FRotator(-17.,0.,0.));
    Mask(Panel,{.091,0.,-.13},{.203,.221,.123},FRotator(21.,0.,0.));
    Mask(Slate,{-.176,0.,.002},{.07,.291,.246});
    Mask(Signal,{-.214,0.,.027},{.016,.168,.03});
    for (double S : {-1.,1.})
    {
        Mask(Steel,{-.047,.175*S,0.},{.196,.08,.196},FRotator(45.,0.,0.));
        Mask(Trim,{-.044,.222*S,0.},{.096,.019,.096},FRotator(45.,0.,0.));
        Mask(Armor,{.103,.142*S,-.098},{.19,.084,.165},FRotator(0.,0.,-21.*S));
        if (Enemy)
        {
            Mask(Panel,{-.115,.204*S,.147},{.116,.06,.347},FRotator(33.,0.,0.));
            Mask(Signal,{.189,.085*S,.003},{.041,.181,.042},FRotator(0.,0.,-19.*S));
        }
    }
    if (!Enemy)
    {
        Mask(Signal,{.18,0.,.009},{.037,.36,.064});
        Mask(Fallen ? Dark : White,{.201,0.,.009},{.016,.092,.039});
        Mask(Trim,{-.016,0.,.221},{.304,.072,.017});
    }

    // Keep the muzzle fixed for tracer alignment. The bolt recoils inside
    // the barrel jacket, and both grips follow the sliding receiver.
    const FVector Origin=Fallen ? FVector(-.572,1.16,.145) : FVector(0.,.32,1.9);
    const FQuat Aim=Fallen ? FRotator(0.,22.,90.).Quaternion() :
        FRotator(AimPitch,0.,0.).Quaternion();
    auto RiflePoint=[&](FVector P){return Origin+Aim.RotateVector(P);};
    auto Gun=[&](int32 Paint,FVector P,FVector Size,double Roll=0.)
    {
        Part(Paint,RiflePoint(P),Size,Aim*FQuat(FVector::ForwardVector,Roll));
    };
    const double Slide=.078*Kick*Kick;
    Gun(Slate,{.265-Slide,0.,-.017},{.639,.149,.167});
    Gun(Dark,{.76,0.,0.},{1.473,.117,.117});
    Gun(Panel,{.735-Slide,0.,0.},{.617,.193,.194});
    Gun(Armor,{.61-Slide,0.,.078},{.811,.173,.081});
    Gun(Slate,{.566-Slide,0.,-.195},{.146,.109,.297});
    Gun(Trim,{.566-Slide,0.,-.316},{.148,.114,.046});
    Gun(Dark,{.443-Slide,0.,.141},{.274,.107,.107});
    Gun(Signal,{.585-Slide,0.,.141},{.021,.074,.069});
    Gun(Steel,{1.353,0.,0.},{.344,.136,.136},UE_DOUBLE_PI*.25);
    Gun(Dark,{1.478,0.,0.},{.104,.133,.133});
    Gun(Trim,{1.421,0.,0.},{.037,.143,.143},UE_DOUBLE_PI*.25);
    for (double S : {-1.,1.})
    {
        Gun(Signal,{.79-Slide,.101*S,.013},{.434,.018,.033});
        const FVector Shoulder=Point({0.,.444*S,.075});
        const double Grip=(S>0. ? .361 : .785)-Slide;
        Gun(Dark,{Grip,0.,-.178},{.085,.083,.227});
        const FVector Palm=Fallen ? FVector(-.092+.22*S,.943*S,.133) :
            RiflePoint({Grip,.093*S,-.195});
        const FVector Elbow=Fallen ? FVector(-.562,.825*S,.138) :
            Joint(Shoulder,Palm,FVector(-.31,.88*S,-1.),S>0. ? .516 : .564);
        Rod(Slate,Shoulder,Elbow,.171,.177);
        Rod(Panel,FMath::Lerp(Shoulder,Elbow,.31),FMath::Lerp(Shoulder,Elbow,.736),.202,.195);
        Block(Steel,Elbow,{.207,.212,.217});
        Rod(Dark,Elbow,Palm,.127,.133);
        Rod(Armor,FMath::Lerp(Elbow,Palm,.147),FMath::Lerp(Elbow,Palm,.737),.192,.195);
        Rod(Panel,FMath::Lerp(Elbow,Palm,.649),FMath::Lerp(Elbow,Palm,.791),.203,.204);
        Suit(Slate,{0.,.444*S,.075},{.341,.329,.307});
        Suit(Armor,{.014,.462*S,.197},{.425,.346,.174},FRotator(0.,0.,15.*S));
        Suit(Panel,{.011,.606*S,.096},{.372,.114,.283},FRotator(0.,0.,15.*S));
        Suit(Trim,{.034,.662*S,.094},{.209,.032,.074},FRotator(0.,0.,15.*S));
        if (Enemy)
            Suit(Steel,{-.11,.571*S,.276},{.518,.142,.106},FRotator(-32.,0.,0.));
        if (Fallen)
        {
            Block(Slate,Palm,{.187,.151,.143});
            Block(Steel,Palm+FVector(.118,0.,-.039),{.113,.157,.083});
            continue;
        }
        Gun(Slate,{Grip,.093*S,-.195},{.155,.098,.168});
        Gun(Steel,{Grip-.06,.038*S,-.155},{.063,.18,.047});
        for (int32 Finger=0;Finger<3;++Finger)
        {
            const double Z=-.138-.057*Finger;
            const double Pull=Finger==0 && S>0. ? .035*Kick : 0.;
            Gun(Steel,{Grip+.069-Pull,.028*S,Z},{.061,.142,.044});
            Gun(Panel,{Grip+.04-Pull,-.047*S,Z},{.092,.046,.043});
        }
    }
    if (Kick>0.)
    {
        const double Reach=Kick*(.627+.094*FMath::Sin(91.*Time));
        Gun(White,{1.53+.5*Reach,0.,0.},{Reach,.114*Kick,.114*Kick});
        for (int32 I=0;I<6;++I)
        {
            const double Angle=I*UE_DOUBLE_PI/3.+Time*1.5;
            const FQuat Cone=Aim*FQuat(FVector::ForwardVector,Angle)*FRotator(19.+6.*(I%3),0.,0.).Quaternion();
            const double Range=(.211+.483*(1.-Kick))*(I%2 ? 1. : .76);
            Part(I%2 ? Trim : Amber,RiflePoint({1.53,0.,0.})+Cone.RotateVector({Range,0.,0.}),
                 {.326*Kick,.034*Kick,.034*Kick},Cone);
        }
    }
}
}
