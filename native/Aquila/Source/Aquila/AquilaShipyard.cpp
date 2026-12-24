#include "AquilaShipyard.h"
#include "AquilaCargo.h"
#include "AquilaWood.h"

namespace AquilaShipyard
{
void Select(FAquilaBase& Base,int32 Tier)
{
    Base.Fit.Tier=Tier;
    // Changing hulls edits a plan. It cannot spend or refund real inventory.
    while (Base.Fit.Bays()>Base.Bays())
    {
        int32 Largest=0;
        for (int32 I=1; I<5; ++I)
            if (Base.Fit.Gear[I]>=Base.Fit.Gear[Largest]) Largest=I;
        --Base.Fit.Gear[Largest];
    }
}

static FString DeliverHull(FAquilaBase& Base,int32 Tier)
{
    ++Base.Fleet[Tier];
    const int32 Ship=Base.NextSerial++;
    Base.Berths[Tier].Insert(Ship,0);
    Base.Unlocked=FMath::Max(Tier,Base.Unlocked);
    Select(Base,Tier);
    return FString::Printf(TEXT("%s %d built. Class selected."),FAquilaRaidFit::Name(Tier),Ship);
}
}

bool FAquilaShipyard::Fail(const TCHAR* Reason)
{
    Status=Reason;
    return false;
}

bool FAquilaShipyard::Fault()
{
    bFault=true;
    return Fail(TEXT("Shipyard save blocked. Reopen Atlas to reload."));
}

bool FAquilaShipyard::CanEdit(int32 G)
{
    if (bFault) return false;
    if (bActive || TimberRun.Active()) return Fail(TEXT("Return to base first."));
    if (DeliveryId.IsValid()) return Fail(TEXT("Unload the pending cargo first."));
    if (!Bases.Contains(G)) return Fail(TEXT("Found a local shipyard first."));
    return true;
}

bool FAquilaShipyard::Commit(FAquilaShipyard& Next)
{
    if (!Next.Save()) return Fault();
    *this=MoveTemp(Next);
    return true;
}

bool FAquilaKestrelRun::Valid() const
{
    return Active() && Star>=0 && Star<AquilaAtlas::Stars*AquilaAtlas::Sectors &&
        Planet>=0 && Planet<AquilaAtlas::Planets && Site>=0 && Site<2 && Gear>=0 && Gear<2 && Job>=0 && Job<2 &&
        FMath::IsFinite(Seconds) && Seconds>=0. && Seconds<=Duration;
}

bool FAquilaShipyard::DispatchTimber(int32 Port,int32 Star,int32 Planet,int32 Site,int32 Gear,int32 Job)
{
    if (!CanEdit(Port)) return false;
    FAquilaShipyard Next=*this;
    Next.TimberRun={FGuid::NewGuid(),Port,Star,Planet,Site,Gear,Job,0.};
    return Next.TimberRun.Valid() && Commit(Next);
}

bool FAquilaShipyard::CloseTimber()
{
    if (!TimberRun.Valid() || TimberRun.Seconds<FAquilaKestrelRun::Duration) return false;
    FAquilaShipyard Next=*this;
    Next.TimberRun={};
    return Commit(Next);
}

bool FAquilaShipyard::Found(int32 G)
{
    if (bFault || bActive || TimberRun.Active() || DeliveryId.IsValid() || !AquilaShipyard::RegionValid(G)) return false;
    if (Bases.Contains(G)) return Fail(TEXT("This galaxy already has a base."));
    FAquilaShipyard Next=*this;
    Next.Bases.Add(G,FAquilaBase{});
    Next.Status=TEXT("Home base founded. Cutter 1 ready.");
    return Commit(Next);
}

FString FAquilaBase::StockAfter(int32 Spend) const
{
    return Stock>=Spend ? FString::Printf(TEXT("%d left"),Stock-Spend) :
        FString::Printf(TEXT("Need %d more"),Spend-Stock);
}

