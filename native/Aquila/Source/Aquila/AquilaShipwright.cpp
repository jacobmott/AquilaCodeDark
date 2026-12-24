#include "AquilaShipwright.h"
#include "AquilaShipyard.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"
#include "AquilaTune.h"

// Same pooled parts as the rest of the station. Use one local unit per
// hundredth of the display dimension, including for the moving joints.
struct FAquilaShipwrightArt
{
    AAquilaOrbitStage& Stage;
    FVector Origin;
    FQuat Basis;
    double Unit;

    FVector ToWorld(FVector P) const { return Origin+Basis.RotateVector(P*Unit); }

    FAquilaShipwrightArt Joint(FVector P,FQuat Turn) const
    {
        return {Stage,ToWorld(P),Basis*Turn,Unit};
    }

    void Box(int32 Paint,FVector P,FVector Size,FQuat Turn=FQuat::Identity) const
    {
        Stage.Shape(Paint,ToWorld(P),Size*Unit,Basis*Turn);
    }

    void Beam(int32 Paint,FVector A,FVector B,double Gauge) const
    {
        Stage.Segment(Paint,ToWorld(A),ToWorld(B),Gauge*Unit);
    }

    void Miniature(int32 Tier,double Length) const { Stage.DrawHull(Tier,Origin,Basis,Length,true); }
    void Hull(int32 Tier,double Completion,double Length,double Time) const;
    void Tender(double Time,double Power) const;
    void Torch(double Side,double Travel,double Time,double Intensity) const;
};

namespace AquilaShipwright
{
    using namespace AquilaOrbitArt;

    static void Helmet(const FAquilaShipwrightArt& Head,double Blink,double Gaze,double Speech)
    {
        // Wide dark faceplate, squared ear defenders and a projecting hardhat brim.
        Head.Box(Alloy,{1.,0.,-.6},{20.,31.,19.});
        Head.Box(Steel,{.4,0.,-9.2},{17.,24.,5.});
        Head.Box(Slate,{-8.,0.,0.},{9.,31.8,16.4});
        Head.Box(Slate,{-10.,0.,0.},{6.,28.,18.3});
        for (double S : {-1.,1.})
        {
            Head.Box(Dark,{1.,16.*S,-.7},{14.,4.2,14.});
            Head.Box(Steel,{1.,18.*S,-.7},{11.,3.,11.});
            Head.Box(Amber,{-5.8,17.*S,-.2},{.9,2.7,6.8});
            const double Y=6.3*S+Gaze;
            Head.Box(Blue,{-13.25,Y,.8},{.9,4.7,1.+5.4*Blink});
            Head.Box(Pearl,{-13.8,Y,.8},{.5,2.8,1.+6.5*Blink});
            Head.Box(Ice,{-13.2,S*11.4,-4.1},{.6,2.1,.76});
        }
        for (int32 I=-2;I<=2;++I)
        {
            const double Span=FMath::Abs(double(I));
            Head.Box(Mint,{-13.4,I*1.65,-5.56+.21*Span*Span},{.72,1.17,.86+(3.-Span)*Speech});
        }
        Head.Box(Steel,{-.9,0.,8.},{26.,35.,3.});
        Head.Box(Amber,{-1.8,0.,9.65},{30.,38.,2.1});
        Head.Box(Amber,{.3,0.,12.3},{22.,33.,4.});
        Head.Box(Amber,{.3,0.,14.5},{19.,26.,3.1});
        Head.Box(Steel,{-.4,0.,15.8},{19.,6.,1.5});
        for (double S : {-1.,1.})
            Head.Box(Slate,{-11.,11.*S,12.45},{1.,2.,3.8});
        Head.Box(Slate,{-11.7,0.,12.8},{4.6,8.2,5.6});
        Head.Box(Pearl,{-14.2,0.,12.8},{.65,5.7,2.5});
    }

