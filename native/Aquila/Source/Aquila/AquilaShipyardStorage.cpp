#include "AquilaShipyard.h"
#include "AquilaCargo.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Crc.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace AquilaShipyard
{
constexpr int32 MaxBytes=16*1024*1024;
constexpr uint32 LegacyMagic=0x31595141; // AQY1
constexpr uint32 Magic=0x32595141; // AQY2 adds recovered hardware and production per base.
constexpr uint32 WithCrew=0x33595141;
constexpr uint32 WithVisits=0x34595141;
constexpr uint32 WithWrecks=0x35595141;
constexpr uint32 WithKits=0x36595141;
constexpr uint32 WithPlans=0x37595141;
constexpr uint32 WithRescue=0x38595141;
constexpr uint32 WithWarning=0x39595141;
constexpr uint32 WithDepot=0x41595141; // AQYA
constexpr uint32 WithRebuild=0x42595141; // AQYB
constexpr uint32 WithFerry=0x43595141; // AQYC
constexpr uint32 WithIron=0x44595141; // AQYD wraps the port format only until the iron delivery is acknowledged.
constexpr uint32 WithExtraIron=0x45595141; // AQYE for amounts that could not fit a single run.
constexpr uint32 WithTimber=0x46595141; // AQYF only while a forest delivery awaits acknowledgment.
constexpr uint32 WithWoodKind=0x47595141; // AQYG for a pending delivery other than pine.
constexpr uint32 WithSealedWood=0x48595141; // AQYH records danger without identifying the timber.
constexpr uint32 WithOrders=0x49595141; // AQYI wraps any current port format inside the optional cargo receipt.
constexpr uint32 WithTimberRun=0x4A595141; // AQYJ wraps the unchanged port only while Kestrel is away.
uint32 IronHeader(const int32 (&Delivered)[FAquilaCargo::Tiers],int32 Iron)
{
    // Preserve the exact older format whenever its one-iron-per-crate rule fits.
    if (Iron<=2)
        for (int32 I=1;I<FAquilaCargo::Tiers;++I)
            if (Delivered[I]>=Iron) return WithIron;
    return WithExtraIron;
}
FString Slot(const FString& Folder,uint32 Number)
{
    return Folder/((Number&1u) ? TEXT("Shipyard1.aqy") : TEXT("Shipyard0.aqy"));
}
}