FString FAquilaBase::NextHull() const
{
    if (OrderTier!=INDEX_NONE)
        return FString::Printf(TEXT("%s on order"),AquilaShipyard::OrderName(OrderTier));
    if (!HasBerth()) return TEXT("All berths full");
    if (Unlocked>=3) return TEXT("All ship classes unlocked");
    const int32 Target=Unlocked+1, Price=FAquilaRaidFit::Price(Target);
    const TCHAR* Name=FAquilaRaidFit::Name(Target);
    if (Secured<Price)
        return FString::Printf(TEXT("%s / %d more %s"),Name,Price-Secured,Price-Secured==1 ? TEXT("crate") : TEXT("crates"));
    if (Stock<Price)
        return FString::Printf(TEXT("%s / %d more %s"),Name,Price-Stock,Price-Stock==1 ? TEXT("supply") : TEXT("supplies"));
    return FString::Printf(TEXT("%s ready / costs %d"),Name,Price);
}

FString FAquilaBase::FleetBrief() const
{
    return FString::Printf(TEXT("%d docked / Supplies %d\n%s"),Docked(),Stock,*NextHull());
}

bool FAquilaShipyard::CanOrder(int32 G,int32 Tier)
{
    using namespace AquilaShipyard;
    if (!CanEdit(G) || !OrderSeconds(Tier)) return false;
    const auto& B=Bases.FindChecked(G);
    if (B.OrderTier!=INDEX_NONE) return Fail(TEXT("Collect the current order first."));
    const int32 Price=OrderPrice(Tier);
    if (Tier==HarvesterTier)
    {
        if (B.bHarvester) return Fail(TEXT("This yard already has the extra harvester."));
    }
    else
    {
        if (Tier>B.Unlocked+1) return Fail(TEXT("Build the preceding ship class first."));
        if (Tier>B.Unlocked && B.Secured<Price) return Fail(TEXT("Secure more local crates to unlock this hull."));
        if (!B.HasBerth()) return Fail(TEXT("No free berths."));
    }
    if (B.Stock<Price) return Fail(TEXT("Not enough local supplies."));
    return true;
}

bool FAquilaShipyard::Commission(int32 G,int32 Tier,double Now)
{
    using namespace AquilaShipyard;
    if (!CanOrder(G,Tier) || !FMath::IsFinite(Now) || Now<=0 || Now>FDateTime::MaxValue().ToUnixTimestamp()-OrderSeconds(Tier)) return false;
    FAquilaShipyard Next=*this;
    auto& Base=Next.Bases.FindChecked(G);
    Base.Stock-=OrderPrice(Tier);
    Base.OrderTier=Tier;
    Base.ReadyAt=Now+OrderSeconds(Tier);
    Next.Status=FString::Printf(TEXT("%s ordered. %d supplies left."),OrderName(Tier),Base.Stock);
    return Commit(Next);
}

bool FAquilaShipyard::CollectOrder(int32 G,double Now)
{
    using namespace AquilaShipyard;
    if (!CanEdit(G) || !FMath::IsFinite(Now) || Now<=0 || Now>FDateTime::MaxValue().ToUnixTimestamp()) return false;
    const auto& B=Bases.FindChecked(G);
    const int32 Tier=B.OrderTier;
    if (!OrderSeconds(Tier)) return Fail(TEXT("No order here."));
    if (Now<B.ReadyAt) return Fail(TEXT("Construction still in progress."));
    if (Tier==HarvesterTier ? B.bHarvester : !B.HasBerth()) return false;
    FAquilaShipyard Next=*this;
    auto& Base=Next.Bases.FindChecked(G);
    Base.OrderTier=INDEX_NONE;
    Base.ReadyAt=0;
    if (Tier==HarvesterTier)
    {
        Base.bHarvester=true;
        Next.Status=TEXT("Harvester ready for this fleet.");
    }
    else Next.Status=DeliverHull(Base,Tier);
    return Commit(Next);
}

// Immediate hulls for existing scenario setup. Play uses Commission and CollectOrder.
bool FAquilaShipyard::Build(int32 G,int32 Tier)
{
    if (!AquilaShipyard::TierValid(Tier) || !CanOrder(G,Tier)) return false;
    FAquilaShipyard Next=*this;
    auto& Base=Next.Bases.FindChecked(G);
    Base.Stock-=AquilaShipyard::OrderPrice(Tier);
    Next.Status=AquilaShipyard::DeliverHull(Base,Tier);
    return Commit(Next);
}

