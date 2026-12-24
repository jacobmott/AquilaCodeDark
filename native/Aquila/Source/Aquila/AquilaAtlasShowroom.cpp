#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"
#include "AquilaShipwright.h"

#include "AquilaTune.h"

namespace AquilaGallery
{
    // Local metres from the deck datum. The open end of the floor is at X=10.
    struct FSlot
    {
        FVector Center;
        double Radius,Length,Yaw;
    };
    const FSlot Slots[]={
        {{3.76,-.33,1.04},.48,.94,53.},
        {{5.93,-.97,1.78},.62,1.14,104.},
        {{7.16,.69,1.49},.73,1.41,61.},
        {{5.64,2.21,1.80},.78,1.38,117.},
        {{3.61,.78,1.12},.43,.53,126.}
    };
    constexpr double ClearEdge=.185;
    constexpr double FullSize=.34;

    AquilaShipwright::FSlip Floating(int32 I,double Clock,FVector Floor,FQuat Axis)
    {
        const auto& Slot=Slots[I];
        const double T=Clock*.86+I*1.71;
        const FVector Drift(.052*FMath::Sin(.61*T),.07*FMath::Cos(.69*T),.092*FMath::Sin(T));
        const FRotator Turn(5.+4.*FMath::Sin(.77*T),Slot.Yaw+21.*FMath::Sin(.52*T),9.+7.*FMath::Cos(.74*T));
        return {Floor+Axis.RotateVector(Slot.Center+Drift),Axis*Turn.Quaternion(),Slot.Length};
    }

    // Sample one trajectory for the lens, the drawing and the pointer target.
    // The little recoil and lift clear the other models before the forward shove.
    AquilaShipwright::FSlip PushOff(int32 I,double Clock,FVector Floor,FQuat Axis,double T,const AquilaShipwright::FSlip& End)
    {
        const auto Start=Floating(I,Clock,Floor,Axis);
        const double Lift=FMath::SmoothStep(0.,.096,T);
        const double Push=FMath::SmoothStep(.04,ClearEdge,T);
        const double Kick=FMath::SmoothStep(0.,.036,T)*(1.-FMath::SmoothStep(.036,.08,T));
        const FVector Local=Axis.UnrotateVector(Start.Center-Floor);
        const FVector Air(FMath::Lerp(Local.X,11.95,Push)-.23*Kick,Local.Y*(1.-.20*Push),
            FMath::Lerp(Local.Z,2.68,Lift)+.27*FMath::Sin(Push*UE_DOUBLE_PI));
        const FQuat Bank=Axis*FRotator(6.,53.,-16.).Quaternion();
        const FQuat Turn=FQuat::Slerp(Start.Heading,Bank,FMath::SmoothStep(.021,.168,T));
        const double Grow=FMath::SmoothStep(ClearEdge,FullSize,T);
        const double Length=Start.Length*FMath::Pow(End.Length/Start.Length,Grow);
        // Travel in proportion to the added length. Even the largest stern stays off the floor.
        const double Out=(Length-Start.Length)/(End.Length-Start.Length);
        return {FMath::Lerp(Floor+Axis.RotateVector(Air),End.Center,Out),FQuat::Slerp(Turn,End.Heading,Grow),Length};
    }
}

