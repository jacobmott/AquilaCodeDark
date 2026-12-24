#include "AquilaBoardingBay.h"
#include "Camera/CameraTypes.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"

namespace
{
constexpr double BoardingSeconds=12., SampleSeconds=4., TurnSeconds=4.;
const FVector CabinFloor(0.,66.,15.12); // Metres, above the broadest part of the fuselage.
}

FTransform AAquilaBoardingBay::SurveyBoardingPoint() const
{
    const FVector Position(-53.,HangarDoorY()-159.,.94);
    const FVector TowardPort=FVector(0,HangarDoorY()-86.,7.)-Position;
    return FTransform(TowardPort.Rotation(),Position*100.);
}

bool AAquilaBoardingBay::CanBoardSurvey(FVector WalkerLocation) const
{
    if (Flight!=EFlight::Parked) return false;
    if (FVector::DistSquared(WalkerLocation,SurveyBoardingPoint().GetLocation())<FMath::Square(850.)) return true;
    const auto P=ShuttleFrame->GetComponentTransform().InverseTransformPosition(WalkerLocation)/100.;
    return FMath::Abs(P.X)<5. && P.Y>=11. && P.Y<=35. && P.Z<7.;
}

void AAquilaBoardingBay::ScheduleSurvey(double Seconds,FVector WalkerLocation,bool bSeated)
{
    // The marked boarding lane is clear of the full turning circle. Yield to anyone walking into it.
    const FVector Offset=WalkerLocation/100.-Craft;
    const bool bTurning=Flight==EFlight::Parked || Flight==EFlight::TakingOff;
    bWaitingForWalker=!bSeated && Offset.Z>-2. && Offset.Z<18. &&
        (bTurning ? Offset.SizeSquared2D()<FMath::Square(49.) : FMath::Abs(Offset.X)<34. &&
         FMath::Abs(Offset.Y)<49.);
    if (Flight!=EFlight::Parked) return;
    SurveyClock=FMath::Min(SurveyClock+Seconds,BoardingSeconds);
    if (SurveyClock>=BoardingSeconds && !bWaitingForWalker)
    {
        SurveyLeg=ESurveyLeg::Outbound;
        SurveyClock=SurveySpeed=BuoyRange=0.;
        StartManeuver(EFlight::TakingOff);
        UE_LOG(LogTemp,Display,TEXT("%s survey %d dispatched from berth 01; %s."),
            bDeltaTree?TEXT("Delta Tree"):TEXT("Glacier Tongue"),SurveyTrips+1,bSeated?TEXT("passenger aboard"):TEXT("observer on deck"));
    }
}

void AAquilaBoardingBay::FlySurveyCourse(double Seconds)
{
    if (bWaitingForWalker) { SurveySpeed=0.; return; }
    if (SurveyLeg==ESurveyLeg::Sampling)
    {
        if (BuoyRange<=0.)
        {
            const FVector Sensor=ShuttleFrame->GetComponentTransform().TransformPosition({0,9200,1200});
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByChannel(Hit,Sensor,SurveyBuoy->GetComponentLocation(),ECC_Visibility,FlightQuery())
                || !Hit.GetComponent() || Hit.GetComponent()->GetAttachParent()!=SurveyBuoy) return;
            BuoyRange=FVector::Distance(Sensor,Hit.ImpactPoint)/100.;
        }
        SurveyClock+=Seconds;
        const double T=FMath::Clamp((SurveyClock-SampleSeconds)/TurnSeconds,0.,1.);
        CraftYaw=180.*T*T*(3.-2.*T);
        PoseShuttle();
        if (T>=1.)
        {
            bOutbound=false;
            SurveyLeg=ESurveyLeg::Inbound;
            SurveySpeed=0.;
        }
        return;
    }
    const double D=Craft.Y-HangarDoorY(), Goal=bOutbound?SurveyRange:-StandDepth;
    const double Remaining=FMath::Abs(Goal-D);
    const double Cruise=FMath::Lerp(24.,58.,FMath::SmoothStep(66.,245.,D));
    const double Desired=FMath::Min(Cruise,FMath::Sqrt(2.*10.*Remaining));
    SurveySpeed=FMath::FInterpConstantTo(SurveySpeed,Desired,Seconds,12.);
    double Next=D+(bOutbound?1.:-1.)*FMath::Min(Remaining,SurveySpeed*Seconds);
    // Hold the whole shuttle outside the sweep of the gate until every slat is overhead.
    if (DoorOpening<.999)
    {
        if (bOutbound && D<=-43.) Next=FMath::Min(Next,-43.);
        if (!bOutbound && D>=43.) Next=FMath::Max(Next,43.);
        if (FMath::IsNearlyEqual(Next,D,.00001) && Remaining>1.) SurveySpeed=0.;
    }
    const double A=FMath::Clamp((Next-ClimbStart)/(SurveyRange-ClimbStart),0.,1.);
    // Follow the same curved survey track in both directions. Its tangent joins the door centerline.
    const double X=23.*(1.-FMath::Cos(UE_TWO_PI*A));
    const double Slope=23.*UE_TWO_PI*FMath::Sin(UE_TWO_PI*A)/(SurveyRange-ClimbStart);
    const double PreviousYaw=CraftYaw;
    CraftYaw=(bOutbound?0.:180.)-FMath::RadiansToDegrees(FMath::Atan(Slope));
    if (!MoveShuttle({X,HangarDoorY()+Next,Hover+30.*A*A*(3.-2.*A)}))
    {
        CraftYaw=PreviousYaw;
        SurveySpeed=0.;
        PoseShuttle();
        return;
    }
    if (FMath::Abs(Next-Goal)>.001) return;
    SurveyClock=SurveySpeed=0.;
    if (bOutbound)
    {
        SurveyLeg=ESurveyLeg::Sampling;
        UE_LOG(LogTemp,Display,TEXT("%s survey %d on station, 480 m beyond the port sill."),
            bDeltaTree?TEXT("Delta Tree"):TEXT("Glacier Tongue"),SurveyTrips+1);
    }
    else StartManeuver(EFlight::Landing);
}