bool FAquilaShipyard::Valid() const
{
    using namespace AquilaShipyard;
    if (!ValidRecovery()) return false;
    if (TimberRun.Active() && (bActive || DeliveryId.IsValid() || CrewTicket.IsValid() ||
        !TimberRun.Valid() || !Bases.Contains(TimberRun.Port))) return false;
    if (Days<0 || Days>2 || (Days ? (From==To || !Bases.Contains(From) || !Bases.Contains(To)) :
        (From!=INDEX_NONE || To!=INDEX_NONE))) return false;
    if (bActive ? (!Battle.bRaid || !Bases.Contains(Battle.World.Galaxy) || Serial<1 ||
        (Battle.bExtracted && Battle.bLost) || DeliveryId.IsValid()) : Serial!=0) return false;
    const bool Trading=PendingDesign!=EAquilaCutterKit::Stock;
    if (!Battle.RescueValid() || (Battle.Rescue!=FAquilaOrbitBattle::ERescue::None &&
        (!bActive || !Mayday(Battle.World)))) return false;
    if (!Battle.AmbushValid() || (Battle.Ambush!=FAquilaOrbitBattle::EAmbush::None &&
        (!bActive || !ExpectWarning(Battle.World)))) return false;
    using Leg=FAquilaOrbitBattle::ETrace;
    if (Battle.Trace!=Leg::None)
    {
        if (!bActive || !Helped(Battle.World) || Battle.bSharedMine || Battle.Landing.Tick ||
            Battle.Rescue!=FAquilaOrbitBattle::ERescue::None || Battle.Trace>Leg::Funded) return false;
        const auto& Port=Bases.FindChecked(Battle.World.Galaxy);
        const uint8 Bit=Partner(Battle.World);
        if (Port.RestoredAt[Bit-1]!=INDEX_NONE) return false;
        if (Battle.Trace==Leg::Funded ? !(Port.Depots&Bit) : !TrailAvailable()) return false;
    }
    if (Trading && (!bActive || !Battle.bSharedMine || PendingDesign!=OfferedDesign(Battle.World))) return false;
    if (bActive && Battle.bSharedMine && (Battle.SignedOre!=(Trading ? 0 : OfferedOre(Battle.World)) ||
        Battle.Landing.Tick || !Battle.World.HasColony())) return false;
    for (const auto& Pair : Bases)
    {
        const auto& B=Pair.Value;
        if (!RegionValid(Pair.Key) || B.City<1 || B.City>3 || B.Stock<0 || B.Stock>MaxStock ||
            B.NextSerial<2 || B.Losses<0 || B.Trips<0 || B.Trips==MAX_int32 || B.Secured<0 ||
            B.Secured>1000000000 || !TierValid(B.Unlocked) || !TierValid(B.Fit.Tier) ||
            B.Fit.Tier>B.Unlocked || B.Fit.bRefit!=(B.City==3) ||
            (B.Unlocked && B.Secured<FAquilaRaidFit::Price(B.Unlocked))) return false;
        if ((B.Recovered&~(Recycler|Relay)) || (B.Installed&~B.Recovered) ||
            (B.Recovered && (!(B.Recovered&Recycler) || !B.Trips || !B.Secured)) ||
            B.StoredSeconds<0 || B.StoredSeconds>BufferSeconds || B.RunningSince<0 ||
            (B.RunningSince && !(B.Recovered&Recycler)) ||
            (!B.RunningSince && (B.StoredSeconds || (B.Installed&Recycler)))) return false;
        for (int32 N : B.Fit.Gear) if (N<0 || N>11) return false;
        if (B.Fit.Bays()>B.Bays()) return false;
        const bool Deployed=bActive && Battle.World.Galaxy==Pair.Key;
        const int32 Tech=AquilaAtlas::Describe(Pair.Key).Tech;
        if (B.Plans && ((B.Plans&~3) || (B.Plans&uint8(LocalKit(Tech))) || !B.Trips || !B.Secured)) return false;
        if ((B.Rescued&~B.Plans) || (B.Rescued && B.Trips<2)) return false;
        if ((B.Warned&~B.Rescued) || (B.Depots&~B.Warned) || (B.Ferries&~B.Depots)) return false;
        for (int32 SlotIndex=0;SlotIndex<2;++SlotIndex)
        {
            const int32 Index=B.RestoredAt[SlotIndex];
            if (Index==INDEX_NONE)
            {
                if (B.Ferries&(SlotIndex+1)) return false;
                continue;
            }
            if (Index<0 || Index>=AquilaAtlas::Stars*AquilaAtlas::Sectors*AquilaAtlas::Planets ||
                !(B.Depots&(SlotIndex+1))) return false;
            FAquilaAtlasWorld Site;
            Site.Galaxy=Pair.Key;
            Site.System=Index/AquilaAtlas::Planets;
            Site.Planet=Index%AquilaAtlas::Planets;
            if (Partner(Site)!=SlotIndex+1 || LastVisit(Site)==EVisit::Unknown) return false;
        }
        if (!B.Retrofitted.IsEmpty())
        {
            TSet<int32> Cutters;
            for (int32 N:B.Berths[0]) Cutters.Add(N);
            if (Deployed && Battle.Fit.Tier==0) Cutters.Add(Serial);
            for (const auto& Mount:B.Retrofitted)
                if (!Cutters.Contains(Mount.Key) || !B.CanFit(Mount.Value,Tech)) return false;
        }
        if (Deployed && (Battle.Kit!=B.Kit(Serial) || Battle.bHarvester!=B.bHarvester)) return false;
        TSet<int32> Ids;
        for (int32 I=0; I<4; ++I)
        {
            if (B.Fleet[I]!=B.Berths[I].Num() || B.Fleet[I]>MaxFleet || (I>B.Unlocked && B.Fleet[I])) return false;
            for (int32 Id : B.Berths[I])
            {
                if (Id<1 || Id>=B.NextSerial || Ids.Contains(Id)) return false;
                Ids.Add(Id);
            }
        }
        if (B.Docked()+int32(Deployed)>MaxFleet ||
            int64(B.Losses)+B.Docked()+int32(Deployed)!=B.NextSerial-1) return false;
        if (B.OrderTier==INDEX_NONE)
        {
            if (B.ReadyAt) return false;
        }
        else
        {
            const int32 Duration=OrderSeconds(B.OrderTier);
            if (!Duration || !FMath::IsFinite(B.ReadyAt) || B.ReadyAt<=Duration || B.ReadyAt>FDateTime::MaxValue().ToUnixTimestamp()) return false;
            if (B.OrderTier==HarvesterTier)
            {
                if (B.bHarvester) return false;
            }
            // Reserve a berth alongside a deployed ship, even while that ship is away.
            else if (B.OrderTier>B.Unlocked+1 || (B.OrderTier>B.Unlocked && B.Secured<OrderPrice(B.OrderTier)) ||
                B.NextSerial==MAX_int32 || B.Docked()+int32(Deployed)>=MaxFleet) return false;
        }
        if (!Deployed)
        {
            if (B.Docked() && !B.Fleet[B.Fit.Tier]) return false;
            continue;
        }
        if (Ids.Contains(Serial) || Serial>=B.NextSerial || Battle.Fit.Tier!=B.Fit.Tier ||
            Battle.Fit.bRefit!=B.Fit.bRefit || Battle.Ore<0 || Battle.Ore>325) return false;
        for (int32 I=0; I<5; ++I)
            if (Battle.Fit.Gear[I]<0 || Battle.Fit.Gear[I]>B.Fit.Gear[I]) return false;
        if (Battle.Fit.Gear[4]!=B.Fit.Gear[4]) return false;
        int32 Cargo=0;
        for (int32 N : Battle.Delivered)
        {
            if (N<0 || N>Battle.Fit.Capacity()) return false;
            Cargo+=N;
        }
        if (Cargo>Battle.Fit.Capacity() || Cargo!=Battle.Landed || Battle.Ore>5*Cargo) return false;
    }
    if (LastGalaxy!=INDEX_NONE)
    {
        const auto* Base=Bases.Find(LastGalaxy);
        if (!Base || !TierValid(LastTier) || LastSerial<=0 || LastSerial>=Base->NextSerial ||
            LastHaul<0 || LastHaul>65 || LastGain<0 || LastGain>6*LastHaul || (bLastLost && LastGain)) return false;
    }
    int32 Count=0;
    for (int32 N : Delivery)
    {
        if (N<0 || N>65) return false;
        Count+=N;
    }
    if ((DeliveryIron || DeliveryTimber || DeliveryWoodKind || DeliveryForestDanger) &&
        (!DeliveryId.IsValid() || bLastLost ||
        !FAquilaCargo::FitsHarvest(Delivery,DeliveryIron,DeliveryTimber,DeliveryWoodKind,DeliveryForestDanger))) return false;
    if (CrewTicket.IsValid())
    {
        if (bActive)
        {
            const int32 N=Battle.ScoutRounds;
            return !bScoutLost && !Count && N>=INDEX_NONE && N<=FAquilaCargo::MagazineSize &&
                (N==INDEX_NONE || (!Battle.Ships.IsEmpty() && Battle.Ships[0].bFriendly));
        }
        return CrewTicket==DeliveryId && LastGalaxy!=INDEX_NONE &&
            (bLastLost ? Count==0 && bScoutLost : Count==LastHaul);
    }
    if (bScoutLost || Battle.ScoutRounds!=INDEX_NONE) return false;
    if (DeliveryId.IsValid()) return !bLastLost && LastGalaxy!=INDEX_NONE && Count>0 && Count==LastHaul;
    return Count==0;
}

