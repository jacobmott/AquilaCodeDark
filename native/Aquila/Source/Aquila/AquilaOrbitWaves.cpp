#include "AquilaOrbitBattle.h"
#include "AquilaWood.h"
#include "Serialization/Archive.h"

namespace AquilaRaidWaves
{
    // Only the dispatch, bookings and recalls drive replay. Validate both
    // final manifests and hulls against the battle rather than restoring them.
    struct FFleetPlan
    {
        int32 Dispatch=0;
        FAquilaLift Ships[2];

        bool Serialize(FArchive& Ar,const FAquilaLanding& Landing,int32 At)
        {
            Dispatch=Landing.FleetTick;
            Ar << Dispatch;
            if (Ar.IsError() || Dispatch<1 || Dispatch>FAquilaOrbitBattle::DrillDeadline || Dispatch>At) return false;
            for (int32 Side=0;Side<2;++Side)
            {
                auto& Ship=Ships[Side];
                if (Ar.IsSaving())
                {
                    Ship=Landing.Lift(Side);
                    if (Ship.Harvesters!=2 || Ship.bRecalled!=(Ship.RecallTick>0) ||
                        Ship.bTransportLost!=(Ship.TransportLostTick>0)) return false;
                }
                Ar << Ship.BookedLoads << Ship.TimberLoads << Ship.RecallTick << Ship.TransportHP << Ship.TransportLostTick;
                if (Ar.IsError() || Ship.BookedLoads<2 || Ship.BookedLoads>FAquilaLift::MaxTimberLoads ||
                    Ship.TimberLoads<1 || Ship.TimberLoads>Ship.BookedLoads ||
                    Ship.RecallTick<0 || Ship.RecallTick>At || (Ship.RecallTick>0)!=(Ship.TimberLoads<Ship.BookedLoads) ||
                    Ship.TransportHP<0 || Ship.TransportHP>FAquilaLift::TransportMaxHP ||
                    Ship.TransportLostTick<0 || Ship.TransportLostTick>At ||
                    (Ship.TransportLostTick>0)!=(Ship.TransportHP==0)) return false;
            }
            return Ships[0].BookedLoads>=Ships[1].BookedLoads;
        }

        bool Matches(const FAquilaLanding& Landing) const
        {
            if (Landing.FleetTick!=Dispatch) return false;
            for (int32 Side=0;Side<2;++Side)
            {
                const auto& A=Landing.Lift(Side);
                const auto& B=Ships[Side];
                if (A.Harvesters!=2 || A.BookedLoads!=B.BookedLoads || A.TimberLoads!=B.TimberLoads ||
                    A.RecallTick!=B.RecallTick || A.TransportHP!=B.TransportHP || A.TransportLostTick!=B.TransportLostTick)
                    return false;
            }
            return true;
        }
    };

    // The ship in port never enters this calculation. Known routes stay predictable.
    struct FGroup
    {
        int32 Count[4];

        FGroup(int32 Danger,int32 Number)
        {
            const int32 Level=FMath::Clamp(Danger,1,5)+FMath::Clamp(Number,1,10000)-1;
            Count[0]=5+(Level-1)%3;
            Count[1]=FMath::Min(3,Level-1);
            Count[2]=FMath::Clamp(Level-2,0,3);
            Count[3]=FMath::Clamp((Level-3)/2,0,5);
        }
    };

    // Countdown in fixed 30 Hz steps. Repeated float subtraction can drift by one tick.
    float Countdown(float Remaining)
    {
        return FMath::Max(0,FMath::RoundToInt(Remaining*30.f)-1)/30.f;
    }
}

void FAquilaOrbitBattle::WaveCounts(int32 Danger,int32 Number,int32 (&Out)[4])
{
    const AquilaRaidWaves::FGroup Group(Danger,Number);
    for (int32 I=0;I<4;++I) Out[I]=Group.Count[I];
}

FString FAquilaOrbitBattle::Forecast(int32 Danger,int32 Number)
{
    const AquilaRaidWaves::FGroup Group(Danger,Number);
    const auto& N=Group.Count;
    if (N[3]) return FString::Printf(TEXT("%d scouts  %d guns  %d corv  %d frig"),N[0],N[1],N[2],N[3]);
    if (N[2]) return FString::Printf(TEXT("%d scouts  %d guns  %d corv"),N[0],N[1],N[2]);
    if (N[1]) return TEXT("6 scouts + 1 gunship");
    return TEXT("5 scouts");
}

void FAquilaOrbitBattle::BeginRaid(const FAquilaAtlasWorld& Site,const FAquilaRaidFit& Loadout)
{
    Begin(Site);
    bRaid=true;
    Fit=Loadout;
    Ammo=Magazine();
    bUpgraded=Fit.bRefit;
    for (int32 I=1;I<WingSize();++I) Spawn(false,true,false,I);
    bHarvesting=bSalvaging=bMiner=true;
    Miner=Flagship;
    OpenWave();
}

void FAquilaOrbitBattle::OpenWave()
{
    BreakLeft=0.f;
    ++Wave;
    const AquilaRaidWaves::FGroup Group(World.Danger,Wave);
    int32 Slot=0;
    for (int32 Kind=0;Kind<4;++Kind)
    {
        for (int32 J=0;J<Group.Count[Kind];++J,++Slot)
        {
            // A loaded field attracts thieves within the forecast, never during the break.
            const bool bThief=Kind==0 && Wave>1 && J<FMath::Min(2,(Unclaimed()+3)/4);
            Spawn(Kind>=2,false,bThief,Slot);
            auto& Ship=Ships.Last();
            Ship.ClassIndex=Kind;
            Ship.Position=FVector((Slot%5-2)*285.,700.+175.*(Slot/5),((Slot*3)%5-2)*89.);
            if (bThief) ++Raids;
        }
    }
    Status=FString::Printf(TEXT("Wave %d incoming. %s."),Wave,*Forecast(World.Danger,Wave));
}

float FAquilaOrbitBattle::WingHealth() const
{
    float Integrity=0.f;
    for (const auto& S : Ships) if (S.bFriendly) Integrity+=.5f*(S.Shield+S.Hull);
    return Integrity/WingSize();
}

