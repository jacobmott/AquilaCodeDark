#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "SAquilaMouseLook.h"
#include "Camera/CameraTypes.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"

namespace
{
constexpr double SurveyPitchLimit=85.;
constexpr double SurveyRangeMetres=3000.;
const FRotator DefaultShuttleOrbit(-17.,118.,0.);
}

void AAquilaBoardingWalker::ResetSurveyCameras()
{
    LeaveSpectator();
    ParkedCameraTarget=nullptr;
    SpectatorSpeed=60.;
    SurveyView=ESurveyView::Personal;
    SeatLook=DeckLook=FRotator::ZeroRotator;
    FMinimalViewInfo Overview;
    Bay->HangarOverview(Overview);
    GalleryLook=Overview.Rotation;
    FollowLook=DefaultShuttleOrbit;
    SeatFov=78.;
    DeckFov=GalleryFov=82.;
    FollowRange=100.;
    SetOrbitFrame(false);
}

void AAquilaBoardingWalker::CycleSurveyView()
{
    if (bRiding) return;
    switch (SurveyView)
    {
    case ESurveyView::Personal:
        SurveyView=!bAboardShuttle && Bay->OnHangarDeck(GetActorLocation()) ? ESurveyView::Hangar : ESurveyView::Shuttle;
        break;
    case ESurveyView::Hangar: SurveyView=ESurveyView::Shuttle; break;
    case ESurveyView::Shuttle: SurveyView=ESurveyView::Personal; ParkedCameraTarget=nullptr; break;
    }
    GetCharacterMovement()->StopMovementImmediately();
}

bool AAquilaBoardingWalker::ReadSurveyTurn(APlayerController& PC,double Seconds,double MouseX,double MouseY)
{
    constexpr double MouseLook=4.;
    constexpr double KeySpeed=120.;
    const auto KeyTurn=[&](FKey Positive,FKey Negative)
    {
        return KeySpeed*Seconds*(int32(PC.IsInputKeyDown(Positive))-int32(PC.IsInputKeyDown(Negative)));
    };
    const double Yaw=MouseX*MouseLook+KeyTurn(EKeys::Right,EKeys::Left);
    const double Pitch=MouseY*MouseLook+KeyTurn(EKeys::Up,EKeys::Down);
    if (SpectatorLook)
    {
        // Slate owns mouse drags in this view. Read only the keyboard axes here.
        SpectatorRotation.Yaw=FRotator::NormalizeAxis(SpectatorRotation.Yaw+KeyTurn(EKeys::Right,EKeys::Left));
        SpectatorRotation.Pitch=FMath::Clamp(SpectatorRotation.Pitch+KeyTurn(EKeys::Up,EKeys::Down),-SurveyPitchLimit,SurveyPitchLimit);
        MoveSpectator(PC,Seconds);
        return true;
    }
    if (bExterior)
    {
        OrbitYaw=FRotator::NormalizeAxis(OrbitYaw-Yaw);
        OrbitPitch=FMath::Clamp(OrbitPitch+Pitch,-SurveyPitchLimit,SurveyPitchLimit);
        return true;
    }
    const bool Orbit=SurveyView==ESurveyView::Shuttle;
    FRotator* Look=&DeckLook;
    if (Orbit) Look=&FollowLook;
    else if (SurveyView==ESurveyView::Hangar) Look=&GalleryLook;
    else if (bAboardShuttle) Look=&SeatLook;
    // Heading wraps around world up, independent of elevation, even at the tilt limits.
    Look->Yaw=FRotator::NormalizeAxis(Look->Yaw+(Orbit?-Yaw:Yaw));
    Look->Pitch=FMath::Clamp(Look->Pitch+(Orbit?-Pitch:Pitch),-SurveyPitchLimit,SurveyPitchLimit);
    return Look!=&DeckLook;
}