bool FAquilaShipyard::SerializeVisits(FArchive& Ar)
{
    int32 Count=Visits.Num();
    Ar << Count;
    constexpr int64 RowSize=sizeof(int64)+sizeof(uint8);
    constexpr int64 Systems=AquilaAtlas::Stars*AquilaAtlas::Sectors;
    if (Ar.IsError() || Count<=0 || Count>AquilaShipyard::MaxBytes/RowSize ||
        (Ar.IsLoading() && int64(Count)*RowSize+int64(sizeof(uint32))!=Ar.TotalSize()-Ar.Tell())) return false;
    TMap<int32,int32> Seen;
    auto Row=[&](int64 Key,EVisit Visit)
    {
        uint8 Code=uint8(Visit);
        Ar << Key << Code;
        if (Ar.IsError() || Key<0 || Key>=AquilaAtlas::Galaxies*Systems*AquilaAtlas::Planets ||
            (Code!=uint8(EVisit::Shared) && Code!=uint8(EVisit::Guards))) return false;
        FAquilaAtlasWorld Site;
        Site.Planet=int32(Key%AquilaAtlas::Planets);
        Site.System=int32(Key/AquilaAtlas::Planets%Systems);
        Site.Galaxy=int32(Key/AquilaAtlas::Planets/Systems);
        const auto* Base=Bases.Find(Site.Galaxy);
        if (!Site.HasColony() || !Base || ++Seen.FindOrAdd(Site.Galaxy)>int64(Base->Trips)+Base->Losses) return false;
        if (Ar.IsLoading())
        {
            if (Visits.Contains(Key)) return false;
            Visits.Add(Key,EVisit(Code));
        }
        return true;
    };
    if (Ar.IsLoading())
    {
        for (int32 I=0;I<Count;++I) if (!Row(0,EVisit::Unknown)) return false;
    }
    else for (const auto& Pair:Visits) if (!Row(Pair.Key,Pair.Value)) return false;
    return true;
}

