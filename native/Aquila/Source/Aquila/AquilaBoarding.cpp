#include "AquilaBoarding.h"
#include "AquilaTune.h"
#include "Camera/PlayerCameraManager.h"
#include "AquilaBoardingBay.h"
#include "AquilaBridgeLayout.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "Widgets/SWindow.h"

namespace
{
constexpr float BoardingWalkMultiplier = 5.f;
constexpr double BoardingMouseMultiplier = 3.;
constexpr double OnFootLook = .28 * BoardingMouseMultiplier;
constexpr double ExteriorLook = .35 * BoardingMouseMultiplier;

double BoardingZoomFactor()
{
    return 1.+AquilaTune::Get(AquilaTune::MoveZoomStep)/100.;
}
}

AAquilaBoardingWalker::AAquilaBoardingWalker()
{
    bManualBridge=FParse::Param(FCommandLine::Get(),TEXT("AquilaManualBridge"));
    const TCHAR* Args=FCommandLine::Get();
    bUprightOrbitComparison=FParse::Param(Args,TEXT("AquilaCompareVerticalOrbit"))
        && !FParse::Param(Args,TEXT("AquilaFullVerticalOrbit"));
    bOffscreen=FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("AquilaHangar"))
        && FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
    bReviewCameraInput=bOffscreen && FParse::Param(FCommandLine::Get(),TEXT("AquilaReviewCameraInput"));
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(34,90);
    BaseEyeHeight = 74;
    bUseControllerRotationYaw = true;
    auto* Movement = GetCharacterMovement();
    Movement->MaxWalkSpeed = 270.f * BoardingWalkMultiplier;
    // Scale acceleration and braking with pace so short presses still work at a doorway.
    Movement->MaxAcceleration = GetDefault<UCharacterMovementComponent>()->MaxAcceleration * BoardingWalkMultiplier;
    Movement->BrakingDecelerationWalking = 1600.f * BoardingWalkMultiplier;
    Movement->MaxStepHeight = 24;
}

void AAquilaBoardingWalker::BeginPlay()
{
    Super::BeginPlay();
    DuelHost=Cast<AAquilaFlightPawn>(GetOwner());
    if (DuelHost) return;
    FString Ship;
    FParse::Value(FCommandLine::Get(),TEXT("AquilaBoardingShip="),Ship);
    FString Start;
    FParse::Value(FCommandLine::Get(),TEXT("AquilaBoardingStart="),Start);
    bStartAtBridge=Start.Equals(TEXT("Bridge"),ESearchCase::IgnoreCase);
    const auto* Mode=GetWorld()->GetAuthGameMode<AAquilaGameMode>();
    bStartWalkingReview=(Mode && Mode->bRobotSurvey) || Start.Equals(TEXT("Walk"),ESearchCase::IgnoreCase);
    if (Mode && Mode->bRobotSurvey && FApp::IsUnattended()) bOffscreen=true;
    // Register the bay's lights after the entry world finishes starting, as on later ship changes.
    GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this,&AAquilaBoardingWalker::BoardShip,
        Ship.Equals(TEXT("DeltaTree"),ESearchCase::IgnoreCase)));
}

bool AAquilaBoardingWalker::IsDeltaTree() const { return Bay && Bay->IsDeltaTree(); }
bool AAquilaBoardingWalker::UsesReviewedExterior() const { return Bay && Bay->UsesReviewedExterior(); }
bool AAquilaBoardingWalker::HasHangar() const { return Bay && Bay->HasHangar(); }
bool AAquilaBoardingWalker::HasSurveyFlight() const { return Bay && Bay->HasSurveyFlight(); }

void AAquilaBoardingWalker::BoardShip(bool bDelta)
{
    auto* Next=GetWorld()->SpawnActorDeferred<AAquilaBoardingBay>(AAquilaBoardingBay::StaticClass(),FTransform::Identity,
        this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Next) return;
    const bool bKeepOrbit=bExterior, bKeepBerth=bDockFocus;
    if (Bay)
    {
        SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
        Bay->SetActorEnableCollision(false);
        Bay->Destroy();
    }
    Next->SelectShip(bDelta,bManualBridge);
    Next->FinishSpawning(FTransform::Identity);
    Bay=Next;
    ResetRamp();
    bExterior=bKeepOrbit && !HasHangar();
    SetOrbitFrame(bKeepOrbit && bKeepBerth);
    if (bStartAtBridge && bDelta && !HasHangar()) StartAtBridgeWindow();
    if (HasHangar() && GetWorld()->GetGameViewport())
        if (const auto Window=GetWorld()->GetGameViewport()->GetWindow())
        {
            const TCHAR* Title=bStartWalkingReview && HasSurveyFlight() ? TEXT("Aquila - Robot Survey") :
                HasSurveyFlight() ? TEXT("Aquila - Spectator Camera") : TEXT("Aquila - Carrier Hangars");
            Window->SetTitle(FText::FromString(Title));
        }
    bStartAtBridge=false;
    UE_LOG(LogTemp, Display, TEXT("%s boarding test ready. Hull %d m."),bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),HullLengthMetres());
}

