#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "AquilaTune.h"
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

double TiltDetachedView(double Pitch,double Delta)
{
    // Detaching at a pole preserves that exact view. Input can always tilt back toward level.
    return FMath::Clamp(Pitch+Delta,FMath::Min(-SurveyPitchLimit,Pitch),FMath::Max(SurveyPitchLimit,Pitch));
}

FRotator InitialShuttleOrbit(const USceneComponent& Craft)
{
    // Use the hull for the opening composition only. The player owns this world heading afterwards.
    return FRotator(-17.,FRotator::NormalizeAxis(Craft.GetComponentRotation().Yaw+118.),0.);
}

FRotator FaceOrbitFocus(const FRotator& Look,const FVector& Focus,const FVector& Eye)
{
    const FVector Direction=(Focus-Eye).GetSafeNormal();
    if (Look.Vector().Equals(Direction,1.e-8)) return Look;
    FRotator Facing=Direction.Rotation();
    if (FMath::Abs(Look.Pitch)>90.)
    {
        Facing.Pitch=FRotator::NormalizeAxis(180.-Facing.Pitch);
        Facing.Yaw=FRotator::NormalizeAxis(Facing.Yaw+180.);
    }
    if (Direction.SizeSquared2D()<1.e-12) Facing.Yaw=Look.Yaw;
    Facing.Roll=Look.Roll;
    return Facing;
}
}

bool AAquilaBoardingWalker::UsesFullShuttleOrbit() const
{
    return !bUprightOrbitComparison && SurveyView==ESurveyView::Shuttle && !bExterior && !ParkedCameraTarget;
}

void AAquilaBoardingWalker::ResetSurveyCameras()
{
    LastOutsideEye.Reset();
    LastHangarEye.Reset();
    LastOrbitRetreat=FVector::ZeroVector;
    LeaveSpectator();
    ParkedCameraTarget=nullptr;
    SpectatorSpeed=60.;
    SurveyView=ESurveyView::Personal;
    SeatLook=Bay->ActiveSurveyCraft()->GetRightVector().Rotation();
    DeckLook=FRotator::ZeroRotator;
    FMinimalViewInfo Overview;
    Bay->HangarOverview(Overview);
    GalleryLook=Overview.Rotation;
    FollowLook=InitialShuttleOrbit(*Bay->ActiveSurveyCraft());
    FullOrbitLook=FollowLook;
    SeatFov=78.;
    DeckFov=GalleryFov=82.;
    FollowRange=100.;
    WalkRange=420.;
    SetOrbitFrame(false);
}