bool FAquilaShipyard::SerializeWrecks(FArchive& Ar)
{
    // Loss order selects the first signal at each planet. The same serial
    // may exist in two different regions, never twice at the same port.
    int32 Count=Wrecks.Num();
    Ar << Count;
    constexpr int64 RowSize=6*sizeof(int32);
    if (Ar.IsError() || Count<=0 || Count>AquilaShipyard::MaxBytes/RowSize ||
        (Ar.IsLoading() && int64(Count)*RowSize+5>Ar.TotalSize()-Ar.Tell())) return false;
    TSet<int64> Used;
    auto ID=[](int32 G,int32 N){return (int64(G)<<32)+N;};
    for (const auto& Pair:Bases)
    {
        for (const auto& Class:Pair.Value.Berths)
            for (int32 N:Class) Used.Add(ID(Pair.Key,N));
    }
    if (bActive) Used.Add(ID(Battle.World.Galaxy,Serial));
    for (int32 I=0;I<Count;++I)
    {
        auto& W=Ar.IsLoading() ? Wrecks.AddDefaulted_GetRef() : Wrecks[I];
        Ar << W.Galaxy << W.System << W.Planet << W.Serial << W.Tier << W.Grade;
        const auto* Base=Bases.Find(W.Galaxy);
        if (Ar.IsError() || !Base || W.System<0 || W.System>=AquilaAtlas::Sectors*AquilaAtlas::Stars ||
            W.Planet<0 || W.Planet>=AquilaAtlas::Planets || W.Serial<=0 || W.Serial>=Base->NextSerial ||
            !AquilaShipyard::TierValid(W.Tier) || W.Tier>Base->Unlocked ||
            W.Grade<0 || W.Grade>=FAquilaCargo::Tiers || Used.Contains(ID(W.Galaxy,W.Serial))) return false;
        Used.Add(ID(W.Galaxy,W.Serial));
    }
    if (bActive)
    {
        uint8 State=uint8(Battle.Recovery);
        Ar << State;
        if (Ar.IsError() || State>uint8(FAquilaOrbitBattle::ERecovery::Aboard)) return false;
        if (Ar.IsLoading())
        {
            Battle.Recovery=FAquilaOrbitBattle::ERecovery(State);
            if (const auto* W=WreckAt(Battle.World)) Battle.RecoveryGrade=W->Grade;
        }
    }
    return true;
}