void AAquilaBoardingWalker::SwitchShip()
{
    if (DuelHost) DuelHost->SwitchDuelShip();
    else BoardShip(!IsDeltaTree());
}

void AAquilaBoardingWalker::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    if (DuelHost && DuelHost->InWalkingRoom())
    {
        bCaptured=false; // Reclaim mouse look on return from the replay cameras.
        return;
    }
    if (DuelHost)
    {
        Input->BindKey(EKeys::N, IE_Pressed, this, &AAquilaBoardingWalker::SwitchShip);
        Input->BindKey(EKeys::Tab, IE_Pressed, this, &AAquilaBoardingWalker::ReturnToDuel);
        Input->BindKey(EKeys::C, IE_Pressed, this, &AAquilaBoardingWalker::ReturnToDuel);
        Input->BindKey(EKeys::Escape, IE_Pressed, this, &AAquilaBoardingWalker::ReturnToDuel);
        return;
    }
    Input->BindKey(EKeys::Tab, IE_Pressed, this, &AAquilaBoardingWalker::ToggleExterior);
    Input->BindKey(EKeys::V, IE_Pressed, this, &AAquilaBoardingWalker::FocusExterior);
    Input->BindKey(EKeys::C, IE_Pressed, this, &AAquilaBoardingWalker::CenterCamera);
    Input->BindKey(EKeys::G, IE_Pressed, this, &AAquilaBoardingWalker::ToggleSpectator);
    Input->BindKey(EKeys::P, IE_Pressed, this, &AAquilaBoardingWalker::ToggleWalkingCamera);
    Input->BindKey(EKeys::M, IE_Pressed, this, &AAquilaBoardingWalker::ToggleManualWalk);
    Input->BindKey(EKeys::Home, IE_Pressed, this, &AAquilaBoardingWalker::FollowPeregrine);
    Input->BindKey(EKeys::B, IE_Pressed, this, &AAquilaBoardingWalker::SwitchHullSize);
    Input->BindKey(EKeys::N, IE_Pressed, this, &AAquilaBoardingWalker::SwitchShip);
    Input->BindKey(EKeys::R, IE_Pressed, this, &AAquilaBoardingWalker::RestartBoarding);
    Input->BindKey(EKeys::F, IE_Pressed, this, &AAquilaBoardingWalker::UseLift);
    if (bManualBridge)
    {
        Input->BindKey(EKeys::T, IE_Pressed, this, &AAquilaBoardingWalker::TargetDrone);
        Input->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AAquilaBoardingWalker::FireTurret);
    }
    Input->BindKey(EKeys::Escape, IE_Pressed, this, &AAquilaBoardingWalker::MainMenu);
    Input->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &AAquilaBoardingWalker::ZoomIn);
    Input->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &AAquilaBoardingWalker::ZoomOut);
}

void AAquilaBoardingWalker::RestartBoarding()
{
    if (!SpectatorLook) ResetRamp();
}

void AAquilaBoardingWalker::ResetRamp()
{
    PendingApproach=EApproach::None;
    WalkClearance={};
    bManualWalk=false;
    CrewWaypoints.Reset();
    ManualFootsteps.Reset();
    bExterior = bArrived = bCrossedLock = false;
    if (bDroneView) SetOrbitFrame(false);
    bRiding=bGoingUp=bDroneView=false;
    LiftProgress=0;
    SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
    GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    if (IsDeltaTree())
    {
        Bay->SetLift(0,false);
        if (bManualBridge && !HasHangar()) Bay->ResetTraining();
    }
    GetCharacterMovement()->StopMovementImmediately();
    if (HasHangar())
    {
        bAboardShuttle=bHangarOverview=false;
        bCockpit=false;
        Bay->ResetHangar();
        if (HasSurveyFlight()) ResetSurveyCameras();
        SetShuttleSeat(HasSurveyFlight() || Bay->IsPiloting());
        if (bStartWalkingReview && HasSurveyFlight())
        {
            StartWalkingReview();
            if (auto* Session=GetWorld()->GetAuthGameMode<AAquilaGameMode>(); Session && Session->bScoutLink)
                ToggleWalkingCamera();
        }
        return;
    }
    SetActorLocationAndRotation(FVector(0,2730,294), FRotator(0,-90,0), false, nullptr, ETeleportType::TeleportPhysics);
    if (Controller) Controller->SetControlRotation(FRotator(0,-90,0));
}

void AAquilaBoardingWalker::SyncHangarPilot()
{
    SetShuttleSeat(HasSurveyFlight() ? bAboardShuttle : Bay->IsPiloting());
}