bool FAquilaShipyard::Pick(int32 G,int32 Tier)
{
    if (!CanEdit(G) || !AquilaShipyard::TierValid(Tier)) return false;
    if (!Bases.FindChecked(G).Fleet[Tier]) return Fail(TEXT("No hulls of this class docked."));
    FAquilaShipyard Next=*this;
    auto& Base=Next.Bases.FindChecked(G);
    // Re-selecting a class cycles through its docked hulls. The front berth
    // stays selected across reloads and follows the ship home on extraction.
    if (Base.Fit.Tier==Tier && Base.Fleet[Tier]>1)
    {
        auto& Line=Base.Berths[Tier];
        const int32 First=Line[0];
        Line.RemoveAt(0);
        Line.Add(First);
    }
    AquilaShipyard::Select(Base,Tier);
    Next.Status=FString::Printf(TEXT("%s %d selected."),FAquilaRaidFit::Name(Tier),Base.Berths[Tier][0]);
    return Commit(Next);
}

bool FAquilaShipyard::RefitCutter(int32 G,int32 ExpectedSerial,EAquilaCutterKit Design)
{
    if (!CanEdit(G)) return false;
    const auto& B=Bases.FindChecked(G);
    if (B.Fit.Tier || B.Berths[0].IsEmpty() || B.Berths[0][0]!=ExpectedSerial)
        return Fail(TEXT("Select this cutter at the yard."));
    if (!B.CanFit(Design,AquilaAtlas::Describe(G).Tech))
        return Fail(TEXT("Design unavailable at this port."));
    if (B.Retrofitted.Contains(ExpectedSerial)) return Fail(TEXT("Already installed."));
    if (B.Stock<AquilaShipyard::KitPrice) return Fail(TEXT("Not enough local supplies."));
    FAquilaShipyard Next=*this;
    auto& Base=Next.Bases.FindChecked(G);
    Base.Retrofitted.Add(ExpectedSerial,Design);
    Base.Stock-=AquilaShipyard::KitPrice;
    Next.Status=FString::Printf(TEXT("Cutter %d refitted."),ExpectedSerial);
    return Commit(Next);
}

bool FAquilaShipyard::Gear(int32 G,int32 Slot,int32 Delta)
{
    if (!CanEdit(G) || Slot<0 || Slot>=5 || (Delta!=1 && Delta!=-1)) return false;
    const auto& B=Bases.FindChecked(G);
    if (Delta<0 && !B.Fit.Gear[Slot]) return Fail(TEXT("No more of that item fitted."));
    if (Delta>0 && B.Fit.Bays()>=B.Bays()) return Fail(TEXT("All bays full. Remove gear or expand the yard."));
    FAquilaShipyard Next=*this;
    auto& Fit=Next.Bases.FindChecked(G).Fit;
    Fit.Gear[Slot]+=Delta;
    Next.Status=Fit.Cost()<=B.Stock ? TEXT("Fit updated. Supplies reserved at launch.") : TEXT("Over budget. Reduce the load before launch.");
    return Commit(Next);
}

bool FAquilaShipyard::Grow(int32 G)
{
    if (!CanEdit(G)) return false;
    const auto& B=Bases.FindChecked(G);
    if (B.City>=3) return Fail(TEXT("Shipyard at maximum level."));
    if (B.Stock<10) return Fail(TEXT("Expanding the yard takes ten supplies."));
    FAquilaShipyard Next=*this;
    auto& Base=Next.Bases.FindChecked(G);
    Base.Stock-=10;
    Base.Fit.bRefit=++Base.City==3;
    Next.Status=Base.Fit.bRefit ? TEXT("Extra bay and regional weapons online.") : TEXT("Extra fitting bay online.");
    return Commit(Next);
}

// Preview without writing every tick. A full buffer stops production and does
// not build a second reserve of elapsed time to spend after collection.
int32 FAquilaBase::Production(int64 Now) const
{
    using namespace AquilaShipyard;
    if (!(Installed&Recycler) || Now<=RunningSince) return StoredSeconds;
    return StoredSeconds+int32(FMath::Min<int64>(Now-RunningSince,BufferSeconds-StoredSeconds));
}

bool FAquilaShipyard::ToggleModule(int32 G,int32 Bit,int64 Now)
{
    using namespace AquilaShipyard;
    if (!CanEdit(G) || (Bit!=Recycler && Bit!=Relay) || Now<=0) return false;
    if (!(Bases.FindChecked(G).Recovered&Bit)) return Fail(TEXT("Recover this module first."));
    FAquilaShipyard Next=*this;
    auto& B=Next.Bases.FindChecked(G);
    if (Bit==Recycler)
    {
        B.StoredSeconds=B.Production(Now);
        B.RunningSince=FMath::Max(B.RunningSince,Now);
    }
    B.Installed^=Bit;
    if (Bit==Recycler)
        Next.Status=(B.Installed&Bit) ? TEXT("Recycler online. One supply per minute.") : TEXT("Recycler stored. Production paused.");
    else
        Next.Status=(B.Installed&Bit) ? TEXT("Freight relay online. New shipments take one shift.") : TEXT("Relay stored. New shipments take two shifts.");
    return Commit(Next);
}