bool FAquilaShipyard::Serialize(FArchive& Ar)
{
    bool AnyKits=false;
    bool AnyPlans=PendingDesign!=EAquilaCutterKit::Stock;
    bool AnyRescue=Battle.Rescue!=FAquilaOrbitBattle::ERescue::None;
    bool AnyWarning=Battle.Ambush!=FAquilaOrbitBattle::EAmbush::None;
    bool AnyDepot=Battle.Trace!=FAquilaOrbitBattle::ETrace::None;
    bool AnyRebuild=Battle.Supplied();
    bool AnyFerry=false;
    bool AnyOrders=false;
    for (const auto& Pair:Bases)
    {
        AnyOrders|=Pair.Value.bHarvester || Pair.Value.OrderTier!=INDEX_NONE;
        AnyKits|=!Pair.Value.Retrofitted.IsEmpty();
        AnyPlans|=Pair.Value.Plans!=0;
        AnyRescue|=Pair.Value.Rescued!=0;
        AnyWarning|=Pair.Value.Warned!=0;
        AnyDepot|=Pair.Value.Depots!=0;
        AnyFerry|=Pair.Value.Ferries!=0;
        for (int32 Index:Pair.Value.RestoredAt) AnyRebuild|=Index!=INDEX_NONE;
    }
    uint32 Tag=AnyFerry ? AquilaShipyard::WithFerry : AnyRebuild ? AquilaShipyard::WithRebuild :
        AnyDepot ? AquilaShipyard::WithDepot :
        AnyWarning ? AquilaShipyard::WithWarning : AnyRescue ? AquilaShipyard::WithRescue :
        AnyPlans ? AquilaShipyard::WithPlans : AnyKits ? AquilaShipyard::WithKits :
        !Wrecks.IsEmpty() ? AquilaShipyard::WithWrecks : !Visits.IsEmpty() ? AquilaShipyard::WithVisits :
        CrewTicket.IsValid() ? AquilaShipyard::WithCrew : AquilaShipyard::Magic;
    uint32 PortTag=Tag;
    if (AnyOrders) Tag=AquilaShipyard::WithOrders;
    uint8 Active=uint8(bActive),Lost=uint8(bLastLost);
    int32 Count=Bases.Num();
    uint32 Header=DeliveryForestDanger ? AquilaShipyard::WithSealedWood :
        DeliveryWoodKind ? AquilaShipyard::WithWoodKind : DeliveryTimber ? AquilaShipyard::WithTimber :
        DeliveryIron ? AquilaShipyard::IronHeader(Delivery,DeliveryIron) : Tag;
    if (TimberRun.Active()) Header=AquilaShipyard::WithTimberRun;
    Ar << Header << Revision << Parent << Active << Serial << From << To << Days << DeliveryId;
    const bool Sealed=Header==AquilaShipyard::WithSealedWood;
    const bool Wood=Sealed || Header==AquilaShipyard::WithTimber || Header==AquilaShipyard::WithWoodKind;
    if (Header==AquilaShipyard::WithTimberRun)
    {
        auto& Run=TimberRun;
        Ar << Tag << Run.Receipt << Run.Port << Run.Star << Run.Planet << Run.Site << Run.Gear << Run.Job << Run.Seconds;
        if (Ar.IsError() || !Run.Valid() || Active || DeliveryId.IsValid() || Tag==AquilaShipyard::LegacyMagic) return false;
    }
    else if (Header==AquilaShipyard::WithIron || Header==AquilaShipyard::WithExtraIron || Wood)
    {
        int32& Amount=Wood ? DeliveryTimber : DeliveryIron;
        Ar << Tag << Amount;
        if (Ar.IsError() || Amount<1 || Active || !DeliveryId.IsValid()) return false;
        if (Sealed)
        {
            Ar << DeliveryForestDanger;
            if (Ar.IsError() || DeliveryForestDanger<1 || DeliveryForestDanger>5) return false;
        }
        else if (Header==AquilaShipyard::WithWoodKind)
        {
            Ar << DeliveryWoodKind;
            if (Ar.IsError() || DeliveryWoodKind<=0 || DeliveryWoodKind>=AquilaWood::Count) return false;
        }
    }
    else Tag=Header;
    const bool HasOrders=Tag==AquilaShipyard::WithOrders;
    if (HasOrders)
    {
        Ar << PortTag;
        if (Ar.IsError() || PortTag==AquilaShipyard::LegacyMagic) return false;
        Tag=PortTag;
    }
    for (auto& N : Delivery) Ar << N;
    if (DeliveryIron && Header!=AquilaShipyard::IronHeader(Delivery,DeliveryIron)) return false;
    Ar << LastGalaxy << LastSerial << LastTier << LastHaul << LastGain << Lost << Count;
    const bool Legacy=Ar.IsLoading() && Tag==AquilaShipyard::LegacyMagic;
    const bool HasFerry=Tag==AquilaShipyard::WithFerry;
    const bool HasRebuild=HasFerry || Tag==AquilaShipyard::WithRebuild;
    const bool HasDepot=HasRebuild || Tag==AquilaShipyard::WithDepot;
    const bool HasWarning=HasDepot || Tag==AquilaShipyard::WithWarning;
    const bool HasRescue=HasWarning || Tag==AquilaShipyard::WithRescue;
    const bool HasPlans=HasRescue || Tag==AquilaShipyard::WithPlans;
    const bool HasKits=HasPlans || Tag==AquilaShipyard::WithKits;
    bool HasWrecks=Tag==AquilaShipyard::WithWrecks;
    bool Remembered=Tag==AquilaShipyard::WithVisits;
    bool Crewed=Tag==AquilaShipyard::WithCrew;
    if (Ar.IsError() || (!Legacy && !Crewed && !Remembered && !HasWrecks && !HasKits && Tag!=AquilaShipyard::Magic) || !Revision || (Revision==1 && Parent!=0) ||
        Active>1 || Lost>1 || Count<0 || Count>AquilaAtlas::Galaxies) return false;
    bActive=Active!=0;
    bLastLost=Lost!=0;

    // No generic array deserialization. Bound each count before allocation.
    auto Record=[&Ar,Legacy,HasKits,HasPlans,HasRescue,HasWarning,HasDepot,HasRebuild,HasFerry,HasOrders,
        &AnyKits,&AnyPlans,&AnyRescue,&AnyWarning,&AnyDepot,&AnyRebuild,&AnyFerry,&AnyOrders](int32 G,FAquilaBase& B)
    {
        Ar << B.Stock << B.City << B.Unlocked << B.Losses << B.Trips << B.Secured << B.NextSerial << B.Fit.Tier;
        for (auto& N : B.Fit.Gear) Ar << N;
        B.Fit.bRefit=B.City==3;
        for (int32 I=0; I<4; ++I)
        {
            Ar << B.Fleet[I];
            if (Ar.IsError() || B.Fleet[I]<0 || B.Fleet[I]>AquilaShipyard::MaxFleet) return false;
            if (Ar.IsLoading()) B.Berths[I].SetNum(B.Fleet[I]);
            for (auto& Id : B.Berths[I]) Ar << Id;
        }
        // Older yards start with empty slots, keeping the original revision
        // and parent checksums intact until the next ordinary save.
        if (!Legacy) Ar << B.Recovered << B.Installed << B.StoredSeconds << B.RunningSince;
        if (HasOrders)
        {
            uint8 Owned=uint8(B.bHarvester);
            Ar << B.OrderTier << B.ReadyAt << Owned;
            if (Ar.IsError() || Owned>1) return false;
            B.bHarvester=Owned!=0;
            AnyOrders|=B.bHarvester || B.OrderTier!=INDEX_NONE;
        }
        if (HasKits)
        {
            if (HasPlans)
            {
                Ar << B.Plans;
                AnyPlans|=B.Plans!=0;
                if (HasRescue)
                {
                    Ar << B.Rescued;
                    AnyRescue|=B.Rescued!=0;
                    if (HasWarning)
                    {
                        Ar << B.Warned;
                        AnyWarning|=B.Warned!=0;
                        if (HasDepot)
                        {
                            Ar << B.Depots;
                            AnyDepot|=B.Depots!=0;
                            if (HasRebuild) for (int32& Index:B.RestoredAt)
                            {
                                Ar << Index;
                                AnyRebuild|=Index!=INDEX_NONE;
                            }
                            if (HasFerry)
                            {
                                Ar << B.Ferries;
                                AnyFerry|=B.Ferries!=0;
                            }
                        }
                    }
                }
            }
            int32 N=B.Retrofitted.Num();
            Ar << N;
            if (Ar.IsError() || N<0 || N>AquilaShipyard::MaxFleet) return false;
            if (N>0) AnyKits=true;
            if (Ar.IsLoading())
            {
                for (int32 I=0;I<N;++I)
                {
                    int32 Id=0;
                    Ar << Id;
                    if (Ar.IsError() || Id<=0 || Id>=B.NextSerial || B.Retrofitted.Contains(Id)) return false;
                    // AQY6 recorded only serials. Those kits were always local.
                    uint8 Design=uint8(AquilaShipyard::LocalKit(AquilaAtlas::Describe(G).Tech));
                    if (HasPlans) Ar << Design;
                    B.Retrofitted.Add(Id,EAquilaCutterKit(Design));
                }
            }
            else for (const auto& Mount:B.Retrofitted)
            {
                int32 Id=Mount.Key;
                uint8 Design=uint8(Mount.Value);
                Ar << Id;
                if (HasPlans) Ar << Design;
            }
        }
        return !Ar.IsError();
    };
    if (Ar.IsLoading())
    {
        for (int32 I=0; I<Count; ++I)
        {
            int32 Key=INDEX_NONE;
            Ar << Key;
            if (Ar.IsError() || !AquilaShipyard::RegionValid(Key) || Bases.Contains(Key)) return false;
            if (!Record(Key,Bases.Add(Key,FAquilaBase{}))) return false;
        }
    }
    else for (auto& Pair : Bases)
    {
        int32 Key=Pair.Key;
        Ar << Key;
        if (!Record(Key,Pair.Value)) return false;
    }
    if (HasOrders!=AnyOrders) return false;
    if (HasPlans)
    {
        uint8 Design=uint8(PendingDesign);
        Ar << Design;
        PendingDesign=EAquilaCutterKit(Design);
        if (Ar.IsError() || (!AnyPlans && !Design)) return false;
    }
    if (bActive && !Battle.SerializeRaid(Ar)) return false;
    // SerializeRaid rebuilds the battle first. Keep these fields outside the old wave formats.
    if (HasRescue)
    {
        if (bActive)
        {
            uint8 State=uint8(Battle.Rescue);
            Ar << State << Battle.AirLeft << Battle.Transfer;
            if (Ar.IsError() || State>uint8(FAquilaOrbitBattle::ERescue::Missed)) return false;
            Battle.Rescue=FAquilaOrbitBattle::ERescue(State);
            AnyRescue|=State!=0;
        }
        if (!AnyRescue) return false;
    }
    if (HasWarning)
    {
        // The raid clock already persists the exact detonation tick.
        if (bActive)
        {
            uint8 State=uint8(Battle.Ambush);
            Ar << State;
            if (Ar.IsError() || State>uint8(FAquilaOrbitBattle::EAmbush::Hit)) return false;
            Battle.Ambush=FAquilaOrbitBattle::EAmbush(State);
            AnyWarning|=State!=0;
        }
        if (!AnyWarning) return false;
    }
    if (HasDepot)
    {
        if (bActive)
        {
            uint8 State=uint8(Battle.Trace);
            Ar << State;
            using Leg=FAquilaOrbitBattle::ETrace;
            if (Ar.IsError() || State>uint8(HasRebuild ? Leg::Funded : Leg::Aboard)) return false;
            Battle.Trace=FAquilaOrbitBattle::ETrace(State);
            AnyDepot|=State!=0;
            AnyRebuild|=Battle.Supplied();
        }
        if (!AnyDepot || (HasRebuild && !AnyRebuild) || (HasFerry && !AnyFerry)) return false;
    }
    if (HasKits)
    {
        if (!AnyKits && !HasPlans) return false;
        if (Ar.IsLoading() && bActive)
        {
            const auto* Base=Bases.Find(Battle.World.Galaxy);
            if (!Base) return false;
            Battle.Kit=Base->Kit(Serial);
        }
        uint8 Flags=uint8(!Wrecks.IsEmpty())+2*uint8(!Visits.IsEmpty());
        Ar << Flags;
        if (Ar.IsError() || Flags>3) return false;
        HasWrecks=(Flags&1)!=0;
        Remembered=(Flags&2)!=0;
    }
    if (Remembered || HasWrecks || HasKits)
    {
        uint8 HasCrew=CrewTicket.IsValid();
        Ar << HasCrew;
        if (Ar.IsError() || HasCrew>1) return false;
        Crewed=HasCrew!=0;
    }
    if (Crewed)
    {
        Ar << CrewTicket;
        if (!CrewTicket.IsValid()) return false;
        if (bActive) Ar << Battle.ScoutRounds;
        else
        {
            uint8 Missing=bScoutLost;
            Ar << Missing;
            if (Missing>1) return false;
            bScoutLost=Missing!=0;
        }
    }
    if (HasWrecks && !SerializeWrecks(Ar)) return false;
    if (HasWrecks && !HasKits)
    {
        uint8 HasVisits=!Visits.IsEmpty();
        Ar << HasVisits;
        if (Ar.IsError() || HasVisits>1) return false;
        Remembered=HasVisits!=0;
    }
    if ((DeliveryIron || DeliveryTimber) && !Remembered) return false;
    if (Remembered && !SerializeVisits(Ar)) return false;
    return !Ar.IsError() && Valid();
}