void AAquilaBoardingWalker::SetShuttleSeat(bool bAboard,bool bExitAtRamp)
{
    if (bAboard)
    {
        if (!bAboardShuttle)
        {
            bHangarOverview=false;
            if (HasSurveyFlight()) SurveyView=ESurveyView::Personal;
            SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
            GetCharacterMovement()->StopMovementImmediately();
            GetCharacterMovement()->DisableMovement();
            SetActorEnableCollision(false);
            bAboardShuttle=true;
            CrewWaypoints.Reset();
            ManualFootsteps.Reset();
        }
        SetActorLocation(HasSurveyFlight() ? Bay->SurveySeatPosition() : Bay->FlightPosition(),false,nullptr,ETeleportType::TeleportPhysics);
    }
    else if (bAboardShuttle)
    {
        bAboardShuttle=false;
        SurveyView=ESurveyView::Personal;
        const auto Ramp=HasSurveyFlight() && !bExitAtRamp ? Bay->SurveyBoardingPoint() : Bay->RampStart();
        if (HasSurveyFlight())
        {
            DeckLook=Ramp.Rotator();
            WalkLook=FRotator(-12.,DeckLook.Yaw,0.);
        }
        SetActorLocationAndRotation(Ramp.GetLocation(),Ramp.GetRotation(),false,nullptr,ETeleportType::TeleportPhysics);
        SetActorEnableCollision(true);
        GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        if (Controller) Controller->SetControlRotation(Ramp.Rotator());
        if (HasSurveyFlight()) AssignCrewWalk(bExitAtRamp);
    }
}

void AAquilaBoardingWalker::StartAtBridgeWindow()
{
    using namespace AquilaBridge;
    LiftProgress=1.;
    Bay->SetLift(1.,false);
    bArrived=bCrossedLock=true;
    const FVector Footing=(Station-Fore*2.6+FVector(0,0,.94))*100.;
    const FRotator Facing(0,BowYaw+2.,0);
    if (HasSurveyFlight()) DeckLook=Facing;
    SetActorLocationAndRotation(Footing,Facing,false,nullptr,ETeleportType::TeleportPhysics);
    if (Controller) Controller->SetControlRotation(Facing);
    UE_LOG(LogTemp,Display,TEXT("Delta Tree walk starts at the bridge window."));
}

void AAquilaBoardingWalker::ToggleExterior()
{
    LastOutsideEye.Reset();
    LastHangarEye.Reset();
    if (SpectatorLook)
    {
        LeaveSpectator();
        bExterior=true;
        if (bDockFocus || bDroneView) SetOrbitFrame(false);
        return;
    }
    if (bRiding) return;
    bHangarOverview=false;
    if (!bExterior && IsDeltaTree() && !HasSurveyFlight())
    {
        const bool bFrameDrone=bManualBridge ? AtTactical() : IsWatchingBridge();
        if (bFrameDrone)
        {
            bDroneView=true;
            OrbitYaw=(-AquilaBridge::Fore*.58+AquilaBridge::Right*.81).Rotation().Yaw;
            OrbitPitch=10.;
            OrbitRadius=5800.;
        }
        else if (bDroneView) SetOrbitFrame(false);
    }
    bExterior = !bExterior;
    GetCharacterMovement()->StopMovementImmediately();
}

int32 AAquilaBoardingWalker::HullLengthMetres() const
{
    return Bay ? Bay->HullLengthMetres() : 0;
}

void AAquilaBoardingWalker::SwitchHullSize()
{
    if (!Bay || IsDeltaTree() || UsesReviewedExterior()) return;
    const FVector Position = GetActorLocation();
    const FVector2D OnDeck(Position.X / 100., Position.Y / 100.);
    const double FootHeight = Position.Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const bool bOnLargerPad = Bay->HullScale() > 1 && Bay->LandingPadMetres().IsInsideOrOn(OnDeck)
        && GetCharacterMovement()->IsMovingOnGround() && FMath::IsWithinInclusive(FootHeight, -5., 130.);
    Bay->SwitchHullSize();
    if (!bOnLargerPad) return;

    // The extra deck can disappear under a walker. Keep their footing inside the smaller perimeter rails.
    FBox2D SafeDeck = Bay->LandingPadMetres();
    const double EdgeMargin = .8 + GetCapsuleComponent()->GetScaledCapsuleRadius() / 100.;
    SafeDeck.Min.X += EdgeMargin;
    SafeDeck.Max.X -= EdgeMargin;
    SafeDeck.Max.Y -= EdgeMargin;
    const FVector2D SafeSpot = SafeDeck.GetClosestPointTo(OnDeck);
    if (!SafeSpot.Equals(OnDeck, .001))
    {
        GetCharacterMovement()->StopMovementImmediately();
        SetActorLocation({SafeSpot.X*100.,SafeSpot.Y*100.,Position.Z-FootHeight+2.},false,nullptr,ETeleportType::TeleportPhysics);
    }
}
void AAquilaBoardingWalker::FocusExterior()
{
    if (SpectatorLook) { FollowPeregrine(); return; }
    if (HasSurveyFlight() && !bExterior) { CycleSurveyView(); return; }
    if (!bExterior && bAboardShuttle) { bCockpit=!bCockpit; return; }
    if (!bExterior && HasHangar() && Bay->OnHangarDeck(GetActorLocation()))
    {
        bHangarOverview=!bHangarOverview;
        GetCharacterMovement()->StopMovementImmediately();
        return;
    }
    if (!bExterior) return;
    SetOrbitFrame(!bDroneView && !bDockFocus);
}
void AAquilaBoardingWalker::SetOrbitFrame(bool bBerth,bool bResetZoom)
{
    bDroneView=false;
    bDockFocus=bBerth;
    double Radius=55000.;
    if (UsesReviewedExterior() && !bBerth)
    {
        OrbitYaw=68; OrbitPitch=19;
    }
    else if (IsDeltaTree())
    {
        OrbitYaw=bBerth ? 35 : 23;
        OrbitPitch=bBerth ? 20 : 6;
        Radius=bBerth ? 15200 : 47000;
    }
    else
    {
        OrbitYaw=bBerth ? 41 : 71;
        OrbitPitch=bBerth ? 8 : -7;
        Radius=bBerth ? 12300 : 47000;
    }
    if (bResetZoom) OrbitRadius=Radius;
}
void AAquilaBoardingWalker::ZoomIn() { ZoomCamera(1./BoardingZoomFactor()); }
void AAquilaBoardingWalker::ZoomOut() { ZoomCamera(BoardingZoomFactor()); }
void AAquilaBoardingWalker::MainMenu()
{
    if (auto* Viewport = GetWorld()->GetGameViewport())
        Viewport->SetMouseCaptureMode(EMouseCaptureMode::NoCapture);
    if (auto* Mode = GetWorld()->GetAuthGameMode<AAquilaGameMode>()) Mode->TravelToBoarding(false);
}