void AAquilaBoardingWalker::ZoomCamera(double Factor)
{
    if (SpectatorLook) return;
    if (bExterior)
    {
        const double Nearest=bDroneView ? 2300. : bDockFocus ? 4500. : 15500.;
        const double Farthest=HasSurveyFlight() ? SurveyRangeMetres*100./(bDockFocus ? 1. : Bay->HullScale()) : 105000.;
        OrbitRadius=FMath::Clamp(OrbitRadius*Factor,Nearest,Farthest);
        return;
    }
    if (!HasSurveyFlight()) return;
    if (SurveyView==ESurveyView::Shuttle)
    {
        FollowRange=FMath::Clamp(FollowRange*Factor,48.,SurveyRangeMetres);
        return;
    }
    double& Fov=SurveyView==ESurveyView::Hangar ? GalleryFov : bAboardShuttle ? SeatFov : DeckFov;
    Fov=FMath::Clamp(Fov*Factor,32.,95.);
}

void AAquilaBoardingWalker::CenterCamera()
{
    if (!HasSurveyFlight() || SpectatorLook) return;
    if (bExterior)
    {
        if (!bDroneView) SetOrbitFrame(bDockFocus);
        return;
    }
    switch (SurveyView)
    {
    case ESurveyView::Shuttle: FollowLook=DefaultShuttleOrbit; FollowRange=100.; break;
    case ESurveyView::Hangar:
    {
        FMinimalViewInfo Overview;
        Bay->HangarOverview(Overview);
        GalleryLook=Overview.Rotation;
        GalleryFov=82.;
        break;
    }
    case ESurveyView::Personal:
        if (bAboardShuttle) { SeatLook=FRotator::ZeroRotator; SeatFov=78.; }
        else if (Controller)
        {
            DeckFov=82.;
            const FVector ToStand=Bay->BerthCenter()-GetActorLocation();
            const double Yaw=Bay->OnHangarDeck(GetActorLocation()) && ToStand.SizeSquared2D()>100. ?
                ToStand.Rotation().Yaw : Controller->GetControlRotation().Yaw;
            Controller->SetControlRotation(FRotator(0,Yaw,0));
            DeckLook=FRotator(0,Yaw,0);
        }
        break;
    }
}

bool AAquilaBoardingWalker::CalcSurveyCamera(FMinimalViewInfo& View) const
{
    switch (SurveyView)
    {
    case ESurveyView::Shuttle:
        Bay->SurveyOrbit(View,FollowLook,FollowRange,ParkedCameraTarget);
        return true;
    case ESurveyView::Hangar:
        Bay->HangarOverview(View);
        View.Rotation=GalleryLook;
        View.FOV=GalleryFov;
        return true;
    case ESurveyView::Personal:
        if (!bAboardShuttle) return false;
        Bay->PassengerCamera(View,SeatLook);
        View.FOV=SeatFov;
        return true;
    }
    return false;
}

FVector AAquilaBoardingBay::SurveyOrbitFocus(const USceneComponent* Target) const
{
    return (Target ? Target : ShuttleFrame.Get())->GetComponentTransform().TransformPosition(FVector(0,6100,800));
}

void AAquilaBoardingBay::SurveyOrbit(FMinimalViewInfo& View,const FRotator& Look,double Distance,const USceneComponent* Target) const
{
    // Start above the shuttle roof. Keep the requested lateral view when a low ceiling limits camera height.
    const auto* Frame=Target ? Target : ShuttleFrame.Get();
    const FTransform& Transform=Frame->GetComponentTransform();
    const FVector Pivot=Transform.TransformPosition(FVector(0,6100,1750));
    const FVector Focus=SurveyOrbitFocus(Frame);
    const FRotator Aim(Look.Pitch,Frame->GetComponentRotation().Yaw+Look.Yaw,0.);
    FVector Eye=Focus-Aim.Vector()*Distance*100.;
    const auto Probe=FCollisionShape::MakeSphere(80.f);
    const auto Query=FlightQuery(Frame);
    FHitResult Hit;
    constexpr double SurfaceClearanceCm=25.;
    if (GetWorld()->SweepSingleByChannel(Hit,Pivot,FVector(Pivot.X,Pivot.Y,Eye.Z),FQuat::Identity,ECC_Visibility,Probe,Query))
        Eye.Z=Hit.Location.Z+FMath::Sign(Pivot.Z-Eye.Z)*SurfaceClearanceCm;
    if (GetWorld()->SweepSingleByChannel(Hit,Pivot,Eye,FQuat::Identity,ECC_Visibility,Probe,Query))
        Eye=Pivot+(Eye-Pivot).GetSafeNormal()*FMath::Max(0.,static_cast<double>(Hit.Distance)-SurfaceClearanceCm);
    View.Location=Eye;
    // A ceiling can shorten the orbit. Preserve the requested heading when close to the roof.
    View.Rotation=FRotator(FMath::Clamp((Focus-Eye).Rotation().Pitch,-SurveyPitchLimit,SurveyPitchLimit),Aim.Yaw,0.);
    View.FOV=70.;
}