int32 FAquilaOrbitBattle::ServiceBudget() const
{
    // Leave one tick for the player before the next attack.
    return FMath::Max(0,FMath::RoundToInt(BreakLeft*30.f)-1)/ServiceTicks;
}

FString FAquilaOrbitBattle::ServiceMargin() const
{
    const int32 Left=FMath::RoundToInt(BreakLeft*30.f)-ServiceTicks;
    if (Left<=0) return {};
    // A legal repair can leave only one tick. Never round that to zero.
    return Left<3 ? FString(TEXT("<0.1 s")) : FString::Printf(TEXT("%.1f s"),Left/30.);
}

FAquilaOrbitBattle::EService FAquilaOrbitBattle::ServiceState(int32 Index) const
{
    if (!bRaid || Locked() || Armed() || Index<0 || Index>3) return EService::Unavailable;
    if (BreakLeft<=0.f) return EService::Combat;
    if (!ServiceBudget()) return EService::Late;
    if (!Fit.Gear[Index]) return EService::NoPack;
    if ((Index==0 && WingHealth()>=100.f) || (Index==1 && Ammo>=Magazine()) ||
        (Index==2 && Shield>=100.f) || (Index==3 && Hull>=100.f))
        return EService::Full;
    return EService::Ready;
}

void FAquilaOrbitBattle::Service(int32 Index)
{
    switch (ServiceState(Index))
    {
    case EService::Combat: Status=TEXT("Wait for a break between waves."); return;
    case EService::Late: Status=TEXT("Too late to start a 20 second service."); return;
    case EService::NoPack: Status=TEXT("No spare packs for this job."); return;
    case EService::Full: Status=TEXT("Already at full strength."); return;
    case EService::Ready: break;
    default: return;
    }
    --Fit.Gear[Index];
    // Let both crews finish real deliveries during service. Never advance into combat here.
    for (int32 I=0;I<ServiceTicks;++I) Step();
    if (Index==0)
    {
        int32 Count=0;
        for (auto& S : Ships)
        {
            if (!S.bFriendly) continue;
            ++Count;
            S.Shield=S.Hull=100.f;
        }
        for (int32 I=Count; I<WingSize(); ++I) Spawn(false,true,false,I);
        Status=TEXT("Fighters repaired and reinforced.");
    }
    else if (Index==1) { Ammo=Magazine(); Status=TEXT("Turrets reloaded."); }
    else if (Index==2) { Shield=FMath::Min(100.f,Shield+80.f); Status=TEXT("Shield recharged."); }
    else { Hull=FMath::Min(100.f,Hull+60.f); Status=TEXT("Hull patched."); }
}

void FAquilaOrbitBattle::SkipBreak()
{
    if (bRaid && !Locked() && !Armed() && BreakLeft>0.f) OpenWave();
}

void FAquilaOrbitBattle::Extract()
{
    if (!bRaid || Locked()) return;
    MissPod();
    EscapeLeft=4.f;
    bMoving=bHunting=bSalvaging=bHarvesting=bMiner=bShuttle=false;
    LeaveBeacon();
    if (Payload) Wrecks.Add({Shuttle,bHeavy,Payload});
    Payload=0;
    Status=Threats() ? TEXT("Jump charging under fire.") : TEXT("Clear route. Charging jump.");
}

void FAquilaOrbitBattle::LoseShip()
{
    MissPod();
    bLost=true;
    bMoving=bHunting=bSalvaging=bHarvesting=bMiner=bShuttle=false;
    EscapeLeft=0.f;
    LeaveBeacon();
    Wrecks.Add({Flagship,true,24+Landed+Payload});
    Payload=0;
    // Retain the manifest only for the loss receipt. The host never credits a lost ship.
    Status=TEXT("Ship destroyed. Cargo and equipment lost.");
}

void FAquilaOrbitBattle::MineStep()
{
    // Reserve the salvage shuttle's entire returning load before dispatching any ore.
    const int32 Free=FreeSlots();
    bMiner=bHarvesting && Free>0;
    if (!bMiner) return;
    ++MiningTicks;
    const int32 Total=MiningTicks<=900 ? 900 : 2700;
    const int32 Elapsed=MiningTicks<=900 ? MiningTicks : MiningTicks-900;
    const int32 Remaining=Total-MiningTicks;
    const double Travel=FMath::Clamp((Port-Flagship).Size()/World.MiningSpeed*30.,30.,240.);
    const double Fraction=FMath::Min(1.,FMath::Min(Elapsed,Remaining)/Travel);
    const FVector Next=FMath::Lerp(Flagship,Port,Fraction);
    if (!Miner.Equals(Next,.001)) MinerFacing=(Next-Miner).GetSafeNormal();
    Miner=Next;
    if (Remaining) return;
    MiningTicks=900;
    const int32 Load=FMath::Min(Free,MiningCrates(World.Danger));
    Ore+=World.OrePerTrip;
    for (int32 I=0;I<Load;++I) ++Delivered[Stream.RandRange(FMath::Max(0,World.Danger-3),World.Danger)];
    Landed+=Load;
    Status=TEXT("Mining cargo aboard. Extract to secure it.");
}

bool FAquilaOrbitBattle::CanHail() const
{
    return bRaid && !Locked() && !Armed() && World.HasColony() && !Landing.Tick;
}

bool FAquilaOrbitBattle::CanShare() const
{
    // The shuttle already owns the space for its entire incoming load.
    return CanHail() && Rescue==ERescue::None && Trace==ETrace::None && !bSharedMine && FreeSlots()>0;
}

bool FAquilaOrbitBattle::ShareMine(int32 Amount)
{
    if (!CanShare() || Amount<0 || Amount>2) return false;
    // Only the exposed hold changes. No inventory credit until a safe jump.
    bSharedMine=true;
    ++Landed;
    ++Delivered[World.Danger];
    SignedOre=Amount;
    Ore+=SignedOre;
    Status=FString::Printf(TEXT("Salt Reach agreement. 1 crate and %d ore aboard. Extract to keep your share."),SignedOre);
    return true;
}