void AAquilaBoardingWalker::Tick(float Seconds)
{
    Super::Tick(Seconds);
    auto* PC = Cast<APlayerController>(Controller);
    if (!PC) return;
    // The vault keeps its pointer free so an engraved mark can be read without turning.
    const bool Vault=DuelHost && DuelHost->InWalkingRoom() && !DuelHost->InMemoryRoom();
    if (!Vault && !bCaptured && !bOffscreen && !SpectatorLook && !(DuelHost && DuelHost->InWalkingRoom() && FApp::IsUnattended()))
    {
        bCaptured = true;
        PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor = false;
        if (auto* Viewport = GetWorld()->GetGameViewport())
            Viewport->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown);
        if (FSlateApplication::IsInitialized()) FSlateApplication::Get().SetUserFocusToGameViewport(0);
    }
    float DX = 0, DY = 0;
    if (DuelHost && DuelHost->InWalkingRoom() && FApp::IsUnattended()) return;
    const bool ReadLook=!bOffscreen || bReviewCameraInput;
    if (ReadLook)
    {
        PC->GetInputMouseDelta(DX,DY);
        const float Gain=AquilaTune::Get(AquilaTune::MoveMouseLook)/100.f;
        DX*=Gain;
        DY*=Gain;
    }
    if (PendingApproach!=EApproach::None) CheckApproach();
    if (HasHangar())
    {
        const bool Manual=!HasSurveyFlight() && !bExterior && !bOffscreen;
        const double Forward=Manual ? int32(PC->IsInputKeyDown(EKeys::W))-int32(PC->IsInputKeyDown(EKeys::S)) : 0.;
        const double Right=Manual ? int32(PC->IsInputKeyDown(EKeys::D))-int32(PC->IsInputKeyDown(EKeys::A)) : 0.;
        Bay->UpdateHangar(Seconds,Forward,Right,GetActorLocation(),bAboardShuttle);
        SyncHangarPilot();
        if (!RobotParts.IsEmpty()) UpdateWalkingBody(Seconds);
        if (HasSurveyFlight() && !bAboardShuttle && !bRiding)
        {
            CheckBoardingProgress();
            if (!bAboardShuttle) TickCrewWalk(Seconds);
        }
        if (HasSurveyFlight() && bRiding)
        {
            UpdateLift(Seconds);
            ReadSurveyTurn(*PC,ReadLook?Seconds:0.,DX,DY);
            return;
        }
        if (HasSurveyFlight() && ReadSurveyTurn(*PC,ReadLook?Seconds:0.,DX,DY)) return;
        if ((bAboardShuttle || bHangarOverview) && !bExterior) return;
        if (HasSurveyFlight() && !bRiding && !bManualWalk) return;
    }
    if (bExterior)
    {
        OrbitYaw -= DX * ExteriorLook;
        OrbitPitch = FMath::Clamp(OrbitPitch + DY * ExteriorLook, -82., 82.);
        return;
    }
    const bool WalkingOrbit=HasSurveyFlight() && SurveyView==ESurveyView::Walking;
    auto Look = PC->GetControlRotation();
    if (HasSurveyFlight())
    {
        Look=FRotator(0.,WalkingOrbit ? WalkLook.Yaw : DeckLook.Yaw,0.);
    }
    else if (!LookingAtPilot() && (!Vault || PC->IsInputKeyDown(EKeys::RightMouseButton)))
    {
        Look.Yaw += DX * OnFootLook;
        Look.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Look.Pitch) + DY * OnFootLook, -84., 84.);
    }
    if (!WalkingOrbit) PC->SetControlRotation(Look);
    if (bRiding) { UpdateLift(Seconds); return; }
    const FRotationMatrix Frame(FRotator(0, Look.Yaw, 0));
    if (!bOffscreen || (WalkingOrbit && bReviewCameraInput))
    {
        const int32 Forward=int32(PC->IsInputKeyDown(EKeys::W))-int32(PC->IsInputKeyDown(EKeys::S));
        const int32 Side=int32(PC->IsInputKeyDown(EKeys::D))-int32(PC->IsInputKeyDown(EKeys::A));
        const FVector Direction=Frame.GetUnitAxis(EAxis::X)*Forward+Frame.GetUnitAxis(EAxis::Y)*Side;
        if (WalkingOrbit && (Forward || Side)) PC->SetControlRotation(Direction.Rotation());
        AddMovementInput(Frame.GetUnitAxis(EAxis::X),Forward);
        AddMovementInput(Frame.GetUnitAxis(EAxis::Y),Side);
    }
    if (!DuelHost && !HasSurveyFlight()) CheckBoardingProgress();
}