FString AAquilaBoardingWalker::SurveyRangeLabel(FVector Eye) const
{
    if (!HasSurveyFlight() || SpectatorLook || (!bExterior && SurveyView!=ESurveyView::Shuttle)) return {};
    const FVector Focus=!bExterior ? Bay->SurveyOrbitFocus(ParkedCameraTarget) : bDockFocus ?
        FVector(0,Bay->HangarDoorY(),15.)*100. : Bay->HullViewCenter();
    const double Metres=FVector::Dist(Eye,Focus)/100.;
    return Metres>=999.5 ? FString::Printf(TEXT("Orbit  /  %.2f km"),Metres/1000.) : FString::Printf(TEXT("Orbit  /  %.0f m"),Metres);
}

FString AAquilaBoardingWalker::SurveyCameraControls() const
{
    if (SpectatorLook) return FString::Printf(TEXT("WASD  Fly    R / F  Rise / fall    Right-drag or arrows  Look    Shift  Fast    Wheel  Speed  %.0f m/s"),SpectatorSpeed);
    FString Help=(bExterior || SurveyView==ESurveyView::Shuttle) ? TEXT("Mouse or arrows  Orbit") : TEXT("Mouse or arrows  Look");
    Help+=TEXT("    Wheel  Zoom    C  Center    G  Detach    ");
    if (bExterior) return Help+TEXT("V  Ship / doors    Tab  Return");
    if (SurveyView==ESurveyView::Shuttle) Help+=bAboardShuttle ? TEXT("V  Window seat") : TEXT("V  Back to your spot");
    else if (SurveyView==ESurveyView::Hangar || bAboardShuttle) Help+=TEXT("V  Orbit Peregrine");
    else if (Bay->OnHangarDeck(GetActorLocation())) Help+=TEXT("WASD  Walk    V  Hangar overlook");
    else Help+=TEXT("WASD  Walk    V  Orbit Peregrine");
    return Help+TEXT("    Tab  Carrier    R  Restart");
}

void AAquilaBoardingWalker::ToggleSpectator()
{
    if (SpectatorLook) { LeaveSpectator(); return; }
    auto* PC=Cast<APlayerController>(Controller);
    auto* Viewport=GetWorld()->GetGameViewport();
    if (!HasSurveyFlight() || !PC || !Viewport) return;
    FMinimalViewInfo View;
    CalcCamera(0.f,View);
    SpectatorEye=View.Location;
    SpectatorRotation=View.Rotation;
    SpectatorFov=View.FOV;
    GetCharacterMovement()->StopMovementImmediately();
    SAssignNew(SpectatorLook,SAquilaMouseLook)
        .OnDrag_UObject(this,&AAquilaBoardingWalker::DragSpectator)
        .OnPick_UObject(this,&AAquilaBoardingWalker::PickSpectatorShip)
        .OnZoom_UObject(this,&AAquilaBoardingWalker::ChangeSpectatorSpeed);
    Viewport->AddViewportWidgetContent(SpectatorLook.ToSharedRef(),10);
    if (!bOffscreen)
    {
        FInputModeGameAndUI Input;
        Input.SetHideCursorDuringCapture(false);
        Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(Input);
        PC->bShowMouseCursor=true;
    }
}