bool FAquilaOrbitBattle::DeployGuards()
{
    if (!CanHail() || Rescue!=ERescue::None || Trace!=ETrace::None ||
        bSharedMine || Fit.Gear[0]<1 || !Opening.Valid()) return false;
    --Fit.Gear[0];
    Landing.Begin(World.Danger,false,false,Opening);
    Status=TEXT("Guards descending. Watch the mine or stay in orbit.");
    return true;
}

bool FAquilaOrbitBattle::ToolBerthOpen() const
{
    return bRaid && !Locked() && !Armed() && World.HasColony() && !bSharedMine &&
        Rescue==ERescue::None && Trace==ETrace::None && !bDrilling && !bLogging &&
        Landing.bWalkers && Landing.Tick>=1 && Landing.Tick<=DrillDeadline;
}

bool FAquilaOrbitBattle::CanDeployCover() const
{
    return bRaid && !Locked() && !Armed() && World.HasColony() && !bSharedMine &&
        Rescue==ERescue::None && Trace==ETrace::None && !Landing.CoverTick &&
        Landing.bWalkers && Landing.Tick>=1 && Landing.Tick<=DrillDeadline;
}

bool FAquilaOrbitBattle::DeployCover()
{
    if (!CanDeployCover()) return false;
    Landing.RaiseCover();
    Status=TEXT("Timber barricades deploying on both infantry flanks.");
    return true;
}

int32 FAquilaOrbitBattle::ForestKind() const
{
    return bForestSurvey ? AquilaWood::Kind(World) : 0;
}

// The tool berth closes at tick 300, before the first shot. Apply the
// ship's armor once, before damage, on both deployment and reconstruction.
static void EquipSurfaceGuards(FAquilaLanding& Landing,int32 Tier)
{
    // Heavier ships can cover the mine road longer before the stronghold
    // sends armor. Derive the delay from the hull on every replay.
    if (Landing.DefendedMine()) Landing.MineCoverTicks=240*Tier;
    const int32 Bonus=AquilaWood::GuardArmor(Landing.Difficulty,Tier);
    for (auto& Unit : Landing.Units)
        if (!Unit.bEnemy) Unit.HP+=Unit.HP*Bonus/100;
}

bool FAquilaOrbitBattle::StartLogging()
{
    if (!ToolBerthOpen()) return false;
    if (FreeSlots()<=0)
    {
        Status=TEXT("No room for timber. The forester stayed aboard.");
        return false;
    }
    // Reserve one slot for each round trip before orbital salvage can claim it.
    Landing.TimberLoads=FMath::Min(FreeSlots(),FAquilaLanding::MaxTimberLoads);
    bLogging=true;
    bForestSurvey=World.Danger>1;
    if (bForestSurvey) EquipSurfaceGuards(Landing,Fit.Tier);
    Status=FString::Printf(TEXT("Forester dispatched for %d logs. Hold the road for %d s."),
        Landing.TimberLoads*2,Landing.FinishTick()/30);
    return true;
}

bool FAquilaOrbitBattle::StartConvoy()
{
    if (!ToolBerthOpen()) return false;
    if (ConvoySize()<2)
    {
        Status=TEXT("Commission a harvester at the shipyard or take a corvette.");
        return false;
    }
    if (!StartLogging()) return false;
    Landing.Harvesters=ConvoySize();
    Landing.BookedLoads=Landing.TimberLoads;
    Status=FString::Printf(TEXT("%d foresters deployed. %d logs per trip. Protect the dropship."),
        Landing.Harvesters,2*Landing.Harvesters);
    return true;
}

bool FAquilaOrbitBattle::StartFleet()
{
    if (!ToolBerthOpen()) return false;
    if (Fit.Tier!=3)
    {
        Status=TEXT("Two dropships need a research battleship.");
        return false;
    }
    const int32 Slots=FMath::Min(FreeSlots(),2*FAquilaLanding::MaxTimberLoads);
    if (Slots<4)
    {
        Status=TEXT("Two dropships need four free cargo slots.");
        return false;
    }
    Landing.StartFleet((Slots+1)/2,Slots/2);
    bLogging=true;
    bForestSurvey=World.Danger>1;
    if (bForestSurvey) EquipSurfaceGuards(Landing,Fit.Tier);
    Status=FString::Printf(TEXT("Two dropships. Four foresters. %d cargo slots reserved."),Slots);
    return true;
}

bool FAquilaOrbitBattle::RecallConvoy(int32 Side)
{
    const bool Mine=bDrilling && Landing.DefendedMine();
    if (!bRaid || (!bLogging && !Mine) || Locked() || Armed() ||
        (Side!=0 && (Side!=1 || !Landing.Fleet())) || !Landing.RecallTransport(Side)) return false;
    if (Landing.Fleet())
    {
        Status=FString::Printf(TEXT("%s returning with %d logs."),Side ? TEXT("Kestrel") : TEXT("Blue"),
            FleetLogsPerCrate*Landing.Lift(Side).TimberLoads);
        return true;
    }
    Status=Mine ? FString::Printf(TEXT("Returning with %d iron. Cover the climb."),
        Landing.MineSlots*Landing.StowedLoads()) :
        FString::Printf(TEXT("Returning with %d logs. Cover the climb."),2*Landing.Harvesters*Landing.TimberLoads);
    return true;
}

bool FAquilaOrbitBattle::StartDrill()
{
    if (!ToolBerthOpen()) return false;
    bDrilling=true;
    Status=TEXT("Iron drill dispatched. Hold the mine until pickup.");
    return true;
}

bool FAquilaOrbitBattle::StartDefendedMine()
{
    if (!ToolBerthOpen()) return false;
    const int32 Slots=FMath::Min(FreeSlots(),2);
    if (Slots<=0)
    {
        Status=TEXT("No room for iron. The drill stayed aboard.");
        return false;
    }
    bDrilling=true;
    Landing.MineSlots=Slots;
    EquipSurfaceGuards(Landing,Fit.Tier);
    Status=FString::Printf(TEXT("Drill dispatched. %d iron per load. Protect the dropship."),Slots);
    return true;
}