    static void Glove(const FAquilaShipwrightArt& Hand,bool Open)
    {
        Hand.Box(Slate,{0.,0.,0.},{7.5,8.,6.2});
        Hand.Box(Steel,{-3.7,0.,.7},{1.3,7.5,5.});
        for (int32 I=-1;I<=1;++I)
        {
            const double Y=I*2.65;
            Hand.Box(Alloy,{0.,Y,4.5},{3.5,2.29,4.3});
            Hand.Box(Dark,{Open ? -.35 : -2.,Y,6.61},
                Open ? FVector(3.6,2.25,2.4) : FVector(6.7,2.25,2.2));
        }
        Hand.Beam(Alloy,{-1.1,-2.,-.2},{-4.,-5.3,2.4},2.7);
    }
}

void AquilaShipwright::Builder(AAquilaOrbitStage& Stage,FVector At,FQuat View,double Height,double Time,bool Speaking)
{
    const bool Still=AquilaInspection::ReducedMotion();
    const double T=Still ? 0. : Time;
    const double Beat=Speaking && !Still ? .5+.32*FMath::Sin(12.*T)+.18*FMath::Sin(17.*T) : 0.;
    const double Greeting=Speaking ? 1. : 0.;
    const double Breath=.37*FMath::Sin(T*2.6);
    const double Glance=FMath::SmoothStep(.55,.93,FMath::Sin(T*1.37));
    const double Blink=FMath::SmoothStep(.012,.093,FMath::Abs(FMath::Fmod(T+1.27,4.6)-2.3));
    const FAquilaShipwrightArt Body{Stage,At,View*FRotator(0.,-16.,0.).Quaternion(),Height*.01};

    // Wide work boots, exposed knee joints, tool belt and reinforced apron.
    Body.Box(Slate,{0.,0.,-12.7},{15.,26.,10.});
    Body.Box(Steel,{0.,0.,-10.2},{20.,30.,5.5});
    Body.Box(Dark,{-10.2,0.,-10.2},{1.7,9.,6.});
    Body.Box(Amber,{-11.2,0.,-10.2},{.7,5.,2.});
    for (double S : {-1.,1.})
    {
        const double Y=9.4*S;
        Body.Box(Dark,{0.,Y,-22.},{9.,9.5,14.});
        Body.Box(Alloy,{-2.2,Y,-21.4},{7.,10.6,9.});
        Body.Box(Slate,{-1.7,Y,-29.},{13.,12.,7.8});
        Body.Box(Steel,{-7.6,Y,-29.},{4.,9.4,5.3});
        Body.Box(Alloy,{.3,Y,-37.6},{12.,11.5,12.2});
        Body.Box(Slate,{-5.,Y,-38.},{3.9,7.7,8.6});
        Body.Box(Ice,{-7.2,Y,-38.},{.8,2.3,6.4});
        Body.Box(Dark,{-2.,Y,-45.8},{20.,14.,7.});
        Body.Box(Steel,{-8.9,Y,-45.6},{8.,13.6,5.1});
        Body.Box(Slate,{-2.9,Y,-49.},{21.,15.,2.});
        Body.Box(Slate,{-7.,12.*S,-13.},{9.,6.4,7.9});
        Body.Box(Alloy,{-11.6,12.*S,-12.1},{1.,6.,2.});
    }
    const auto Chest=Body.Joint({0.,0.,4.+Breath},FQuat::Identity);
    Chest.Box(Slate,{0.,0.,.5},{18.,25.,24.});
    Chest.Box(Alloy,{-1.,0.,3.},{20.,31.,16.});
    Chest.Box(Steel,{-1.,0.,9.},{21.,27.,7.});
    Chest.Box(Dark,{-10.5,0.,.2},{5.,21.,18.});
    Chest.Box(Steel,{-13.,0.,1.},{1.2,15.,10.});
    Chest.Box(Slate,{-13.7,0.,1.},{.8,12.,7.});
    for (int32 I=-1;I<=1;++I)
        Chest.Box(I==1 ? Mint : Ice,{-14.2,3.4*I,1.},{.7,2.1,4.});
    Chest.Box(Dark,{0.,0.,15.},{12.,14.,7.5});
    Chest.Box(Ice,{0.,0.,15.3},{13.,15.,1.1});
    const auto Head=Chest.Joint({-.4,0.,27.1},
        FRotator(6.+3.7*Beat,-5.-7.*Glance,2.2*FMath::Sin(T*2.)).Quaternion());
    Helmet(Head,Blink,1.2*Glance,Beat);

    for (double S : {-1.,1.})
    {
        Chest.Beam(Amber,{-11.7,S*12.7,11.},{-11.7,S*10.6,-5.},2.);
        const bool Offer=S>0.;
        const FVector Shoulder(0.,19.4*S,6.6);
        const FVector Elbow=Offer ? FVector(-2.,26.,-7.1+1.8*Beat) : FVector(.3,-22.,-8.);
        const FVector Wrist=Offer ? FVector(-9.,27.4,-1.3+6.*Greeting+2.*Beat) : FVector(-8.,-23.,-18.);
        Chest.Beam(Slate,Shoulder,Elbow,7.);
        Chest.Box(Dark,Elbow,{9.6,9.4,9.8});
        Chest.Box(Alloy,Shoulder,{16.,11.,12.8});
        Chest.Box(Amber,Shoulder+FVector(0.,0.,4.7),{16.7,11.3,1.95});
        Chest.Box(Steel,Shoulder+FVector(-8.,0.,.8),{2.,5.,6.});
        Chest.Beam(Alloy,Elbow,Wrist,7.5);
        Chest.Beam(Slate,FMath::Lerp(Elbow,Wrist,.59),Wrist,9.);
        Chest.Beam(Amber,FMath::Lerp(Elbow,Wrist,.66),FMath::Lerp(Elbow,Wrist,.78),9.3);
        const FQuat Palm=Offer ? FRotator(-18.,10.,58.-24.*Greeting-6.*Beat).Quaternion()
                               : FQuat(FVector::ForwardVector,UE_DOUBLE_PI);
        Glove(Chest.Joint(Wrist+Palm.GetUpVector()*3.1,Palm),Offer);
    }
}

