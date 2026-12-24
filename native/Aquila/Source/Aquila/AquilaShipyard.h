#pragma once

#include "AquilaOrbitBattle.h"
#include "AquilaRaidFit.h"
#include "AquilaKestrel.h"

namespace AquilaShipyard
{
constexpr int32 MaxFleet=1024;
constexpr int32 MaxStock=1000000000;
constexpr int32 KitPrice=4;
constexpr int32 RescueReward=4;
constexpr int32 DepotReward=5;
inline uint8 Partner(const FAquilaAtlasWorld& Site)
{
    return uint8(Site.LinkedEnvoy() ? EAquilaCutterKit::Silk : EAquilaCutterKit::Ice);
}
inline int32 LocalAddress(const FAquilaAtlasWorld& Site)
{
    return Site.System*AquilaAtlas::Planets+Site.Planet;
}
inline EAquilaCutterKit LocalKit(int32 Tech)
{
    return Tech==0 ? EAquilaCutterKit::Silk : Tech==5 ? EAquilaCutterKit::Ice : EAquilaCutterKit::Stock;
}
enum : int32 { Recycler=1, Relay=2 };
constexpr int32 SecondsPerSupply=60;
constexpr int32 BufferSeconds=6*SecondsPerSupply;
inline bool RegionValid(int32 G) { return G>=0 && G<AquilaAtlas::Galaxies; }
inline bool TierValid(int32 T) { return T>=0 && T<4; }
constexpr int32 HarvesterTier=4;
inline int32 OrderPrice(int32 Tier)
{
    return Tier==HarvesterTier ? 4 : TierValid(Tier) ? FAquilaRaidFit::Price(Tier) : 0;
}
inline int32 OrderSeconds(int32 Tier)
{
    return Tier==HarvesterTier ? 5 : TierValid(Tier) ? 6+2*Tier : 0;
}
inline const TCHAR* OrderName(int32 Tier)
{
    return Tier==HarvesterTier ? TEXT("Harvester") : TierValid(Tier) ? FAquilaRaidFit::Name(Tier) : TEXT("");
}
inline FString CrateCount(int32 Count)
{
    return Count==1 ? FString(TEXT("1 crate")) : FString::Printf(TEXT("%d crates"),Count);
}
}

// The fitting plan does not reserve stock. Only launch moves gear aboard.
// IDs are local to a galaxy. Retired numbers are never reused.
struct FAquilaBase
{
    int32 Stock=15, City=1, Unlocked=0, Losses=0, Trips=0, Secured=0, Fleet[4]={1,0,0,0};
    FAquilaRaidFit Fit;
    int32 NextSerial=2;
    TArray<int32> Berths[4]={{1},{},{},{}};
    // Each port has one paid construction slot. Serials are assigned only at handoff.
    int32 OrderTier=INDEX_NONE;
    double ReadyAt=0.; // UTC Unix seconds, including time away from the game.
    bool bHarvester=false;
    // Imported plans belong to the port. Fitted hardware belongs to one hull.
    uint8 Plans=0; // Silk = 1, Ice = 2. Local designs need no plan.
    uint8 Rescued=0; // One rescue for each trading partner at this port.
    uint8 Warned=0; // Settled ambushes, including an early jump or loss.
    uint8 Depots=0; // Stolen supplies delivered, once per partner.
    int32 RestoredAt[2]={INDEX_NONE,INDEX_NONE}; // Exact ocean world, indexed by partner bit minus one.
    uint8 Ferries=0; // Routes use the same exact addresses as the repairs.
    TMap<int32,EAquilaCutterKit> Retrofitted;
    EAquilaCutterKit Kit(int32 Serial) const { return Retrofitted.FindRef(Serial); }
    bool CanFit(EAquilaCutterKit Design,int32 Tech) const
    {
        return (Design==EAquilaCutterKit::Silk || Design==EAquilaCutterKit::Ice) &&
            (Design==AquilaShipyard::LocalKit(Tech) || (Plans&uint8(Design)));
    }

    // The last accounting time remains a lower bound even while paused.
    int32 Recovered=0, Installed=0, StoredSeconds=0;
    int64 RunningSince=0;
    int32 Production(int64 Now) const;
    int32 FreightShifts() const { return (Installed&AquilaShipyard::Relay) ? 1 : 2; }

    int32 Bays() const { return 5+Fit.Tier+City; }
    int32 Docked() const { return Fleet[0]+Fleet[1]+Fleet[2]+Fleet[3]; }
    bool HasBerth() const { return Docked()<AquilaShipyard::MaxFleet && NextSerial!=MAX_int32; }
    FString StockAfter(int32 Spend) const;
    FString NextHull() const;
    FString FleetBrief() const;
};

