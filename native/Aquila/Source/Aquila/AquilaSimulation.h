#pragma once

#include "CoreMinimal.h"
#include "AquilaWeapons.h"
#include "AquilaDefenses.h"
#include "AquilaAmmunition.h"
#include "AquilaHullLayout.h"
#include "AquilaTurretSupply.h"
#include "AquilaPropulsion.h"

// Simulation positions and velocities are meters and meters/second, independent of rendering and device quality.
enum class EAquilaOrder : uint8 { Hold, Approach, CombatRange, Withdraw, Signal, Recover };
enum class EAquilaExpedition : uint8 { Available, Travel, Survey, Battle, Salvage, Complete, Failed };

struct FAquilaTurret
{
    static constexpr int32 MountCount = AquilaHulls::GunCount;
    int32 Mount = INDEX_NONE;
    EAquilaWeapon Weapon = EAquilaWeapon::TwinTurrets;
    EAquilaAmmo Ammo = EAquilaAmmo::Standard;
    bool bIntercept = false;
    FTransform MountedPose(bool bEnemy) const;
    FVector Muzzle(bool bEnemy,int32 Barrel=0) const;
    static FVector BarrelTip(EAquilaWeapon Type,int32 Barrel);
    static bool IsPlasma(EAquilaWeapon Type) { return Type == EAquilaWeapon::PlasmaCaster || Type == EAquilaWeapon::PulseRepeater; }
    double BaseDamage() const;
    const TCHAR* RoundsName() const;
};

struct FAquilaTurretRack
{
    TArray<FAquilaTurret> Stock; // Stable item indices; an unassigned item stays in this ship's inventory.
    int32 At(int32 Mount) const;
    int32 Installed() const;
    bool Place(int32 Item, int32 Mount);
    bool Fit(int32 Mount, EAquilaWeapon Type);
};

struct FAquilaShipLoadout
{
    EAquilaWeapon Weapon = EAquilaWeapon::TwinTurrets;
    bool bPiercing = false;
    EAquilaArmor Armor = EAquilaArmor::Light;
    bool bShield = true;
    bool bWeave = false;
    TOptional<FAquilaTurretRack> Rack;
    bool bReserveCapacitor = false;
    bool bShieldRecharger = false;
    EAquilaHullSide ReinforcedSide = EAquilaHullSide::None;
    bool bReservePlates=false, bEchoDecoys=false, bEscort=false;
    int32 FighterBerths=2;
    int32 EmbarkedFighters() const { return bEscort ? FMath::Clamp(FighterBerths,1,FAquilaCarrierStores::MaxFighters) : 0; }
    bool UsesPlasma() const { return FAquilaTurret::IsPlasma(Weapon); }
    int32 StarterCount() const { return Weapon == EAquilaWeapon::TwinTurrets ? 2 : 1; }
    FAquilaTurret Starter(int32 Item) const;
    void PrepareRack(int32 Available=FAquilaTurret::MountCount);
    void ClearFitting();
};

struct FAquilaDuelLoadout
{
    static FAquilaDuelLoadout Carriers();
    FAquilaShipLoadout Resolute;
    FAquilaShipLoadout Sentinel{EAquilaWeapon::KineticCannon, false, EAquilaArmor::Reinforced, true};
    FAquilaShipLoadout& ForShip(bool bEnemy) { return bEnemy ? Sentinel : Resolute; }
    const FAquilaShipLoadout& ForShip(bool bEnemy) const { return bEnemy ? Sentinel : Resolute; }
};

struct FAquilaShotTally
{
    int32 Hits = 0;
    int32 Blocked = 0;
    int32 Misses = 0;
    int32 Intercepted = 0;
};

struct FAquilaScreenShot
{
    uint64 TargetId;
    bool bEnemy;
    FVector Origin;
    FVector Position;
    double Time = 0;
    double Duration;
    EAquilaWeapon Weapon=EAquilaWeapon::TwinTurrets;
};

struct FAquilaInterceptFlash
{
    FVector Position;
    double Age = 0;
};