bool FAquilaShipyard::CollectSupplies(int32 G,int64 Now)
{
    using namespace AquilaShipyard;
    if (!CanEdit(G) || Now<=0) return false;
    const auto& B=Bases.FindChecked(G);
    const int32 Seconds=B.Production(Now);
    const int32 Units=Seconds/SecondsPerSupply;
    if (!Units) return Fail(TEXT("No supplies ready."));
    if (B.Stock>MaxStock-Units) return Fail(TEXT("Make room in local stock first."));
    FAquilaShipyard Next=*this;
    auto& Base=Next.Bases.FindChecked(G);
    Base.Stock+=Units;
    Base.StoredSeconds=Seconds%SecondsPerSupply;
    Base.RunningSince=FMath::Max(B.RunningSince,Now);
    Next.Status=FString::Printf(TEXT("Recycler unloaded. Local supplies +%d."),Units);
    return Commit(Next);
}

bool FAquilaShipyard::Send(int32 G,int32 Destination)
{
    if (!CanEdit(G)) return false;
    if (G==Destination || !Bases.Contains(Destination)) return Fail(TEXT("Choose another established base."));
    if (Days) return Fail(TEXT("Freighter still in transit."));
    if (Bases.FindChecked(G).Stock<6) return Fail(TEXT("Freight needs four supplies and two for fuel."));
    FAquilaShipyard Next=*this;
    Next.Bases.FindChecked(G).Stock-=6;
    Next.From=G;
    Next.To=Destination;
    Next.Days=Next.Bases.FindChecked(G).FreightShifts();
    Next.Status=TEXT("Four supplies in transit. Two spent on fuel.");
    return Commit(Next);
}

void FAquilaShipyard::EndDay()
{
    if (Days && --Days==0)
    {
        Bases.FindChecked(To).Stock+=4;
        From=To=INDEX_NONE;
        Status+=TEXT(" Freight delivered.");
    }
}

bool FAquilaShipyard::Work(int32 G)
{
    if (!CanEdit(G)) return false;
    if (Bases.FindChecked(G).Stock>=8 && !Days) return Fail(TEXT("Enough supplies. Start an expedition."));
    FAquilaShipyard Next=*this;
    auto& B=Next.Bases.FindChecked(G);
    if (B.Stock<8)
    {
        B.Stock+=2;
        Next.Status=TEXT("Dock robots reclaimed two supplies.");
    }
    else Next.Status=TEXT("Dock cycle complete.");
    Next.EndDay();
    return Commit(Next);
}

bool FAquilaShipyard::Launch(const FAquilaAtlasWorld& Site,FGuid Escort,const FAquilaLandingPlan& Plan)
{
    const int32 G=Site.Galaxy;
    if (!CanEdit(G) || Site.System<0 || Site.System>=AquilaAtlas::Stars*AquilaAtlas::Sectors ||
        Site.Planet<0 || Site.Planet>=AquilaAtlas::Planets) return false;
    const auto& B=Bases.FindChecked(G);
    const int32 T=B.Fit.Tier;
    if (!Plan.Valid() || (Plan.Custom() && (!Site.HasColony() || !B.Fit.Gear[0])))
        return Fail(TEXT("Walker orders need a contested mine and fighter stores."));
    if (!B.Fleet[T]) return Fail(TEXT("Build or select a docked ship first."));
    if (B.Stock<B.Fit.Cost()) return Fail(TEXT("Not enough supplies for this loadout."));
    FAquilaShipyard Next=*this;
    auto& Base=Next.Bases.FindChecked(G);
    Base.Stock-=Base.Fit.Cost();
    Next.Serial=Base.Berths[T][0];
    --Base.Fleet[T];
    Base.Berths[T].RemoveAt(0);
    Next.Battle.BeginRaid(AquilaAtlas::Describe(G,Site.System,Site.Planet),Base.Fit);
    Next.Battle.Kit=Base.Kit(Next.Serial);
    Next.Battle.bHarvester=Base.bHarvester;
    if (ExpectWarning(Next.Battle.World))
        Next.Battle.Ambush=FAquilaOrbitBattle::EAmbush::Incoming;
    if (const auto* W=WreckAt(Site))
    {
        Next.Battle.Recovery=FAquilaOrbitBattle::ERecovery::Ready;
        Next.Battle.RecoveryGrade=W->Grade;
    }
    Next.Battle.Opening=Plan;
    Next.CrewTicket=Escort;
    if (Escort.IsValid()) Next.Battle.ScoutRounds=FAquilaCargo::MagazineSize;
    Next.bActive=true;
    Next.Status=FString::Printf(TEXT("%s %d deployed."),FAquilaRaidFit::Name(T),Next.Serial);
    return Commit(Next);
}