// The service deck holds the tracked machine at its working size.
static void YardHarvester(AAquilaOrbitStage& Stage,FVector At,FQuat Turn,double Scale)
{
    using namespace AquilaOrbitArt;
    const FAquilaShipwrightArt Car{Stage,At+Turn.RotateVector(FVector(.24,0.,-1.6)*Scale),Turn,Scale};
    Car.Box(Slate,{0.,0.,.62},{4.,2.02,.82});
    Car.Box(Steel,{0.,0.,1.07},{4.46,2.63,.28});
    Car.Box(Dark,{-.73,0.,1.2},{2.77,1.84,.14});
    Car.Box(Alloy,{1.35,0.,1.51},{1.37,1.58,.69});
    Car.Box(Alloy,{2.,0.,1.44},{.33,1.55,.64},FQuat(FVector::RightVector,.4));
    Car.Box(Slate,{1.37,0.,2.02},{1.18,1.41,.49});
    Car.Box(Alloy,{1.37,0.,2.24},{1.32,1.55,.15});
    Car.Box(Steel,{1.24,0.,2.43},{.54,.77,.32});
    Car.Box(Pearl,{1.99,0.,2.02},{.08,1.34,.13});
    for (double S : {-1.,1.})
    {
        Car.Box(Dark,{0.,S*1.03,.54},{4.03,.77,.94});
        for (int32 I=-2;I<=2;++I)
        {
            const FVector Hub(.78*I,1.39*S,.52);
            for (int32 J=0;J<3;++J)
                Car.Box(Steel,Hub,{.66,.15,.36},FQuat(FVector::RightVector,J*UE_DOUBLE_PI/3.));
            Car.Box(Alloy,Hub+FVector(0.,.12*S,0.),{.24,.14,.24});
        }
        Car.Box(Alloy,{0.,S*1.22,1.12},{4.46,.48,.14});
        Car.Box(Amber,{0.,S*1.48,1.14},{3.8,.07,.06});
        Car.Box(Pearl,{2.18,S*1.14,1.3},{.19,.23,.14});
        Car.Box(Ice,{1.42,.71*S,2.02},{.84,.075,.14});
        for (double X : {-1.51,.14})
        {
            Car.Box(Steel,{X,.92*S,1.63},{.16,.15,.92});
            Car.Box(Amber,{X,.92*S,2.07},{.18,.17,.09});
        }
    }
    for (double X : {-1.97,1.94})
    {
        Car.Box(Slate,{X,-1.14,1.97},{.32,.33,1.56});
        Car.Box(Alloy,{X,-1.14,2.76},{.21,.21,.44});
        Car.Box(Amber,{X,-1.14,2.68},{.34,.35,.12});
    }
    Car.Box(Steel,{-.25,-1.14,2.89},{5.36,.32,.34});
    Car.Box(Dark,{-.25,-.97,2.89},{5.19,.07,.17});
    Car.Box(Alloy,{.3,-1.14,3.},{.54,.53,.54});
    Car.Box(Slate,{.3,.08,3.07},{.37,2.72,.26});
    Car.Box(Amber,{.3,.08,3.2},{.14,2.64,.064});
    Car.Box(Alloy,{.3,1.32,3.07},{.51,.58,.36});
    Car.Box(Steel,{.3,1.32,2.68},{.23,.24,.56});
    Car.Box(Slate,{.3,1.34,2.41},{.82,.68,.24});
    Car.Box(Ice,{.3,1.69,2.41},{.57,.07,.09});
    for (double S : {-1.,1.})
    {
        const FVector Pivot(.3+.34*S,1.48,2.36),Bend(.3+.48*S,1.48,2.04);
        Car.Beam(Alloy,Pivot,Bend,.16);
        Car.Beam(Dark,Bend,{.3+.19*S,1.48,1.81},.16);
    }
}