void AAquilaBoardingWalker::LeaveSpectator()
{
    if (!SpectatorLook) return;
    if (auto* Viewport=GetWorld()->GetGameViewport()) Viewport->RemoveViewportWidgetContent(SpectatorLook.ToSharedRef());
    SpectatorLook.Reset();
    bCaptured=false;
}

void AAquilaBoardingWalker::EndPlay(const EEndPlayReason::Type Reason)
{
    LeaveSpectator();
    Super::EndPlay(Reason);
}

void AAquilaBoardingWalker::FollowPeregrine()
{
    if (!HasSurveyFlight()) return;
    LeaveSpectator();
    bExterior=false;
    SurveyView=ESurveyView::Shuttle;
    ParkedCameraTarget=nullptr;
    GetCharacterMovement()->StopMovementImmediately();
}

void AAquilaBoardingWalker::DragSpectator(FVector2D Delta,FKey Button)
{
    SpectatorRotation.Yaw=FRotator::NormalizeAxis(SpectatorRotation.Yaw+Delta.X*.375);
    SpectatorRotation.Pitch=FMath::Clamp(SpectatorRotation.Pitch-Delta.Y*.3,-SurveyPitchLimit,SurveyPitchLimit);
}

void AAquilaBoardingWalker::ChangeSpectatorSpeed(float Steps)
{
    SpectatorSpeed=FMath::Clamp(SpectatorSpeed*FMath::Pow(1.3,double(Steps)),2.,1000.);
}

void AAquilaBoardingWalker::MoveSpectator(APlayerController& PC,double Seconds)
{
    const auto Axis=[&PC](FKey Positive,FKey Negative)
    { return int32(PC.IsInputKeyDown(Positive))-int32(PC.IsInputKeyDown(Negative)); };
    const FVector Flight=SpectatorRotation.RotateVector(FVector(Axis(EKeys::W,EKeys::S),Axis(EKeys::D,EKeys::A),0.))
        +FVector::UpVector*Axis(EKeys::R,EKeys::F);
    const bool Fast=PC.IsInputKeyDown(EKeys::LeftShift) || PC.IsInputKeyDown(EKeys::RightShift);
    SpectatorEye+=Flight.GetClampedToMaxSize(1.)*SpectatorSpeed*100.*Seconds*(Fast ? 4. : 1.);
}

USceneComponent* AAquilaBoardingBay::PickSurveyShip(FVector Start,FVector Direction) const
{
    // Trace to the far side of the fleet even after a long free flight.
    const FVector Hull=HullViewCenter();
    const double Reach=FVector::Dist(Start,Hull)+FVector::Dist(FlightPosition(),Hull)+HullLengthMetres()*200.;
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Direction*Reach,ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(SurveyShipPick),true,GetOwner()))) return nullptr;
    const auto* Part=Hit.GetComponent();
    if (!Part || Hit.GetActor()!=this || !Part->IsVisible()) return nullptr;
    if (Part->IsAttachedTo(ShuttleFrame)) return ShuttleFrame;
    for (const auto& Frame : StoredShips)
        if (Part->IsAttachedTo(Frame)) return Frame;
    if (Part->IsAttachedTo(HullFrame)) return GetRootComponent();
    for (const auto& Door : DoorSlats)
        if (Part->IsAttachedTo(Door)) return GetRootComponent();
    return nullptr;
}

void AAquilaBoardingWalker::PickSpectatorShip(FVector2D ViewUV)
{
    auto* PC=Cast<APlayerController>(Controller);
    if (!SpectatorLook || !PC) return;
    int32 Width,Height;
    PC->GetViewportSize(Width,Height);
    FVector Start,Direction;
    if (!PC->DeprojectScreenPositionToWorld(ViewUV.X*Width,ViewUV.Y*Height,Start,Direction)) return;
    auto* Target=Bay->PickSurveyShip(Start,Direction);
    if (!Target) return;
    if (Target==Bay->GetRootComponent()) { ToggleExterior(); return; }
    FollowPeregrine();
    if (Target!=Bay->ActiveSurveyCraft()) ParkedCameraTarget=Target;
    CenterCamera();
}