FString FAquilaLostShip::Label() const
{
    return FString::Printf(TEXT("%s %d wreck\n1 %s crate"),FAquilaRaidFit::Name(Tier),Serial,FAquilaCargo::Grade(Grade));
}

const FAquilaLostShip* FAquilaShipyard::WreckAt(const FAquilaAtlasWorld& Site) const
{
    return Wrecks.FindByPredicate([&](const auto& W)
    {
        return W.Galaxy==Site.Galaxy && W.System==Site.System && W.Planet==Site.Planet;
    });
}

const FAquilaLostShip* FAquilaShipyard::FirstWreck(int32 Galaxy) const
{
    return Wrecks.FindByPredicate([Galaxy](const auto& W){return Galaxy==INDEX_NONE || W.Galaxy==Galaxy;});
}

bool FAquilaShipyard::ValidRecovery() const
{
    const auto* W=bActive ? WreckAt(Battle.World) : nullptr;
    return Battle.RecoveryValid(W ? W->Grade : INDEX_NONE);
}

int64 FAquilaShipyard::Address(const FAquilaAtlasWorld& Site)
{
    return (int64(Site.Galaxy)*AquilaAtlas::Stars*AquilaAtlas::Sectors+Site.System)*AquilaAtlas::Planets+Site.Planet;
}

FAquilaShipyard::EVisit FAquilaShipyard::LastVisit(const FAquilaAtlasWorld& Site) const
{
    return Site.HasColony() ? Visits.FindRef(Address(Site)) : EVisit::Unknown;
}

int32 FAquilaShipyard::OfferedOre(const FAquilaAtlasWorld& Site) const
{
    const auto Last=LastVisit(Site);
    return Last==EVisit::Shared ? 2 : Last==EVisit::Guards ? 0 : 1;
}

EAquilaCutterKit FAquilaShipyard::OfferedDesign(const FAquilaAtlasWorld& Site) const
{
    using Kit=EAquilaCutterKit;
    const auto* Base=Bases.Find(Site.Galaxy);
    if (!Base || LastVisit(Site)!=EVisit::Shared) return Kit::Stock;
    const auto Design=Kit(AquilaShipyard::Partner(Site));
    return Base->CanFit(Design,Site.Tech) ? Kit::Stock : Design;
}

bool FAquilaShipyard::Mayday(const FAquilaAtlasWorld& Site) const
{
    const auto* Base=Bases.Find(Site.Galaxy);
    return Base && LastVisit(Site)==EVisit::Shared &&
        (Base->Plans & ~Base->Rescued & AquilaShipyard::Partner(Site))!=0;
}

bool FAquilaShipyard::Helped(const FAquilaAtlasWorld& Site) const
{
    const auto* Base=Bases.Find(Site.Galaxy);
    return Base && LastVisit(Site)==EVisit::Shared && (Base->Rescued&AquilaShipyard::Partner(Site));
}

bool FAquilaShipyard::ExpectWarning(const FAquilaAtlasWorld& Site) const
{
    return Helped(Site) && !(Bases.FindChecked(Site.Galaxy).Warned&AquilaShipyard::Partner(Site));
}

bool FAquilaShipyard::TrailAvailable() const
{
    if (!bActive || !Helped(Battle.World)) return false;
    const auto& Base=Bases.FindChecked(Battle.World.Galaxy);
    const uint8 Bit=AquilaShipyard::Partner(Battle.World);
    using Trap=FAquilaOrbitBattle::EAmbush;
    // The current ambush only enters port memory when this sortie ends.
    return !(Base.Depots&Bit) && ((Base.Warned&Bit) ||
        Battle.Ambush==Trap::Evaded || Battle.Ambush==Trap::Hit);
}

