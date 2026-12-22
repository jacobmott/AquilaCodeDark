#pragma once

#include "AquilaOrbitStage.h"

// One tool body for a ship's remote eyes and the port's freight units.
// Metres above the deck, +X forward. Keep part order stable for the mobile rig.
namespace AquilaDeckRobot
{
template<typename T>
void Draw(T&& Part,double GazeDegrees,double DrivePhase,bool Freight,bool CarryCase=true)
{
    using namespace AquilaOrbitArt;
    auto Box=[&](int32 Paint,FVector P,FVector Size)
    {
        Part(Paint,P,Size,FQuat::Identity);
    };
    auto Link=[&](FVector A,FVector B,double Gauge)
    {
        Part(Steel,(A+B)*.5,FVector((B-A).Size(),Gauge,Gauge),(B-A).ToOrientationQuat());
    };
    Box(Slate,{0.,0.,.215},{.65,.508,.29});
    const FQuat Spin(FVector::RightVector,DrivePhase);
    for (double S : {-1.,1.})
    {
        for (double X : {-.215,.215})
        {
            const FVector Axle(X,S*.317,.136);
            // Octagonal tyres with one index mark on each drive hub.
            for (int32 I=0;I<4;++I)
                Part(Slate,Axle,FVector(.26,.13,.107),Spin*FQuat(FVector::RightVector,I*UE_DOUBLE_PI/4.));
            Part(Steel,{X,S*.386,.136},{.147,.019,.147},Spin);
            Part(Amber,{X,S*.398,.136},{.105,.01,.025},Spin);
        }
        Box(Alloy,{0.,S*.313,.319},{.70,.16,.072});
        Box(Ice,{.337,S*.19,.26},{.029,.095,.053});
        Box(Amber,{-.332,S*.19,.26},{.027,.094,.044});
    }
    Box(Steel,{0.,0.,.386},{.54,.54,.085});
    Box(Slate,{-.06,0.,.59},{.216,.31,.39});
    Box(Alloy,{-.174,0.,.626},{.092,.245,.306});
    for (double S : {-1.,1.})
    {
        Box(Steel,{-.072,S*.19,.578},{.105,.073,.385});
        Box(Ice,{-.015,S*.19,.578},{.019,.04,.305});
    }
    // Open waist, two torque arms and fork grips. The pack sits between the jaws.
    Box(Slate,{-.04,0.,.942},{.365,.437,.388});
    Box(Alloy,{-.11,0.,.972},{.351,.465,.248});
    Box(Steel,{-.293,0.,.969},{.067,.381,.289});
    for (int32 I=-1;I<=1;++I)
        Box(I==1 ? Ice : Slate,{-.33,0.,.964+I*.069},{.017,.295,.037});
    Box(Slate,{.086,0.,1.063},{.184,.387,.115});
    Box(Mint,{.184,0.,1.069},{.014,.214,.035});
    const double Reach=Freight ? .428 : .257;
    const double Height=Freight ? .832 : .681;
    for (double S : {-1.,1.})
    {
        const FVector Shoulder(-.079,.283*S,1.039),Elbow(.052,.318*S,.808),Wrist(Reach,.298*S,Height);
        Link(Shoulder,Elbow,.104);
        Link(Elbow,Wrist,.099);
        Box(Slate,Shoulder,{.21,.153,.21});
        Box(Alloy,Shoulder+FVector(0.,0.,.081),{.241,.183,.108});
        Box(Amber,Shoulder+FVector(0.,S*.083,0.),{.124,.032,.05});
        Box(Slate,Elbow,{.148,.139,.148});
        Box(Steel,Elbow+FVector(0.,S*.073,0.),{.075,.022,.075});
        Box(Slate,Wrist,{.151,.085,.186});
        for (double V : {-1.,1.})
            Box(Alloy,Wrist+FVector(.042,-.037*S,V*.086),{.136,.082,.047});
    }
    if (Freight && CarryCase)
    {
        Box(Steel,{Reach,0.,Height},{.372,.45,.411});
        for (double S : {-1.,1.})
            Box(Alloy,{Reach,S*.171,Height},{.405,.049,.435});
        Box(Slate,{Reach+.184,0.,Height},{.045,.28,.304});
        for (int32 I=-1;I<=1;++I)
            Box(Amber,{Reach+.215,0.,Height+.078*I},{.02,.18,.048});
    }
    // Exposed gimbal and a single large machine eye. The rear repeats the
    // signal stripe so a following camera can still read the unit's heading.
    Box(Steel,{-.055,0.,1.194},{.127,.127,.184});
    Box(Ice,{-.055,0.,1.213},{.148,.148,.037});
    const FQuat Pan=FRotator(0.,GazeDegrees,0.).Quaternion();
    auto Head=[&](int32 Paint,FVector P,FVector Size,double Roll=0.)
    {
        Part(Paint,FVector(0.,0.,1.427)+Pan.RotateVector(P),Size,Pan*FRotator(0.,0.,Roll).Quaternion());
    };
    Head(Alloy,{-.057,0.,0.},{.356,.562,.322});
    Head(Slate,{.121,0.,0.},{.182,.588,.298});
    Head(Alloy,{0.,0.,.163},{.523,.616,.055});
    Head(Slate,{-.239,0.,0.},{.028,.46,.194});
    Head(Ice,{-.26,0.,.024},{.024,.33,.046});
    for (double S : {-1.,1.})
    {
        Head(Steel,{-.029,.295*S,-.02},{.221,.073,.211});
        Head(Amber,{-.018,.336*S,.016},{.112,.02,.038});
        Head(Ice,{.215,.211*S,.035},{.024,.066,.019});
    }
    for (double Roll : {0.,45.})
    {
        Head(Steel,{.222,0.,0.},{.061,.208,.208},Roll);
        Head(Slate,{.261,0.,0.},{.028,.165,.165},Roll);
        Head(Ice,{.279,0.,0.},{.014,.116,.116},Roll);
    }
    Head(White,{.29,0.,0.},{.013,.061,.061});
    Head(Steel,{-.165,.206,.239},{.032,.032,.144});
    Head(Freight ? Amber : Mint,{-.165,.206,.32},{.044,.044,.058});
}
}
