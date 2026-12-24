#include "AquilaBoardingBay.h"
#include "AquilaCarrierLayout.h"
#include "AquilaTune.h"
#include "Camera/CameraTypes.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"

namespace
{
constexpr double ManeuverDuration=2.5;
constexpr double TaxiSpeed=29.;
constexpr double DoorRate=.42;
constexpr double MaxFlightStep=.12;
}

FCollisionQueryParams AAquilaBoardingBay::FlightQuery(const USceneComponent* IgnoreCraft) const
{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HangarFlight),true,GetOwner());
    TArray<USceneComponent*> ShuttleParts;
    (IgnoreCraft ? IgnoreCraft : ShuttleFrame.Get())->GetChildrenComponents(true,ShuttleParts);
    for (const auto* Child : ShuttleParts)
        if (const auto* Primitive=Cast<UPrimitiveComponent>(Child)) Query.AddIgnoredComponent(Primitive);
    return Query;
}

void AAquilaBoardingBay::ResetHangar()
{
    Craft=bAutomaticFlight ? FVector(0,HangarDoorY()-StandDepth,0.) : FVector(0,HangarDoorY()+125.,Hover);
    CraftYaw=180.;
    Flight=bAutomaticFlight ? EFlight::Parked : EFlight::Flying;
    SurveyLeg=ESurveyLeg::Boarding;
    SurveyClock=SurveySpeed=BuoyRange=0.;
    ChaseClearance={};
    TaxiLead=FVector::ZeroVector;
    SurveyTrips=0;
    bWaitingForWalker=false;
    DoorOpening=DoorDelay=ManeuverTime=0.;
    bDoorRequested=bCrossing=bOutbound=false;
    PoseDoor();
    PoseShuttle(bAutomaticFlight ? 1. : 0.);
}

void AAquilaBoardingBay::PoseShuttle(double Ramp)
{
    ShuttleFrame->SetRelativeTransform(ShuttlePoseAt(Craft));
    ShuttleRamp->SetRelativeLocation(FVector(0,1200,220)*(1.-Ramp));
}

bool AAquilaBoardingBay::MoveShuttle(FVector Destination)
{
    if (Destination.Equals(Craft,.00001)) return true;
    const FTransform Pose=ShuttlePoseAt(Craft);
    // The passenger cabin reaches 17.92 m. Keep the same lower clearance on both variants.
    const FVector HullExtent(3200.,3400.,bAutomaticFlight ? 900. : 800.);
    const FVector LocalCenter(0,6100,HullExtent.Z+6.);
    const FVector Center=Pose.TransformPosition(LocalCenter);
    const FVector End=ShuttlePoseAt(Destination).TransformPosition(LocalCenter);
    FHitResult Hit;
    const bool Blocked=GetWorld()->SweepSingleByChannel(Hit,Center,End,Pose.GetRotation(),
        ECC_Visibility,FCollisionShape::MakeBox(HullExtent),FlightQuery());
    const double Fraction=Blocked ? FMath::Max(0.,static_cast<double>(Hit.Time)-.015) : 1.;
    Craft=FMath::Lerp(Craft,Destination,Fraction);
    PoseShuttle();
    return !Blocked;
}

bool AAquilaBoardingBay::ShopFlightLaneClear() const
{
    if (!ShopDeckReady()) return false;
    // Check the full passenger envelope on the lift and the approach to the shut gate.
    const auto Pose=GetActorTransform();
    const FVector Start=Pose.TransformPosition(FVector(0.,HangarDoorY()-StandDepth,9.06)*100.);
    const FVector Raised=Start+FVector(0,0,Hover*100.);
    const FVector Threshold=Pose.TransformPosition(FVector(0.,HangarDoorY()-36.,9.06+Hover)*100.);
    const auto Extent=FCollisionShape::MakeBox(FVector(3200,3400,900));
    const auto Query=FlightQuery();
    for (int I=0;I<2;++I)
    {
        FHitResult Hit;
        if (GetWorld()->SweepSingleByChannel(Hit,I ? Raised : Start,I ? Threshold : Raised,Pose.GetRotation(),
            ECC_Visibility,Extent,Query))
        {
            UE_LOG(LogTemp,Warning,TEXT("Shop lane blocked by %s at %s"),*GetNameSafe(Hit.GetComponent()),*Hit.ImpactPoint.ToString());
            return false;
        }
    }
    return true;
}

bool AAquilaBoardingBay::AtStand() const
{
    return FMath::Abs(Craft.X)<9. && FMath::Abs(Craft.Y-HangarDoorY()+StandDepth)<9.;
}

FTransform AAquilaBoardingBay::RampStart() const
{
    return FTransform(FRotator(0,CraftYaw-90.,0),ShuttleFrame->GetComponentTransform().TransformPosition({0,2730,294}));
}