bool FAquilaShipyard::AcceptTrail()
{
    if (bFault || !TrailAvailable() || !Battle.CanHail() || Battle.bSharedMine ||
        Battle.Trace!=FAquilaOrbitBattle::ETrace::None) return false;
    FAquilaShipyard Next=*this;
    Next.Battle.Trace=FAquilaOrbitBattle::ETrace::First;
    Next.Battle.Status=TEXT("Follow the violet signal [B]. Stop to scan.");
    return Commit(Next);
}

bool FAquilaShipyard::Restored(const FAquilaAtlasWorld& Site) const
{
    const auto* Base=Bases.Find(Site.Galaxy);
    if (!Base || !Site.HasColony()) return false;
    if (bActive && Battle.Supplied() && Address(Battle.World)==Address(Site)) return true;
    return Base->RestoredAt[AquilaShipyard::Partner(Site)-1]==AquilaShipyard::LocalAddress(Site);
}

bool FAquilaShipyard::CanVisitShore() const
{
    // An invitation belongs to this town, on a later flight with no other commitment.
    return !bFault && bActive && Battle.CanHail() && !Battle.bSharedMine &&
        Battle.Trace==FAquilaOrbitBattle::ETrace::None && Battle.Rescue==FAquilaOrbitBattle::ERescue::None &&
        Restored(Battle.World) && Helped(Battle.World);
}

bool FAquilaShipyard::FerryOpen(const FAquilaAtlasWorld& Site) const
{
    const auto* Base=Bases.Find(Site.Galaxy);
    return Base && Restored(Site) && (Base->Ferries&AquilaShipyard::Partner(Site));
}

bool FAquilaShipyard::ReopenFerry()
{
    if (!CanVisitShore() || FerryOpen(Battle.World)) return false;
    FAquilaShipyard Next=*this;
    Next.Bases.FindChecked(Battle.World.Galaxy).Ferries|=AquilaShipyard::Partner(Battle.World);
    return Commit(Next);
}

bool FAquilaShipyard::CanRebuild() const
{
    if (bFault || !bActive || !Battle.CanHail() || Battle.bSharedMine || !Helped(Battle.World)) return false;
    const auto& Base=Bases.FindChecked(Battle.World.Galaxy);
    const uint8 Bit=AquilaShipyard::Partner(Battle.World);
    if (Base.RestoredAt[Bit-1]!=INDEX_NONE) return false;
    if (Battle.HasCache()) return TrailAvailable();
    // A previous trip may already have banked the cache, including in an AQYA save.
    return Battle.Trace==FAquilaOrbitBattle::ETrace::None &&
        (Base.Depots&Bit) && Base.Stock>=AquilaShipyard::DepotReward;
}

bool FAquilaShipyard::ReturnSupplies()
{
    if (!CanRebuild()) return false;
    FAquilaShipyard Next=*this;
    using Leg=FAquilaOrbitBattle::ETrace;
    if (Battle.HasCache()) Next.Battle.Trace=Leg::Given;
    else
    {
        Next.Bases.FindChecked(Battle.World.Galaxy).Stock-=AquilaShipyard::DepotReward;
        Next.Battle.Trace=Leg::Funded;
    }
    Next.Battle.Status=Battle.World.LinkedEnvoy() ? TEXT("Relay restored. Five supplies delivered.") :
        TEXT("Sea wall restored. Five supplies delivered.");
    return Commit(Next);
}

bool FAquilaShipyard::AcceptRescue()
{
    if (bFault || !bActive || !Battle.CanHail() || Battle.bSharedMine ||
        Battle.Rescue!=FAquilaOrbitBattle::ERescue::None || !Mayday(Battle.World)) return false;
    FAquilaShipyard Next=*this;
    Next.Battle.Rescue=FAquilaOrbitBattle::ERescue::Seeking;
    Next.Battle.AirLeft=FAquilaOrbitBattle::AirTicks;
    Next.Battle.Status=TEXT("Distress beacon. Approach [B] and hold for three seconds.");
    return Commit(Next);
}