struct FAquilaDuelStats
{
    TOptional<FAquilaCarrierFlight> Flight;
    FAquilaHelmReports HelmReports[2];
    FVector Axis;
    FVector Sideways;
    FAquilaShotTally Shots[2];
    bool bReserveSpent[2] = {};
    uint64 NextRoundId = 0;
    TArray<FAquilaScreenShot> ScreenShots;
    TArray<FAquilaInterceptFlash> Flashes;
    // Stable inventory indices, one instrumented twin on each fitted carrier.
    bool bSpatialTwins = false;
    int32 TwinItem[2] = {INDEX_NONE, INDEX_NONE};
    EAquilaTwinAim TwinAim = EAquilaTwinAim::Barrel;
};

struct FAquilaFiringCycle
{
    double Clock[FAquilaTurret::MountCount] = {0.4, 0.65};
    int32 Burst[FAquilaTurret::MountCount] = {};
    bool Blocked[FAquilaTurret::MountCount] = {};
    uint8 BrokenBarrels[FAquilaTurret::MountCount] = {}; // Two bits per inventory item, encounter-local.
    TMap<int32,FVector2D> BarrelBreakTimes; // Inventory item, then barrel. Rebuilding a view must not reheat old damage.
    TMap<int32,FAquilaReceiverDamage> Receivers; // Follows the fitted item, including when moved to another mount.
    double Deployment = 0;
    // Physical fitting, then barrel. Purely visual, reset at a new encounter and never saved.
    TMap<int32, FVector2D> LastMuzzleTime;
    void RecordShot(const FAquilaTurret& Gun, int32 Barrel, double Time);
};

struct FAquilaRound
{
    FVector Position = FVector::ZeroVector;
    FVector Velocity = FVector::ZeroVector;
    double Age = 0;
    bool bEnemy = false;
    EAquilaAmmo Ammo = EAquilaAmmo::Standard;
    bool HitsShield(double Charge) const { return Charge > 0 && Ammo != EAquilaAmmo::Phase; }
    double FighterDamage() const;
    double DamageScale = 1; // Captured at launch; upgrades never change a round already flying.
    int32 Turret = INDEX_NONE;
    EAquilaWeapon Weapon = EAquilaWeapon::TwinTurrets;
    uint64 Id = 0;
    bool bClaimed = false;
    bool bMeshFlight = false;
    bool bEchoSeeker=false, bDrawnToDecoy=false, bFighterGun=false;
    int32 FighterTarget=INDEX_NONE;
    FVector EchoTarget=FVector::ZeroVector;
};

struct FAquilaImpact
{
    // Contact and incoming direction in the struck ship's frame, in simulation meters.
    FVector LocalContact = FVector::ZeroVector;
    FVector LocalDirection = FVector::ForwardVector;
    uint64 Serial = 0;
    double Age = 0;
    bool bTargetEnemy = false;
    bool bShield = false;
    bool bBlocked = false;
    bool bHull = false;
    bool bDestroyed = false;
    uint64 RoundId = 0;
    FVector SurfaceNormal = FVector::ZeroVector; // Nonzero for a contact measured on the fitted geometry.
    int32 StruckBarrel = INDEX_NONE;
    int32 StruckMount = INDEX_NONE;
    EAquilaReceiverContact ReceiverContact = EAquilaReceiverContact::None;
};

// Powered-shield travel since the last presentation tick, in the target's displayed frame.
// The final segment ends at physical contact, even when the projectile disappears this tick.
struct FAquilaPhasePath
{
    FVector Start, End;
    bool bTargetEnemy, bMeshFlight, bStopped;
};
using FAquilaPhasePaths = TMap<uint64, FAquilaPhasePath>;

// All sections inherit this world-space pose and momentum when the live carrier breaks.
struct FAquilaWreck
{
    FVector Origin = FVector::ZeroVector;
    FVector Velocity = FVector::ZeroVector;
    double Yaw = 0., YawRate = 0., Age = 0.; // Degrees, radians per second, simulation seconds.
};