FVector AAquilaBoardingBay::SurveySeatPosition() const
{
    return ShuttleFrame->GetComponentTransform().TransformPosition((CabinFloor+FVector(0,0,1.48))*100.);
}

void AAquilaBoardingBay::PassengerCamera(FMinimalViewInfo& View,const FRotator& Look) const
{
    View.Location=SurveySeatPosition();
    View.Rotation=Look;
    View.FOV=78.;
}

FString AAquilaBoardingBay::SurveyHint(FVector WalkerLocation,bool bSeated) const
{
    if (bWaitingForWalker) return TEXT("Peregrine holding    /    Move clear of the flight lane");
    if (Flight==EFlight::Parked)
    {
        const TCHAR* Action=bSeated ? TEXT("F  Watch from deck") :
            CanBoardSurvey(WalkerLocation) ? TEXT("F  Take a window seat") : TEXT("Board at berth 01");
        return FString::Printf(TEXT("%s    /    Departure in %d s    /    %s"),
            SurveyTrips?TEXT("Survey complete    /    Ramp down"):TEXT("Berth 01    /    Boarding"),
            FMath::CeilToInt32(BoardingSeconds-SurveyClock),Action);
    }
    if (Flight==EFlight::TakingOff) return TEXT("Departing berth 01    /    Ramp stowing");
    if (Flight==EFlight::Landing) return TEXT("Landing at berth 01    /    Ramp lowering");
    if (SurveyLeg==ESurveyLeg::Sampling)
    {
        if (BuoyRange<=0.) return TEXT("Survey buoy    /    Acquiring signal");
        if (SurveyClock<SampleSeconds)
            return FString::Printf(TEXT("Sampling    /    Range %.1f m    /    Turn in %d s"),BuoyRange,
                FMath::CeilToInt32(SampleSeconds-SurveyClock));
        return FString::Printf(TEXT("Range recorded    /    Turning home    /    %d s"),
            FMath::CeilToInt32(SampleSeconds+TurnSeconds-SurveyClock));
    }
    if (SurveyLeg==ESurveyLeg::Inbound)
        return FString::Printf(TEXT("Returning to %s    /    Berth 01"),bDeltaTree?TEXT("Delta Tree"):TEXT("Glacier Tongue"));
    return TEXT("Outbound    /    Survey buoy");
}

void AAquilaBoardingBay::BuildSurveyFittings()
{
    // Mount the observation cabin above the hull crown. Only the slim corner posts cross eye height.
    auto SeatPart=[&](FVector At,FVector Size,EFinish Finish)
    { Part(CabinFloor+At,Size,Finish,false,FRotator::ZeroRotator,BoxShape,ShuttleFrame); };
    SeatPart({0,0,-.50},{6.,5.65,.92},GatePlate);
    SeatPart({0,-.20,2.72},{6.3,5.65,.16},Rib);
    SeatPart({0,0,0},{6.2,5.9,.25},Rib);
    SeatPart({0,2.67,.18},{6.24,.31,.38},GatePlate);
    SeatPart({0,2.48,.29},{5.80,.07,.07},Ice);
    for (double Side : {-1.,1.})
    {
        SeatPart({Side*3.,0,.30},{.24,5.6,.55},GatePlate);
        SeatPart({Side*3.,0,2.62},{.20,5.65,.14},Rib);
        for (double Along : {-2.80,2.48})
            SeatPart({Side*2.95,Along,1.39},{.17,.18,2.60},Rib);
    }
    // The backless seat and pedestal sit directly beneath the passenger, clear of the windows.
    SeatPart({0,0,.19},{.82,.70,.18},GatePlate);
    SeatPart({0,0,.37},{1.34,1.05,.18},Rib);

    const FVector Pad=SurveyBoardingPoint().GetLocation()/100.;
    for (double Side : {-1.,1.})
    {
        Part({Pad.X+Side*3.7,Pad.Y,.045},{.18,7.6,.04},Marking,false);
        Part({Pad.X,Pad.Y+Side*3.7,.045},{7.6,.18,.04},Marking,false);
    }
    SurveyBuoy=BridgeFrame(RootComponent,{18.,HangarDoorY()+SurveyRange+65.,50.4});
    auto Instrument=[&](FVector At,FVector Size,EFinish Finish,bool Solid=true,EShape Shape=BoxShape)
    { Part(At,Size,Finish,Solid,FRotator::ZeroRotator,Shape,SurveyBuoy); };
    Instrument({0,0,0},{5.,5.,7.8},Bulkhead,true,CylinderShape);
    for (double H : {-2.6,2.6})
        Instrument({0,0,H},{5.4,5.4,.4},Ice,false,CylinderShape);
    for (double Side : {-1.,1.})
    {
        Instrument({Side*6.8,0,0},{9.,.52,.65},Rib);
        Instrument({Side*9.7,0,0},{10.2,.62,4.8},GatePlate);
        for (int32 I=0; I<4; ++I)
            Instrument({Side*(6.0+2.45*I),-.36,0},{2.10,.12,4.10},Window,false);
        Instrument({Side*14.9,-.35,0},{.24,.19,3.8},Amber,false);
    }
    Instrument({0,0,5.7},{.35,.35,5.},Rib);
    Instrument({0,0,8.2},{1.2,1.2,1.2},Amber,false,OvalShape);
}