FString FAquilaShipyard::MineBrief(const FAquilaAtlasWorld& Site) const
{
    if (FerryOpen(Site) && LastVisit(Site)==EVisit::Shared)
        return TEXT("Ferry running\n1 crate and 2 ore");
    if (Restored(Site) && LastVisit(Site)==EVisit::Shared)
        return Site.LinkedEnvoy() ? TEXT("Relay online\n1 crate and 2 ore") :
            TEXT("Sea wall restored\n1 crate and 2 ore");
    if (Mayday(Site)) return Site.LinkedEnvoy() ? TEXT("Mayday  /  Mera\nTwo crew adrift. Hail [H]") :
        TEXT("Mayday  /  Tide Choir\nTwo singers adrift. Hail [H]");
    const auto Design=OfferedDesign(Site);
    if (Design!=EAquilaCutterKit::Stock)
        return Design==EAquilaCutterKit::Silk ? TEXT("Salt Reach  /  Trusted\n1 crate + 2 ore or silk plans") :
            TEXT("Salt Reach  /  Trusted\n1 crate + 2 ore or ice plans");
    switch (LastVisit(Site))
    {
        case EVisit::Shared: return TEXT("Salt Reach  /  Trusted\n1 crate and 2 ore");
        case EVisit::Guards: return TEXT("Salt Reach  /  Wary\n1 crate. No ore. Rebuild trust.");
        default: return TEXT("Salt Reach  /  First contact\n1 crate and 1 ore");
    }
}

bool FAquilaShipyard::SignMine(bool TakePlan)
{
    if (bFault || !bActive || !Battle.CanShare()) return false;
    FAquilaShipyard Next=*this;
    if (TakePlan)
    {
        Next.PendingDesign=OfferedDesign(Battle.World);
        if (Next.PendingDesign==EAquilaCutterKit::Stock) return false;
    }
    if (!Next.Battle.ShareMine(TakePlan ? 0 : OfferedOre(Battle.World))) return false;
    if (TakePlan) Next.Battle.Status=TEXT("Crate and cutter plans aboard. Extract to keep both.");
    return Commit(Next);
}

FString FAquilaShipyard::Receipt() const
{
    if (LastGalaxy==INDEX_NONE) return FString();
    const TCHAR* Name=FAquilaRaidFit::Name(LastTier);
    const FString Cargo=AquilaShipyard::CrateCount(LastHaul);
    if (bLastLost) return FString::Printf(TEXT("%s %d lost with %s. Base safe."),Name,LastSerial,*Cargo);
    return FString::Printf(TEXT("%s %d home. %s, +%d %s."),Name,LastSerial,*Cargo,LastGain,
        LastGain==1 ? TEXT("supply") : TEXT("supplies"));
}

