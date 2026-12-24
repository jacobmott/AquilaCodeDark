#pragma once

#include "AquilaAtlasData.h"
#include "AquilaRaidFit.h"
#include "AquilaLanding.h"

// Positions relative to the orbital theatre, in cm. Health bars use percentages.
struct FAquilaOrbitShip
{
    FVector Position=FVector::ZeroVector, Facing=FVector::ForwardVector;
    bool bLarge=false, bFriendly=false, bRaider=false;
    float Shield=100.f, Hull=100.f, Cooldown=0.f;
    int32 Haul=0;
    double Phase=0.;
    int32 ClassIndex=0; // scout, gunship, corvette, frigate
};

struct FAquilaOrbitWreck
{
    FVector Position;
    bool bLarge;
    int32 Crates;
};

struct FAquilaOrbitShot
{
    FVector Start, End;
    bool bFriendly, bBlast, bShield;
    float Life;
};

// One live site per visited planet. The host drains Delivered only after a cargo commit.
struct FAquilaOrbitBattle
{
    FAquilaAtlasWorld World;
    TArray<FAquilaOrbitShip> Ships;
    TArray<FAquilaOrbitWreck> Wrecks;
    TArray<FAquilaOrbitShot> Shots;
    FVector Flagship=FVector(0,-540,0), Facing=FVector(0,1,0);
    FVector Port=FVector(870,-620,0), Shuttle=Flagship, ShuttleFacing=FVector::ForwardVector;
    float Shield=100.f, Hull=100.f, ShuttleHull=100.f;
    bool bAway=false, bHunting=false, bHarvesting=false, bSalvaging=false, bUpgraded=false, bShuttle=false;
    bool bMoving=false;
    FVector Waypoint=FVector::ZeroVector;
    int32 Ore=0, Delivered[6]={}, Landed=0, Stolen=0, Raids=0;
    FString Status;

