#pragma once

#include "AquilaDeckRobot.h"

// A single build station in deck metres. +X points out of the machine.
// The caller owns the job. Only the finished robot's gaze uses ambient time.
namespace AquilaRobotPress
{
template<typename T>
void Draw(T&& Part,double Progress,double Time,bool Freight,bool Steady)
{
    using namespace AquilaOrbitArt;
    const double P=FMath::Clamp(Progress,0.,1.);
    const int32 Hue=Freight ? Amber : Ice;
    const int32 Finish=P>=1. ? Mint : Hue;
    auto Phase=[P](double A,double B) { return FMath::SmoothStep(A,B,P); };
    auto Box=[&](int32 Kind,FVector At,FVector Size)
    {
        Part(Kind,At,Size,FQuat::Identity);
    };
    auto Bar=[&](int32 Kind,FVector A,FVector B,double Width)
    {
        const FVector Span=B-A;
        Part(Kind,(A+B)*.5,FVector(Span.Size(),Width,Width),Span.ToOrientationQuat());
    };

    // Two roller beds, an inset keel cradle and a luminous edge on the apron.
    Box(Dark,{0.,0.,-.157},{1.15,1.82,.18});
    Box(Steel,{0.,0.,-.077},{1.24,1.96,.092});
    Box(Slate,{0.,0.,-.033},{1.11,1.31,.066});
    Box(Slate,{.582,0.,-.149},{.045,1.43,.118});
    Box(Finish,{.607,0.,-.136},{.011,.51,.019});
    const double Dock=Phase(.025,.19);
    const double Head=Phase(.72,.88);
    const double Lift=Phase(.89,.995);
    const double HeadRise=.215*(1.-Head);
    const double Slide=Phase(.045,.84)-Lift;
    const double Reach=Phase(.01,.105)-Phase(.845,.98);
    const double Clamp=Phase(.45,.665);
    for (double S : {-1.,1.})
    {
        Box(Steel,{0.,.317*S,-.009},{1.1,.174,.017});
        Box(Hue,{0.,.461*S,-.005},{1.05,.018,.014});
        for (int32 I=0;I<3;++I)
            Box(I==0 ? Finish : Dark,{.608,S*(.36+.108*I),-.151},{.016,.072,.044});

        // The rear brace stays clear of the moving carriage on the front face.
        Box(Slate,{-.393,.819*S,.891},{.23,.239,1.87});
        Box(Alloy,{-.312,.819*S,1.771},{.249,.263,.147});
        Box(Hue,{-.184,.819*S,1.772},{.014,.159,.024});
        Box(Steel,{-.262,.819*S,.86},{.069,.15,1.662});
        Box(Dark,{-.22,.819*S,.86},{.035,.068,1.662});
        Bar(Alloy,{-.435,.819*S,.62},{-.578,.819*S,.012},.095);
        Box(Slate,{.1,.819*S,.041},{.747,.27,.154});
        const double Z=.175+1.20*Slide;
        const FVector Root(-.135,.819*S,Z);
        Box(Steel,Root,{.218,.283,.212});
        Box(Alloy,Root+FVector(.11,0.,0.),{.032,.22,.151});
        Box(Hue,Root+FVector(.129,0.,0.),{.012,.113,.025});

        // A hinged upper arm and telescoping ram follow the joint being fitted.
        const double Swing=Reach*(.73+.22*FMath::Sin(P*UE_DOUBLE_PI*10.));
        const FVector Elbow=Root+FVector(.32,.004*S,.217-.13*Swing);
        const double Width=.70-Reach*(.34-.25*(1.-Dock)-.227*(1.-Clamp)*Phase(.34,.465));
        const FVector Tip(.054+.093*Swing,Width*S,Z);
        const FVector Wrist=Tip+FVector(.035,.074*S,.014);
        Bar(Steel,Root,Elbow,.11);
        Bar(Alloy,Elbow,Wrist,.048);
        Bar(Steel,Elbow,FMath::Lerp(Elbow,Wrist,.57),.087);
        for (const FVector& Joint : {Elbow,Wrist})
        {
            Box(Slate,Joint,{.106,.123,.124});
            Part(Alloy,Joint+FVector(.055,0.,0.),{.024,.084,.084},FQuat(FVector::ForwardVector,UE_DOUBLE_PI*.25));
            Box(Hue,Joint+FVector(.071,0.,0.),{.014,.04,.025});
        }
        Bar(Steel,Wrist,Tip,.043);
        if (P>.07 && P<.865)
        {
            Box(White,Tip,{.031,.033,.029});
            if (!Steady)
            {
                for (int32 I=0;I<4;++I)
                {
                    const double Age=FMath::Frac(P*29.+.25*I+(S+1.)*.095)*FMath::Min(1.,.41+Z);
                    const FVector V(.18+.035*I,S*(.155-.056*I),.08+.065*I);
                    const FVector A=Tip+V*Age-FVector(0.,0.,.29*Age*Age);
                    Bar(I%2 ? White : Amber,A,A+(V-FVector(0.,0.,.58*Age))*.115,.009*(1.-Age*.76));
                }
            }
        }
    }

    // Suspended sensor head. Lift its yoke free after the spindle engages.
    Box(Steel,{-.428,0.,1.799},{.16,1.638,.101});
    Box(Slate,{-.30,0.,1.908},{.254,.226,.298});
    const double Hoist=1.648+HeadRise+Lift*.32;
    Bar(Alloy,{-.291,0.,2.},{-.291,0.,Hoist},.088);
    Box(Steel,{-.149,0.,Hoist},{.443,.116,.062});
    Box(Hue,{.075,0.,Hoist},{.009,.074,.017});

    // Group the actual deck model by its joints. Wheels dock from the sides,
    // the lift lowers the trunk, then the manipulators lock onto the shoulders.
    const double Gaze=Steady ? 0. : 16.*Lift*FMath::Sin(Time*1.38);
    AquilaDeckRobot::Draw([&](int32 Kind,FVector At,FVector Size,FQuat Turn)
    {
        const double Y=FMath::Abs(At.Y);
        if (At.Z>1.25)
            At.Z+=HeadRise;
        else if (At.Z>1.18)
        {
            if (P<.63) return;
            At.Z+=.121*(1.-Phase(.63,.72));
        }
        else if (At.Z<.43)
        {
            if (At.Z<.17) At.Y+=FMath::Sign(At.Y)*.214*(1.-Dock);
        }
        else if (Y>.25)
        {
            if (P<.45) return;
            At.Y+=FMath::Sign(At.Y)*.214*(1.-Clamp);
        }
        else if (At.X>.22)
        {
            if (P<.48) return;
            At.Z+=.331*(1.-Phase(.48,.63));
            At.X=FMath::Min(At.X,.65-Size.X*.5);
        }
        else if (At.Z<.74)
        {
            if (P<.16) return;
            At.Z+=.43*(1.-Phase(.16,.30));
        }
        else
        {
            if (P<.30) return;
            At.Z+=.266*(1.-Phase(.30,.455));
        }
        if (Kind==Ice || Kind==Amber || Kind==Mint || Kind==White)
        {
            if (P<.875) Kind=Steel;
            else if (Kind!=White) Kind=Hue;
        }
        Part(Kind,At,Size,Turn);
    },Gaze,0.,Freight);
}
}
