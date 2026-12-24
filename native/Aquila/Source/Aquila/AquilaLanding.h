#pragma once

#include "CoreMinimal.h"

enum class EAquilaGroundRole : uint8 { Armor, Infantry, Drone, Walker };
enum class EAquilaWalkerOrder : uint8 { Auto, Siege, Assault, Flight, Scout, Recall, Strike };
enum class EAquilaScoutMode : uint8 { Docked, Survey, Returning, Dive, Spent };

// One launch, two chassis. Scout commands are never opening roles.
struct FAquilaLandingPlan
{
    using EOrder=EAquilaWalkerOrder;
    EOrder Roles[2]={EOrder::Auto,EOrder::Auto};
    bool Valid() const { return Roles[0]<=EOrder::Flight && Roles[1]<=EOrder::Flight; }
    bool Custom() const { return Roles[0]!=EOrder::Auto || Roles[1]!=EOrder::Auto; }
    static const TCHAR* Name(EOrder Role);
    FString Summary() const;
};

struct FAquilaWalkerOrder
{
    int32 Tick=0, Slot=0;
    EAquilaWalkerOrder Job=EAquilaWalkerOrder::Auto;
};

struct FAquilaBattery
{
    FVector At=FVector::ZeroVector,Impact=FVector::ZeroVector;
    double Yaw=0.;
    int32 HP=3, Hit=0, Flash=0;
};

struct FAquilaShell
{
    FVector From=FVector::ZeroVector,To=FVector::ZeroVector;
    int32 Age=0,Target=INDEX_NONE;
    bool bEnemy=false;
    static constexpr int32 Duration=27;
    FVector Position(double Frame) const;
};

struct FAquilaScout
{
    EAquilaScoutMode Mode=EAquilaScoutMode::Docked;
    FVector At=FVector::ZeroVector,Impact=FVector::ZeroVector;
    int32 Age=0, Flash=0, Target=INDEX_NONE;
    bool bSpotted=false, bLaunched=false;
};

struct FAquilaGroundUnit
{
    EAquilaGroundRole Role=EAquilaGroundRole::Armor;
    FVector At=FVector::ZeroVector; // Ground contact or drone altitude, metres
    double Run=0., Bank=0., Size=1., Flight=0.;
    bool bSiege=false, bHeavyFrame=false, bRampLaunch=false;
    void MountRole(EAquilaWalkerOrder Job);
    int32 Swing=0, Cool=0, ModeTicks=0;
    bool Heavy() const { return Role==EAquilaGroundRole::Walker; }
    FVector Dock() const;
    EAquilaWalkerOrder Order=EAquilaWalkerOrder::Auto;
    FAquilaScout Scout;
    int32 FallenTicks=0;
    FVector Pivot() const;
    FVector Muzzle() const;
    FVector Optic() const;
    double CenterHeight() const
    {
        if (Heavy()) return (bSiege ? 5.63 : 4.21)*Size;
        return (Role==EAquilaGroundRole::Drone ? 1.22 : 1.79)*Size;
    }
    double Yaw=0., Pitch=0., Pace=0.;
    int32 HP=100;
    bool bEnemy=false, bVisible=false;
    int32 Target=INDEX_NONE, Flash=0;
    FVector Impact=FVector::ZeroVector;
    int32 Hit=0;
    // Trial reinforcements keep their own clock, corridor and attack order.
    int32 ArrivalTick=0;
    double Lane=0.;
    bool bBreach=false;
};

// Cargo, damage and departure belong to each dropship. The original lift
// remains the default for old saves and all single-ship landings.
struct FAquilaLift
{
    static constexpr int32 End=1200;
    static constexpr int32 LoggingCycle=900, UnloadDelay=90, MaxTimberLoads=3;
    static constexpr int32 StowTick=1080, RecallWindow=120, TransportMaxHP=300, WreckTicks=90;
    // Zero keeps the original 40-second landing, including older forest saves.
    int32 TimberLoads=0;
    int32 Harvesters=1, BookedLoads=0;
    int32 TransportHP=TransportMaxHP, TransportHit=0, TransportLostTick=0, RecallTick=0;
    FVector TransportImpact=FVector::ZeroVector;
    bool bTransportLost=false, bRecalled=false;
    int32 LoggingDelay() const { return TimberLoads ? UnloadDelay+(TimberLoads-1)*LoggingCycle : 0; }
};

// Disposable forest exercise. No practice state belongs to a campaign replay.
struct FAquilaPracticeTuning
{
    bool bActive=false;
    int32 Threat=0, Fire=100, Warning=0, WavePace=100, Effects=0;
    int32 LiftSpeed=100, CrewSpeed=100, Window=FAquilaLift::RecallWindow, Buffer=0;
    int32 Retargets=0, WarnedWave=0, WaveClock=100;
};

struct FAquilaPracticeLift
{
    // Work and climb are hundredths of a tick. The other times are absolute
    // landing ticks so changing a speed cannot move an earlier event.
    int32 Work=0, Climb=0, Loads=0;
    int32 Filled=0, Close=0, QueuedUntil=0, Returned=0;
};