AquilaShipwright::FSlip AquilaShipwright::Slip(int32 Tier,FVector Station,FQuat View)
{
    // Keep the keel broadside on one mooring. The counter and the optional
    // inspection pass look at this very same hull.
    return {Station+View.RotateVector(FVector(SlipDepth,SlipOffset,183.)),
        View*FRotator(0.,90.,19.).Quaternion(),AquilaDockArt::HullLength(Tier)};
}

void FAquilaShipwrightArt::Tender(double Time,double Power) const
{
    using namespace AquilaOrbitArt;
    // A 20 metre service vessel for every class. The same hull, cabin,
    // welding lance and engine spacing are visible on the inspection pass.
    Box(Dark,{0.,0.,0.},{AquilaShipwright::TenderLength,6.8,4.2});
    Box(Amber,{-1.1,0.,1.2},{14.,7.5,3.1});
    Box(Alloy,{4.,0.,2.5},{7.4,6.6,4.1});
    Box(Canopy,{5.,0.,3.5},{6.,6.95,1.8});
    Box(Ice,{7.9,0.,3.5},{.24,6.4,1.45});
    Box(White,{1.4,0.,5.1},{.6,.6,1.2});
    for (double S : {-1.,1.})
    {
        Box(Steel,{-4.,S*4.,-.4},{9.,2.8,3.7});
        Box(Blue,{-8.6,S*4.,-.4},{.4,2.45,2.8});
        Box(Pearl,{-8.9,S*4.,-.4},{.4,1.1,1.8});
        Box(Amber,{6.8,S*3.4,-.9},{4.6,1.6,2.1});
    }
    if (Power<=0.) return;
    Beam(Alloy,{3.,-3.,0.},{4.,-8.,-3.},1.5);
    Beam(Amber,{4.,-8.,-3.},{1.,-12.,-4.},1.);
    const FVector Contact(0.,-15.,-4.6);
    Beam(White,{1.,-12.,-4.},Contact,.65*Power);
    Box(Pearl,Contact,FVector(2.6*Power));
    Box(Blue,Contact,{13.*Power,.7,.64});
    for (int32 J=0; J<15 && J<15.*Power; ++J)
    {
        const double U=FMath::Frac(Time*(2.5+.2*(J%4))+J*.618);
        const FVector V(3.6*((J*5)%11-5),5.+J%7,2.3*(J%7-3));
        Beam(J%3 ? Amber : Pearl,Contact+V*U,Contact+V*FMath::Max(U-.14,0.),.4*Power);
    }
}