void AAquilaBoardingWalker::CheckBoardingProgress()
{
    const FVector P = GetActorLocation();
    if (P.Z < -800) { ResetRamp(); return; }
    const bool bDelta=IsDeltaTree();
    const double LockOuter=bDelta?-3940.:255., LockInner=bDelta?-4540.:-465.;
    const double GoalOuter=bDelta?-6660.:-770., GoalInner=bDelta?-7880.:-2000.;
    if (FMath::Abs(P.X)<210 && P.Y<LockOuter && P.Y>LockInner) bCrossedLock=true;
    if (!bArrived && bCrossedLock && FMath::Abs(P.X)<450 && P.Y<GoalOuter && P.Y>GoalInner)
    {
        bArrived = true;
        UE_LOG(LogTemp, Display, TEXT("%s reached through airlock."),bDelta?TEXT("Delta Tree first branch junction"):TEXT("Glacier Tongue lift lobby"));
    }
}

void AAquilaBoardingWalker::ReturnToDuel()
{
    if (DuelHost) DuelHost->LeaveDuelBridge();
}

void AAquilaBoardingWalker::CalcCamera(float Seconds, FMinimalViewInfo& View)
{
    if (SpectatorLook || bExterior || SurveyView!=ESurveyView::Walking)
        ShowSurveyRobot(!bAboardShuttle && (SpectatorLook || bExterior || SurveyView!=ESurveyView::Personal));
    if (SpectatorLook)
    {
        View.Location=SpectatorEye;
        View.Rotation=SpectatorRotation;
        View.FOV=SpectatorFov;
        return;
    }
    if (HasSurveyFlight() && !bExterior && CalcSurveyCamera(View)) return;
    if (bAboardShuttle && Bay && !bExterior)
    {
        Bay->FlightCamera(View,bCockpit);
        return;
    }
    if (bHangarOverview && Bay)
    {
        Bay->HangarOverview(View);
        return;
    }
    if (!bExterior)
    {
        Super::CalcCamera(Seconds, View);
        if (HasSurveyFlight()) View.Rotation=DeckLook;
        View.FOV = HasSurveyFlight() ? DeckFov : 82.;
        if (PilotLook)
        {
            // Temporary lens only. Leave the player's walk direction and normal camera untouched.
            View.Rotation=(*PilotLook-View.Location).Rotation();
            // Frame the optic, shoulder drive and control grip from the gallery rail.
            View.FOV=3.5f;
        }
        else if (DuelHost) DuelHost->FrameDelivery(*this,View);
        return;
    }
    const FRotator Aim(-OrbitPitch,OrbitYaw+180.,0.);
    const FVector Offset=-Aim.Vector()*OrbitRadius;
    if (bDroneView)
    {
        View.Location=AquilaBridge::Drone*100.+Offset;
        View.Rotation=Aim;
        View.FOV=58.;
        return;
    }
    const double FramingScale = !bDockFocus && Bay ? Bay->HullScale() : 1.;
    FVector Center = bDockFocus ? FVector(0,5400,780) : FVector(0,0,5400)*FramingScale;
    if (IsDeltaTree()) Center = bDockFocus ? FVector(0,1200,500) : Bay->HullViewCenter();
    else if (UsesReviewedExterior() && !bDockFocus) Center = Bay->HullViewCenter();
    if (HasHangar() && bDockFocus) Center=FVector(0,Bay->HangarDoorY(),15.)*100.;
    View.Location = Center + Offset*FramingScale;
    View.Rotation=Aim;
    View.FOV = 70;
}