struct FAquilaCampaign
{
    static constexpr int32 SchemaVersion = 4;
    static constexpr int32 GenerationVersion = 1;
    static constexpr int32 MaxRounds = 160;
    static constexpr int32 SalvageReward = 120;
    static constexpr int32 UpgradeCost = 100;
    static constexpr double SurveyDuration = 90;
    static constexpr double RecoveryDuration = 45;
    static constexpr double ExpeditionDamageScale = 0.035;
    static constexpr double HullRadius = 2200;
    static constexpr double ShieldRadius = 3000;
    FString CampaignId = FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphens);
    FString RevisionId;
    FString ParentRevisionId;
    int32 Sequence = 0;
    int32 WorldSeed = 7142;
    int32 Victories = 0;
    int32 ExpeditionNumber = 0;
    int32 CompletedExpeditions = 0;
    int32 Salvage = 0;
    int32 PortTurretLevel = 0;
    EAquilaExpedition Expedition = EAquilaExpedition::Available;
    FVector SignalPosition = FVector::ZeroVector;
    double ExpeditionSeconds = 0;
    double SurveySeconds = 0;
    double RecoverySeconds = 0;
    FVector ShipPosition = FVector::ZeroVector;
    FVector EnemyPosition = FVector(35000, 12000, 0);
    double Heading = 0;
    double Shield = 100;
    double Hull = 100;
    double EnemyShield = 100;
    double EnemyHull = 100;
    double BattleTime = 0;
    double StepRemainder = 0;
    FAquilaDuelLoadout Loadout;
    TOptional<FAquilaDuelStats> DuelStats; // Present only in the unsaved simulator.
    TOptional<FAquilaTurretSupply> TrialSupply; // Only the dedicated turret exercise installs this fitting.
    FAquilaFiringCycle Guns[2] = {{}, {{1.5, 0.65}, {}}};
    EAquilaOrder Order = EAquilaOrder::Hold;
    bool bBattle = false;
    bool bHoldFire = false;
    bool bArmorBlocked = false;
    bool bEnemyArmorBlocked = false;
    TArray<FAquilaRound> Rounds;
    TArray<FAquilaImpact> Impacts; // Cosmetic; never persisted or used for damage.
    TOptional<FAquilaWreck> Wrecks[2];
    void AdvanceWrecks(double Seconds);
    uint64 LastImpactSerial = 0;
    uint64 NextPhaseVisualId = 0;
    uint32 EncounterGeneration = 0;

    bool CoreFailing(bool bGlacier) const;
    bool HullPresent(bool bGlacier) const;
    FAquilaImpact& NewImpact(bool bGlacier);

    int32 RoundLimit() const;
    bool StartPractice();
    void BeginEncounter();
    void BeginDuel(const FAquilaDuelLoadout& Fitting, bool bSpatialTwins=false);
    FRotator HullFacing(bool bGlacier) const;
    void StepCarrierFlight(double Seconds, bool bManeuver);
    void SelectDuelTwin(bool bEnemy);
    const FAquilaTurret* DuelTwin(bool bEnemy) const;
    void EditDuelShip(bool bEnemy, TFunctionRef<void(FAquilaShipLoadout&)> Edit);
    void BeginExpeditionBattle();
    bool StartExpedition();
    bool ExpeditionAction();
    bool UpgradePortTurret();
    bool ExpeditionActive() const;
    bool CanExpeditionAction() const;
    bool CanUpgradePortTurret() const;
    void AdvanceExpedition(double Seconds);
    FString ExpeditionActionLabel() const;
    FString ExpeditionStatus() const;
    FString UpgradeStatus() const;
    FString OrderStatus() const;
    void Advance(double Seconds, FAquilaPhasePaths* PhasePaths = nullptr);
    void Step(double Seconds, FAquilaPhasePaths* PhasePaths = nullptr);
    // Standalone practice scenes use their own fixed display prop.
    bool bFixedRangeProp = false;
    FVector MountedMuzzle(const FAquilaTurret& Gun,bool bEnemy,int32 Barrel=0) const;
    static constexpr double BatteryTravelSeconds = 1.5;
    bool WantsBattery(bool bEnemy, double Range) const;
    void StowBatteries(double Seconds);
    // Emit from a ready battery. The simulation clock handles deployment before calling this.
    void FireBattery(bool bEnemy, const FVector& TargetVelocity, double Range, double Seconds, bool bReady=true);
    void AdvanceScreenShots(double Seconds);
    void SetPiercing(bool bEnabled);
    FString CombatStatus() const;
    static bool SegmentHitsSphere(const FVector& Start, const FVector& End, const FVector& Center, double Radius, FVector* Entry = nullptr);
};
