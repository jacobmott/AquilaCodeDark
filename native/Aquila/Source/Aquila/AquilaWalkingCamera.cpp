#include "AquilaBoarding.h"
#include "AquilaDeckRobot.h"
#include "AquilaTune.h"
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "Materials/MaterialInstanceDynamic.h"

void AAquilaBoardingWalker::PrepareWalkingBody()
{
    RobotLast=GetActorLocation();
    if (!RobotParts.IsEmpty()) return;
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_Hull.M_Hull"));
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_Glow.M_Glow"));
    if (!ensure(Cube && Paint && Glow)) return;
    TMap<int32,UMaterialInstanceDynamic*> Finishes;
    auto Coat=[&](int32 Kind,FLinearColor Tint,bool Lit=false)
    {
        auto* M=UMaterialInstanceDynamic::Create(Lit ? Glow : Paint,this);
        M->SetVectorParameterValue(TEXT("Color"),Tint);
        if (Lit) M->SetScalarParameterValue(TEXT("Glow"),1.6f);
        Finishes.Add(Kind,M);
    };
    Coat(AquilaOrbitArt::Slate,{.026f,.049f,.089f});
    Coat(AquilaOrbitArt::Steel,{.22f,.30f,.38f});
    Coat(AquilaOrbitArt::Alloy,{.50f,.59f,.68f});
    Coat(AquilaOrbitArt::Ice,{.08f,.46f,.96f},true);
    Coat(AquilaOrbitArt::Amber,{2.9f,1.28f,.08f},true);
    Coat(AquilaOrbitArt::White,{3.f,2.6f,2.f},true);
    Coat(AquilaOrbitArt::Mint,{.1f,1.9f,.61f},true);

    // The capsule still owns navigation. Allocate the shell once, including its rotating wheel segments.
    AquilaDeckRobot::Draw([&](int32 Kind,FVector,FVector,FQuat)
    {
        auto* Piece=NewObject<UStaticMeshComponent>(this);
        Piece->SetupAttachment(GetCapsuleComponent());
        Piece->SetStaticMesh(Cube);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetGenerateOverlapEvents(false);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetMaterial(0,Finishes.FindChecked(Kind));
        RobotParts.Add(Piece);
    },0.,0.,false);
    MoveSurveyRobot(0.,0.);
    for (auto& Piece : RobotParts) Piece->RegisterComponent();
}

void AAquilaBoardingWalker::ShowSurveyRobot(bool bShow)
{
    if (RobotParts.IsEmpty() || RobotParts[0]->IsVisible()==bShow) return;
    for (auto& Piece : RobotParts) Piece->SetVisibility(bShow);
}

void AAquilaBoardingWalker::MoveSurveyRobot(double DistanceCm,double Gaze)
{
    // Integrate actual deck travel. A wheel at rest holds its last angle.
    RobotPhase=FMath::Fmod(RobotPhase+DistanceCm/13.,2.*UE_DOUBLE_PI);
    RobotGaze=FMath::Clamp(Gaze,-28.,28.);
    const FVector Floor(0.,0.,-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight());
    int32 Index=0;
    AquilaDeckRobot::Draw([&](int32,FVector Center,FVector Size,FQuat Turn)
    {
        const FTransform Pose(Turn,Floor+Center*100.,Size);
        auto* Piece=RobotParts[Index++].Get();
        if (!Pose.Equals(Piece->GetRelativeTransform(),.00001)) Piece->SetRelativeTransform(Pose);
    },RobotGaze,RobotPhase,false);
    check(Index==RobotParts.Num());
}

void AAquilaBoardingWalker::UpdateWalkingBody(float Seconds)
{
    const FVector Here=GetActorLocation();
    const FVector Travel=Here-RobotLast;
    RobotLast=Here;
    if (bAboardShuttle || bRiding || RobotParts.IsEmpty() || !RobotParts[0]->IsVisible()) return;
    const double Distance=Travel.Size2D();
    const double Ahead=FVector::DotProduct(Travel,GetActorForwardVector());
    const double Across=FVector::DotProduct(Travel,GetActorRightVector());
    // Rolling backward should not flip the sensor between the two yaw stops.
    double Bearing=Distance>.01 ? FMath::RadiansToDegrees(FMath::Atan2(Across,FMath::Abs(Ahead))) : 0.;
    const double Preview=AquilaTune::Get(AquilaTune::MoveRobotLead);
    if (Preview>0. && !bManualWalk && ManualFootsteps.IsEmpty() && CrewWaypoints.Num()>1)
    {
        const FVector2D Corner=CrewWaypoints.Last();
        // Crew walk consumes a waypoint 40 cm from its center.
        const double Anticipation=1.-FMath::SmoothStep(40.,40.+Preview,(Corner-FVector2D(Here)).Size());
        const FVector Exit(CrewWaypoints[CrewWaypoints.Num()-2]-Corner,0.);
        const double Next=FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw,Exit.Rotation().Yaw);
        Bearing=FMath::Lerp(Bearing,FMath::Clamp(Next,-28.,28.),Anticipation);
    }
    const double Target=FMath::Clamp(Bearing,-28.,28.);
    const double Rate=AquilaTune::Get(AquilaTune::MoveRobotResponse);
    const double Gaze=FMath::IsNearlyEqual(RobotGaze,Target,.01) ? Target :
        FMath::Lerp(RobotGaze,Target,1.-FMath::Exp(-Rate*Seconds));
    if (Distance>.001 || RobotGaze!=Gaze)
        MoveSurveyRobot(Ahead,Gaze);
}