bool FAquilaOrbitBattle::CanOrderSecondRun() const
{
    if (!bRaid || !bDrilling || Locked() || Armed()) return false;
    if (Landing.DefendedMine()) return Landing.CanOrderMineLoad();
    return !Landing.bSecondRun &&
        Landing.Tick>=Landing.SecondOpen && Landing.Tick<=Landing.SecondClose &&
        Landing.FriendlyAlive()>0 && FreeSlots()>0;
}

bool FAquilaOrbitBattle::OrderSecondRun()
{
    if (!CanOrderSecondRun()) return false;
    if (Landing.DefendedMine())
    {
        if (!Landing.OrderMineLoad()) return false;
        Status=FString::Printf(TEXT("Load %d ordered. Keep the dropship covered."),Landing.MineTrips());
        return true;
    }
    Landing.bSecondRun=true;
    Status=TEXT("Second load ordered. Hold the mine for both loads.");
    return true;
}

void FAquilaOrbitBattle::GroundStep()
{
    if (!Landing.Tick || Landing.Tick>=Landing.FinishTick()) return;
    Landing.Step();
    if (Landing.Fleet())
    {
        // Cleared lifts convert their reservations to exposed cargo immediately.
        // The other lift may still be working, returning or already destroyed.
        const int32 Added=Landing.ReturnedTimber()/FleetLogsPerCrate-ShoreCargo;
        if (Added>0)
        {
            ShoreCargo+=Added;
            Landed+=Added;
            Delivered[World.Danger]+=Added;
            Status=FString::Printf(TEXT("%d logs aboard. Jump to keep them."),HarvestedTimber());
        }
        else if (Landing.Tick==Landing.TransportLostTick || Landing.Tick==Landing.Wing.TransportLostTick)
        {
            const TCHAR* Lost=Landing.Tick!=Landing.TransportLostTick ? TEXT("Kestrel") :
                Landing.Tick!=Landing.Wing.TransportLostTick ? TEXT("Blue") : TEXT("Both dropships");
            Status=FString::Printf(TEXT("%s lost. %d logs aboard in orbit."),Lost,HarvestedTimber());
        }
        return;
    }
    if (Landing.bTransportLost)
    {
        if (Landing.Tick==Landing.TransportLostTick)
            Status=bDrilling ? TEXT("Dropship destroyed. Iron lost. Your ship remains in orbit.") :
                TEXT("Dropship destroyed. Timber lost. Your ship remains in orbit.");
        return;
    }
    if (Landing.Tick!=Landing.FinishTick()) return;
    if (!Landing.bWon)
    {
        Status=bLogging ? TEXT("Road overrun. Timber lost.") : TEXT("Mine overrun. No ground cargo.");
        return;
    }
    // Respect the salvage shuttle's reservation. Normal mining is a separate route.
    ShoreCargo=Landing.DefendedMine() ? Landing.MineSlots :
        Landing.TimberLoads ? Landing.TimberLoads : FMath::Clamp(FreeSlots(),0,2);
    Landed+=ShoreCargo;
    Delivered[World.Danger]+=ShoreCargo;
    Status=ShoreCargo ? TEXT("Ground cargo aboard. Extract to keep it.") : TEXT("Mine held. No free cargo slots.");
    if (DrilledIron()) Status=FString::Printf(TEXT("Mine held. %d iron aboard. Extract to keep it."),DrilledIron());
    if (bLogging) Status=HarvestedTimber() ?
        FString::Printf(TEXT("Road held. %d logs aboard. Jump to keep them."),HarvestedTimber()) :
        TEXT("Road held. No space for timber.");
}

bool FAquilaOrbitBattle::TakeRoute()
{
    if (!Armed() || Locked()) return false;
    Navigate(SafePoint());
    Status=TEXT("Following the blue lights. Weapons free.");
    return true;
}

bool FAquilaOrbitBattle::AmbushValid() const
{
    if (Ambush==EAmbush::None) return true;
    if (!bRaid || !World.HasColony() || Rescue!=ERescue::None) return false;
    if (Incoming() || Armed())
    {
        if (bSharedMine || Landing.Tick || Wave!=1 || Fuse()<=0 || Fuse()>FuseTicks) return false;
        return !Incoming() || (Time==0. && Remainder==0. && Flagship==MineCenter() &&
            !bLost && !bExtracted && !EscapeLeft && !bHunting && !bMoving);
    }
    return (Ambush==EAmbush::Evaded || Ambush==EAmbush::Hit) && Fuse()<=0;
}

FVector FAquilaOrbitBattle::SignalPoint() const
{
    const double Side=World.LinkedEnvoy() ? 1. : -1.;
    if (Trace==ETrace::First) return {580.*Side,-260.,0.};
    if (Trace==ETrace::Second) return {560.*Side,360.,0.};
    return {-260.*Side,610.,0.};
}

bool FAquilaOrbitBattle::FollowSignal()
{
    if (!Tracking() || Locked()) return false;
    const FVector Target=SignalPoint();
    const FVector Offset=Flagship-Target;
    if (Offset.SizeSquared2D()<=210.*210.) Defend();
    else Navigate(Target+Offset.GetSafeNormal2D()*175.);
    return true;
}

void FAquilaOrbitBattle::TraceStep()
{
    if (!Tracking() || bMoving || bHunting || FVector::DistSquared2D(Flagship,SignalPoint())>210.*210.) return;
    if (Trace==ETrace::First)
    {
        Trace=ETrace::Second;
        Status=TEXT("Drive signature matched. Follow the second signal [B].");
    }
    else if (Trace==ETrace::Second)
    {
        Trace=ETrace::Depot;
        Status=TEXT("Raider depot located. Approach the loading bay [B].");
    }
    else
    {
        Trace=ETrace::Aboard;
        Status=TEXT("Cache aboard. Jump to keep five supplies or hail [H] to give them back.");
    }
}