bool FAquilaShipyard::ReadSlot(const FString& Path)
{
    TUniquePtr<IFileHandle> In(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*Path));
    if (!In) return false;
    const int64 Size=In->Size();
    if (Size<64 || Size>AquilaShipyard::MaxBytes) return false;
    TArray<uint8> Bytes;
    Bytes.SetNumUninitialized(int32(Size));
    if (!In->Read(Bytes.GetData(),Size)) return false;
    FMemoryReader Reader(Bytes,true);
    Reader.Seek(Size-4);
    Reader << Checksum;
    if (Reader.IsError() || Checksum!=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()-4)) return false;
    Reader.Seek(0);
    return Serialize(Reader) && Reader.Tell()==Size-4;
}

bool FAquilaShipyard::Load(const FString& Folder)
{
    *this=FAquilaShipyard{};
    auto& Files=IFileManager::Get();
    if (Folder.IsEmpty() || Files.FileExists(*Folder)) return Fault();
    FAquilaShipyard Slots[2];
    for (uint32 I=0; I<2; ++I)
    {
        const FString Path=AquilaShipyard::Slot(Folder,I);
        if (!Files.FileExists(*Path)) continue;
        if (!Slots[I].ReadSlot(Path) || (Slots[I].Revision&1u)!=I) return Fault();
    }
    const int32 Index=Slots[1].Revision>Slots[0].Revision ? 1 : 0;
    const auto& Prior=Slots[1-Index];
    const auto& Current=Slots[Index];
    if (Current.Revision && (Current.Revision-1!=Prior.Revision || Current.Parent!=Prior.Checksum)) return Fault();
    *this=MoveTemp(Slots[Index]);
    Directory=Folder;
    Status=bActive ? TEXT("Expedition in progress.") : Receipt();
    return true;
}