FString AAquilaBoardingWalker::LocationName() const
{
    const double Y = GetActorLocation().Y;
    if (HasHangar())
    {
        if (SpectatorLook) return TEXT("Spectator  /  Free flight");
        if (bHangarOverview) return TEXT("Lower hangar  /  Deck overview");
        if (bExterior) return bDockFocus ? TEXT("Side hangar doors") : IsDeltaTree() ? TEXT("Delta Tree exterior") : TEXT("Glacier Tongue exterior");
        if (HasSurveyFlight() && SurveyView==ESurveyView::Hangar) return TEXT("Lower hangar  /  Overlook");
        if (HasSurveyFlight() && SurveyView==ESurveyView::Walking) return TEXT("Survey robot  /  Orbit");
        if (HasSurveyFlight() && SurveyView==ESurveyView::Shuttle) return Bay->SurveyShipName(ParkedCameraTarget)+TEXT("  /  Orbit camera");
        if (bAboardShuttle && HasSurveyFlight()) return TEXT("Peregrine  /  Window seat");
        if (bAboardShuttle) return Y>Bay->HangarDoorY()*100. ? TEXT("Peregrine  /  Port approach") : TEXT("Peregrine  /  Lower hangar");
        if (Bay->OnHangarDeck(GetActorLocation())) return TEXT("Lower hangar  /  Flight deck");
    }
    if (IsDeltaTree())
    {
        if (IsDroneView()) return TEXT("Training drone exterior");
        if (bExterior) return bDockFocus?TEXT("Outer dock and shuttle"):TEXT("Delta Tree exterior");
        if (bRiding || InLift()) return TEXT("Command lift");
        if (GetActorLocation().Z>4600 && LiftProgress==1)
            return bManualBridge && AtTactical()?TEXT("Tactical station"):GetActorLocation().X < -16900 ? TEXT("Command bridge") : TEXT("Command deck");
        if (Y>1510 && Y<3150 && FMath::Abs(GetActorLocation().X)<210) return TEXT("Peregrine ramp");
        if (Y>815) return TEXT("Outer landing apron");
        if (Y>-3940) return TEXT("Round arrivals dock");
        if (Y>-4540) return TEXT("Branch airlock");
        if (Y>-6640) return TEXT("Branch passage");
        return TEXT("First branch junction");
    }
    if (bExterior) return bDockFocus ? TEXT("Shuttle berth") : TEXT("Port exterior");
    if (Y > 1510) return TEXT("Peregrine ramp");
    if (Y > 260) return TEXT("Boarding deck");
    if (Y > -490) return TEXT("Airlock 01");
    return TEXT("Lift lobby");
}

bool AAquilaBoardingWalker::InLift() const
{
    return AtLift(GetActorLocation());
}

bool AAquilaBoardingWalker::AtLift(FVector Location) const
{
    if (!IsDeltaTree()) return false;
    const FVector Delta=Location/100.-AquilaBridge::CarPosition(LiftProgress);
    return FMath::Abs(Delta.X)<3.02 && FMath::Abs(Delta.Y)<2.71 && Delta.Z>.4 && Delta.Z<2.4;
}

void AAquilaBoardingWalker::UseLift()
{
    PendingApproach=EApproach::None;
    if (SpectatorLook || ParkedCameraTarget) return;
    if (!bExterior && !bRiding && HasSurveyFlight() && Bay->IsShuttleParked() &&
        (bAboardShuttle || Bay->CanBoardSurvey(GetActorLocation())))
    {
        SetShuttleSeat(!bAboardShuttle);
        return;
    }
    if (bHangarOverview || (HasSurveyFlight() && (bAboardShuttle || (SurveyView!=ESurveyView::Personal && SurveyView!=ESurveyView::Walking)))) return;
    if (!bExterior && !bRiding && HasHangar() && Bay->UseHangar(GetActorLocation())) { SyncHangarPilot(); return; }
    if (bExterior || bRiding) return;
    if (InLift()) { StartLiftRide(); return; }
    if (bAboardShuttle || (HasSurveyFlight() && !bManualWalk) || !GetCharacterMovement()->IsMovingOnGround()) return;

    // Remember an early F only when approaching this specific entrance.
    // Prediction selects the target. The real position still decides entry.
    // Changing the dial only affects a new press. A queued entry keeps its deadline.
    const double Grace=AquilaTune::Get(AquilaTune::MoveBoardingBuffer)/1000.;
    if (Grace<=0.) return;
    const FVector Ahead=GetActorLocation()+GetVelocity()*Grace;
    if (AtLift(Ahead)) PendingApproach=EApproach::Lift;
    else if (HasHangar() && (HasSurveyFlight() ? Bay->CanBoardSurvey(Ahead) : Bay->CanReboard(Ahead)))
        PendingApproach=EApproach::Shuttle;
    if (PendingApproach!=EApproach::None) ApproachDeadline=GetWorld()->GetTimeSeconds()+Grace;
}

void AAquilaBoardingWalker::CheckApproach()
{
    if (GetWorld()->GetTimeSeconds()>ApproachDeadline || bAboardShuttle || bRiding || bExterior || SpectatorLook ||
        bHangarOverview || ParkedCameraTarget || !GetCharacterMovement()->IsMovingOnGround() ||
        (HasSurveyFlight() && (!bManualWalk || (SurveyView!=ESurveyView::Personal && SurveyView!=ESurveyView::Walking))))
    {
        PendingApproach=EApproach::None;
        return;
    }
    if (PendingApproach==EApproach::Lift)
    {
        if (!InLift()) return;
        PendingApproach=EApproach::None;
        StartLiftRide();
    }
    else if (HasHangar() && (HasSurveyFlight() ? Bay->CanBoardSurvey(GetActorLocation()) : Bay->CanReboard(GetActorLocation())))
        UseLift();
}