bool AAquilaBoardingBay::CanReboard(FVector WalkerLocation) const
{
    if (bAutomaticFlight || Flight!=EFlight::Parked) return false;
    const auto Local=ShuttleFrame->GetComponentTransform().InverseTransformPosition(WalkerLocation)/100.;
    return FMath::Abs(Local.X)<=5. && Local.Y>=11. && Local.Y<=35. && Local.Z<=7.;
}

bool AAquilaBoardingBay::UseHangar(FVector WalkerLocation)
{
    if (bAutomaticFlight) return false;
    if (Flight==EFlight::Parked)
    {
        if (!CanReboard(WalkerLocation)) return false;
        StartManeuver(EFlight::TakingOff);
        return true;
    }
    if (Flight!=EFlight::Flying) return true;
    if (AtStand() && !bOutbound)
    {
        StartManeuver(EFlight::Landing);
    }
    else if (!bCrossing) bDoorRequested=!bDoorRequested;
    return true;
}

void AAquilaBoardingBay::StartManeuver(EFlight Next)
{
    Flight=Next;
    TaxiLead=FVector::ZeroVector;
    LiftStart=Craft;
    ManeuverTime=0.;
}

void AAquilaBoardingBay::UpdateHangar(double Seconds,double Forward,double Right,FVector WalkerLocation,bool bSeated)
{
    Seconds=FMath::Min(Seconds,MaxFlightStep);
    if (bAutomaticFlight)
    {
        ScheduleSurvey(Seconds,WalkerLocation,bSeated);
        Forward=Flight==EFlight::Flying && SurveyLeg!=ESurveyLeg::Sampling ? 1. : 0.;
        Right=0.;
    }
    const double Distance=Craft.Y-HangarDoorY();
    const bool InThreshold=FMath::Abs(Distance)<37. && FMath::Abs(Craft.X)<75.;
    const bool PersonAtDoor=!bSeated && (Flight==EFlight::Parked || bAutomaticFlight) && FMath::Abs(WalkerLocation.Y/100.-HangarDoorY())<4.
        && FMath::Abs(WalkerLocation.X)<4400.;
    const double TravelY=(bOutbound?1.:-1.)*Forward;
    // Allow the nose to clear even at full throttle with one late frame.
    constexpr double ApproachDistance=37.+TaxiSpeed*(1./DoorRate+MaxFlightStep);
    if ((TravelY*Distance<0 && FMath::Abs(Distance)<(bAutomaticFlight?108.:ApproachDistance)) || InThreshold || PersonAtDoor)
        bDoorRequested=true;
    if (InThreshold || PersonAtDoor) bCrossing=true;
    if (bCrossing && !InThreshold && !PersonAtDoor)
    {
        DoorDelay+=Seconds;
        if (DoorDelay>=1.2) { bDoorRequested=false; bCrossing=false; DoorDelay=0.; }
    }
    else DoorDelay=0.;
    const double Opening=FMath::FInterpConstantTo(DoorOpening,bDoorRequested?1.:0.,Seconds,DoorRate);
    if (Opening!=DoorOpening) { DoorOpening=Opening; PoseDoor(); }
    if (Flight==EFlight::Flying)
    {
        if (bAutomaticFlight) { FlySurveyCourse(Seconds); return; }
        const FVector Before=Craft;
        const FVector2D Input=FVector2D(bOutbound?-Right:Right,TravelY).GetClampedToMaxSize(1.);
        FVector Next=Craft+FVector(Input.X,Input.Y,0)*Seconds*TaxiSpeed;
        const auto Profile=AquilaCarrier::Profile(bDeltaTree);
        Next.X=FMath::Clamp(Next.X,Profile[0].X,Profile.Last().X);
        Next.Y=FMath::Clamp(Next.Y,HangarDoorY()-AquilaCarrier::Section(Profile,Next.X).Inboard,HangarDoorY()+180.);
        if (!bOutbound && Forward>0 && FMath::Abs(Next.X)<9. && Craft.Y>=HangarDoorY()-StandDepth)
            Next.Y=FMath::Max(Next.Y,HangarDoorY()-StandDepth);
        if (!MoveShuttle(Next) && Forward && Right)
        {
            const FVector Remainder=Next-Craft;
            MoveShuttle(Craft+FVector(Remainder.X,0,0));
            MoveShuttle(Craft+FVector(0,Remainder.Y,0));
        }
        // Lead with actual travel. A blocked wing or a stopped shuttle gets no false lead.
        const double Lead=AquilaTune::Get(AquilaTune::MoveTaxiLead)/1000.;
        if (Lead<=0. || AquilaInspection::ReducedMotion()) TaxiLead=FVector::ZeroVector;
        else if (Seconds>0.)
        {
            const double Rate=AquilaTune::Get(AquilaTune::MoveTaxiResponse);
            const FVector Wanted=((Craft-Before)*(Lead/Seconds)).GetClampedToMaxSize(FMath::Max(10.,TaxiSpeed*Lead));
            TaxiLead=FMath::Lerp(TaxiLead,Wanted,1.-FMath::Exp(-Rate*Seconds));
        }
        return;
    }
    if (Flight==EFlight::Parked || bWaitingForWalker) return;
    ManeuverTime+=Seconds;
    const double T=FMath::Clamp(ManeuverTime/ManeuverDuration,0.,1.);
    const double Ease=T*T*(3.-2.*T);
    if (Flight==EFlight::Landing)
    {
        const FVector Target(0,HangarDoorY()-StandDepth,0);
        if (!MoveShuttle(FMath::Lerp(LiftStart,Target,Ease))) { Flight=EFlight::Flying; return; }
        PoseShuttle(Ease);
        if (T>=1.)
        {
            Flight=EFlight::Parked;
            if (bAutomaticFlight)
            {
                SurveyLeg=ESurveyLeg::Boarding;
                SurveyClock=0.;
                ++SurveyTrips;
                UE_LOG(LogTemp,Display,TEXT("%s survey %d parked at berth 01; ramp down."),
                    bDeltaTree?TEXT("Delta Tree"):TEXT("Glacier Tongue"),SurveyTrips);
            }
        }
    }
    else
    {
        const double OldYaw=CraftYaw;
        const FVector OldCraft=Craft;
        CraftYaw=180.*(1.-Ease);
        const FVector Raised=LiftStart+FVector(0,0,Hover*Ease);
        if (!MoveShuttle(Raised))
        {
            // Keep the ramp and hull on the last safe pose, including the last lift frame.
            CraftYaw=OldYaw;
            Craft=OldCraft;
            ManeuverTime-=Seconds;
            PoseShuttle(1.-FMath::SmoothStep(0.,ManeuverDuration,ManeuverTime));
            return;
        }
        PoseShuttle(1.-Ease);
        if (T>=1.) { bOutbound=true; Flight=EFlight::Flying; }
    }
}