// Only replace the older slot, after a checksummed read-back. Hold an exclusive
// profile lock across the revision check so stale windows cannot spend twice.
bool FAquilaShipyard::Save()
{
    if (bFault || Directory.IsEmpty() || !Valid() || Revision==MAX_uint32) return Fault();
    auto& Platform=FPlatformFileManager::Get().GetPlatformFile();
    if (!Platform.CreateDirectoryTree(*Directory)) return Fault();
    TUniquePtr<IFileHandle> Lock(Platform.OpenWrite(*(Directory/TEXT("Shipyard.lock")),true,false));
    FAquilaShipyard Disk;
    if (!Lock || !Disk.Load(Directory) || Disk.Revision!=Revision || Disk.Checksum!=Checksum) return Fault();
    FAquilaShipyard Next=*this;
    ++Next.Revision;
    Next.Parent=Checksum;
    TArray<uint8> Bytes;
    FMemoryWriter Writer(Bytes,true);
    if (!Next.Serialize(Writer) || Bytes.Num()>AquilaShipyard::MaxBytes-4) return Fault();
    Next.Checksum=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());
    Writer << Next.Checksum;
    const FString Final=AquilaShipyard::Slot(Directory,Next.Revision);
    const FString Pending=Directory/TEXT("Shipyard.pending");
    TUniquePtr<IFileHandle> Out(Platform.OpenWrite(*Pending));
    if (Writer.IsError() || !Out || !Out->Write(Bytes.GetData(),Bytes.Num()) || !Out->Flush(true)) return Fault();
    Out.Reset();
    FAquilaShipyard Check;
    if (!Check.ReadSlot(Pending) || Check.Checksum!=Next.Checksum ||
        !IFileManager::Get().Move(*Final,*Pending,true,false,false,true)) return Fault();
    Revision=Next.Revision;
    Parent=Next.Parent;
    Checksum=Next.Checksum;
    return true;
}