struct FAquilaLostShip
{
    int32 Galaxy=0, System=0, Planet=0, Serial=0, Tier=0, Grade=0;
    FString Label() const;
};

// One journal covers the fleet, freight, deployed ship and crates pending
// delivery. The cargo store acknowledges a delivery by its persistent ID.
struct FAquilaShipyard
{
    TMap<int32,FAquilaBase> Bases;
    FAquilaOrbitBattle Battle;
    FAquilaKestrelRun TimberRun;
    bool DispatchTimber(int32 Port,int32 Star,int32 Planet,int32 Site,int32 Gear,int32 Job);
    bool CloseTimber();
    bool bActive=false, bFault=false;
    int32 Serial=0;
    int32 From=INDEX_NONE, To=INDEX_NONE, Days=0;
    FGuid DeliveryId;
    FGuid CrewTicket;
    bool bScoutLost=false;
    int32 Delivery[6]={};
    int32 DeliveryIron=0;
    int32 DeliveryTimber=0;
    int32 DeliveryWoodKind=0;
    int32 DeliveryForestDanger=0; // Zero for old receipts already promised a specific wood.
    FString Status;

    bool Load(const FString& Folder);
    bool Save();
    bool Found(int32 G);
    bool Commission(int32 G,int32 Tier,double Now);
    bool CollectOrder(int32 G,double Now);
    bool Build(int32 G,int32 Tier);
    bool Pick(int32 G,int32 Tier);
    bool RefitCutter(int32 G,int32 ExpectedSerial,EAquilaCutterKit Design);
    bool Gear(int32 G,int32 Slot,int32 Delta);
    bool Grow(int32 G);
    bool Work(int32 G);
    bool ToggleModule(int32 G,int32 Bit,int64 Now);
    bool CollectSupplies(int32 G,int64 Now);
    bool Send(int32 G,int32 Destination);
    bool Launch(const FAquilaAtlasWorld& Site,FGuid Escort=FGuid(),const FAquilaLandingPlan& Plan={});
    enum class EVisit : uint8 { Unknown, Shared, Guards };
    EVisit LastVisit(const FAquilaAtlasWorld& Site) const;
    int32 OfferedOre(const FAquilaAtlasWorld& Site) const;
    EAquilaCutterKit OfferedDesign(const FAquilaAtlasWorld& Site) const;
    EAquilaCutterKit PendingDesign=EAquilaCutterKit::Stock;
    FString MineBrief(const FAquilaAtlasWorld& Site) const;
    bool SignMine(bool TakePlan=false);
    bool Mayday(const FAquilaAtlasWorld& Site) const;
    bool ExpectWarning(const FAquilaAtlasWorld& Site) const;
    bool Helped(const FAquilaAtlasWorld& Site) const;
    bool AcceptRescue();
    bool TrailAvailable() const;
    bool AcceptTrail();
    bool CanRebuild() const;
    bool CanVisitShore() const;
    bool FerryOpen(const FAquilaAtlasWorld& Site) const;
    bool ReopenFerry();
    bool ReturnSupplies();
    bool Restored(const FAquilaAtlasWorld& Site) const;
    const FAquilaLostShip* WreckAt(const FAquilaAtlasWorld& Site) const;
    const FAquilaLostShip* FirstWreck(int32 Galaxy=INDEX_NONE) const;
    bool Resolve();
    bool AckDelivery();
    bool ShipLost() const { return bLastLost; }

private:
    // Exact planet address. A ship, a delegate and a whole galaxy can each
    // be shared by many settlements.
    TMap<int64,EVisit> Visits;
    TArray<FAquilaLostShip> Wrecks;
    bool SerializeWrecks(FArchive& Ar);
    bool ValidRecovery() const;
    static int64 Address(const FAquilaAtlasWorld& Site);
    bool SerializeVisits(FArchive& Ar);
    FString Directory;
    uint32 Revision=0, Checksum=0;
    uint32 Parent=0;
    int32 LastGalaxy=INDEX_NONE, LastSerial=0, LastTier=0, LastHaul=0, LastGain=0;
    bool bLastLost=false;
    FString Receipt() const;
    bool Fail(const TCHAR* Reason);
    bool Fault();
    bool CanEdit(int32 G);
    bool CanOrder(int32 G,int32 Tier);
    bool Commit(FAquilaShipyard& Next);
    void EndDay();
    bool Valid() const;
    bool Serialize(FArchive& Ar);
    bool ReadSlot(const FString& Path);
};
