#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"

void AAquilaBoardingWalker::PrepareWalkingBody()
{
    if (GetMesh()->GetSkeletalMeshAsset()) return;
    const FString Folder=TEXT("/Engine/Tutorial/SubEditors/TutorialAssets/Character/");
    auto* Body=LoadObject<USkeletalMesh>(nullptr,*(Folder+TEXT("TutorialTPP.TutorialTPP")));
    WalkIdle=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Tutorial_Idle.Tutorial_Idle")));
    WalkStride=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Tutorial_Walk_Fwd.Tutorial_Walk_Fwd")));
    if (!ensure(Body && WalkIdle && WalkStride)) return;
    const FBox Bounds=Body->GetBounds().GetBox();
    const double Scale=175./Bounds.GetSize().Z;
    auto* ObserverMesh=GetMesh();
    ObserverMesh->SetSkeletalMeshAsset(Body);
    ObserverMesh->SetRelativeScale3D(FVector(Scale));
    ObserverMesh->SetRelativeLocationAndRotation(FVector(0.,0.,-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()-Scale*Bounds.Min.Z),
        FRotator(0.,-90.,0.));
    ObserverMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ObserverMesh->SetGenerateOverlapEvents(false);
    ObserverMesh->PlayAnimation(WalkIdle,true);
}

void AAquilaBoardingWalker::StartWalkingReview()
{
    SetShuttleSeat(false,true);
    ToggleWalkingCamera();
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
    SurveyView=ESurveyView::Walking;
}

void AAquilaBoardingWalker::UpdateWalkingBody()
{
    if (bAboardShuttle || !GetMesh()->IsVisible()) return;
    auto* Current=GetMesh()->GetSingleNodeInstance();
    const double Speed=GetVelocity().Size2D();
    auto* Pose=Speed>8. ? WalkStride.Get() : WalkIdle.Get();
    if (!Current || Current->GetCurrentAsset()!=Pose)
        GetMesh()->PlayAnimation(Pose,true);
    GetMesh()->SetPlayRate(Speed>8. ? FMath::Clamp(Speed/155.,.65,2.1) : 1.);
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
    const double Range=Contact ? FMath::Max(0.,double(Hit.Distance)-2.) : WalkRange;
    View.Location=Focus+Back*Range;
    View.Rotation=WalkLook;
    View.FOV=66.;
    GetMesh()->SetVisibility(Range>48.);
}