void AAquilaAtlas::InspectHull(float Seconds)
{
    using namespace AquilaGallery;
    if (HullPass<0.) return;
    if (Deck!=Construction || !bAutoFrame)
    {
        HullPass=-1.;
        return;
    }
    HullPass+=Seconds/AquilaTune::Get(AquilaTune::PortFlyby);
    if (HullPass>=1.)
    {
        HullPass=-1.;
        Focus=INDEX_NONE;
        SurveyRay=FVector::ZeroVector;
        Eye=FoundryEye();
        Look=FoundryView().Rotator();
        return;
    }

    const bool Machine=DisplayTier==AquilaShipyard::HarvesterTier;
    auto Ship=AquilaShipwright::Slip(DisplayTier,FoundryEye(),FoundryView());
    if (Machine) Ship.Length=AquilaShipwright::HarvesterLength;
    const bool Still=AquilaInspection::ReducedMotion();
    const double NearRange=Machine ? 1.83 : DisplayTier==3 ? 1.23 : 1.12;
    if (!Still && HullPass<FullSize)
    {
        const FQuat Axis=YardHeading();
        const auto Sample=PushOff(DisplayTier,LaunchClock,ShopFloor(),Axis,HullPass,Ship);
        SampleHeading=Sample.Heading;
        const double Grow=FMath::SmoothStep(ClearEdge,FullSize,HullPass);
        const double Track=FMath::SmoothStep(0.,ClearEdge,HullPass);
        const FRotator ArmAngle(-10.+Grow,Axis.Rotator().Yaw+14.+37.*Grow,0.);
        const double Fill=FMath::Lerp(Slots[DisplayTier].Length/8.5,1./(NearRange+.1),Grow);
        const FVector Follow=Sample.Center-ArmAngle.Vector()*(Sample.Length/Fill);
        const FVector InitialEye=FoundryEye()+FVector(0.,0.,.46*FMath::Sin(Track*UE_DOUBLE_PI));
        Eye=FMath::Lerp(InitialEye,Follow,Track);
        const double Lock=FMath::SmoothStep(.008,.139,HullPass);
        FRotator CameraAngle=(Sample.Center-Eye).Rotation();
        CameraAngle.Pitch-=FMath::Lerp(3.8,6.1,Grow);
        Look=FQuat::Slerp(FoundryView(),CameraAngle.Quaternion(),Lock).Rotator();
        return;
    }

    // Meet the camera at full size, then circle the real berth at fixed focal length.
    SampleHeading=Ship.Heading;
    const double Phase=Still ? .42 : (HullPass-FullSize)/(1.-FullSize);
    const double U=.28*Phase+.72*FMath::SmoothStep(0.,1.,Phase);
    const double Lift=FMath::Sin(UE_DOUBLE_PI*U);
    const double Bearing=FoundryView().Rotator().Yaw+51.-102.*U;
    const FRotator AimToKeel(-9.-6.*Lift,Bearing,0.);
    Eye=Ship.Center-AimToKeel.Vector()*(Ship.Length*(NearRange+.1*(1.-Lift)));
    Look=AimToKeel;
    Look.Pitch-=6.1;
}

void AAquilaAtlas::FloatType(FVector At,FQuat Facing,const FString& Text,double Height,FColor Tint)
{
    // Thin ink shadow keeps the free letters legible as they cross clouds and deck seams.
    WriteAt(At+Facing.RotateVector(FVector(-.035,.055,-.064)*Height),Facing,Text,Height,FColor(4,11,22));
    WriteAt(At,Facing,Text,Height,Tint);
}

