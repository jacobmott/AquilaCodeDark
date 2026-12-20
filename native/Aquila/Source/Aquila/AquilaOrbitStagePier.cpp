#include "AquilaDeckRobot.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"

// The arrival pier uses metres, including its pressure doors, handrails and robot chassis.
void AAquilaOrbitStage::DrawPier(float Seconds,bool Freight)
{
    using namespace AquilaOrbitArt;
    const FVector Centre(-828.,-106.,12.);
    const double Range=(YardEye-FVector(-866.,-109.,13.)).Size();
    const bool Close=Range<230.;
    auto PartAt=[&](int32 Kind,FVector Offset,FVector Size)
    {
        Shape(Kind,Centre+Offset,Size);
    };
    // Slung service spine below the receiving ramp. Leave the approach to the tank clear.
    for (double S : {-1.,1.})
    {
        const FVector Root(-589.,-106.+S*36.,-86.);
        Segment(Dark,Root,Centre+FVector(35.,S*49.,-32.),16.);
        Segment(Steel,Root+FVector(0.,0.,22.),Centre+FVector(53.,S*49.,-17.),7.);
        Segment(Slate,Root,Centre+FVector(-46.,S*49.,-23.),8.);
        PartAt(Dark,{0.,S*66.,-11.},{106.,12.,21.});
        PartAt(Alloy,{0.,S*69.,-1.},{100.,5.,2.});
        PartAt(Ice,{-53.2,S*66.,-8.},{.5,8.,1.});
        PartAt(Slate,{0.,S*48.,-3.},{107.,31.,6.});
        PartAt(Blue,{0.,S*33.,-1.},{99.,1.,2.2});
        for (int32 I=-2; I<=2; ++I)
        {
            const double X=I*21.;
            PartAt(Steel,{X,S*51.,-1.},{19.,27.,2.});
            PartAt(Dark,{X,S*44.,-11.},{13.,39.,15.});
            PartAt(Slate,{X,S*66.,-11.},{13.,17.,8.});
            PartAt(Amber,{X,S*66.,-6.8},{4.,1.,.5});
        }
    }
    PartAt(Dark,{0.,0.,-17.},{101.,93.,17.});
    PartAt(Slate,{0.,0.,-4.8},{108.,68.,8.2});
    for (int32 I=0; I<9; ++I)
    {
        const double X=-48.+I*12.;
        PartAt(Steel,{X,0.,-.5},{11.84,65.,1.});
        PartAt(Dark,{X,-3.,-.18},{11.85,5.,.39});
        for (double S : {-1.,1.})
        {
            PartAt(Slate,{X,18.*S,-.25},{10.,21.,.56});
            PartAt(Amber,{X,29.*S,.04},{7.,.38,.05});
            PartAt(Ice,{X,-3.+S*2.45,.02},{10.,.055,.018});
        }
    }
    // Two banks of pressure locks flank the central throughway.
    for (double S : {-1.,1.})
    {
        PartAt(Dark,{22.,S*28.,4.},{40.,8.,8.});
        PartAt(Slate,{22.,S*28.,8.},{39.,7.,1.});
        for (int32 I=0; I<7; ++I)
        {
            PartAt(Steel,{5.+I*5.5,S*28.,4.},{.7,9.,9.});
            PartAt(Ice,{7.+I*5.5,S*23.9,5.2},{2.,.4,.55});
        }
    }
    const FVector Lock(-859.,-116.,12.);
    Shape(Slate,Lock+FVector(4.,-4.,2.2),{8.,14.,4.4});
    Shape(Steel,Lock+FVector(4.,-4.,4.42),{8.4,14.2,.36});
    Shape(Dark,Lock+FVector(4.,-4.,.39),{8.2,14.1,.78});
    Shape(Amber,Lock+FVector(4.,-4.,3.66),{8.13,14.1,.15});
    if (!Close) return;

    // Cable trenches and painted stopping lines. Keep the centre walking strip dark.
    for (double S : {-1.,1.})
    {
        PartAt(Alloy,{-36.,-3.+S*2.3,.02},{35.,.105,.025});
        PartAt(Dark,{-36.,-3.+S*2.88,.02},{35.,.62,.035});
        for (int32 I=0; I<12; ++I)
        {
            const double X=-49.+I*2.2;
            PartAt(Steel,{X,-3.+S*2.88,.05},{1.97,.58,.05});
            PartAt(Alloy,{X,-3.+S*2.17,.03},{.65,.07,.023});
        }
        for (int32 I=0; I<5; ++I)
            Segment(Amber,Centre+FVector(-43.+I*.48,-3.+S*2.24,.046),
                    Centre+FVector(-42.73+I*.48,-3.+S*1.81,.046),.095);
    }
    for (int32 I=0; I<4; ++I)
    {
        const double X=-31.+I*5.;
        for (double S : {-1.,1.})
            Segment(Alloy,Centre+FVector(X,-3.+S*.54,.03),Centre+FVector(X+.35,-3.,.03),.085);
    }
    // Rail between the service lane and the vehicle lane.
    auto Rail=[&](double X,double Y,int32 Count)
    {
        for (double H : {.58,1.08})
            Segment(H>1. ? Amber : Steel,{X,Y,12.+H},{X+2.*Count,Y,12.+H},.052);
        for (int32 I=0; I<=Count; ++I)
        {
            Shape(Slate,{X+2.*I,Y,12.54},{.079,.079,1.08});
            Shape(Alloy,{X+2.*I,Y,12.11},{.21,.15,.21});
        }
    };
    Rail(-871.,-106.12,6);
    Rail(-870.,-112.14,3);
    Rail(-854.,-112.14,6);
    Shape(Dark,Lock+FVector(-.14,0.,1.66),{.32,2.56,3.32});
    for (double S : {-1.,1.})
    {
        Shape(Steel,Lock+FVector(-.31,.46*S,1.56),{.12,.89,2.38});
        Shape(Canopy,Lock+FVector(-.39,.44*S,1.99),{.13,.53,.39});
        Shape(Alloy,Lock+FVector(-.45,1.04*S,1.46),{.3,.2,2.18});
        Shape(Amber,Lock+FVector(-.62,1.04*S,1.46),{.055,.15,.48});
        Segment(Alloy,Lock+FVector(-.45,1.04*S,2.53),Lock+FVector(-.45,.64*S,2.96),.21);
        Shape(Mint,Lock+FVector(-.47,.39*S,1.36),{.07,.21,.048});
    }
    Shape(Pearl,Lock+FVector(-.41,0.,3.08),{.16,1.42,.09});
    for (int32 I=0; I<3; ++I)
    {
        Shape(Dark,Lock+FVector(-.63-.33*I,0.,.07*(3-I)),{.37,2.3,.14*(3-I)});
        Shape(Amber,Lock+FVector(-.8-.33*I,0.,.14*(3-I)),{.052,2.31,.035});
    }

    // Four-wheeled service tender with a glass cabin and an articulated floodlight mast.
    const FVector Buggy(-862.,-103.32,12.);
    const FQuat Heading=FRotator(0.,-32.,0.).Quaternion();
    auto Van=[&](int32 Kind,FVector P,FVector D,double Tilt=0.)
    {
        Shape(Kind,Buggy+Heading.RotateVector(P),D,Heading*FRotator(Tilt,0.,0.).Quaternion());
    };
    Van(Slate,{0.,0.,.044},{4.12,2.12,.019});
    Van(Dark,{0.,0.,.59},{4.21,1.74,.5});
    Van(Alloy,{0.,0.,.97},{4.08,1.82,.46});
    Van(Slate,{-.86,0.,1.56},{2.22,1.72,.94});
    Van(Canopy,{-1.61,0.,1.63},{1.77,1.9,.85});
    Van(Steel,{-1.,0.,2.04},{2.15,1.91,.17});
    Van(Amber,{-.96,0.,2.2},{.24,1.56,.11});
    Van(Slate,{1.09,0.,1.33},{1.69,1.58,.24});
    Van(Amber,{1.25,0.,1.55},{1.1,1.12,.38});
    Van(Steel,{.32,0.,2.12},{.15,.15,1.88});
    Van(Dark,{.32,0.,3.08},{.4,1.41,.38});
    for (double S : {-1.,1.})
    {
        Van(White,{.1,S*.32,3.08},{.06,.53,.21});
        Van(White,{-2.09,S*.68,1.05},{.07,.22,.12});
        Van(Dark,{-1.15,S*.94,1.45},{.16,.08,.92});
        Van(Slate,{.71,S*.93,.98},{2.1,.05,.12});
        for (double X : {-1.33,1.33})
        {
            for (double Angle : {0.,45.,90.,135.})
                Van(Dark,{X,.92*S,.46},{.9,.43,.37},Angle);
            Van(Steel,{X,1.14*S,.46},{.45,.04,.45},45.);
            Van(Alloy,{X,1.17*S,.46},{.24,.04,.24});
        }
    }

    // The robot by the rack holds a sealed module only while uninstalled
    // equipment exists here. No work is awarded by watching a shuttle pass.
    if (Range>70.) return;
    auto Robot=[&](FVector Foot,double Heading,double Gaze,double Travel,bool Loaded)
    {
        const FQuat Yaw=FRotator(0.,Heading,0.).Quaternion();
        AquilaDeckRobot::Draw([&](int32 Kind,FVector P,FVector Size,FQuat Rotation)
        {
            Shape(Kind,Foot+Yaw.RotateVector(P),Size,Yaw*Rotation);
        },Gaze,Travel/.13,Loaded);
    };
    const double T=AquilaInspection::ReducedMotion() ? 0. : Seconds;
    const double Travel=3.6*FMath::Sin(.53*T);
    Robot({-868.35,-110.54,12.025},152.,13.*FMath::Sin(1.35*T),0.,Freight);
    // Bidirectional inspection carriage. The wheels track signed distance.
    Robot({-865.45-Travel,-108.08,12.025},180.,22.*FMath::Sin(.91*T),Travel,false);
}