void AquilaShipwright::BuildHull(AAquilaOrbitStage& Stage,const FSlip& Berth,int32 Tier,double Time,double Completion)
{
    FAquilaShipwrightArt Dock{Stage,Berth.Center,Berth.Heading,1.};
    Dock.Hull(Tier,Completion,Berth.Length,Time);
}

void FAquilaShipwrightArt::Hull(int32 Tier,double Completion,double Length,double Time) const
{
    const bool Still=AquilaInspection::ReducedMotion();
    const bool Joining=!Still && Completion>=0. && Completion<.51 && Tier<3;
    if (Joining)
    {
        const double Gap=(1.-FMath::SmoothStep(.02,.37,Completion))*Length*.058;
        for (int32 Half : {-1,1})
            Stage.PlateHull(Tier,ToWorld({Gap*Half,0.,0.}),Basis,Length*.001,Half);
    }
    else Stage.DrawHull(Tier,Origin,Basis,Length,true);

    // Tenders patrol outside the beam. During a job they converge on the joint.
    const bool Welding=Completion>=0. && Completion<1. && !Still;
    const double Pass=Welding ? FMath::SmoothStep(.06,.45,Completion)*(1.-FMath::SmoothStep(.5,1.,Completion)) : 0.;
    const double Power=Welding ? AquilaTune::Get(AquilaTune::PortWeld)*.01 : 0.;
    for (double S : {-1.,1.})
    {
        // Two separated loops along the visible flank. Fly the tangent and
        // bank into each bend. Align both lances before approaching a weld.
        const double T=Still ? .54*S : Time*(S>0. ? .59 : .51)+S*1.85;
        const double Radius=FMath::Min(.137,82./Length);
        const double Outboard=Tier==0 ? .29 : Tier==1 ? .36 : Tier==2 ? .32 : .29;
        const double Along=S*(.246+Radius*FMath::Cos(T));
        const double Reach=Outboard+Radius*(.57+.52*FMath::Sin(T));
        const double Height=S*.08+.065+Radius*.41*FMath::Sin(T*2.);
        const FVector Patrol(Along,Reach,Height);
        const FVector JointPoint(S*.052,Tier==1 ? .26 : .232,S*.074+.046);
        const FVector P=Length*FMath::Lerp(Patrol,JointPoint,Pass)+FVector(0.,16.,0.);
        const FVector Tangent(-S*FMath::Sin(T),.52*FMath::Cos(T),.18*FMath::Cos(T*2.));
        FRotator Course=Tangent.Rotation();
        Course.Roll=9.*S*FMath::Cos(T);
        const FQuat Turn=Still || Welding ? FQuat::Identity : Course.Quaternion();
        Joint(P,Turn).Tender(Time+S,Power);
    }
}

// Two opposed carriages share a welding pass. The torch tip, flare and
// ballistic spark trails all originate at the end of the same articulated arm.
void FAquilaShipwrightArt::Torch(double Side,double Travel,double Time,double Intensity) const
{
    using namespace AquilaOrbitArt;
    const double Engage=FMath::SmoothStep(.0,.14,Travel)*(1.-FMath::SmoothStep(.85,1.,Travel));
    const double Pass=FMath::SmoothStep(.36,.9,Travel);
    const double Reach=FMath::Lerp(35.8,2.2+23.*Pass,Engage);
    const FVector Base(-5.,Side*FMath::Lerp(40.,Reach+7.9,Engage),Side*17.8);
    const FVector Knee(-13.5,Side*(Reach+6.7),Side*12.);
    const FVector Tip(-15.5,Side*Reach,Side*(9.-Engage*(7.+1.84*FMath::Sin(Time*4.31))));
    const FVector Grip=FMath::Lerp(Knee,Tip,.73);
    Box(Slate,Base,{7.,7.,4.3});
    Box(Steel,Base+FVector(-3.7,0.,0.),{2.,5.6,3.6});
    Box(Amber,Base+FVector(-4.9,0.,0.),{.53,3.5,.65});
    Beam(Alloy,Base,Knee,2.6);
    Box(Dark,Knee,{4.2,4.6,4.2});
    Box(Steel,Knee+FVector(-2.1,0.,0.),{1.,3.,3.});
    Beam(Steel,Knee,Grip,2.2);
    Beam(Alloy,Knee+FVector(-1.2,0.,0.),Grip+FVector(-1.2,0.,0.),.74);
    Beam(Dark,Grip,Tip,1.2);
    Beam(Amber,Grip,FMath::Lerp(Grip,Tip,.27),1.73);

    const double Power=Intensity*Engage;
    if (Power<.025) return;
    const FVector Spot=Tip+FVector(-.8,0.,0.);
    Box(White,Spot,FVector(1.55*Power));
    Box(Blue,Spot,{.44,6.6*Power,.37});
    Box(Pearl,Spot,{.45,.37,4.4*Power});
    for (int32 I=0;I<14 && I<14.*Power;++I)
    {
        const double U=FMath::Frac(Time*(2.7+.21*(I%4))+I*.618+Side*.17+1.);
        const FVector Speed(-1.9,(I%2 ? -1. : 1.)*(2.+(I*3)%7),3.+(I*5)%12);
        auto Arc=[&](double V){return Spot+Speed*V-FVector(0.,0.,12.*V*V);};
        Beam(I%3 ? Amber : Pearl,Arc(U),Arc(FMath::Max(0.,U-.12)),(.12+.19*(1.-U))*Power);
    }
}