void AAquilaAtlas::DrawCatalog(const FAquilaBase& Base,int32 SecondsLeft)
{
    using namespace AquilaShipyard;
    using namespace AquilaGallery;
    const FQuat Axis=YardHeading();
    const double Clock=AquilaInspection::ReducedMotion() ? 0. : Time;
    const bool Reviewing=QuotedTier!=INDEX_NONE;
    const double Clear=FMath::SmoothStep(0.,1.,DeskLean);
    static_assert(UE_ARRAY_COUNT(Slots)==HarvesterTier+1);
    for (int32 I=0;I<=HarvesterTier;++I)
    {
        const bool Chosen=DisplayTier==I;
        if (Chosen && HullPass>=0.) continue;
        const auto& Slot=Slots[I];
        const auto Sample=Floating(I,Clock,ShopFloor(),Axis);
        const double R=Slot.Radius;
        const bool Hot=Focus==Catalog+I && !Reviewing;
        const bool Paid=Base.OrderTier==I;
        const FVector Side=Axis.GetRightVector()*(Slot.Center.Y>0. ? 1. : -1.);
        const FVector Center=Sample.Center+Side*Clear*4.8;
        AquilaShipwright::Model(*Stage,I,Center,Sample.Heading,Sample.Length);
        if (Reviewing || Clear>.04 || HullPass>=0.) continue;

        const FQuat Letters=Axis*FRotator(-15.,Slot.Center.Rotation().Yaw,0.).Quaternion()*FRotator(0.,180.,0.).Quaternion();
        const FVector NameAt=Center-FVector(0.,0.,R*(I==HarvesterTier || I==0 ? .99 : .80));
        const TCHAR* Name=I==3 ? TEXT("Battleship") : OrderName(I);
        FloatType(NameAt,Letters,Name,.245*R,Hot || Chosen ? FColor(163,255,202) : FColor(231,242,255));
        if (Hot || Chosen || Paid)
        {
            const bool Installed=I==HarvesterTier && Base.bHarvester;
            const bool Locked=!Installed && I!=HarvesterTier && I>Base.Unlocked &&
                (I>Base.Unlocked+1 || Base.Secured<OrderPrice(I));
            FString State=Paid ? (SecondsLeft ? TEXT("Building") : TEXT("Ready")) :
                Installed ? TEXT("In service") : Locked ? FString::Printf(TEXT("%d / locked"),OrderPrice(I)) : FString::Printf(TEXT("%d supplies"),OrderPrice(I));
            FloatType(NameAt-FVector(0.,0.,.284*R),Letters,State,.218*R,FColor(254,212,123));
        }
        if (Course<=0.f)
        {
            Nodes.Add({Catalog+I,Center,R*1.06,R*.63,{}});
            Nodes.Add({Catalog+I,NameAt,R*.84,R*.33,{}});
        }
    }
}