    // A raid owns one deployed fit and an exposed hold until the host commits a terminal outcome.
    FAquilaRaidFit Fit;
    EAquilaCutterKit Kit=EAquilaCutterKit::Stock;
    bool Cooling() const { return Kit==EAquilaCutterKit::Ice && !bMoving && !bHunting && !Locked(); }
    bool CoveringShuttle() const
    {
        return Cooling() && Shield>0.f && bShuttle && FVector::DistSquared(Flagship,Shuttle)<=620.*620.;
    }
    bool bRaid=false, bExtracted=false, bLost=false, bMiner=false;
    int32 Wave=0, Ammo=0;
    // The original lead fighter spawns first. Ordered removals keep it at
    // index zero until destroyed. Reinforcements never inherit its pilot.
    int32 ScoutRounds=INDEX_NONE;
    float BreakLeft=0.f, EscapeLeft=0.f;
    FVector Miner=Flagship, MinerFacing=FVector::ForwardVector;
    FAquilaLandingPlan Opening;
    FAquilaLanding Landing;
    int32 ShoreCargo=0;
    // The dropship has one tool berth. A rig shares the returning shore crates.
    static constexpr int32 DrillDeadline=300;
    static constexpr int32 FleetLogsPerCrate=4;
    bool bDrilling=false, bLogging=false;
    // The shipyard lends its extra machine to this sortie. The solo order
    // always brings one machine and the two-ship order still uses two per pad.
    bool bHarvester=false;
    static int32 CrewForHull(int32 Tier,bool Extra)
    {
        const int32 Standard=Tier==3 ? 3 : Tier>=1 ? 2 : 1;
        return FMath::Min(3,Standard+int32(Extra));
    }
    int32 ConvoySize() const { return CrewForHull(Fit.Tier,bHarvester); }
    // Distinguish original timber runs on the same coordinates during replay.
    bool bForestSurvey=false;
    int32 ForestKind() const;
    bool ToolBerthOpen() const;
    bool CanDeployCover() const;
    bool DeployCover();
    bool StartDrill();
    bool StartDefendedMine();
    bool StartLogging();
    bool StartConvoy();
    bool StartFleet();
    bool RecallConvoy(int32 Side=0);
    int32 HarvestedTimber() const
    {
        if (!bLogging || bLost) return 0;
        // A fleet can jump with the first ship's cargo while its partner is still on the road.
        if (Landing.Fleet()) return FleetLogsPerCrate*ShoreCargo;
        if (!Landing.bWon || Landing.bTransportLost) return 0;
        return ShoreCargo*(Landing.TimberLoads ? 2*Landing.Harvesters : 1);
    }
    bool CanOrderSecondRun() const;
    bool OrderSecondRun();
    int32 DrilledIron() const
    {
        if (!bDrilling || bLost || !Landing.bWon || Landing.bTransportLost) return 0;
        return ShoreCargo*(Landing.DefendedMine() ? Landing.StowedLoads() : Landing.bSecondRun ? 2 : 1);
    }
    // One marked hull per sortie. The shipyard owns its identity and grade.
    enum class ERecovery : uint8 { None, Ready, Ordered, Inbound, Aboard };
    ERecovery Recovery=ERecovery::None;
    int32 RecoveryGrade=INDEX_NONE;
    static FVector BeaconPosition() { return FVector(-340.,-85.,480.); }
    int32 FreeSlots() const
    {
        int32 Reserved=0;
        if (Landing.Fleet())
        {
            for (int32 Side=0;Side<2;++Side)
                if (Landing.LiftExposed(Side)) Reserved+=Landing.Lift(Side).TimberLoads;
        }
        else if (!Landing.bTransportLost && Landing.Tick<Landing.FinishTick())
            Reserved=Landing.TimberLoads+Landing.MineSlots;
        return Fit.Capacity()-Landed-Payload-int32(Recovery==ERecovery::Ordered)-Reserved;
    }
    bool OrderRecovery();
    bool RecoveryValid(int32 Grade) const;
    // The skiff crew boards through the airlock. Cargo slots and the salvage tug stay independent.
    enum class ERescue : uint8 { None, Seeking, Aboard, Missed };
    ERescue Rescue=ERescue::None;
    static constexpr int32 AirTicks=18*30, TransferTicks=3*30;
    int32 AirLeft=0, Transfer=0;
    static FVector Lifeboat() { return FVector(-240.,345.,0.); }
    bool Assisting() const { return Rescue==ERescue::Seeking; }
    bool InReach() const { return !bMoving && !bHunting && FVector::DistSquared(Flagship,Lifeboat())<=285.*285.; }
    bool ApproachPod();
    bool RescueValid() const;
    // The rescued crew reports a fixed minefield. It never follows the ship.
    enum class EAmbush : uint8 { None, Incoming, Armed, Evaded, Hit };
    EAmbush Ambush=EAmbush::None;
    static constexpr int32 FuseTicks=240;
    static constexpr double BlastRadius=350.;
    static constexpr float MineDamage=45.f;
    static FVector MineCenter() { return {0.,-540.,0.}; }
    FVector SafePoint() const { return {World.LinkedEnvoy() ? 215. : -215.,110.,0.}; }
    bool Exposed() const { return FVector::DistSquared2D(Flagship,MineCenter())<=BlastRadius*BlastRadius; }
    int32 Fuse() const { return FuseTicks-FMath::RoundToInt(Time*30.); }
    bool Incoming() const { return Ambush==EAmbush::Incoming; }
    bool Armed() const { return Ambush==EAmbush::Armed; }
    bool AmbushValid() const;
    bool TakeRoute();
    enum class ETrace : uint8 { None, First, Second, Depot, Aboard, Given, Funded };
    ETrace Trace=ETrace::None;
    bool Tracking() const { return Trace>=ETrace::First && Trace<=ETrace::Depot; }
    bool HasCache() const { return Trace==ETrace::Aboard; }
    bool Supplied() const { return Trace==ETrace::Given || Trace==ETrace::Funded; }
    bool ClearedBay() const { return HasCache() || Trace==ETrace::Given; }
    FVector SignalPoint() const;
    bool FollowSignal();
    // The agreement and the guard sortie are mutually exclusive for this raid.
    bool bSharedMine=false;
    int32 SignedOre=0;
    bool CanHail() const;
    bool CanShare() const;
    bool ShareMine(int32 Amount=1);
    bool DeployGuards();
    void BeginRaid(const FAquilaAtlasWorld& Site,const FAquilaRaidFit& Loadout);
    void Extract();
    enum class EService { Unavailable, Combat, Late, NoPack, Full, Ready };
    static constexpr int32 ServiceTicks=600;
    EService ServiceState(int32 Index) const;
    int32 ServiceBudget() const;
    FString ServiceMargin() const;
    int32 Magazine() const { return 22+Fit.Tier*4; }
    void Service(int32 Index);
    void SkipBreak();
    static FString Forecast(int32 Danger,int32 Number);
    static void WaveCounts(int32 Danger,int32 Number,int32 (&Out)[4]);
    static int32 MiningCrates(int32 Danger) { return (Danger+1)/2; }
    float WingHealth() const;
    bool SerializeRaid(FArchive& Ar);

    void Begin(const FAquilaAtlasWorld& Site);
    void Tick(float Seconds);
    void SeedWreck(bool bLarge);
    void Navigate(FVector Goal);
    void Hunt();
    void Defend();
    void Harvest();
    void Salvage();
    void Retreat();
    void Return();
    void Upgrade();
    int32 Threats() const;
    int32 Unclaimed() const;
    int32 ShuttleLoad() const { return Payload; }
    float BatteryWait() const { return FMath::Max(0.f,Cooldown); }

private:
    double Time=0., Remainder=0., RaidClock=0.;
    float Cooldown=0.f, LaunchDelay=0.f;
    int32 Payload=0;
    bool bOre=false, bHeavy=false;
    FRandomStream Stream;
    TOptional<FAquilaOrbitShip> Escort;
    int32 MiningTicks=0;

    bool Departing() const { return bAway || bLost || bExtracted || EscapeLeft>0.f; }
    bool Locked() const { return Departing() || Incoming(); }
    int32 WingSize() const { return 1+Fit.Tier/2; }
    void OpenWave();
    void RaidStep();
    void RescueStep();
    void TraceStep();
    void MissPod();
    void MineStep();
    void GroundStep();
    void LoseShip();

    void Step();
    void Spawn(bool bLarge,bool bFriendly,bool bRaider,int32 Slot);
    void Fight();
    void Recover();
    void LeaveBeacon();
    void Drop(const FVector& Position,bool bLarge,int32 Extra=0);
    int32 NearestWreck(const FVector& Position) const;
};
