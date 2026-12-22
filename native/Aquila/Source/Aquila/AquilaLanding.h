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
};

// Fixed 30 Hz. Replay the initial loadout before applying any live orders.
struct FAquilaLanding
{
    static constexpr int32 End=1200;
    static constexpr int32 SecondOpen=690, SecondClose=889, Extra=720;
    int32 Tick=0;
    bool bWon=false, bSecondRun=false;
    int32 FinishTick() const { return End+(bSecondRun ? Extra : 0); }
    // The miner unloads in the bay between trips.
    int32 MinerTick() const { return Tick-(bSecondRun && Tick>=1010 ? Extra : 0); }
    // Hold the ramp open. Combat and orders stay on the original clock.
    int32 PickupTick() const
    {
        return bSecondRun ? Tick-FMath::Clamp(Tick-(SecondClose+1),0,Extra) : Tick;
    }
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
    FVector Ship() const;
    FVector Shipment(int32 Slot) const;
    double Ramp() const;
};