void AAquilaAtlas::DrawShowroom(const FAquilaBase& Base,int32 SecondsLeft,double Completion)
{
    using namespace AquilaShipyard;
    using namespace AquilaOrbitArt;
    using namespace AquilaGallery;
    auto Mooring=AquilaShipwright::Slip(DisplayTier,FoundryEye(),FoundryView());
    const bool Machine=DisplayTier==HarvesterTier;
    const bool Still=AquilaInspection::ReducedMotion();
    if (Machine) Mooring.Length=AquilaShipwright::HarvesterLength;
    const FQuat Axis=YardHeading();
    if (!Still && HullPass<FullSize)
    {
        const auto Sample=PushOff(DisplayTier,LaunchClock,ShopFloor(),Axis,HullPass,Mooring);
        // As the battleship expands, the eye backs past the shop. Keep the
        // floor in the scene until it has receded out of the orbit view.
        AquilaShipwright::Apron(*Stage,ShopFloor(),Axis);
        DrawWorkshop(Base);
        DrawCatalog(Base,SecondsLeft);
        const double Thrust=FMath::SmoothStep(.025,.07,HullPass)*(1.-FMath::SmoothStep(.141,.21,HullPass));
        if (Thrust>.01)
        {
            for (double S : {-1.,1.})
            {
                const FVector Tail=Sample.Center+Axis.RotateVector(FVector(-.08,.105*S,-.12)*Sample.Length);
                const FVector Tip=Tail-Axis.GetForwardVector()*Thrust*.95;
                Stage->Segment(Ice,Tail,Tip,.029*Thrust);
                Stage->Segment(Pearl,Tail,FMath::Lerp(Tail,Tip,.41),.045*Thrust);
            }
        }
        AquilaShipwright::Model(*Stage,DisplayTier,Sample.Center,Sample.Heading,Sample.Length);
        Nodes.Add({Consult,Sample.Center,Sample.Length*.54,Sample.Length*(Machine ? .39 : .19),{}});
        return;
    }
    const double Phase=Still ? .42 : (HullPass-FullSize)/(1.-FullSize);
    const double Length=Mooring.Length;
    const FVector Keel=Mooring.Center;
    if (Machine)
    {
        AquilaShipwright::Model(*Stage,DisplayTier,Keel,Mooring.Heading,Length);
        AquilaShipwright::MachineEscort(*Stage,Keel,Axis,Phase);
    }
    else AquilaShipwright::BuildHull(*Stage,Mooring,DisplayTier,Still ? 0. : Time,Completion);

    // A real length of rail, parallel to the keel. The near end gets larger
    // than the far end on approach. Its markings never move to follow the eye.
    const double Drop=Machine ? .49 : .303;
    auto At=[&](double X,double Y,double Z)
    {
        return Keel+Axis.RotateVector(FVector(X,Y,Z-Drop)*Length);
    };
    auto Part=[&](int32 Kind,FVector Point,FVector Size)
    {
        Stage->Shape(Kind,Point,Size*Length,Axis);
    };
    Part(Steel,At(0.,0.,-.011),{.03,1.022,.026});
    Part(Focus==EndPass ? White : Mint,At(-.017,0.,0.),{.005,1.,.006});
    const double Step=Machine ? .5 : Length>1000. ? 50. : Length>400. ? 25. : 10.;
    for (int32 I=1;I*Step<Length;++I)
    {
        const double Height=I%5 ? .014 : .028;
        Part(I%5 ? Alloy : Pearl,At(-.015,-.5+I*Step/Length,Height*.5),{.005,.003,Height});
    }
    for (double S : {-1.,1.})
    {
        Part(Slate,At(0.,S*.50,.02),{.066,.026,.135});
        Part(Amber,At(0.,S*.5,.092),{.04,.02,.013});
        Part(Alloy,At(-.037,S*.5,.021),{.012,.009,.096});
        Stage->Segment(Steel,At(0.,S*.49,-.017),At(.04,S*.33,-.102),.013*Length);
        Stage->Segment(Dark,At(.04,S*.33,-.102),At(.10,S*.16,-.012),.012*Length);
        Part(Blue,At(.04,S*.33,-.108),{.014,.067,.011});
    }
    // The yard stamps dimensions and build specifications into the spine.
    const FQuat Die=Axis*FRotator(-12.,0.,0.).Quaternion();
    const FQuat Face=Die*FRotator(0.,180.,0.).Quaternion();
    const int32 Crew=FAquilaOrbitBattle::CrewForHull(Machine ? Base.Fit.Tier : DisplayTier,Base.bHarvester);
    const FString Name=Machine ? TEXT("Harvester    5.5 m") :
        FString::Printf(TEXT("%s    %d m"),OrderName(DisplayTier),int32(Length));
    const FString Specs=Machine ? FString(TEXT("Cutter crew 1 to 2")) :
        FString::Printf(TEXT("%d bays   /   %d cargo   /   %d %s"),5+Base.City+DisplayTier,6+DisplayTier*5,Crew,Crew==1 ? TEXT("harvester") : TEXT("harvesters"));
    const FString Cost=Base.OrderTier==DisplayTier ?
        (SecondsLeft ? FString::Printf(TEXT("%d s left"),SecondsLeft) : FString(TEXT("Ready"))) :
        FString::Printf(TEXT("%d supplies   /   %d s"),OrderPrice(DisplayTier),OrderSeconds(DisplayTier));
    const double Scale=Machine ? 1.22 : 1.;
    const FVector Spine=At(-.023,0.,-.022-.051*Scale);
    Stage->Shape(Slate,Spine,FVector(.033,.70,.108)*Length*Scale,Die);
    auto Mark=[&](double Z,const FString& Inscription,double Height,FColor Ink)
    {
        WriteAt(Spine+Die.RotateVector(FVector(-.0175,0.,Z)*Length*Scale),Face,Inscription,Length*Height*Scale,Ink);
    };
    Mark(.023,Name,.041,FColor(219,251,255));
    Mark(-.020,Specs+TEXT("   /   ")+Cost,.025,FColor(251,204,121));
    Nodes.Add({Consult,Keel,Length*.54,Length*(Machine ? .39 : .16),{}});
    Nodes.Add({EndPass,Spine,Length*.14,Length*.072,{}});
    for (int32 I=-5;I<=5;++I)
        Nodes.Add({EndPass,At(0.,I*.1,0.),Length*.078,Length*.05,{}});
}
