#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"

namespace
{
constexpr double CrewPace=270.; // cm/s
constexpr double ArrivalRadius=40.;
}

void AAquilaBoardingWalker::AssignCrewWalk(bool bFromRamp)
{
    PrepareWalkingBody();
    bArrived=bCrossedLock=false;
    ManualFootsteps.Reset();
    // Store the route from destination back to its entrance. Steering consumes the last point.
    const double AisleEnd=(Bay->HangarDoorY()-186.)*100.;
    CrewWaypoints={{0.,IsDeltaTree()?-7200.:-1800.},{0.,AisleEnd}};
    if (bFromRamp)
    {
        const double RampFoot=Bay->BerthCenter().Y+5000.;
        CrewWaypoints.Append({{3800.,AisleEnd},{3800.,RampFoot},{0.,RampFoot}});
    }
    else CrewWaypoints.Add({Bay->SurveyBoardingPoint().GetLocation().X,AisleEnd});
    if (bManualWalk) ManualFootsteps.Add(GetActorLocation());
}

void AAquilaBoardingWalker::ToggleManualWalk()
{
    if (!HasSurveyFlight() || bAboardShuttle || bRiding || bExterior || SpectatorLook) return;
    bManualWalk=!bManualWalk;
    GetCharacterMovement()->StopMovementImmediately();
    if (bManualWalk) ManualFootsteps.Add(GetActorLocation());
}

void AAquilaBoardingWalker::TickCrewWalk(double Seconds)
{
    // Keep the robot on the ramp while its view loads. Manual control,
    // a different camera or a blocked lens must never strand an assignment.
    if (SurveyStartDeadline>0.)
    {
        if (!bManualWalk && !bExterior && !SpectatorLook && SurveyView==ESurveyView::Walking &&
            FPlatformTime::Seconds()<SurveyStartDeadline && !SurveyBodyDrawn()) return;
        SurveyStartDeadline=0.;
    }
    const FVector Here=GetActorLocation();
    if (bManualWalk)
    {
        // Retain the walked turns so handing control back cannot cut across a wall.
        if (ManualFootsteps.IsEmpty()) ManualFootsteps.Add(Here);
        if (FVector::DistSquared(Here,ManualFootsteps.Last())<FMath::Square(50.)) return;
        const int32 Last=ManualFootsteps.Num()-1;
        if (Last>0 && FVector::DotProduct((ManualFootsteps[Last]-ManualFootsteps[Last-1]).GetSafeNormal(),
                                            (Here-ManualFootsteps[Last]).GetSafeNormal())>.9999)
            ManualFootsteps[Last]=Here;
        else ManualFootsteps.Add(Here);
        return;
    }
    if (!GetCharacterMovement()->IsMovingOnGround()) return;
    const bool Returning=!ManualFootsteps.IsEmpty();
    if (!Returning && CrewWaypoints.IsEmpty()) return;
    if (Returning && FMath::Abs(ManualFootsteps.Last().Z-Here.Z)>1500. && InLift())
    {
        StartLiftRide();
        return;
    }
    const FVector2D Target=Returning ? FVector2D(ManualFootsteps.Last()) : CrewWaypoints.Last();
    const FVector2D To=Target-FVector2D(Here);
    if (To.SizeSquared()<=FMath::Square(ArrivalRadius))
    {
        if (Returning) ManualFootsteps.Pop(EAllowShrinking::No);
        else CrewWaypoints.Pop(EAllowShrinking::No);
        if (CrewWaypoints.IsEmpty() && ManualFootsteps.IsEmpty())
        {
            GetCharacterMovement()->StopMovementImmediately();
            UE_LOG(LogTemp,Display,TEXT("%s observer on duty at the %s."),IsDeltaTree()?TEXT("Delta Tree"):TEXT("Glacier Tongue"),
                IsDeltaTree()?TEXT("first branch junction"):TEXT("lift lobby"));
        }
        return;
    }
    const FVector Direction(To.GetSafeNormal(),0.);
    const double Yaw=FMath::FixedTurn(GetActorRotation().Yaw,Direction.Rotation().Yaw,240.*Seconds);
    Controller->SetControlRotation(FRotator(0.,Yaw,0.));
    AddMovementInput(Direction,CrewPace/GetCharacterMovement()->MaxWalkSpeed);
}

FString AAquilaBoardingWalker::CrewWalkHint() const
{
    if (bManualWalk) return Bay->CanBoardSurvey(GetActorLocation())
        ? TEXT("Remote drive    /    F  Board Peregrine") : TEXT("Remote drive");
    const TCHAR* Destination=IsDeltaTree()?TEXT("first branch junction"):TEXT("lift lobby");
    return FString(CrewWaypoints.IsEmpty() && ManualFootsteps.IsEmpty()
        ? TEXT("Robot on duty at the ") : TEXT("Robot heading to the "))+Destination;
}