bool FAquilaOrbitBattle::ApproachPod()
{
    if (!Assisting() || Locked()) return false;
    // Stop short, leaving room for a tractor beam between the hulls.
    if (FVector::DistSquared(Flagship,Lifeboat())<=285.*285.) Defend();
    else Navigate(Lifeboat()+(Flagship-Lifeboat()).GetSafeNormal2D()*210.);
    return true;
}

void FAquilaOrbitBattle::MissPod()
{
    if (!Assisting()) return;
    Rescue=ERescue::Missed;
    AirLeft=Transfer=0;
    Status=TEXT("Rescue beacon lost.");
}

void FAquilaOrbitBattle::RescueStep()
{
    if (!Assisting()) return;
    --AirLeft;
    Transfer=InReach() ? Transfer+1 : 0;
    if (Transfer==TransferTicks)
    {
        Rescue=ERescue::Aboard;
        AirLeft=0;
        Status=TEXT("Two survivors aboard. Jump home.");
    }
    else if (!AirLeft) MissPod();
}

bool FAquilaOrbitBattle::RescueValid() const
{
    if (Rescue!=ERescue::None && (!bRaid || !World.HasColony() || bSharedMine || Landing.Tick)) return false;
    switch (Rescue)
    {
        case ERescue::None:
        case ERescue::Missed: return !AirLeft && !Transfer;
        case ERescue::Aboard: return !AirLeft && Transfer==TransferTicks;
        case ERescue::Seeking:
            return !Locked() && AirLeft>0 && AirLeft<=AirTicks && Transfer>=0 &&
                Transfer<TransferTicks && Transfer<=AirTicks-AirLeft && (!Transfer || InReach());
        default: return false;
    }
}

void FAquilaOrbitBattle::RaidStep()
{
    Fight();
    if (bLost) return;
    if (EscapeLeft>0.f)
    {
        // Lethal hits on the final approach win over a simultaneous successful departure.
        EscapeLeft=AquilaRaidWaves::Countdown(EscapeLeft);
        if (EscapeLeft<=0.f)
        {
            bExtracted=true;
            Status=TEXT("Jump complete. Returning to port.");
        }
        return;
    }
    RescueStep();
    TraceStep();
    Recover();
    GroundStep();
    MineStep();
    if (BreakLeft>0.f)
    {
        BreakLeft=AquilaRaidWaves::Countdown(BreakLeft);
        if (BreakLeft<=0.f) OpenWave();
    }
    else if (!Threats())
    {
        BreakLeft=120.f;
        Status=TEXT("Wave clear. Service, salvage or extract.");
    }
}

