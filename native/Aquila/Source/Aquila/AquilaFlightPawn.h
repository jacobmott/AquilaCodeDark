#pragma once
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "AquilaWeapons.h"
#include "AquilaDefenses.h"
#include "AquilaFiringPreview.h"
#include "AquilaTurretSupply.h"
#include "AquilaShipSpeech.h"
#include "Async/Future.h"
#include "AquilaFlightPawn.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UStaticMesh;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMeshComponent;
struct FAquilaCampaign;
struct FAquilaRound;
struct FAquilaFighter;
struct FAquilaDuelLoadout;
struct FAquilaShipLoadout;
class SCanvas;
class SWidget;
class SAquilaMouseLook;
class SAquilaFiringRibbon;
class AAquilaGameMode;
class AAquilaTurretTrial;
class AAquilaBoardingBay;
class AAquilaBoardingWalker;
class UAudioComponent;
enum class EAquilaShipQuestion : uint8;

enum class EAquilaCameraTarget : uint8 { Free, Resolute, Sentinel, DeltaFighter, GlacierFighter };
enum class EAquilaBurst : uint8 { Shield, Armor, Hull, Destruction };

struct FAquilaVisualBurst
{
    EAquilaBurst Kind;
    bool bEnemy;
    FVector Point; // Render centimeters in the struck ship's frame.
    FVector Normal;
    uint64 Serial;
    float Age = 0; // Presentation seconds, independent of duel speed.
    bool bContactFlame = true;
    double SizeScale = 1.;
};

struct FAquilaPhaseRipple
{
    FVector Point;
    float Age = 0;
    uint64 RoundId = 0;
    static constexpr float Seconds = .42f;
    static void Apply(UMaterialInstanceDynamic* Material, TConstArrayView<FAquilaPhaseRipple> Ripples,
        const FTransform& WorldFromShip, double Radius);
};