void AAquilaBoardingWalker::StartLiftRide()
{
    if (HasSurveyFlight() && bManualWalk) ManualFootsteps.Add(GetActorLocation());
    bGoingUp=LiftProgress==0;
    RiderOffset=GetActorLocation()-AquilaBridge::CarPosition(LiftProgress)*100.;
    GetCharacterMovement()->StopMovementImmediately();
    SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
    GetCharacterMovement()->DisableMovement();
    bRiding=true;
    Bay->SetLift(LiftProgress,true);
}

void AAquilaBoardingWalker::UpdateLift(double Seconds)
{
    using namespace AquilaBridge;
    LiftProgress=FMath::Clamp(LiftProgress+(bGoingUp?Seconds:-Seconds)/RideSeconds,0.,1.);
    const bool bArriving=bGoingUp ? LiftProgress==1. : LiftProgress==0.;
    Bay->SetLift(LiftProgress,!bArriving);
    SetActorLocation(CarPosition(LiftProgress)*100.+RiderOffset,false,nullptr,ETeleportType::TeleportPhysics);
    if (!bArriving) return;
    bRiding=false;
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    if (HasSurveyFlight() && bManualWalk) ManualFootsteps.Add(GetActorLocation());
    if (Controller) Controller->SetControlRotation(FRotator(0,180,0));
}

bool AAquilaBoardingWalker::AtTactical() const
{
    if (!IsDeltaTree() || bRiding) return false;
    return FVector::DistSquared(GetActorLocation()/100.,AquilaBridge::Station+FVector(0,0,.9))<FMath::Square(2.05);
}

bool AAquilaBoardingWalker::IsWatchingBridge() const
{
    if (bManualBridge || !IsDeltaTree() || bRiding) return false;
    if (bExterior) return IsDroneView();
    const FVector Offset=GetActorLocation()/100.-AquilaBridge::Center;
    return Offset.SizeSquared2D()<=FMath::Square(17.4) && Offset.Z>=0 && Offset.Z<5.5;
}

void AAquilaBoardingWalker::TargetDrone()
{
    if (!bManualBridge || bExterior || !AtTactical()) return;
    Bay->LockDrone();
    if (Controller) Controller->SetControlRotation((AquilaBridge::Drone*100.-GetPawnViewLocation()).Rotation());
}

void AAquilaBoardingWalker::FireTurret()
{
    if (!bExterior && AtTactical()) Bay->FireTrainingTurret();
}

bool AAquilaBoardingWalker::TracksDrone() const
{
    return IsDeltaTree() && Bay->DroneLocked() && (IsDroneView() || (!bExterior && AtTactical()));
}
int32 AAquilaBoardingWalker::ShieldReading() const { return IsDeltaTree() ? Bay->DroneShield():0; }

FString AAquilaBoardingWalker::BoardingHint() const
{
    if (SpectatorLook) return TEXT("Click a ship to follow    /    Home  Peregrine    /    Tab  Carrier    /    G  Previous view");
    // A local lift prompt takes precedence over the generic remote-drive hint.
    if (!bExterior && !bAboardShuttle && !bHangarOverview &&
        (SurveyView==ESurveyView::Walking || SurveyView==ESurveyView::Personal))
    {
        if (bRiding)
        {
            const double Remaining=(bGoingUp ? 1.-LiftProgress : LiftProgress)*AquilaBridge::RideSeconds;
            return FString::Printf(TEXT("Lift to %s    /    %d s"),bGoingUp ? TEXT("Command deck") : TEXT("Junction 01"),
                FMath::CeilToInt32(Remaining));
        }
        if (InLift()) return LiftProgress==0 ? TEXT("F   Ride to Command deck") : TEXT("Move to bridge    /    F   Return to junction");
    }
    if (HasSurveyFlight() && !bExterior && !bAboardShuttle &&
        (SurveyView==ESurveyView::Walking || SurveyView==ESurveyView::Personal))
        return CrewWalkHint();
    if (ParkedCameraTarget && !bExterior) return TEXT("Parked in the lower hangar    /    Home  Follow Peregrine    /    V  Return to your spot");
    if (HasSurveyFlight() && !bExterior && (bAboardShuttle || SurveyView!=ESurveyView::Personal || Bay->OnHangarDeck(GetActorLocation())))
        return Bay->SurveyHint(GetActorLocation(),bAboardShuttle);
    if (bHangarOverview) return TEXT("Carrier hangar    /    Survey, escort and support craft       V  Return to deck");
    if (HasHangar() && !bExterior && (bAboardShuttle || Bay->OnHangarDeck(GetActorLocation())))
        return Bay->HangarHint(GetActorLocation());
    if (!IsDeltaTree()) return !bExterior && bArrived ? TEXT("Boarding route complete") : TEXT("");
    if (IsWatchingBridge()) return FString();
    if (IsDroneView()) return TEXT("Tab   Return to tactical station");
    if (bExterior) return TEXT("");
    if (bManualBridge && AtTactical())
    {
        if (!Bay->DroneLocked()) return TEXT("T   Lock training drone");
        return ShieldReading() ? TEXT("Space   Fire kinetic cannon     Tab   View drone outside") : TEXT("T   Recharge training drone");
    }
    if (LiftProgress==1 && GetActorLocation().Z>4600) return TEXT("Forward windows    /    Follow the deck lights");
    if (bArrived) return TEXT("Command lift    /    Follow the blue line through the right branch");
    return TEXT("Command bridge    /    Follow Arrivals to Junction 01");
}

void AAquilaBoardingHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Walker = PlayerOwner ? Cast<AAquilaBoardingWalker>(PlayerOwner->GetPawn()) : nullptr;
    if (!Walker || !Canvas || (Walker->IsWatchingBridge() && !Walker->HasSurveyFlight())) return;
    // On the dispatch route the robot's socket carries the control guide.
    if (const auto* Mode=GetWorld()->GetAuthGameMode<AAquilaGameMode>(); Mode && Mode->bRobotSurvey) return;
    const float S = FMath::Clamp(Canvas->ClipX / 1440.f, .75f, 1.5f);
    const FLinearColor Cyan(.44f,.88f,.94f), Ink(.012f,.025f,.038f,.86f);
    DrawRect(Ink,20*S,20*S,256*S,58*S);
    DrawRect(Cyan,20*S,20*S,3*S,58*S);
    const FString ShipLabel = FString(Walker->IsDeltaTree()?TEXT("DELTA TREE   /   "):TEXT("GLACIER TONGUE   /   "))
        + FText::AsNumber(Walker->HullLengthMetres()).ToString() + TEXT(" m");
    DrawText(ShipLabel, Cyan,34*S,25*S,GEngine->GetSmallFont(),1.05f*S);
    DrawText(Walker->LocationName(), FLinearColor::White,34*S,44*S,GEngine->GetMediumFont(),1.15f*S);
    const FString Range=PlayerOwner->PlayerCameraManager ? Walker->SurveyRangeLabel(PlayerOwner->PlayerCameraManager->GetCameraLocation()) : FString();
    if (!Range.IsEmpty())
    {
        float W,H;
        GetTextSize(Range,W,H,GEngine->GetSmallFont(),1.05f*S);
        DrawRect(Ink,Canvas->ClipX-W-44*S,20*S,W+24*S,30*S);
        DrawText(Range,Cyan,Canvas->ClipX-W-32*S,25*S,GEngine->GetSmallFont(),1.05f*S);
    }
    FString Help=Walker->IsDeltaTree()?TEXT("N  Glacier Tongue     "):TEXT("N  Delta Tree     ");
    if (!Walker->IsDeltaTree() && !Walker->UsesReviewedExterior()) Help+=TEXT("B  compare sizes     ");
    if (Walker->HasSurveyFlight())
        Help+=Walker->SurveyCameraControls();
    else if (Walker->IsFlyingShuttle() && !Walker->IsOutside())
        Help+=TEXT("W/S  thrust     A/D  strafe     V  camera     Tab  exterior     R  restart");
    else if (Walker->HasHangar() && !Walker->IsOutside())
        Help+=TEXT("WASD  move     Mouse  look     F  interact     V  hangar view     Tab  exterior     R  restart");
    else Help+=Walker->IsOutside() ? TEXT("Mouse  orbit     Wheel  zoom     V  ship / berth     Tab  aboard     Esc  menu") :
        TEXT("WASD  move     Mouse  look     Tab  exterior     R  ramp     Esc  menu");
    float HelpWidth,HelpHeight;
    GetTextSize(Help,HelpWidth,HelpHeight,GEngine->GetSmallFont(),1.02f*S);
    DrawRect(Ink,20*S,Canvas->ClipY-52*S,HelpWidth+20*S,32*S);
    DrawText(Help,FLinearColor::White,30*S,Canvas->ClipY-47*S,GEngine->GetSmallFont(),1.02f*S);
    const FString Hint=Walker->BoardingHint();
    if (!Hint.IsEmpty())
    {
        float W,H;
        GetTextSize(Hint,W,H,GEngine->GetSmallFont(),1.12f*S);
        DrawRect(Ink,20*S,85*S,W+26*S,28*S);
        DrawText(Hint,Cyan,32*S,89*S,GEngine->GetSmallFont(),1.12f*S);
    }
    if (Walker->TracksDrone())
    {
        float X,Y;
        FVector2D Mark, Top;
        if (PlayerOwner->ProjectWorldLocationToScreen(AquilaBridge::Drone*100.,Mark) &&
            PlayerOwner->ProjectWorldLocationToScreen((AquilaBridge::Drone+FVector(0,0,AquilaBridge::ShieldRadius))*100.,Top))
        {
            const double Gap=FVector2D::Distance(Mark,Top)*1.14;
            for (double Side : {-1.,1.})
                DrawLine(Mark.X+Side*Gap,Mark.Y,Mark.X+Side*(Gap+8*S),Mark.Y,Cyan,1.5f*S);
        }
        const FString Readout=FString::Printf(TEXT("DRONE 01    /    SHIELD  %d%%"),Walker->ShieldReading());
        GetTextSize(Readout,X,Y,GEngine->GetSmallFont(),1.12f*S);
        DrawRect(Ink,20*S,117*S,X+26*S,28*S);
        DrawText(Readout,FLinearColor::White,32*S,121*S,GEngine->GetSmallFont(),1.12f*S);
    }
}
