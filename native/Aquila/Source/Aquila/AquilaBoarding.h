#pragma once

#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "AquilaBoarding.generated.h"

class AAquilaBoardingBay;
class AAquilaFlightPawn;
class SAquilaMouseLook;

UCLASS()
class AAquilaBoardingWalker : public ACharacter
{
    GENERATED_BODY()
public:
    AAquilaBoardingWalker();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float Seconds) override;
    virtual void CalcCamera(float Seconds, FMinimalViewInfo& View) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    bool IsOutside() const { return bExterior; }
    bool CompletedBoardingRoute() const { return bArrived; }
    bool IsDeltaTree() const;
    bool UsesReviewedExterior() const;
    bool HasHangar() const;
    bool HasSurveyFlight() const;
    bool IsAboardShuttle() const { return bAboardShuttle; }
    bool IsFlyingShuttle() const { return bAboardShuttle && !HasSurveyFlight(); }
    int32 HullLengthMetres() const;
    FString LocationName() const;
    FString BoardingHint() const;
    FString SurveyCameraControls() const;
    FString SurveyRangeLabel(FVector Eye) const;
    bool AtTactical() const;
    bool IsWatchingBridge() const;
    bool IsRiding() const { return bRiding; }
    bool IsDroneView() const { return bDroneView && bExterior; }
    bool TracksDrone() const;
    int32 ShieldReading() const;
private:
    friend class FReviewedBoardingWalk;
    friend class FHangarPlaytest;
    friend class FSurveyFlightPlaytest;
    friend class FSurveyCameraPlaytest;
    UPROPERTY() TObjectPtr<AAquilaBoardingBay> Bay;
    UPROPERTY() TObjectPtr<AAquilaFlightPawn> DuelHost;
    void ReturnToDuel();
    void SwitchHullSize();
    void BoardShip(bool bDelta);
    void SwitchShip();
    void SetOrbitFrame(bool bBerth);
    void ToggleExterior();
    void FocusExterior();
    void ResetRamp();
    void RestartBoarding();
    void SyncHangarPilot();
    void SetShuttleSeat(bool bAboard);
    void StartAtBridgeWindow();
    void ZoomIn();
    void ZoomOut();
    void CenterCamera();
    void CycleSurveyView();
    void ResetSurveyCameras();
    void ToggleSpectator();
    void LeaveSpectator();
    void FollowPeregrine();
    void PickSpectatorShip(FVector2D ViewUV);
    void DragSpectator(FVector2D Delta, FKey Button);
    void ChangeSpectatorSpeed(float Steps);
    void MoveSpectator(APlayerController& PC, double Seconds);
    bool ReadSurveyTurn(APlayerController& PC, double Seconds, double MouseX, double MouseY);
    bool CalcSurveyCamera(FMinimalViewInfo& View) const;
    void ZoomCamera(double Factor);
    void MainMenu();
    void UseLift();
    void TargetDrone();
    void FireTurret();
    void UpdateLift(double Seconds);
    bool InLift() const;
    bool bManualBridge = false;
    bool bStartAtBridge = false;
    bool bRiding=false, bGoingUp=false, bDroneView=false;
    double LiftProgress=0.;
    FVector RiderOffset=FVector::ZeroVector;
    bool bExterior = false;
    bool bDockFocus = false;
    bool bArrived = false;
    bool bCrossedLock = false;
    bool bCaptured = false;
    bool bAboardShuttle=false, bCockpit=false, bHangarOverview=false, bOffscreen=false;
    enum class ESurveyView { Personal, Hangar, Shuttle };
    ESurveyView SurveyView=ESurveyView::Personal;
    UPROPERTY() TObjectPtr<USceneComponent> ParkedCameraTarget;
    TSharedPtr<SAquilaMouseLook> SpectatorLook;
    FVector SpectatorEye=FVector::ZeroVector;
    FRotator SpectatorRotation=FRotator::ZeroRotator;
    double SpectatorFov=70., SpectatorSpeed=60.;
    FRotator SeatLook=FRotator::ZeroRotator, GalleryLook=FRotator::ZeroRotator;
    FRotator FollowLook=FRotator::ZeroRotator, DeckLook=FRotator::ZeroRotator;
    double SeatFov=78., DeckFov=82., GalleryFov=82., FollowRange=100.;
    bool bReviewCameraInput=false;
    double OrbitYaw = 71, OrbitPitch = -7, OrbitRadius = 47000;
};

UCLASS()
class AAquilaBoardingHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
