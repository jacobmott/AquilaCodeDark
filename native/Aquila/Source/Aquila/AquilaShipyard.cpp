#include "AquilaShipyard.h"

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
    if (bActive) return Fail(TEXT("Return to base first."));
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

bool FAquilaShipyard::Found(int32 G)
{
    if (bFault || bActive || DeliveryId.IsValid() || !AquilaShipyard::RegionValid(G)) return false;
    if (Bases.Contains(G)) return Fail(TEXT("This galaxy already has a base."));
    FAquilaShipyard Next=*this;
    Next.Bases.Add(G,FAquilaBase{});
    Next.Status=TEXT("Home base founded. Cutter 1 ready.");
    return Commit(Next);
}

bool FAquilaShipyard::Build(int32 G,int32 Tier)
{
    if (!CanEdit(G) || !AquilaShipyard::TierValid(Tier)) return false;
    const auto& B=Bases.FindChecked(G);
    const int32 Price=FAquilaRaidFit::Price(Tier);
    if (Tier>B.Unlocked+1) return Fail(TEXT("Build the preceding ship class first."));
    if (Tier>B.Unlocked && B.Secured<Price) return Fail(TEXT("Secure more local crates to unlock this hull."));
    if (B.Stock<Price) return Fail(TEXT("Not enough local supplies."));
    if (B.Docked()>=AquilaShipyard::MaxFleet || B.NextSerial==MAX_int32) return Fail(TEXT("No free berths."));
    FAquilaShipyard Next=*this;
    auto& Base=Next.Bases.FindChecked(G);
    Base.Stock-=Price;
    ++Base.Fleet[Tier];
    const int32 Ship=Base.NextSerial++;
    Base.Berths[Tier].Insert(Ship,0);
    Base.Unlocked=FMath::Max(Tier,Base.Unlocked);
    AquilaShipyard::Select(Base,Tier);
    Next.Status=FString::Printf(TEXT("%s %d built. Class selected."),FAquilaRaidFit::Name(Tier),Ship);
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

bool FAquilaShipyard::Launch(const FAquilaAtlasWorld& Site)
{
    const int32 G=Site.Galaxy;
    if (!CanEdit(G) || Site.System<0 || Site.System>=AquilaAtlas::Stars*AquilaAtlas::Sectors ||
        Site.Planet<0 || Site.Planet>=AquilaAtlas::Planets) return false;
    const auto& B=Bases.FindChecked(G);
    const int32 T=B.Fit.Tier;
    if (!B.Fleet[T]) return Fail(TEXT("Build or select a docked ship first."));
    if (B.Stock<B.Fit.Cost()) return Fail(TEXT("Not enough supplies for this loadout."));
    FAquilaShipyard Next=*this;
    auto& Base=Next.Bases.FindChecked(G);
    Base.Stock-=Base.Fit.Cost();
    Next.Serial=Base.Berths[T][0];
    --Base.Fleet[T];
    Base.Berths[T].RemoveAt(0);
    Next.Battle.BeginRaid(AquilaAtlas::Describe(G,Site.System,Site.Planet),Base.Fit);
    Next.bActive=true;
    Next.Status=FString::Printf(TEXT("%s %d deployed."),FAquilaRaidFit::Name(T),Next.Serial);
    return Commit(Next);
}

FString FAquilaShipyard::Receipt() const
{
    if (LastGalaxy==INDEX_NONE) return FString();
    const TCHAR* Name=FAquilaRaidFit::Name(LastTier);
    if (bLastLost) return FString::Printf(TEXT("%s %d lost with %d crates. Base safe."),Name,LastSerial,LastHaul);
    return FString::Printf(TEXT("%s %d home. %d crates, +%d supplies."),Name,LastSerial,LastHaul,LastGain);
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
    auto& Base=Next.Bases.FindChecked(Next.LastGalaxy);
    const int32 PriorModules=Base.Recovered;
    if (Battle.bLost)
    {
        ++Base.Losses;
        if (!Base.Fleet[Next.LastTier])
            for (int32 I=3; I>=0; --I)
                if (Base.Fleet[I]) { AquilaShipyard::Select(Base,I); break; }
    }
    else
    {
        ++Base.Fleet[Next.LastTier];
        Base.Berths[Next.LastTier].Insert(Serial,0);
        ++Base.Trips;
        Base.Secured+=Battle.Landed;
        Next.LastGain=Battle.Ore+Battle.Landed;
        Base.Stock+=Next.LastGain+Battle.Fit.Cost();
        if (Battle.Landed)
        {
            Next.DeliveryId=FGuid::NewGuid();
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
    Next.Status=Next.Receipt();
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
    for (auto& N : Next.Delivery) N=0;
    return Commit(Next);
}