#if WITH_DEV_AUTOMATION_TESTS
bool AAquilaBoardingWalker::SurveyRobotReady(bool bVisible) const
{
    if (RobotParts.Num()<2) return false;
    for (const auto& Piece : RobotParts)
    {
        if (!IsValid(Piece.Get()) || !Piece->IsRegistered() || Piece->GetAttachParent()!=GetCapsuleComponent() ||
            !Piece->GetStaticMesh() || !Piece->GetMaterial(0) || Piece->IsVisible()!=bVisible ||
            Piece->GetCollisionEnabled()!=ECollisionEnabled::NoCollision || Piece->GetGenerateOverlapEvents()) return false;
    }
    return true;
}

bool AAquilaBoardingWalker::CheckSurveyRobot()
{
    PrepareWalkingBody();
    if (!SurveyRobotReady()) return false;
    const int32 Count=RobotParts.Num();
    const auto Chassis=RobotParts[0]->GetRelativeTransform();
    const auto Wheel=RobotParts[1]->GetRelativeTransform();
    const auto Sensor=RobotParts.Last()->GetRelativeTransform();
    MoveSurveyRobot(13.,0.);
    const auto Turned=RobotParts[1]->GetRelativeTransform();
    const double Roll=Wheel.GetRotation().AngularDistance(Turned.GetRotation());
    if (!Chassis.Equals(RobotParts[0]->GetRelativeTransform()) || !FMath::IsNearlyEqual(Roll,1.,.0001)) return false;
    MoveSurveyRobot(0.,35.);
    const double Pan=Sensor.GetRotation().AngularDistance(RobotParts.Last()->GetRelativeTransform().GetRotation());
    if (!Turned.Equals(RobotParts[1]->GetRelativeTransform()) || !FMath::IsNearlyEqual(Pan,FMath::DegreesToRadians(28.),.0001))
        return false;
    ShowSurveyRobot(false);
    const bool Hidden=SurveyRobotReady(false);
    PrepareWalkingBody();
    ShowSurveyRobot(true);
    return Hidden && RobotParts.Num()==Count && SurveyRobotReady();
}
#endif

bool AAquilaBoardingWalker::SurveyBodyDrawn() const
{
    int32 Visible=0;
    for (const auto& Piece : RobotParts)
    {
        if (Piece->IsPSOPrecaching() || !Piece->GetSceneProxy()) return false;
        if (Piece->GetLastRenderTimeOnScreen()>0.f) ++Visible;
    }
    return Visible>=4;
}

void AAquilaBoardingWalker::StartWalkingReview()
{
    SetShuttleSeat(false,true);
    ToggleWalkingCamera();
    // A cold renderer may still be preparing the room and the unit.
    SurveyStartDeadline=FPlatformTime::Seconds()+8.;
    UE_LOG(LogTemp,Display,TEXT("Walking camera ready on %s at Peregrine's ramp."),IsDeltaTree()?TEXT("Delta Tree"):TEXT("Glacier Tongue"));
}

void AAquilaBoardingWalker::ToggleWalkingCamera()
{
    if (!HasSurveyFlight() || bAboardShuttle || SpectatorLook || bExterior) return;
    if (SurveyView==ESurveyView::Walking)
    {
        SurveyView=ESurveyView::Personal;
        DeckLook=FRotator(0.,GetActorRotation().Yaw,0.);
        return;
    }
    PrepareWalkingBody();
    ParkedCameraTarget=nullptr;
    LastOutsideEye.Reset();
    LastHangarEye.Reset();
    WalkClearance={};
    SurveyView=ESurveyView::Walking;
}

void AAquilaBoardingWalker::CalcWalkingCamera(FMinimalViewInfo& View)
{
    // Keep the whole near plane in the walkable room. Shorten only the rendered distance at a surface.
    const FVector Focus=GetActorLocation()+FVector(0.,0.,37.);
    const FVector Back=-WalkLook.Vector();
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(WalkingCamera),false,this);
    FHitResult Hit;
    const bool Contact=GetWorld()->SweepSingleByChannel(Hit,Focus,Focus+Back*WalkRange,FQuat::Identity,
        ECC_Camera,FCollisionShape::MakeSphere(22.),Query);
    const double Safe=Contact ? FMath::Max(0.,double(Hit.Distance)-2.)/WalkRange : 1.;
    const double Range=WalkRange*WalkClearance.Resolve(Safe,GetWorld()->GetTimeSeconds());
    View.Location=Focus+Back*Range;
    View.Rotation=WalkLook;
    View.FOV=66.;
    // Avoid flicker when a wall leaves the lens on the edge of the shell.
    const bool Showing=!RobotParts.IsEmpty() && RobotParts[0]->IsVisible();
    ShowSurveyRobot(!bAboardShuttle && Range>(Showing ? 48. : 56.));
}