bool FAquilaShipyard::Resolve()
{
    if (bFault || !bActive || Battle.bLost==Battle.bExtracted || !Valid()) return false;
    FAquilaShipyard Next=*this;
    Next.LastGalaxy=Battle.World.Galaxy;
    Next.LastTier=Battle.Fit.Tier;
    Next.LastSerial=Serial;
    Next.LastHaul=Battle.Landed;
    Next.bLastLost=Battle.bLost;
    Next.LastGain=0;
    // The settlement saw the action even if the ship was lost or jumped early.
    // Never count an inspection, declined offer, orbit-only visit or receipt retry.
    if (Battle.bSharedMine || Battle.Landing.Tick)
        Next.Visits.Add(Address(Battle.World),Battle.bSharedMine ? EVisit::Shared : EVisit::Guards);
    auto& Base=Next.Bases.FindChecked(Next.LastGalaxy);
    if (Battle.Ambush!=FAquilaOrbitBattle::EAmbush::None)
        Base.Warned|=AquilaShipyard::Partner(Battle.World);
    // The crew received the shipment in orbit. A later ship loss cannot undo it.
    if (Battle.Supplied())
    {
        const uint8 Bit=AquilaShipyard::Partner(Battle.World);
        Base.Depots|=Bit;
        Base.RestoredAt[Bit-1]=AquilaShipyard::LocalAddress(Battle.World);
    }
    const int32 PriorModules=Base.Recovered;
    // A docked recovery is part of the exposed hold. Resolve the source and
    // destination together, including when the rescue ship itself was lost.
    if (Battle.Recovery==FAquilaOrbitBattle::ERecovery::Aboard)
    {
        const auto* Source=WreckAt(Battle.World);
        if (!Source) return Fault();
        Next.Wrecks.RemoveAt(int32(Source-Wrecks.GetData()));
    }
    if (Battle.bLost)
    {
        ++Base.Losses;
        Base.Retrofitted.Remove(Serial);
        int32 Grade=FAquilaCargo::Tiers-1;
        while (Grade>0 && !Battle.Delivered[Grade]) --Grade;
        Next.Wrecks.Add({Battle.World.Galaxy,Battle.World.System,Battle.World.Planet,Serial,Next.LastTier,Grade});
        if (!Base.Fleet[Next.LastTier])
            for (int32 I=3; I>=0; --I)
                if (Base.Fleet[I]) { AquilaShipyard::Select(Base,I); break; }
    }
    else
    {
        Base.Plans|=uint8(PendingDesign);
        ++Base.Fleet[Next.LastTier];
        Base.Berths[Next.LastTier].Insert(Serial,0);
        ++Base.Trips;
        Base.Secured+=Battle.Landed;
        Next.LastGain=Battle.Ore+Battle.Landed;
        Base.Stock+=Next.LastGain+Battle.Fit.Cost();
        if (Battle.HasCache())
        {
            Base.Depots|=AquilaShipyard::Partner(Battle.World);
            Base.Stock+=AquilaShipyard::DepotReward;
        }
        if (Battle.Rescue==FAquilaOrbitBattle::ERescue::Aboard)
        {
            Base.Rescued|=AquilaShipyard::Partner(Battle.World);
            Base.Stock+=AquilaShipyard::RescueReward;
        }
        if (Battle.Landed)
        {
            Next.DeliveryId=FGuid::NewGuid();
            Next.DeliveryIron=Battle.DrilledIron();
            Next.DeliveryTimber=Battle.HarvestedTimber();
            // Recover the forest's danger before clearing the sortie. Old
            // single-cut saves still deliver their original pine directly.
            Next.DeliveryForestDanger=Next.DeliveryTimber && Battle.Landing.TimberLoads ? Battle.World.Danger : 0;
            for (int32 I=0; I<6; ++I) Next.Delivery[I]=Battle.Delivered[I];
            // Salvaged hardware belongs to this port. Award it once in the
            // return transaction, independent of retries in the Treasure Room.
            for (int32 I=1; I<6; ++I)
            {
                if (!Battle.Delivered[I]) continue;
                Base.Recovered|=AquilaShipyard::Recycler;
                if (I>=2) Base.Recovered|=AquilaShipyard::Relay;
            }
        }
    }
    if (CrewTicket.IsValid())
    {
        // Even an empty return or defeat requires a durable crew receipt.
        Next.DeliveryId=CrewTicket;
        Next.bScoutLost=Battle.bLost || Battle.ScoutRounds==INDEX_NONE;
    }
    Next.PendingDesign=EAquilaCutterKit::Stock;
    Next.Status=Next.Receipt();
    if (!Battle.bLost && Battle.HasCache()) Next.Status+=TEXT(" Raider cache. Five extra supplies.");
    if (Battle.Supplied()) Next.Status+=Battle.World.LinkedEnvoy() ? TEXT(" Relay restored.") : TEXT(" Sea wall restored.");
    if (!Battle.bLost && Battle.Rescue==FAquilaOrbitBattle::ERescue::Aboard)
        Next.Status+=TEXT(" Two rescued. Four extra supplies.");
    const int32 NewModules=Base.Recovered&~PriorModules;
    if (NewModules&AquilaShipyard::Recycler) Next.Status+=TEXT(" Recycler recovered.");
    if (NewModules&AquilaShipyard::Relay) Next.Status+=TEXT(" Freight relay recovered.");
    Next.EndDay();
    Next.bActive=false;
    Next.Serial=0;
    Next.Battle=FAquilaOrbitBattle{};
    return Commit(Next);
}

bool FAquilaShipyard::AckDelivery()
{
    if (bFault || bActive || !DeliveryId.IsValid()) return false;
    FAquilaShipyard Next=*this;
    Next.DeliveryId=FGuid();
    Next.DeliveryIron=0;
    Next.DeliveryTimber=0;
    Next.DeliveryWoodKind=0;
    Next.DeliveryForestDanger=0;
    Next.CrewTicket.Invalidate();
    Next.bScoutLost=false;
    for (auto& N : Next.Delivery) N=0;
    return Commit(Next);
}