// The outer campaign owns revision, integrity check and two-slot commit.
// Render-only shots expire on reload. Resume every live crew, cooldown and cargo handoff.
bool FAquilaOrbitBattle::SerializeRaid(FArchive& Ar)
{
    if (Ar.IsLoading())
    {
        *this=FAquilaOrbitBattle{};
        bRaid=true;
    }
    if (!bRaid || bAway || bOre) return false;
    // Keep WVE1 through WVE4 byte-for-byte for automatic deployments.
    constexpr uint32 Original=0x31455657, WithLanding=0x32455657, MixedLanding=0x33455657, Walkers=0x34455657;
    constexpr uint32 Planned=0x35455657;
    constexpr uint32 Shared=0x36455657;
    constexpr uint32 Returning=0x37455657;
    // WVE9 holds the dropship for a second load. The two routes are
    // identical up to the last decision tick, so no extra clock is needed.
    constexpr uint32 Drilling=0x38455657, Second=0x39455657;
    // WVEA keeps the same guard orders as a single drill, with a different cargo.
    constexpr uint32 Forest=0x41455657;
    constexpr uint32 Logging=0x42455657; // WVEB retains the reserved number of trips.
    constexpr uint32 Surveyed=0x43455657; // WVEC uses local wood and the deployed hull.
    constexpr uint32 Convoy=0x44455657; // WVED adds crew, recall and dropship damage.
    constexpr uint32 DefendedMine=0x45455657; // WVEE adds locked bins and up to two drill orders.
    constexpr uint32 Barricades=0x46455657; // WVEF wraps a walker deployment with its cover order.
    constexpr uint32 Fleet=0x47455657; // WVEG tracks both dropships at one forest.
    constexpr uint32 ExtraHarvester=0x48455657; // WVEH keeps the port upgrade even before dispatch.
    if (Ar.IsSaving())
    {
        const auto& Wing=Landing.Wing;
        if (Landing.Fleet())
        {
            if (!Landing.Convoy() || Fit.Tier!=3) return false;
        }
        else if (Landing.FleetTick || Wing.Harvesters!=1 || Wing.BookedLoads || Wing.TimberLoads || Wing.bRecalled ||
            Wing.RecallTick || Wing.bTransportLost || Wing.TransportLostTick || Wing.TransportHP!=FAquilaLift::TransportMaxHP ||
            Wing.TransportHit || !Wing.TransportImpact.IsZero()) return false;
        if (Landing.CoverTick)
        {
            if (!Landing.bWalkers || !Landing.Tick) return false;
        }
        else if (Landing.CoverHP[0] || Landing.CoverHP[1] || Landing.CoverHit[0] || Landing.CoverHit[1] ||
            !Landing.CoverImpact[0].IsZero() || !Landing.CoverImpact[1].IsZero()) return false;
        if (Landing.DefendedMine())
        {
            if (!bDrilling || Landing.bSecondRun || Landing.Harvesters!=1 || Landing.BookedLoads) return false;
        }
        else if (Landing.MineSlots || Landing.MineOrders[0] || Landing.MineOrders[1]) return false;
        if (Landing.Convoy())
        {
            if (!bLogging || bForestSurvey!=(World.Danger>1)) return false;
        }
        else if (!Landing.DefendedMine() && (Landing.Harvesters!=1 || Landing.BookedLoads || Landing.bRecalled ||
            Landing.RecallTick || Landing.bTransportLost || Landing.TransportLostTick ||
            Landing.TransportHP!=FAquilaLanding::TransportMaxHP))
            return false;
    }
    if (Ar.IsSaving() && bForestSurvey && (!bLogging || !Landing.TimberLoads || World.Danger<2)) return false;
    if (Ar.IsSaving() && Landing.TimberLoads && !bLogging) return false;
    if (Ar.IsSaving() && (bDrilling || bLogging) &&
        (bSharedMine || !Landing.bWalkers || !Landing.Tick || (bDrilling && bLogging))) return false;
    if (Ar.IsSaving() && Landing.bSecondRun && !bDrilling) return false;
    uint32 Tag=Landing.Fleet() ? Fleet : Landing.DefendedMine() ? DefendedMine : Landing.Convoy() ? Convoy :
        bLogging ? (bForestSurvey ? Surveyed : Landing.TimberLoads ? Logging : Forest) :
        bDrilling ? (Landing.bSecondRun ? Second : Drilling) : bSharedMine ? (SignedOre==1 ? Shared : Returning) : Opening.Custom() ? Planned : !Landing.Tick ? Original :
        Landing.bWalkers ? Walkers : Landing.bMixed ? MixedLanding : WithLanding;
    // Leave every route without a cover order byte-identical. The two HP
    // values are replay checks, never input to the simulated barricades.
    uint32 Format=Landing.CoverTick ? Barricades : Tag;
    int32 Deployment=Landing.CoverTick, LeftHP=Landing.CoverHP[0], RightHP=Landing.CoverHP[1];
    // A single optional wrapper leaves older deployments byte-identical.
    // The campaign also checks this against the launching port's ownership.
    uint32 Envelope=bHarvester ? ExtraHarvester : Format;
    Ar << Envelope;
    bHarvester=Envelope==ExtraHarvester;
    if (bHarvester) Ar << Format;
    else Format=Envelope;
    const bool Covered=Format==Barricades;
    if (Covered)
    {
        Ar << Deployment << LeftHP << RightHP << Tag;
        if (Ar.IsError() || Deployment<1 || Deployment>DrillDeadline ||
            LeftHP<0 || LeftHP>Landing.CoverMaxHP || RightHP<0 || RightHP>Landing.CoverMaxHP) return false;
    }
    else Tag=Format;
    Ar << World.Galaxy << World.System << World.Planet;
    if (Ar.IsError() || (Tag!=Original && Tag!=WithLanding && Tag!=MixedLanding && Tag!=Walkers && Tag!=Planned &&
        Tag!=Shared && Tag!=Returning && Tag!=Drilling && Tag!=Second && Tag!=Forest && Tag!=Logging &&
        Tag!=Surveyed && Tag!=Convoy && Tag!=DefendedMine && Tag!=Fleet) ||
        World.Galaxy<0 || World.Galaxy>=AquilaAtlas::Galaxies ||
        World.System<0 || World.System>=AquilaAtlas::Stars*AquilaAtlas::Sectors ||
        World.Planet<0 || World.Planet>=AquilaAtlas::Planets) return false;
    if (Ar.IsLoading()) World=AquilaAtlas::Describe(World.Galaxy,World.System,World.Planet);
    Ar << Fit.Tier;
    for (auto& N : Fit.Gear)
    {
        Ar << N;
        if (N<0 || N>11) return false;
    }
    if (Fit.Tier<0 || Fit.Tier>3 || Fit.Bays()>8+Fit.Tier || (Tag==Fleet && Fit.Tier!=3)) return false;

    // Validate every flag. An unknown value must not turn a loss into a successful jump.
    auto Flag=[&Ar](bool& Value)
    {
        uint8 Byte=uint8(Value);
        Ar << Byte;
        if (Ar.IsError() || Byte>1) return false;
        Value=Byte!=0;
        return true;
    };
    if (!Flag(Fit.bRefit) || !Flag(bExtracted) || !Flag(bLost) || !Flag(bMiner) || !Flag(bShuttle) ||
        !Flag(bHunting) || !Flag(bHarvesting) || !Flag(bSalvaging) || !Flag(bMoving) || !Flag(bHeavy))
        return false;
    if (Ar.IsLoading()) bUpgraded=Fit.bRefit;
    if (bUpgraded!=Fit.bRefit || (bLost && bExtracted)) return false;

    int32 Seed=Stream.GetCurrentSeed();
    Ar << Seed << Wave << Ammo << BreakLeft << EscapeLeft << MiningTicks << Time << Remainder;
    Ar << Shield << Hull << ShuttleHull << Cooldown << LaunchDelay << Payload << Ore << Landed << Stolen << Raids;
    if (Ar.IsLoading()) Stream.Initialize(Seed);
    const auto Percent=[](float V){return V>=0.f && V<=100.f;};
    const auto Timer=[](float V){return V>=-3600000.f && V<=120.f;};
    const auto Clock=[](float V,float Max)
    {
        return V>=0.f && V<=Max && FMath::IsNearlyEqual(FMath::RoundToInt(V*30.f)/30.f,V,.00001f);
    };
    if (Ar.IsError() || Wave<1 || Wave>10000 || Ammo<0 || Ammo>Magazine() ||
        !Clock(BreakLeft,120.f) || !Clock(EscapeLeft,4.f) ||
        !(Time>=0. && Time<=3600000. && Remainder>=0. && Remainder<1./30.) ||
        MiningTicks<0 || MiningTicks>=2700 || !Percent(Shield) || !Percent(Hull) || !Percent(ShuttleHull) ||
        !Timer(Cooldown) || !Timer(LaunchDelay) || (Hull==0.f)!=bLost || (bLost && EscapeLeft>0.f) ||
        (bExtracted && EscapeLeft>0.f) || (Departing() && (bMiner || bShuttle || bSalvaging || bHarvesting)) ||
        (bMoving && bHunting) || Payload<0 || Payload>4 || (Payload && !bShuttle) ||
        Landed<0 || Landed>Fit.Capacity()-Payload || Ore<0 || Ore>5*Landed ||
        Stolen<0 || Stolen>10*Wave || Raids<0 || Raids>2*Wave) return false;
    int32 Counted=0;
    for (auto& N : Delivered)
    {
        Ar << N;
        if (N<0 || N>Landed) return false;
        Counted+=N;
    }
    if (Counted!=Landed) return false;
    bSharedMine=Tag==Shared || Tag==Returning;
    bDrilling=Tag==Drilling || Tag==Second || Tag==DefendedMine;
    bForestSurvey=Tag==Surveyed || ((Tag==Convoy || Tag==Fleet) && World.Danger>1);
    if (bForestSurvey && World.Danger<2) return false;
    const bool Repeated=Tag==Logging || Tag==Surveyed || Tag==Convoy;
    bLogging=Tag==Forest || Repeated || Tag==Fleet;
    if (!bSharedMine && SignedOre) return false;
    bool Started=Tag!=Original && !bSharedMine;
    if (Tag==Planned || bSharedMine || bDrilling || bLogging)
    {
        // A pending plan survives a quit in orbit, even before spending the fighter pack.
        for (auto& Role:Opening.Roles)
        {
            uint8 Value=uint8(Role);
            Ar << Value;
            Role=EAquilaWalkerOrder(Value);
        }
        if (Ar.IsError() || !World.HasColony() || !Opening.Valid()) return false;
        if (bSharedMine)
        {
            // WVE6 always gave one ore. A return agreement stores the exact
            // quantity. Never replay the transfer when loading either version.
            if (Tag==Shared) SignedOre=1;
            else
            {
                Ar << SignedOre;
                if (Ar.IsError() || (SignedOre!=0 && SignedOre!=2)) return false;
            }
            if (Landing.Tick || !Delivered[World.Danger] || Ore<SignedOre || Ore>SignedOre+5*(Landed-1)) return false;
        }
        else if (Tag==Planned)
        {
            Started=Landing.Tick>0;
            if (!Flag(Started) || !Opening.Custom() || (Ar.IsSaving() && Started && !Landing.bWalkers)) return false;
        }
    }
    if (Covered && (!Started || Tag==WithLanding || Tag==MixedLanding)) return false;
    if (Started)
    {
        // Replay the bounded surface clock and accepted orders only. The
        // cargo handoff belongs to GroundStep and must never run here.
        int32 At=Landing.Tick;
        Ar << At << ShoreCargo;
        if (Ar.IsError() || Deployment>At) return false;
        // A defended run can finish early, either through recall or destruction.
        // Validate the same decision and damage history on both save and load.
        const bool Defended=Tag==Convoy || Tag==DefendedMine;
        const bool Verify=Defended || Covered || Tag==Fleet;
        FAquilaLanding Check;
        FAquilaLanding& Sim=Ar.IsSaving() && Verify ? Check : Landing;
        const bool Replay=Ar.IsLoading() || Verify;
        if (Replay)
        {
            Sim.Begin(World.Danger,Tag==WithLanding,Tag==MixedLanding,Opening);
            Sim.bSecondRun=Tag==Second;
            if (Deployment==Sim.Tick) Sim.RaiseCover();
        }
        int32 Trips=Landing.TimberLoads, Recall=Landing.RecallTick;
        int32 TransportHP=Landing.TransportHP, Destroyed=Landing.TransportLostTick;
        int32 NextLoad=Landing.MineOrders[0], LastLoad=Landing.MineOrders[1];
        if (Repeated)
        {
            Ar << Trips;
            if (Ar.IsError() || Trips<1 || Trips>FAquilaLanding::MaxTimberLoads) return false;
            if (Tag==Convoy)
            {
                int32 Crew=Landing.Harvesters, Booked=Landing.BookedLoads;
                Ar << Crew << Booked;
                if (Ar.IsError() || Crew<2 || Crew!=ConvoySize() ||
                    Booked<Trips || Booked>FAquilaLanding::MaxTimberLoads) return false;
                Sim.Harvesters=Crew;
                Sim.TimberLoads=Sim.BookedLoads=Booked;
            }
            else Sim.TimberLoads=Trips;
        }
        if (Tag==DefendedMine)
        {
            int32 Slots=Landing.MineSlots;
            Ar << Slots << NextLoad << LastLoad;
            if (Ar.IsError() || Slots<1 || Slots>2 || NextLoad<0 || NextLoad>At ||
                LastLoad<0 || LastLoad>At || (LastLoad && (!NextLoad || LastLoad<=NextLoad))) return false;
            Sim.MineSlots=Slots;
        }
        if (Defended)
        {
            Ar << Recall << TransportHP << Destroyed;
            if (Ar.IsError() || Recall<0 || Recall>At || TransportHP<0 || TransportHP>Sim.TransportMaxHP ||
                Destroyed<0 || Destroyed>At || (Destroyed>0)!=(TransportHP==0) ||
                (Tag==Convoy && (Recall>0)!=(Sim.BookedLoads>Trips))) return false;
        }
        AquilaRaidWaves::FFleetPlan Plan;
        if (Tag==Fleet && !Plan.Serialize(Ar,Landing,At)) return false;
        auto DispatchFleet=[&Sim,&Plan,this]()
        {
            Sim.StartFleet(Plan.Ships[0].BookedLoads,Plan.Ships[1].BookedLoads);
            if (bForestSurvey) EquipSurfaceGuards(Sim,Fit.Tier);
        };
        if (Tag==Fleet)
        {
            if (Sim.Tick==Plan.Dispatch) DispatchFleet();
        }
        else if (Replay && (bForestSurvey || Tag==DefendedMine)) EquipSurfaceGuards(Sim,Fit.Tier);
        // Drill orders extend the initial clock during replay. Each is checked
        // against live guards and its own window before the next step.
        const int32 Extension=(int32(NextLoad>0)+int32(LastLoad>0))*Sim.MineCycle;
        const int32 Reserved=Tag==Fleet ? Plan.Ships[0].TimberLoads+Plan.Ships[1].TimberLoads :
            Tag==DefendedMine ? Sim.MineSlots : Trips;
        const int32 LastTick=Tag==Fleet ? Sim.End+Sim.UnloadDelay+(Plan.Ships[0].BookedLoads-1)*Sim.LoggingCycle+Sim.WreckTicks :
            Sim.FinishTick()+Extension+(Destroyed ? Sim.WreckTicks : 0);
        if (Ar.IsError() || !World.HasColony() || At<(Sim.bSecondRun ? Sim.SecondOpen : 1) ||
            At>LastTick ||
            ShoreCargo<0 || ShoreCargo>(Reserved ? Reserved : 2) || ShoreCargo>Delivered[World.Danger]) return false;
        auto Advance=[&Sim,&Plan,&DispatchFleet,Recall,NextLoad,LastLoad,Deployment](int32 Stop)
        {
            if (Stop<Sim.Tick) return false;
            while (Sim.Tick<Stop)
            {
                // Loss can shorten the clock while replaying a corrupt future order.
                if (Sim.Tick>=Sim.FinishTick()) return false;
                Sim.Step();
                if (Sim.Tick==Deployment) Sim.RaiseCover();
                if (Sim.Tick==Plan.Dispatch) DispatchFleet();
                if ((Sim.Tick==NextLoad || Sim.Tick==LastLoad) && !Sim.OrderMineLoad()) return false;
                if (Plan.Dispatch)
                {
                    for (int32 Side=0;Side<2;++Side)
                        if (Sim.Tick==Plan.Ships[Side].RecallTick && !Sim.RecallTransport(Side)) return false;
                }
                else if (Sim.Tick==Recall && !Sim.RecallTransport()) return false;
            }
            return true;
        };
        if (Tag==Walkers || Tag==Planned || bDrilling || bLogging)
        {
            int32 Count=Landing.Orders.Num();
            Ar << Count;
            if (Ar.IsError() || Count<0 || Count>128) return false;
            for (int32 I=0;I<Count;++I)
            {
                FAquilaWalkerOrder Cmd;
                if (Ar.IsSaving()) Cmd=Landing.Orders[I];
                uint8 Job=uint8(Cmd.Job);
                Ar << Cmd.Tick << Cmd.Slot << Job;
                if (Ar.IsError() || Cmd.Tick<1 || Cmd.Tick>At || Job>uint8(EAquilaWalkerOrder::Strike)) return false;
                if (Replay && (!Advance(Cmd.Tick) || !Sim.Command(Cmd.Slot,EAquilaWalkerOrder(Job)))) return false;
            }
        }
        if (Replay && !Advance(At)) return false;
        if (Covered && (Sim.CoverTick!=Deployment || Sim.CoverHP[0]!=LeftHP || Sim.CoverHP[1]!=RightHP)) return false;
        if (Verify && (Sim.MineCoverTicks!=Landing.MineCoverTicks || Sim.MineOrders[0]!=NextLoad || Sim.MineOrders[1]!=LastLoad ||
            Sim.bWon!=Landing.bWon || Sim.Wave!=Landing.Wave || Sim.LastWaveTick!=Landing.LastWaveTick)) return false;
        if (Landing.Tick!=At || (Reserved && FreeSlots()<0)) return false;
        if (Tag==Fleet)
        {
            if (!Plan.Matches(Sim) || ShoreCargo*FleetLogsPerCrate!=Sim.ReturnedTimber()) return false;
        }
        else
        {
            if (Verify && (Sim.TimberLoads!=Trips || Sim.RecallTick!=Recall || Sim.TransportHP!=TransportHP ||
                Sim.TransportLostTick!=Destroyed || Sim.bRecalled!=Landing.bRecalled ||
                Sim.bTransportLost!=Landing.bTransportLost)) return false;
            if (ShoreCargo && (At!=Landing.FinishTick() || !Landing.bWon)) return false;
            if (Reserved && ShoreCargo!=(Landing.bWon ? Reserved : 0)) return false;
        }
    }
    else if (ShoreCargo) return false;

    auto Vector=[&Ar](FVector& V)
    {
        Ar << V.X << V.Y << V.Z;
        return !Ar.IsError() && V.SizeSquared()<=1.e12;
    };
    if (!Vector(Flagship) || !Vector(Facing) || !Vector(Waypoint) || !Vector(Shuttle) ||
        !Vector(ShuttleFacing) || !Vector(Miner) || !Vector(MinerFacing)) return false;
    int32 Units=Ships.Num(), Debris=Wrecks.Num();
    Ar << Units << Debris;
    if (Ar.IsError() || Units<0 || Units>20 || Debris<0 || Debris>1024) return false;
    if (Ar.IsLoading())
    {
        Ships.SetNum(Units);
        Wrecks.SetNumZeroed(Debris);
    }
    int32 Allies=0;
    for (auto& S : Ships)
    {
        if (!Vector(S.Position) || !Vector(S.Facing) || !Flag(S.bLarge) || !Flag(S.bFriendly) || !Flag(S.bRaider))
            return false;
        Ar << S.Shield << S.Hull << S.Cooldown << S.Haul << S.Phase << S.ClassIndex;
        if (Ar.IsError() || !Percent(S.Shield) || !Percent(S.Hull) || S.Hull==0.f || !Timer(S.Cooldown) ||
            !(S.Phase>=0. && S.Phase<=6.29) || S.ClassIndex<0 || S.ClassIndex>3 || S.bLarge!=(S.ClassIndex>=2) ||
            S.Haul<0 || S.Haul>5 || (!S.bRaider && S.Haul) || (S.bFriendly && S.bRaider) ||
            ((S.bFriendly || S.bRaider) && S.ClassIndex)) return false;
        if (S.bFriendly) ++Allies;
    }
    if (Allies>WingSize() || (BreakLeft>0.f && Threats())) return false;
    for (auto& W : Wrecks)
    {
        if (!Vector(W.Position) || !Flag(W.bLarge)) return false;
        Ar << W.Crates;
        if (Ar.IsError() || W.Crates<1 || W.Crates>128) return false;
    }
    if (Ar.IsLoading())
        Status=bLost ? TEXT("Ship destroyed.") : bExtracted ? TEXT("Jump complete.") :
            EscapeLeft>0.f ? TEXT("Jump charging.") : TEXT("Expedition resumed.");
    return !Ar.IsError();
}