// Fixed 30 Hz. Replay the initial loadout before applying any live orders.
struct FAquilaLanding : public FAquilaLift
{
    static constexpr int32 SecondOpen=690, SecondClose=889, Extra=720;
    int32 Tick=0;
    bool bWon=false, bSecondRun=false;
    // A pair of low log stacks fronts the two infantry stops. The standing
    // guns clear the top, while incoming rounds aimed at the torso hit timber.
    static constexpr double CoverDepth=.5, CoverWidth=5., CoverHeight=1.45;
    static constexpr int32 CoverMaxHP=48, CoverRise=45;
    int32 CoverTick=0, CoverHP[2]={}, CoverHit[2]={};
    FVector CoverImpact[2]={FVector::ZeroVector,FVector::ZeroVector};
    static FVector CoverBase(int32 Side) { return FVector(3.8,Side ? 12.5 : -12.5,0.); }
    void RaiseCover();
    // The two pads share a battlefield and six guards, but never share a hold.
    FAquilaLift Wing;
    int32 FleetTick=0;
    bool Fleet() const { return Wing.BookedLoads>0; }
    bool HasLift(int32 Side) const { return Side==0 || (Side==1 && Fleet()); }
    const FAquilaLift& Lift(int32 Side) const { return Side ? Wing : static_cast<const FAquilaLift&>(*this); }
    FAquilaLift& Lift(int32 Side) { return Side ? Wing : static_cast<FAquilaLift&>(*this); }
    static FVector PadOffset(int32 Side) { return FVector(0.,Side ? -40. : 0.,0.); }
    void StartFleet(int32 First,int32 Second);
    int32 LiftEnd(int32 Side) const;
    bool LiftRecovered(int32 Side) const;
    bool LiftExposed(int32 Side) const;
    bool AnyExposed() const { return LiftExposed(0) || LiftExposed(1); }
    int32 Wave=1, LastWaveTick=1;
    bool Convoy() const { return bWalkers && Harvesters>1 && TimberLoads>0; }
    // One drill refills the same one or two reserved crates. Old mines have
    // no reservation and keep the earlier single / double trip rules.
    static constexpr int32 MineStow=1010, MineCycle=840, MaxMineTrips=3;
    int32 MineSlots=0, MineOrders[MaxMineTrips-1]={}, MineCoverTicks=0;
    bool DefendedMine() const { return MineSlots>0; }
    bool Defended() const { return Convoy() || DefendedMine(); }
    int32 MineTrips() const;
    int32 MineIndex() const;
    bool CanOrderMineLoad() const;
    bool OrderMineLoad();
    // Derived from the live or replayed flight, never another saved order.
    enum class EPickup : uint8 { Working, Queued, Ready, Continuing, Accepted, Closing, Airborne, Recovered, Lost };
    EPickup PickupState(int32 Side=0,bool Held=false) const;
    FString PickupMessage(int32 Side=0,bool Held=false) const;
    int32 StowedLoads(int32 Side=0) const;
    bool CanRecall(int32 Side=0) const;
    bool RecallTransport(int32 Side=0);
    int32 ReturnedTimber() const;
    FAquilaPracticeTuning Practice;
    FAquilaPracticeLift Clocks[2];
    bool PracticeRecall(int32 Side);
    bool RecallQueued(int32 Side) const;
    int32 WindowLeft(int32 Side=0) const;
    int32 LoadIn(int32 Side) const;
    int32 LastStow(int32 Side) const;
    int32 CrewTick(int32 Side) const;
    void AdvancePractice(int32 Side);
    int32 NextWaveTick() const;
    // Project a recall made now. A positive value beats the next scheduled gate.
    // Damage or changing the practice dials can still change the outcome.
    TOptional<int32> RecallLead() const;
    FString RecallForecast() const;
    int32 FinishTick() const { return Fleet() ? FMath::Max(LiftEnd(0),LiftEnd(1)) : LiftEnd(0); }
    // The miner unloads in the bay between trips.
    int32 MinerTick() const
    {
        if (DefendedMine()) return FMath::Min(MineStow,(bTransportLost ? TransportLostTick : Tick)-MineIndex()*MineCycle);
        return Tick-(bSecondRun && Tick>=1010 ? Extra : 0);
    }
    // Hold the ramp open. Combat and orders stay on the original clock.
    int32 PickupTick(int32 Side=0) const;
    bool bMixed=false, bWalkers=false;
    int32 Difficulty=1;
    FAquilaBattery Forts[2];
    TArray<FAquilaWalkerOrder> Orders;
    TArray<FAquilaShell> Shells;
    void DeployWalkers(int32 Danger,const FAquilaLandingPlan& Plan);
    void WalkerStep();
    bool Command(int32 Slot,EAquilaWalkerOrder Job);
    TArray<FAquilaGroundUnit> Units;

    int32 FriendlyAlive() const;
    int32 EnemyAlive() const;
    void Begin(int32 Danger,bool bLegacy=false,bool bPriorMix=false,const FAquilaLandingPlan& Plan={});
    void FormUp(int32 Danger);
    void MixedStep();
    void Step();
    FVector Ship(int32 Side=0) const;
    FVector Shipment(int32 Slot) const;
    double Ramp(int32 Side=0) const;
};