void AAquilaBoardingWalker::CycleSurveyView()
{
    if (bRiding) return;
    LastOutsideEye.Reset();
    LastHangarEye.Reset();
    switch (SurveyView)
    {
    case ESurveyView::Walking:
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
    const double MouseYaw=MouseX*MouseLook;
    const double MousePitch=MouseY*MouseLook;
    const double KeyYaw=KeyTurn(EKeys::Right,EKeys::Left);
    const double KeyPitch=KeyTurn(EKeys::Up,EKeys::Down);
    const double Yaw=MouseYaw+KeyYaw;
    const double Pitch=MousePitch+KeyPitch;
    if (SpectatorLook)
    {
        // Slate owns mouse drags in this view. Read only the keyboard axes here.
        SpectatorRotation.Yaw=FRotator::NormalizeAxis(SpectatorRotation.Yaw+KeyYaw);
        SpectatorRotation.Pitch=TiltDetachedView(SpectatorRotation.Pitch,KeyPitch);
        MoveSpectator(PC,Seconds);
        return true;
    }
    if (bExterior)
    {
        OrbitYaw=FRotator::NormalizeAxis(OrbitYaw-Yaw);
        OrbitPitch=FMath::Clamp(OrbitPitch+Pitch,-SurveyPitchLimit,SurveyPitchLimit);
        return true;
    }
    if (SurveyView==ESurveyView::Walking)
    {
        WalkLook.Yaw=FRotator::NormalizeAxis(WalkLook.Yaw+MouseYaw-KeyYaw);
        WalkLook.Pitch=FMath::Clamp(WalkLook.Pitch+MousePitch-KeyPitch,-78.,72.);
        return false; // Continue through the normal walking movement tick.
    }
    if (SurveyView==ESurveyView::Shuttle)
    {
        const bool Full=UsesFullShuttleOrbit();
        FRotator& Look=Full ? FullOrbitLook : FollowLook;
        if (Yaw==0. && Pitch==0.) return true;
        const FVector Focus=Bay->SurveyOrbitFocus(ParkedCameraTarget);
        FMinimalViewInfo View;
        CalcSurveyCamera(View);
        if (!LastOutsideEye.IsSet())
        {
            Look.Yaw=FRotator::NormalizeAxis(Look.Yaw-Yaw);
            Look.Pitch=Full ? FRotator::NormalizeAxis(Look.Pitch-Pitch) : FMath::Clamp(Look.Pitch-Pitch,-SurveyPitchLimit,SurveyPitchLimit);
            return true;
        }
        const double Radius=FVector::Dist(View.Location,Focus);
        const double Tilt=Full ? -Pitch : FMath::Clamp(View.Rotation.Pitch-Pitch,-SurveyPitchLimit,SurveyPitchLimit)-View.Rotation.Pitch;
        Look=Bay->TurnOutsideOrbit(Focus,View.Rotation,Radius,-Yaw,Tilt);
        LastOutsideEye=Focus-Look.Vector()*Radius;
        const FVector Back=View.Location-*LastOutsideEye;
        if (Back.SizeSquared()>1.) LastOrbitRetreat=Back.GetSafeNormal();
        return true;
    }
    FRotator* Look=&DeckLook;
    if (SurveyView==ESurveyView::Hangar) Look=&GalleryLook;
    else if (bAboardShuttle) Look=&SeatLook;
    // Heading wraps around world up, independent of elevation, even at the tilt limits.
    Look->Yaw=FRotator::NormalizeAxis(Look->Yaw+Yaw);
    Look->Pitch=FMath::Clamp(Look->Pitch+Pitch,-SurveyPitchLimit,SurveyPitchLimit);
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
    if (SurveyView==ESurveyView::Walking)
    {
        WalkRange=FMath::Clamp(WalkRange*Factor,150.,1000.);
        // Explicit zoom takes precedence over any old obstruction recovery.
        WalkClearance={};
        return;
    }
    if (SurveyView==ESurveyView::Shuttle)
    {
        const double Requested=FMath::Clamp(FollowRange*Factor,48.,SurveyRangeMetres);
        const FVector Focus=Bay->SurveyOrbitFocus(ParkedCameraTarget);
        FMinimalViewInfo View;
        CalcSurveyCamera(View);
        if (!LastOutsideEye.IsSet()) FollowRange=Requested;
        else
        {
            const FVector Eye=Bay->ZoomOutsideOrbit(Focus,View.Location,Requested*100.,LastOrbitRetreat);
            auto& Look=UsesFullShuttleOrbit() ? FullOrbitLook : FollowLook;
            Look=FaceOrbitFocus(View.Rotation,Focus,Eye);
            const double Reached=FVector::Dist(Focus,Eye)/100.;
            FollowRange=FMath::IsNearlyEqual(Reached,Requested,1.e-6) ? Requested : FMath::Clamp(Reached,48.,SurveyRangeMetres);
            LastOutsideEye=Eye;
        }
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
        if (!bDroneView) SetOrbitFrame(bDockFocus,false);
        return;
    }
    switch (SurveyView)
    {
    case ESurveyView::Walking:
        WalkLook=FRotator(-12.,GetActorRotation().Yaw,0.);
        WalkClearance={};
        break;
    case ESurveyView::Shuttle:
        LastOutsideEye.Reset();
        LastHangarEye.Reset();
        if (UsesFullShuttleOrbit())
            FullOrbitLook=FRotator(0.,Bay->ActiveSurveyCraft()->GetRightVector().Rotation().Yaw,0.);
        else
            FollowLook=InitialShuttleOrbit(ParkedCameraTarget ? *ParkedCameraTarget : *Bay->ActiveSurveyCraft());
        break;
    case ESurveyView::Hangar:
    {
        FMinimalViewInfo Overview;
        Bay->HangarOverview(Overview);
        GalleryLook=Overview.Rotation;
        break;
    }
    case ESurveyView::Personal:
        if (bAboardShuttle) SeatLook=Bay->ActiveSurveyCraft()->GetRightVector().Rotation();
        else if (Controller)
        {
            const FVector ToStand=Bay->BerthCenter()-GetActorLocation();
            const double Yaw=Bay->OnHangarDeck(GetActorLocation()) && ToStand.SizeSquared2D()>100. ?
                ToStand.Rotation().Yaw : Controller->GetControlRotation().Yaw;
            Controller->SetControlRotation(FRotator(0,Yaw,0));
            DeckLook=FRotator(0,Yaw,0);
        }
        break;
    }
}

bool AAquilaBoardingWalker::CalcSurveyCamera(FMinimalViewInfo& View)
{
    switch (SurveyView)
    {
    case ESurveyView::Walking:
        CalcWalkingCamera(View);
        return true;
    case ESurveyView::Shuttle:
    {
        const FVector Focus=Bay->SurveyOrbitFocus(ParkedCameraTarget);
        auto& Look=UsesFullShuttleOrbit() ? FullOrbitLook : FollowLook;
        const FVector Wanted=Focus-Look.Vector()*FollowRange*100.;
        bool ExitThroughPort=false;
        if (!LastOutsideEye.IsSet() && (ParkedCameraTarget || Bay->IsShuttleParked()) && Bay->InCameraHangar(Focus))
        {
            Bay->SurveyOrbit(View,Look,FollowRange,ParkedCameraTarget);
            if (Bay->InCameraHangar(View.Location))
            {
                LastHangarEye=View.Location;
                return true;
            }
            if (Bay->CarrierEnvelopeTravel(Wanted,Wanted)==1. && Bay->CarrierEnvelopeTravel(View.Location,View.Location)==1.)
            {
                LastOutsideEye=View.Location;
                LastOutsideFocus=Focus;
                LastHangarEye.Reset();
                return true;
            }
            ExitThroughPort=true;
        }
        else if (!LastOutsideEye.IsSet() && Bay->InCameraHangar(Focus))
            ExitThroughPort=Bay->OrbitEyeBlocked(Wanted,Focus,true);
        if (ExitThroughPort || (LastHangarEye.IsSet() && (Bay->InCameraHangar(*LastHangarEye) || Bay->OrbitEyeBlocked(Wanted,Focus,true))))
        {
            // On leaving the bay, enter the outside orbit on the open side of the port.
            // Starting on a rear face could trap the eye there as the shuttle flies away.
            const FRotator Seaward=FaceOrbitFocus(Look,Focus,Focus+Bay->GetActorRightVector()*FollowRange*100.);
            Bay->SurveyOrbit(View,Seaward,FollowRange,ParkedCameraTarget,true);
            const double Radius=FVector::Dist(View.Location,Focus);
            Look=Bay->TurnOutsideOrbit(Focus,Seaward,Radius,
                FMath::FindDeltaAngleDegrees(Seaward.Yaw,Look.Yaw),FMath::FindDeltaAngleDegrees(Seaward.Pitch,Look.Pitch));
            View.Location=Focus-Look.Vector()*Radius;
            View.Rotation=Look;
        }
        else if (LastOutsideEye.IsSet() && !Bay->OrbitEyeBlocked(*LastOutsideEye,Focus,true))
        {
            // The moving shuttle carries the pivot. The eye can only follow across a clear path.
            FVector Normal;
            const double Travel=Bay->OrbitTravel(*LastOutsideEye,Wanted,Focus,&Normal);
            View.Location=FMath::Lerp(*LastOutsideEye,Wanted,Travel);
            if (Travel<1. && !Focus.Equals(LastOutsideFocus,.01))
            {
                // Follow along the near face at the shuttle's speed until its chosen offset clears.
                const FVector Slide=FVector::VectorPlaneProject(Wanted-View.Location,Normal)
                    .GetClampedToMaxSize(FVector::Dist(LastOutsideFocus,Focus));
                View.Location+=Slide*Bay->OrbitTravel(View.Location,View.Location+Slide,Focus);
            }
            View.Rotation=FaceOrbitFocus(Look,Focus,View.Location);
            View.FOV=70.;
        }
        else
        {
            Bay->SurveyOrbit(View,Look,FollowRange,ParkedCameraTarget,true);
            if (LastOutsideEye.IsSet())
            {
                // A moving object can occupy the old eye. Its recovery must stay on this side of the carrier.
                const FVector From=*LastOutsideEye;
                const double Hit=Bay->CarrierEnvelopeTravel(From,View.Location);
                if (Hit<1.)
                {
                    const double Gap=2./FMath::Max(1.,FVector::Dist(From,View.Location));
                    View.Location=FMath::Lerp(From,View.Location,FMath::Max(0.,Hit-Gap));
                    View.Rotation=FaceOrbitFocus(Look,Focus,View.Location);
                }
            }
        }
        LastHangarEye.Reset();
        LastOutsideEye=View.Location;
        LastOutsideFocus=Focus;
        return true;
    }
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

void AAquilaBoardingBay::SurveyOrbit(FMinimalViewInfo& View,const FRotator& Look,double Distance,const USceneComponent* Target,bool ExteriorEye) const
{
    const FVector Focus=SurveyOrbitFocus(Target);
    const FVector Outward=-Look.Vector();
    // Clearance changes the rendered radius only. The next clear frame uses the player's stored distance.
    const double Radius=ClearOrbitRadius(Focus,Outward,Distance*100.,ExteriorEye);
    View.Location=Focus+Outward*Radius;
    View.Rotation=Look;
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
    if (!bExterior && SurveyView==ESurveyView::Walking)
        return (bManualWalk ? FString(TEXT("WASD  Drive    M  Resume duty    ")) : FString())+
            TEXT("Mouse or arrows  Orbit    Wheel  Zoom    C  Behind    P  First person    G  Detach    R  Restart");
    FString Help=(bExterior || SurveyView==ESurveyView::Shuttle) ? TEXT("Mouse or arrows  Orbit") : TEXT("Mouse or arrows  Look");
    if (UsesFullShuttleOrbit())
        Help=TEXT("Mouse or arrows  Full orbit    Wheel  Zoom    C  Upright stern    G  Detach    ");
    else
        Help+=TEXT("    Wheel  Zoom    C  Center    G  Detach    ");
    if (bExterior) return Help+TEXT("V  Ship / doors    Tab  Return");
    if (SurveyView==ESurveyView::Shuttle) Help+=bAboardShuttle ? TEXT("V  Window seat") : TEXT("V  Back to your spot");
    else if (SurveyView==ESurveyView::Hangar || bAboardShuttle) Help+=TEXT("V  Orbit Peregrine");
    else
    {
        if (bManualWalk) Help+=TEXT("WASD  Drive    M  Resume duty    ");
        Help+=Bay->OnHangarDeck(GetActorLocation()) ? TEXT("P  Robot orbit    V  Hangar overlook") : TEXT("P  Robot orbit    V  Orbit Peregrine");
    }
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
    LastOutsideEye.Reset();
    LastHangarEye.Reset();
    SpectatorEye=View.Location;
    SpectatorRotation=View.Rotation;
    if (UsesFullShuttleOrbit() && FMath::Abs(SpectatorRotation.Pitch)>90.)
        SpectatorRotation=SpectatorRotation.GetEquivalentRotator().GetNormalized();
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
    LastOutsideEye.Reset();
    LastHangarEye.Reset();
    bExterior=false;
    SurveyView=ESurveyView::Shuttle;
    ParkedCameraTarget=nullptr;
    GetCharacterMovement()->StopMovementImmediately();
}

void AAquilaBoardingWalker::DragSpectator(FVector2D Delta,FKey Button)
{
    Delta*=AquilaTune::Get(AquilaTune::MoveMouseLook)/100.;
    SpectatorRotation.Yaw=FRotator::NormalizeAxis(SpectatorRotation.Yaw+Delta.X*.375);
    SpectatorRotation.Pitch=TiltDetachedView(SpectatorRotation.Pitch,-Delta.Y*.3);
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
}