void AAquilaBoardingBay::FlightCamera(FMinimalViewInfo& View,bool bCockpit)
{
    const FVector Forward=FRotator(0,CraftYaw,0).RotateVector(FVector::RightVector);
    const FVector Focus=Craft+FVector(0,0,12.);
    FVector Eye, Target;
    if (bCockpit)
    {
        ChaseClearance={};
        Eye=Focus+Forward*27.+FVector(0,0,3.8);
        Target=Eye+Forward*50.-FVector(0,0,3.);
    }
    else
    {
        const FVector Pivot=Focus-Forward*5.+FVector(0,0,3.);
        const double Outside=FMath::SmoothStep(-20.,70.,Craft.Y-HangarDoorY());
        const FVector Right(Forward.Y,-Forward.X,0);
        Eye=Focus-Forward*(80.+15.*Outside)+Right*8.+FVector(0,0,12.+17.*Outside);
        FHitResult Hit;
        const bool Blocked=GetWorld()->SweepSingleByChannel(Hit,Pivot*100.,Eye*100.,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(65.),FlightQuery());
        const double Safe=Blocked ? FMath::Max(0.,double(Hit.Time)-.025) : 1.;
        const double Reach=ChaseClearance.Resolve(Safe,GetWorld()->GetTimeSeconds());
        Eye=FMath::Lerp(Pivot,Eye,Reach);
        Target=Focus+Forward*30.+TaxiLead*Reach;
    }
    View.Location=Eye*100.;
    View.Rotation=(Target-Eye).Rotation();
    View.FOV=bCockpit ? 81. : 73.;
}

FString AAquilaBoardingBay::HangarHint(FVector WalkerLocation) const
{
    if (Flight==EFlight::Landing) return TEXT("Landing at berth 01   /   Ramp deploying");
    if (Flight==EFlight::TakingOff) return TEXT("Ramp stowing   /   Turning toward port doors");
    if (Flight==EFlight::Parked)
    {
        if (CanReboard(WalkerLocation))
            return TEXT("Drive down the ramp to explore     F  Reboard and depart");
        return TEXT("Crew airlock at rear wall     /     Return to Peregrine's ramp to depart");
    }
    if (!bOutbound && AtStand()) return TEXT("Berth 01     F  Land and lower ramp");
    if (DoorOpening>0 && DoorOpening<1.) return bDoorRequested?TEXT("Port doors opening"):TEXT("Port doors closing");
    if (bOutbound) return TEXT("W  Depart through port doors");
    if (Craft.Y>HangarDoorY()+34.) return bDoorRequested ? TEXT("W  Fly through the open side doors") :
        TEXT("W  Approach side opening     F  Open hangar doors");
    return TEXT("Follow centerline to berth 01     /     Survey and escort berths run along the inboard wall");
}