// Miniatures are solid, lit instances of the same art used at the mooring.
void AquilaShipwright::Model(AAquilaOrbitStage& Stage,int32 Tier,FVector At,FQuat Turn,double Length)
{
    if (Tier==AquilaShipyard::HarvesterTier) YardHarvester(Stage,At,Turn,Length/HarvesterLength);
    else FAquilaShipwrightArt{Stage,At,Turn,1.}.Miniature(Tier,Length);
}

// The service ships keep their real length. With a five-metre subject the
// safe patrol lanes are well behind it, separated vertically from its boom.
void AquilaShipwright::MachineEscort(AAquilaOrbitStage& Stage,FVector At,FQuat Axis,double Phase)
{
    const FAquilaShipwrightArt Patrol{Stage,At,Axis,1.};
    for (double S : {-1.,1.})
    {
        const double Arc=Phase*UE_TWO_PI+S*1.36;
        // Keep both twenty-metre vessels beyond the saw, clear of the
        // top callouts even at the closest part of the turn.
        const FVector Point(110.+6.*FMath::Sin(Arc),S*(62.+3.*FMath::Cos(Arc)),-7.+6.*FMath::Sin(Arc));
        Patrol.Joint(Point,FRotator(4.*FMath::Cos(Arc),-S*83.+18.*FMath::Sin(Arc),14.).Quaternion()).Tender(Phase,0.);
    }
}

