#pragma once

#include "GameFramework/Actor.h"
#include "AquilaSimulation.h"
#include "AquilaCameraClearance.h"
#include "AquilaBoardingBay.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

struct FAquilaCameraSection
{
    double Limits[16];
};

UCLASS()
class AAquilaBoardingBay : public AActor
{
    GENERATED_BODY()
public:
    AAquilaBoardingBay();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    static constexpr int32 ReferenceLengthMetres = 640;
    int32 HullLengthMetres() const { return ReferenceLengthMetres * ScaleFactor; }
    int32 HullScale() const { return ScaleFactor; }
    void SelectShip(bool bDelta, bool bManual) { bDeltaTree=bDelta; bManualBridge=bManual; }
    void SelectDuelDeck(bool bGlacier) { bDeltaTree=!bGlacier; bDuelDeck=true; }
    void SelectShopDeck(bool bGlacier) { bDeltaTree=!bGlacier; bShopDeck=true; }
    bool ShopDeckReady() const { return bShopDeck && bReviewedExterior && StoredShips.Num()==5 && IsShuttleParked(); }
    bool ShopFlightLaneClear() const;
    void UpdateDuelInstruments(const FAquilaCampaign& Duel);
    FTransform CoreArrival() const;
    void AnimateCore(double Clock,bool bSpeaking);
    bool IsDeltaTree() const { return bDeltaTree; }
    bool UsesReviewedExterior() const { return bReviewedExterior; }
    bool HasHangar() const { return bHangar; }
    bool HasSurveyFlight() const { return bAutomaticFlight; }
    bool IsShuttleParked() const { return Flight==EFlight::Parked; }
    bool IsPiloting() const { return Flight != EFlight::Parked; }
    double HangarDoorY() const { return bDeltaTree ? 155. : 197.; }
    bool OnHangarDeck(FVector WorldLocation) const;
    void HangarOverview(FMinimalViewInfo& View) const;
    void ResetHangar();
    void UpdateHangar(double Seconds, double Forward, double Right, FVector WalkerLocation, bool bSeated=false);
    bool UseHangar(FVector WalkerLocation);
    FTransform RampStart() const;
    FVector FlightPosition() const { return Craft * 100.; }
    void FlightCamera(FMinimalViewInfo& View, bool bCockpit);
    bool CanReboard(FVector WalkerLocation) const;
    FTransform SurveyBoardingPoint() const;
    FVector SurveySeatPosition() const;
    bool CanBoardSurvey(FVector WalkerLocation) const;
    void PassengerCamera(FMinimalViewInfo& View,const FRotator& Look) const;
    FVector SurveyOrbitFocus(const USceneComponent* Target) const;
    void SurveyOrbit(FMinimalViewInfo& View,const FRotator& Look,double Distance,const USceneComponent* Target=nullptr,bool ExteriorEye=false) const;
    bool InCameraHangar(const FVector& Point) const;
    bool OrbitEyeBlocked(const FVector& Eye,const FVector& Focus,bool ExteriorEye=false) const;
    double CarrierEnvelopeTravel(const FVector& Start,const FVector& End,FVector* Normal=nullptr) const;
    double OrbitTravel(const FVector& Start,const FVector& End,const FVector& Focus,FVector* Normal=nullptr) const;
    FRotator TurnOutsideOrbit(const FVector& Focus,const FRotator& Look,double Radius,double Yaw,double Pitch) const;
    FVector ZoomOutsideOrbit(const FVector& Focus,const FVector& Eye,double Radius,const FVector& Retreat) const;
    USceneComponent* PickSurveyShip(FVector Start,FVector Direction) const;
    const USceneComponent* ActiveSurveyCraft() const { return ShuttleFrame.Get(); }
    FString SurveyShipName(const USceneComponent* Target) const;
    FVector BerthCenter() const { return FVector(0.,HangarDoorY()-StandDepth,0.)*100.; }
    FString SurveyHint(FVector WalkerLocation,bool bSeated) const;
    FString HangarHint(FVector WalkerLocation) const;
    FVector HullViewCenter() const;
    FBox2D LandingPadMetres() const;
    void SwitchHullSize();
    void SetLift(double Progress, bool bTravelling);
    void ResetTraining();
    void LockDrone();
    void FireTrainingTurret();
    bool DroneLocked() const { return bLocked; }
    int32 DroneShield() const { return FMath::RoundToInt(Training.EnemyShield); }
    uint64 TrainingShots() const { return Training.DuelStats ? Training.DuelStats->NextRoundId : 0; }
    uint64 TrainingHits() const { return Training.LastImpactSerial; }
private:
    friend class AAquilaMemoryRoom;
    friend class AAquilaTreasureRoom;
    bool bTreasureDeck=false;
    bool bMemoryDeck=false;
    void BuildMemoryChamber();
    friend class FAquilaDuelShipJump;
    friend class FHangarPlaytest;
    friend class FSurveyFlightPlaytest;
    friend class FSurveyCameraPlaytest;
    enum class EFlight { Flying, Landing, Parked, TakingOff };
    enum class ESurveyLeg { Boarding, Outbound, Sampling, Inbound };
    enum EFinish { Armor, Trim, Spine, Deck, Inset, Pale, Ceramic, Bronze, Graphite, Amber, Ice, Window, Star, Exhaust, ImpactRail, FlightDeck, Bulkhead, Rib, Marking, GatePlate, FinishCount };
    enum EShape { BoxShape, OvalShape, CylinderShape };
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
    UPROPERTY() TObjectPtr<UStaticMesh> Cylinder;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ExteriorMesh;
    UPROPERTY() TObjectPtr<UStaticMesh> CameraPressureHull;
    UPROPERTY() TObjectPtr<USceneComponent> HullFrame;
    UPROPERTY() TObjectPtr<USceneComponent> ShuttleFrame;
    UPROPERTY() TObjectPtr<USceneComponent> ShuttleRamp;
    UPROPERTY() TObjectPtr<USceneComponent> SurveyBuoy;
    UPROPERTY() TObjectPtr<USceneComponent> SurveyStars;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> DoorSlats;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> StoredShips;
    FCollisionQueryParams FlightQuery(const USceneComponent* IgnoreCraft=nullptr) const;
    TMap<int32,FAquilaCameraSection> CameraSections;
    void BuildCameraSections();
    bool InsideCarrierBody(const FVector& Eye,const FVector& Focus) const;
    double ClearOrbitRadius(const FVector& Focus,const FVector& Outward,double Requested,bool ExteriorEye) const;
    bool bHangar = false;
    bool bAutomaticFlight=false, bWaitingForWalker=false;
    ESurveyLeg SurveyLeg=ESurveyLeg::Boarding;
    double SurveyClock=0., SurveySpeed=0., BuoyRange=0.;
    int32 SurveyTrips=0;
    static constexpr double StandDepth=137., Hover=5.5;
    static constexpr double SurveyRange=480., ClimbStart=105.;
    EFlight Flight = EFlight::Flying;
    FVector Craft = FVector::ZeroVector, LiftStart = FVector::ZeroVector;
    FAquilaCameraClearance ChaseClearance;
    FVector TaxiLead=FVector::ZeroVector;
    double DoorOpening = 0., DoorDelay = 0., ManeuverTime = 0., CraftYaw = 180.;
    bool bDoorRequested = false, bCrossing = false, bOutbound = false;
    void BuildHangar();
    void BuildCarrierHall();
    void BuildShopAccess();
    void BuildSurveyFittings();
    void ScheduleSurvey(double Seconds,FVector WalkerLocation,bool bSeated);
    void FlySurveyCourse(double Seconds);
    void StartManeuver(EFlight Next);
    void PoseDoor();
    FTransform ShuttlePoseAt(FVector Position) const;
    void PoseShuttle(double Ramp = 0.);
    bool MoveShuttle(FVector Destination);
    bool AtStand() const;
    UPROPERTY() TObjectPtr<USceneComponent> BerthStructure;
    TMap<TPair<USceneComponent*, int32>, UInstancedStaticMeshComponent*> Batches;
    int32 ScaleFactor = 2;
    bool bDeltaTree = false;
    bool bDuelDeck = false;
    bool bShopDeck = false;
    bool bManualBridge = false;
    bool bReviewedExterior = false;
    void Part(FVector Center, FVector Size, EFinish Finish, bool bSolid = true, FRotator Rotation = FRotator::ZeroRotator,
        EShape Shape = BoxShape, USceneComponent* Parent = nullptr);
    void Beam(FVector A, FVector B, double Width, double Height, EFinish Finish, bool bSolid = true, USceneComponent* Parent = nullptr);
    void FitHullToBerth();
    void BuildLandingPad();
    void SeatReviewedDock();
    void Lamp(FVector Position, FColor Color, float Lumens, float Reach, USceneComponent* Parent = nullptr);
    UTextRenderComponent* Sign(const TCHAR* Text, FVector Position, double Height, FColor Color, double Yaw = 90,
        USceneComponent* Parent = nullptr);
    void Exterior();
    TArray<TWeakObjectPtr<class UAquilaGunRig>> DeckRigs;
    void FitCarrierGuns(UStaticMeshComponent* Hull);
    void GlacierExteriorLights();
    void DeltaTerminal();
    void DeltaPassage();
    void DeltaBridge();
    void CommandRoom();
    void GlacierCommandRoom();
    void BuildAICore();
    UPROPERTY() TObjectPtr<USceneComponent> CoreFigure;
    void TrainingRange();
    USceneComponent* BridgeFrame(USceneComponent* Parent,FVector Position);
    UPROPERTY() TObjectPtr<USceneComponent> LiftCar;
    UPROPERTY() TObjectPtr<USceneComponent> CarDoor;
    UPROPERTY() TObjectPtr<USceneComponent> LowerGate;
    UPROPERTY() TObjectPtr<USceneComponent> UpperGate;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> DroneShell;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DroneShieldMaterial;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Tracers;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Contacts;
    UPROPERTY() TObjectPtr<UTextRenderComponent> StationReadout;
    FAquilaCampaign Training;
    double RechargeAt = 0.;
    FVector Muzzle;
    bool bLocked=false;
    void Shuttle(USceneComponent* Frame = nullptr, const TCHAR* Name = TEXT("PEREGRINE"));
    void Arrivals();
};
