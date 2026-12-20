#pragma once

#include "AquilaOrbitBattle.h"
#include "AquilaRaidFit.h"

namespace AquilaShipyard
{
constexpr int32 MaxFleet=1024;
constexpr int32 MaxStock=1000000000;
enum : int32 { Recycler=1, Relay=2 };
constexpr int32 SecondsPerSupply=60;
constexpr int32 BufferSeconds=6*SecondsPerSupply;
inline bool RegionValid(int32 G) { return G>=0 && G<AquilaAtlas::Galaxies; }
inline bool TierValid(int32 T) { return T>=0 && T<4; }
}

// The fitting plan does not reserve stock. Only launch moves gear aboard.
// IDs are local to a galaxy. Retired numbers are never reused.
struct FAquilaBase
{
    int32 Stock=15, City=1, Unlocked=0, Losses=0, Trips=0, Secured=0, Fleet[4]={1,0,0,0};
    FAquilaRaidFit Fit;
    int32 NextSerial=2;
    TArray<int32> Berths[4]={{1},{},{},{}};

    // The last accounting time remains a lower bound even while paused.
    int32 Recovered=0, Installed=0, StoredSeconds=0;
    int64 RunningSince=0;
    int32 Production(int64 Now) const;
    int32 FreightShifts() const { return (Installed&AquilaShipyard::Relay) ? 1 : 2; }

    int32 Bays() const { return 5+Fit.Tier+City; }
    int32 Docked() const { return Fleet[0]+Fleet[1]+Fleet[2]+Fleet[3]; }
};

// One journal covers the fleet, freight, deployed ship and crates pending
// delivery. The cargo store acknowledges a delivery by its persistent ID.
struct FAquilaShipyard
{
    TMap<int32,FAquilaBase> Bases;
    FAquilaOrbitBattle Battle;
    bool bActive=false, bFault=false;
    int32 Serial=0;
    int32 From=INDEX_NONE, To=INDEX_NONE, Days=0;
    FGuid DeliveryId;
    int32 Delivery[6]={};
    FString Status;

    bool Load(const FString& Folder);
    bool Save();
    bool Found(int32 G);
    bool Build(int32 G,int32 Tier);
    bool Pick(int32 G,int32 Tier);
    bool Gear(int32 G,int32 Slot,int32 Delta);
    bool Grow(int32 G);
    bool Work(int32 G);
    bool ToggleModule(int32 G,int32 Bit,int64 Now);
    bool CollectSupplies(int32 G,int64 Now);
    bool Send(int32 G,int32 Destination);
    bool Launch(const FAquilaAtlasWorld& Site);
    bool Resolve();
    bool AckDelivery();

private:
    FString Directory;
    uint32 Revision=0, Checksum=0;
    uint32 Parent=0;
    int32 LastGalaxy=INDEX_NONE, LastSerial=0, LastTier=0, LastHaul=0, LastGain=0;
    bool bLastLost=false;
    FString Receipt() const;
    bool Fail(const TCHAR* Reason);
    bool Fault();
    bool CanEdit(int32 G);
    bool Commit(FAquilaShipyard& Next);
    void EndDay();
    bool Valid() const;
    bool Serialize(FArchive& Ar);
    bool ReadSlot(const FString& Path);
};
