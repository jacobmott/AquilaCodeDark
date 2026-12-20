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
    bool bRaid=false, bExtracted=false, bLost=false, bMiner=false;
    int32 Wave=0, Ammo=0;
    float BreakLeft=0.f, EscapeLeft=0.f;
    FVector Miner=Flagship, MinerFacing=FVector::ForwardVector;
    FAquilaLanding Landing;
    int32 ShoreCargo=0;
    bool DeployGuards();
    void BeginRaid(const FAquilaAtlasWorld& Site,const FAquilaRaidFit& Loadout);
    void Extract();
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

private:
    double Time=0., Remainder=0., RaidClock=0.;
    float Cooldown=0.f, LaunchDelay=0.f;
    int32 Payload=0;
    bool bOre=false, bHeavy=false;
    FRandomStream Stream;
    TOptional<FAquilaOrbitShip> Escort;
    int32 MiningTicks=0;

    bool Locked() const { return bAway || bLost || bExtracted || EscapeLeft>0.f; }
    int32 Magazine() const { return 22+Fit.Tier*4; }
    int32 WingSize() const { return 1+Fit.Tier/2; }
    void OpenWave();
    void RaidStep();
    void MineStep();
    void GroundStep();
    void LoseShip();

    void Step();
    void Spawn(bool bLarge,bool bFriendly,bool bRaider,int32 Slot);
    void Fight();
    void Recover();
    void Drop(const FVector& Position,bool bLarge,int32 Extra=0);
    int32 NearestWreck(const FVector& Position) const;
};
