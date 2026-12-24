#pragma once

#include "CoreMinimal.h"
#include "AquilaWood.h"

struct FAquilaBattleRecord;

// Stock and the last reveal use [grade][resource]. Forest hauls are extra loot.
struct FAquilaCargo
{
    static constexpr int32 Tiers=6, Types=6;
    static const TCHAR* Resource(int32 Type);
    static const TCHAR* Grade(int32 Tier);

    int32 Boxes[Tiers]={};
    int32 Stock[Tiers][Types]={};
    // Harvested separately. Keep the six crate rolls and workshop costs unchanged.
    int32 Timber=0;
    int32 WoodUnits(int32 Kind) const { return Kind>=0 && Kind<AquilaWood::Count ? WoodStock[Kind] : 0; }
    int32 SealedTimber(int32 Tier) const;
    static constexpr int32 CoverCost=4, SuitCost=5;
    static double TripSeconds(int32 Source);
    bool HasCover() const { return bCover; }
    bool BuildCover();
    int32 LastWoodKind=INDEX_NONE, LastTimber=0;
    int32 LastTier=INDEX_NONE;
    int32 LastType[Tiers]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
    int32 LastAmount[Tiers]={};
    bool bSuit=false;
    int32 Job=INDEX_NONE;
    double Remaining=0., Duration=0.;
    TSet<FGuid> Recovered;

    bool Load(const FString& Directory);
    bool Save() const;
    bool Dispatch(int32 Source,FGuid Wreck=FGuid());
    // Atlas sites and the Treasure Room draw from the same one-use battle IDs.
    int32 NextSite(const TArray<FAquilaBattleRecord>& History) const;
    bool ClaimSite(FGuid WreckId);
    bool Deposit(const int32 (&Delivered)[Tiers],FGuid Receipt=FGuid(),int32 Iron=0,int32 Wood=0,
        int32 WoodKind=0,int32 ForestDanger=0);
    static bool FitsHarvest(const int32 (&Delivered)[Tiers],int32 Iron,int32 Wood,int32 WoodKind=0,int32 ForestDanger=0);
    bool Advance(double Seconds);
    bool Open(int32 Tier);
    bool FitSuit();
    enum ERobot { Scout, Hauler, RobotCount };
    bool HasRobot(int32 Slot) const { return Slot>=0 && Slot<RobotCount && (Robots&(1u<<Slot)); }
    bool FinishRobot(int32 Slot);
    // The two press slots double as replacement recipe indices.
    enum { MagazineJob=RobotCount, MagazineSize=12 };
    enum ELoad : uint8 { Empty, Parked, Armed, Deployed };
    bool NeedsReplacement(int32 Slot) const { return Slot>=0 && Slot<RobotCount && (Lost&(1u<<Slot)); }
    int32 Units(int32 Type) const;
    FString Recipe(int32 Part) const;
    bool CanMake(int32 Part) const;
    bool StartWork(int32 Part);
    bool AdvanceWork(double Seconds);
    int32 Order() const { return Work; }
    double Progress() const;
    double WorkRemaining() const;
    ELoad LoadState() const { return Rack; }
    bool CrewBusy() const { return Work==MagazineJob || Rack>=Armed; }
    FGuid NextEscort() const { return Rack==Armed ? Magazine : FGuid(); }
    bool ToggleEscort();
    bool Board(FGuid Ticket);
    bool ReturnCrew(FGuid Ticket,bool ScoutLost,bool ShipLost,const int32 (&Delivered)[Tiers],
        int32 Iron=0,int32 Wood=0,int32 WoodKind=0,int32 ForestDanger=0);
    int32 Total() const;

private:
    FString Folder;
    int32 WoodStock[AquilaWood::Count]={};
    bool bCover=false;
    // The next boxes of each grade carry these whole hauls in arrival order.
    struct FHaul { FGuid Receipt; uint8 Logs, Kind; };
    TArray<FHaul> Hauls[Tiers];
    uint8 Robots=0;
    uint8 Lost=0;
    int32 Work=INDEX_NONE;
    double Elapsed=0.;
    ELoad Rack=Empty;
    FGuid Magazine;
    bool WorkshopValid() const;
    int32 Seed=0;
    int32 Delivery=INDEX_NONE;
    mutable uint32 Revision=0, Checksum=0;
    bool Valid() const;
    bool AddManifest(const int32 (&Delivered)[Tiers],FGuid Receipt,int32 Iron,int32 Wood,int32 WoodKind,
        int32 ForestDanger,bool AllowEmpty,bool ShipLost);
    bool Commit(FAquilaCargo& Next);
    static bool Serialize(FArchive& Ar,FAquilaCargo& State);
    static bool ReadSlot(const FString& File,FAquilaCargo& State);
};