UCLASS()
class AAquilaFlightPawn : public APawn
{
    GENERATED_BODY()
public:
    AAquilaFlightPawn();
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void ToggleBridge();
    void LeaveDuelBridge();
    void SwitchDuelShip();
private:
    friend class FAquilaCombatFeedbackFrames;
    friend class FAquilaCarrierShieldViewsTest;
    friend class FAquilaCarrierVolleyFrames;
    friend class FAquilaTurretTrialFrames;
    friend class FAquilaSpatialDuelFrames;
    friend class FAquilaSpatialDuelTest;
    friend class FAquilaPhasePassageFrames;
    friend class FAquilaReceiverDuelFrames;
    friend class FAquilaReceiverDuelTest;
    friend class FAquilaPropulsionFrames;
    friend class FAquilaCombatHelmFrames;
    friend class FAquilaIntercomVisit;
    friend class FAquilaCarrierConversation;
    friend class FAquilaDeployablesPlaytest;
    friend class FAquilaBreakupFrames;
    friend class FAquilaSimulatorTest;
    friend class FAquilaObserverTest;
    friend class FAquilaDuelBridgeWalk;
    friend class FAquilaDuelShipJump;
    static constexpr double ExteriorScale = AquilaHulls::DuelScale;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<USceneComponent> ShipRoot;
    UPROPERTY() TObjectPtr<USceneComponent> EnemyRoot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> HullBodies[2];
    UPROPERTY() TObjectPtr<USceneComponent> RoomRoot;
    UPROPERTY() TObjectPtr<AAquilaBoardingBay> DuelDecks[2];
    UPROPERTY() TObjectPtr<AAquilaBoardingWalker> DuelVisitor;
    TOptional<FTransform> DuelFooting[2];
    TOptional<FTransform> BeforeCore;
    TOptional<bool> ReturnToCoreSide;
    TOptional<FTransform> ReturnToCorePose;
    void PlaceCoreVisitor(const FTransform& Arrival);
    void TravelToCore();
    void OpenCoreFittings();
    void CloseDuelFittings();
    void RememberBridge(APlayerController* PC);
    void AddShipIntercom();
    void UpdateIntercom(float Seconds);
    void AskShip(EAquilaShipQuestion Question);
    void TuneIntercom();
    bool IntercomSpeaker() const;
    void SwitchIntercom();
    void ToggleShipSpeech();
    void CancelShipSpeech();
    void PumpShipSpeech(float Seconds);
    TSharedPtr<SWidget> IntercomOverlay;
    UPROPERTY() TObjectPtr<UAudioComponent> ShipSpeaker;
    TFuture<AquilaShipSpeech::FClip> RenderingVoice;
    FString VoiceWanted, RenderingLine, RadioCampaign;
    int32 VoiceRevision=0, RenderingRevision=0;
    uint32 RadioEncounter=MAX_uint32, HeardLine=0;
    double CaptionLeft=0., VoiceLeft=0.;
    bool bRadioGlacier=false, bLastChannel=false, bIntercomOpen=false, bVoiceOn=true;
    bool FinalCallHeard[2]={};
#if WITH_DEV_AUTOMATION_TESTS
    TFunction<void(bool,const FString&,const AquilaShipSpeech::FClip&)> IntercomAudioProbe;
#endif
    bool bOnGlacier = false;
    FTransform ExteriorTransform;
    uint64 LastDuelViewFrame = MAX_uint64;
    bool bStartAboard = false;
    bool bStartTurretTrial = false;
    TOptional<bool> WatchedTwinOnGlacier;
    bool bFrameShieldPassage = false;
    UPROPERTY() TObjectPtr<AAquilaTurretTrial> TrialStation;
    TSharedPtr<SWidget> TrialOverlay;
    void OpenTurretTrial();
    void CloseTurretTrial();
    EMouseCaptureMode ExteriorCapture = EMouseCaptureMode::NoCapture;
    void EnterDuelBridge();
    void VisitDuelShip(bool bGlacier);
    void StartDuelAboard();
    void WatchTwinDuel(bool bGlacier, bool bShowPassage=false, EAquilaTwinAim Aim=EAquilaTwinAim::Barrel);
    bool WatchingReceiver() const;
    void ReplayDuel();
    void ToggleDeltaDrive();
    void ReleaseDuelHelms();
    void FrameCarrierFlight(EAquilaCameraTarget Target);
    void WatchEscort(bool bGlacier,int32 Berth=0);
    int32 WatchedFighter=0;
    TOptional<FVector> PreviousEscortEye;
    void RenderEngines();
    void RenderCarrierStores(const FVector& Origin);
    void BuildFighterModel(int32 Index,bool Glacier,UMaterialInterface* Skin);
    void RenderFighter(int32 Index,bool Glacier,const FAquilaFighter& Fighter,const FVector& Origin,double Now);
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> EscortModels;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> EscortIntact;
    UPROPERTY() TArray<TObjectPtr<UMeshComponent>> EscortPieces;
    UPROPERTY() TArray<TObjectPtr<UMeshComponent>> EscortShields;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> EscortFields;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> EscortSparks;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> EscortImpacts;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> EchoLights;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> SeekerLights;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ReservePanels[2];
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> PanelFrames;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> PanelLatches;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> EnginePlumes;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ManeuverPorts;
    void RenderDuelBridge(float Seconds);
    UPROPERTY() TObjectPtr<USceneComponent> SignalRoot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PortUpgradeGlow;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Planet;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> FriendlyRounds;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> HostileRounds;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> DefensiveBolts;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> EnergyRounds[4];
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> HotFragments;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> HullChips[2];
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> DestructionFlares;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ImpactVolumes;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CoreVents;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> WreckFire;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> WreckMeshes[14];
    FVector WreckVents[14][2] = {};
    void BuildCarrierWrecks(UMaterialInterface* FireMaterial);
    void RenderCarrierWrecks(const FAquilaCampaign& Campaign,const FVector& Origin,bool bShow);
    UPROPERTY() TObjectPtr<USceneComponent> HullShieldRoots[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ClosedShieldHulls[2];
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HullShieldMaterials[2];
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Stars;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;
    TSharedPtr<SWidget> Overlay;
    TSharedPtr<SAquilaMouseLook> MouseLook;
    TArray<TSharedPtr<SWidget>> TouchUIRegions;
    bool bTouchLayout = false;
    bool bCommandsVisible = false;
    int32 CommandTab = 2;
    bool bBridge = false;
    EAquilaCameraTarget CameraTarget = EAquilaCameraTarget::Free;
    bool bObserverPlaced = false;
    FVector ObserverOrigin = FVector::ZeroVector; // Simulation meters: the free eye, or the center of the followed ship.
    double OrbitDistance = 4800; // Render centimeters.
    double MinimumOrbitDistance = 1000.;
    float OrbitYaw = 32;
    float OrbitPitch = 38;
    float BridgeYaw = 0;
    float BridgePitch = 0;
    FVector Eye = FVector(-650, 0, 175);
    FVector2D LastTouch = FVector2D::ZeroVector;
    FVector2D TouchStart = FVector2D::ZeroVector;
    bool bTouching = false;
    bool bTouchDragged = false;
    bool bTouchRotate = false;
    FVector2D TouchWalk = FVector2D::ZeroVector;
    double AliveTime = 0;
    bool bCaptured = false;
    TArray<TWeakObjectPtr<class UAquilaGunRig>> MountedRigs[2];
    TArray<uint8> MountedStyles[2];
    UPROPERTY() TObjectPtr<UStaticMesh> TurretMeshes[4];
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TurretLights[4];
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TurretPlate;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TurretFrame;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TurretEdge;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ShipPlating[8];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> TurretPreviews[4];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> AmmoPreviews[3];
    UPROPERTY() TObjectPtr<UStaticMesh> DefenseMeshes[6];
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DefensePlates[6];
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DefenseEdges[6];
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DefenseLights[6];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> DefensePreviews[6];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> MountedReserve[2];
    int32 MountedDefense[2] = {-1,-1};
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> FittingStars;
    TSharedPtr<SCanvas> MountCanvas;
    TOptional<EAquilaWeapon> PlacementWeapon;
    TOptional<EAquilaWeapon> HoveredWeapon;
    TOptional<EAquilaAmmo> PlacementAmmo;
    bool bMountListOpen=false;
    bool bInspectPort = false;
    TOptional<FAquilaFiringPreview> FiringPreview;
    TSharedPtr<SAquilaFiringRibbon> FiringRibbon;
    UPROPERTY() TObjectPtr<USceneComponent> PreviewTarget;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PreviewShield;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PreviewShieldMaterial;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> PreviewTracers;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PreviewShotMaterial;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> PreviewSparks;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> PreviewDeflections;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> PreviewCounters;
    bool bFitEnemy = false;
    bool bMoveHere = false;
    int32 SelectedPart = 6;
    static constexpr int32 ArmorPart = -2, ShieldPart = -3;
    TArray<FAquilaVisualBurst> Bursts;
    TArray<FAquilaPhaseRipple> PhaseRipples[2];
    TSet<uint64> CrossedShields;
    uint64 SeenImpact = 0;
    uint32 SeenEncounter = 0;
    FString VisualCampaignId;
    AAquilaGameMode* Game() const;
    bool CommandEnabled(int32 Id) const;
    void RunControl(int32 Id);
    void ToggleCommands();
    void BeginCameraTouch(ETouchIndex::Type Finger, FVector Position);
    void EndCameraTouch(ETouchIndex::Type Finger, FVector Position);
    void UpdateTouchCamera(APlayerController* PC);
    void UpdateCursor();
    void DragDesktopCamera(FVector2D Delta, FKey Button);
    void PickShip(FVector2D ViewUV);
    void Follow(EAquilaCameraTarget Target);
    void ReleaseFollow();
    void FrameFreeView(FVector Point);
    void MoveObserver(FVector WorldDirection, double RenderDistance);
    void PanByPixels(FVector2D Delta);
    void ZoomObserver(float Steps);
    FRotator ObserverRotation() const;
    void UpdateCamera();
    UStaticMeshComponent* Shape(USceneComponent* Parent, const TCHAR* MeshPath, FVector Position, FVector Size, int32 Material);
    UInstancedStaticMeshComponent* Instances(UMaterialInterface* Material, const TCHAR* MeshPath);
    UInstancedStaticMeshComponent* Instances(UMaterialInterface* Material, UStaticMesh* Asset);
    UStaticMeshComponent* BuildShip(USceneComponent* Parent, bool bEnemy);
    void LoadTurretModels(UMaterialInterface* Glow);
    UStaticMeshComponent* TurretModel(USceneComponent* Parent, EAquilaWeapon Weapon, bool bChip);
    UStaticMeshComponent* DefenseModel(USceneComponent* Parent, EAquilaDefense Type, bool bGlacier);
    UMaterialInterface* ArmorFinish(bool bGlacier, EAquilaArmor Armor) const;
    UStaticMeshComponent* AmmoModel(const AquilaAmmunition::FModel& Style);
    UStaticMeshComponent* FittingMesh(USceneComponent* Parent, UStaticMesh* Mesh, UMaterialInterface* Plate,
        UMaterialInterface* Edge, UMaterialInterface* Light, UMaterialInterface* Chip);
    void FitDefenseModels(int32 Side, const FAquilaShipLoadout& Fit);
    bool DefenseGalleryVisible(EAquilaDefense Type) const;
    static FVector2D DefensePreviewUV(EAquilaDefense Type);
    static FVector2D AmmoPreviewUV(EAquilaAmmo Type);
    TOptional<EAquilaWeapon> AmmoFittingWeapon() const;
    void UpdateTurretPreviews(bool bFitting, float Seconds);
    const FAquilaTurret* FittedTurret() const;
    TOptional<EAquilaWeapon> InspectedWeapon() const;
    FAquilaTurret SampleGun(EAquilaWeapon Weapon) const;
    void ClearFiringSelection();
    void UpdateFiringSelection(bool bFitting, float Seconds);
    void BuildPreviewTarget();
    void RenderFiringPreview(FVector Target, double TargetSpan);
    void AddFiringReadout();
    static FVector2D PreviewTargetUV() { return FVector2D(.5,.18); }
    static FVector2D TurretPreviewUV(EAquilaWeapon Weapon);
    void RefreshHardpoints(const FAquilaDuelLoadout& Fittings);
    const FAquilaShipLoadout* EditingShip() const;
    void EditFitting(TFunctionRef<void(FAquilaShipLoadout&)> Edit);
    void EditFittedTurret(TFunctionRef<void(FAquilaTurret&)> Edit);
    FVector2D FittingPin(int32 Part) const;
    void SelectPart(int32 Part);
    TSharedRef<SWidget> BuildFittingView();
    void BuildRoom();
    void BuildMatchScene();
    void ResetSessionView();
    TSharedRef<SWidget> BuildModeMenu();
    TSharedRef<SWidget> BuildDuelPanel();
    void BuildOverlay();
    void BuildTouchOverlay();
    void RenderCampaign(float Seconds = 0);
    void BuildCombatVisuals();
    void BuildHullShields();
    void RenderShieldShells(const FAquilaCampaign& Campaign, const FVector* Centers, const FQuat* Rotations, bool bFitting = false);
    void RenderCombatVisuals(const FAquilaCampaign& Campaign, const FVector& Origin, float Seconds);
    void RenderCoreFailure(const FAquilaCampaign& Campaign,const FVector* Centers,const FQuat* Rotations);
    void UpdatePhaseRipples(const FAquilaCampaign& Campaign, float Seconds);
    FVector ProjectRoundToSurface(int32 Side, FVector Point, FVector Direction, bool bShield, bool bStopped=false) const;
    FVector HullContact(int32 Side, FVector RayPoint, FVector Direction, FVector& Normal, bool bShield=false, bool bHullOnly=false) const;
    FVector RenderRoundPosition(const FAquilaCampaign& Campaign, const FAquilaRound& Round, const FVector& Origin) const;
};