// The tracked machine has its own service pad beyond the workshop.
void AquilaShipwright::ServiceDeck(AAquilaOrbitStage& Stage,FVector At,FQuat View,double Time,double Completion,bool Selected)
{
    const FAquilaShipwrightArt Pad{Stage,At,View,1.};
    const bool Building=Completion>=0. && Completion<1.;
    const bool Moving=Building && !AquilaInspection::ReducedMotion();
    const int32 Signal=Building ? Amber : Selected ? Mint : Ice;
    const double Power=Moving ? AquilaTune::Get(AquilaTune::PortWeld)*.01 : 0.;
    Pad.Box(Slate,{0.,-1.91,-2.52},{6.,13.8,1.36});
    Pad.Box(Steel,{0.,-1.91,-1.93},{6.3,14.,.24});
    Pad.Box(Amber,{-3.19,-6.28,-2.04},{.1,4.6,.11});
    for (double S : {-1.,1.})
    {
        Pad.Box(Steel,{0.,S*3.84,-1.68},{4.6,.76,.25});
        Pad.Box(Signal,{0.,S*3.84,-1.51},{4.4,.63,.1});
    }
    // The near and far ends of each guide share a physical line in the yard.
    // Evenly spaced beacons get closer together as they approach the hull.
    for (double S : {-1.,1.})
    {
        const FVector Start(2.8,-1.91+S*6.39,-2.16);
        const FVector End(SlipDepth-42.,-280.+S*6.39,-5.);
        Pad.Beam(Slate,Start,End,.83);
        Pad.Beam(Steel,Start+FVector(0.,0.,.46),End+FVector(0.,0.,.46),.24);
        for (int32 I=0;I<=24;++I)
        {
            const FVector P=FMath::Lerp(Start,End,I/24.);
            Pad.Box(Steel,P+FVector(0.,0.,.94),{.8,.8,2.});
            Pad.Box(I%4 ? Ice : Amber,P+FVector(0.,0.,2.17),{.85,.85,.58});
        }
    }
    YardHarvester(Stage,At,View*FRotator(0.,109.,22.).Quaternion(),1.);
    if (!Selected) return;

    // Keep the welders on the sides of the pad, without a frame over the cab.
    const FAquilaShipwrightArt Bench{Stage,At,View,HarvesterLength/.486*.01};
    for (int32 I=0;I<20;++I)
    {
        const bool On=!Building || I<Completion*20.;
        Pad.Box(On ? Signal : Steel,{-3.2,(I-9.5)*.422,-2.04},{.12,.36,.13});
    }
    for (double S : {-1.,1.})
    {
        const FVector Mount(-.56,S*4.53,S*2.01);
        if (S>0.) Pad.Beam(Slate,{-.56,S*4.53,-1.98},Mount,.36);
        Pad.Box(Signal,Mount+FVector(0.,0.,.32),{.7,.63,.12});
        Bench.Torch(S,Moving ? Completion : 0.,Moving ? Time : 0.,Power);
    }
}

// Open observation pier with a slotted floor and a pair of crane ways.
// Structural members continue past the camera and below the work surface.
void AquilaShipwright::Apron(AAquilaOrbitStage& Stage,FVector Floor,FQuat Heading)
{
    using namespace AquilaOrbitArt;
    const FAquilaShipwrightArt P{Stage,Floor,Heading,1.};
    P.Box(Slate,{3.,0.,-.23},{14.,12.6,.38});
    for (int32 I=-3;I<10;++I)
    {
        for (int32 J=-3;J<3;++J)
        {
            P.Box((I+J)%4 ? Dark : Steel,{I+.5,2.*J+1.,-.045},{.98,1.972,.085});
            if (J%2) P.Box(Slate,{I+.69,2.*J+1.,.001},{.078,1.73,.006});
        }
    }
    for (double S : {-1.,1.})
    {
        P.Box(Slate,{4.5,S*3.1,.01},{10.,.63,.05});
        for (int32 I=0;I<63;++I)
            P.Box(Steel,{I*.15,S*3.1,.04},{.067,.51,.03});
        P.Box(Alloy,{4.5,S*2.77,.045},{10.,.04,.024});
        P.Box(Ice,{4.5,S*3.46,.05},{10.,.03,.027});
        P.Box(Steel,{9.94,S*3.05,.04},{.15,6.1,.11});
        for (int32 I=0;I<16;++I)
            P.Box(I%4 ? Steel : Amber,{9.78,(.19+.38*I)*S,.04},{.19,.19,.03},FRotator(0.,28.,0.).Quaternion());

        // Recessed lights pick out the drop into space. No fence above the lip.
        P.Box(Steel,{3.,6.12*S,-.048},{14.,.23,.16});
        for (int32 I=0;I<12;++I)
        {
            P.Box(I%3 ? Ice : Lamp,{9.96,S*(.26+.51*I),.102},{.077,.394,.017});
            P.Box(I%3 ? Ice : Amber,{I-2.5,6.12*S,.04},{.71,.071,.013});
        }
        for (int32 I=0;I<6;++I)
        {
            const double X=2.36+1.23*I;
            P.Box(Alloy,{X,S*1.61,.016},{1.13,.033,.018});
            P.Box(Ice,{X+.36,S*1.61,.029},{.234,.055,.013});
        }
        for (int32 I=0;I<3;++I)
            P.Beam(I ? Alloy : Amber,{8.88-.51*I,0.,.034},{8.55-.51*I,.54*S,.034},.045);
    }
}
