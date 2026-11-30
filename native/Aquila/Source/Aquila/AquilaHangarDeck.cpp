#include "AquilaBoardingBay.h"

void AAquilaBoardingBay::BuildHangar()
{
    const double Y=HangarDoorY();
    const EFinish Guide=bDeltaTree ? Amber : Ice;
    const FColor White(226,238,243);
    auto Place=[&](double X,double Depth,double Z,FVector Size,EFinish Finish,bool Solid=true)
    { Part({X,Y-Depth,Z},Size,Finish,Solid); };
    auto Stripe=[&](double X,double Depth,double Width,double Length,EFinish Finish)
    { Place(X,Depth,.025,{Width,Length,.05},Finish,false); };
    // Through the hull, the throat steps out twice. All loads sit on the sides of the flight lane.
    auto Section=[&](double HalfWidth,double Start,double End,double Height)
    {
        const double Mid=(Start+End)/2., Length=End-Start;
        Place(0,Mid,-.45,{HalfWidth*2.,Length,.9},FlightDeck);
        Place(0,Mid,Height+.45,{HalfWidth*2.,Length,.9},Bulkhead);
        for (double D=Start+7.; D<End; D+=12.)
            Place(0,D,.007,{HalfWidth*2.-.4,.075,.014},Rib,false);
        for (double X=-HalfWidth+7.; X<HalfWidth; X+=14.)
            Place(X,Mid,.008,{.065,Length-.1,.016},Rib,false);
        for (double Side : {-1.,1.})
        {
            Place(Side*(HalfWidth+.36),Mid,Height/2.,{.72,Length,Height},Bulkhead);
            Place(Side*(HalfWidth-.15),Mid,2.2,{.3,Length,4.4},Rib);
            Place(Side*(HalfWidth-.31),Mid,4.45,{.12,Length,.12},Guide,false);
            for (double D=Start+7.; D<End-1.; D+=14.)
            {
                Place(Side*(HalfWidth-.25),D,Height*.51,{.5,.8,Height*.99},Rib);
                Place(Side*(HalfWidth-.43),D,Height-4.3,{.12,7.6,.23},Ice,false);
            }
        }
    };
    Section(42.,0.,36.,40.);
    Section(42.,36.,58.,32.);
    Section(73.,58.,82.,32.);
    auto ReturnWall=[&](double Depth,double Inner,double Outer)
    {
        for (double Side : {-1.,1.})
            Place(Side*(Inner+Outer)*.5,Depth,16.,{Outer-Inner,.8,32},Bulkhead);
    };
    ReturnWall(58.,42.,73.);
    Place(0,36.,36.,{84.,.7,8.},Rib);
    // Entrance casing stays within the port collar. The sill ends flush with the hull.
    Place(0,.8,36.3,{90.,2.,8.6},Rib);
    Place(0,-.27,36.25,{67.,.15,4.7},FlightDeck,false);
    Place(0,1.4,39.8,{93.,3.2,1.2},Bulkhead);
    for (double Side : {-1.,1.})
    {
        Place(Side*43.2,1.25,16.,{2.4,2.6,32.},Rib);
        Place(Side*42.8,.0,16.,{.32,.18,29.8},Guide,false);
        for (double Z=3; Z<32.; Z+=6.)
            Place(Side*44.,.15,Z,{1.4,.32,.26},Ice,false);
    }
    Sign(bDeltaTree?TEXT("DELTA TREE     /     HANGAR 06"):TEXT("GLACIER TONGUE     /     HANGAR 01"),
        {0,Y+.38,36.25},2.2,White);
    for (int I=0; I<8; ++I)
    {
        auto* Slat=BridgeFrame(RootComponent,FVector::ZeroVector);
        DoorSlats.Add(Slat);
        Part({0,0,0},{84.,.8,3.90},GatePlate,true,FRotator::ZeroRotator,BoxShape,Slat);
        Part({0,0,-1.99},{84.,.56,.22},Rib,true,FRotator::ZeroRotator,BoxShape,Slat);
        for (double Face : {-1.,1.})
        {
            Part({0,Face*.50,-1.6},{83.,.14,.24},Rib,false,FRotator::ZeroRotator,BoxShape,Slat);
            for (double X : {-32.,-16.,16.,32.})
                Part({X,Face*.415,0},{.13,.06,3.65},Rib,false,FRotator::ZeroRotator,BoxShape,Slat);
            if (I==3 || I==4)
                for (double Side : {-1.,1.})
                {
                    const double X=Side*(I==3 ? 3.3 : 6.9);
                    Part({X,Face*.48,0},{.68,.08,5.0},Guide,false,FRotator(0,0,Side*41.),BoxShape,Slat);
                }
        }
    }
    for (double D=5.; D<StandDepth-29.; D+=9.)
    {
        Stripe(0,D,.3,4,Marking);
        for (double Side : {-1.,1.}) Stripe(Side*34.8,D,.28,2.6,Guide);
    }
    for (double D : {17.,35.,48.,64.,78.})
    {
        const double Half=D<58. ? 42. : 73.;
        const double Z=D<36. ? 39.4 : 31.4;
        Place(0,D,Z,{Half*2.,.9,.8},Rib,false);
        for (double Side : {-1.,1.})
        {
            Place(Side*Half*.50,D,Z-.49,{Half*.72,.38,.18},Ice,false);
            Lamp({Side*Half*.52,Y-D,Z-5.},White,5800.,91.);
        }
    }
    Lamp({0,Y+16.,28.},White,7100.,100.);
    BuildCarrierHall();
    PoseDoor();
    UE_LOG(LogTemp,Display,TEXT("%s carrier hangar ready: 84 m gate, %d stored craft."),
        bDeltaTree?TEXT("Delta Tree"):TEXT("Glacier Tongue"),StoredShips.Num());
}

void AAquilaBoardingBay::PoseDoor()
{
    constexpr double Radius=6.;
    for (int I=0; I<DoorSlats.Num(); ++I)
    {
        const double Travel=2.+4.*I+38.2*DoorOpening;
        const double Angle=FMath::Clamp((Travel-32.)/Radius,0.,UE_DOUBLE_HALF_PI);
        const double Depth=Radius*(1.-FMath::Cos(Angle))+FMath::Max(0.,Travel-32.-UE_DOUBLE_HALF_PI*Radius);
        const double Z=FMath::Min(Travel,32.)+Radius*FMath::Sin(Angle);
        const auto Rot=FRotationMatrix::MakeFromXZ(FVector::ForwardVector,FVector(0,-FMath::Sin(Angle),FMath::Cos(Angle))).Rotator();
        DoorSlats[I]->SetRelativeLocationAndRotation(FVector(0,HangarDoorY()-Depth,Z)*100.,Rot);
    }
}
