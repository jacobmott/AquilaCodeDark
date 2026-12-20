#include "AquilaOrbitBattle.h"
#include "Serialization/Archive.h"

namespace AquilaRaidWaves
{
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

void FAquilaOrbitBattle::Service(int32 Index)
{
    if (!bRaid || Locked() || Index<0 || Index>3) return;
    if (BreakLeft<=0.f) { Status=TEXT("Wait for a break between waves."); return; }
    if (FMath::RoundToInt(BreakLeft*30.f)<=600) { Status=TEXT("Too late to start a 20 second service."); return; }
    if (!Fit.Gear[Index]) { Status=TEXT("No spare packs for this job."); return; }
    if ((Index==0 && WingHealth()>=100.f) || (Index==1 && Ammo>=Magazine()) ||
        (Index==2 && Shield>=100.f) || (Index==3 && Hull>=100.f))
    {
        Status=TEXT("Already at full strength.");
        return;
    }
    --Fit.Gear[Index];
    // Let both crews finish real deliveries during service. Never advance into combat here.
    for (int32 I=0;I<600;++I) Step();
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
    if (bRaid && !Locked() && BreakLeft>0.f) OpenWave();
}

void FAquilaOrbitBattle::Extract()
{
    if (!bRaid || Locked()) return;
    EscapeLeft=4.f;
    bMoving=bHunting=bSalvaging=bHarvesting=bMiner=bShuttle=false;
    if (Payload) Wrecks.Add({Shuttle,bHeavy,Payload});
    Payload=0;
    Status=Threats() ? TEXT("Jump charging under fire.") : TEXT("Clear route. Charging jump.");
}

void FAquilaOrbitBattle::LoseShip()
{
    bLost=true;
    bMoving=bHunting=bSalvaging=bHarvesting=bMiner=bShuttle=false;
    EscapeLeft=0.f;
    Wrecks.Add({Flagship,true,24+Landed+Payload});
    Payload=0;
    // Retain the manifest only for the loss receipt. The host never credits a lost ship.
    Status=TEXT("Ship destroyed. Cargo and equipment lost.");
}

void FAquilaOrbitBattle::MineStep()
{
    // Reserve the salvage shuttle's entire returning load before dispatching any ore.
    const int32 Free=Fit.Capacity()-Landed-Payload;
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

bool FAquilaOrbitBattle::DeployGuards()
{
    if (!bRaid || Locked() || !World.HasColony() || Landing.Tick || Fit.Gear[0]<1) return false;
    --Fit.Gear[0];
    Landing.Begin(World.Danger);
    Status=TEXT("Guards descending. Watch the mine or stay in orbit.");
    return true;
}

void FAquilaOrbitBattle::GroundStep()
{
    if (!Landing.Tick || Landing.Tick>=FAquilaLanding::End) return;
    Landing.Step();
    if (Landing.Tick!=FAquilaLanding::End) return;
    if (!Landing.bWon)
    {
        Status=TEXT("Mine overrun. No ground cargo.");
        return;
    }
    // Respect the salvage shuttle's reservation. Normal mining is a separate route.
    ShoreCargo=FMath::Clamp(Fit.Capacity()-Landed-Payload,0,2);
    Landed+=ShoreCargo;
    Delivered[World.Danger]+=ShoreCargo;
    Status=ShoreCargo ? TEXT("Ground cargo aboard. Extract to keep it.") : TEXT("Mine held. No free cargo slots.");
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
    // WVE1 remains byte-for-byte unchanged on trips without a landing.
    constexpr uint32 Original=0x31455657, WithLanding=0x32455657, MixedLanding=0x33455657, Walkers=0x34455657;
    uint32 Tag=!Landing.Tick ? Original : Landing.bWalkers ? Walkers : Landing.bMixed ? MixedLanding : WithLanding;
    Ar << Tag << World.Galaxy << World.System << World.Planet;
    if (Ar.IsError() || (Tag!=Original && Tag!=WithLanding && Tag!=MixedLanding && Tag!=Walkers) || World.Galaxy<0 || World.Galaxy>=AquilaAtlas::Galaxies ||
        World.System<0 || World.System>=AquilaAtlas::Stars*AquilaAtlas::Sectors ||
        World.Planet<0 || World.Planet>=AquilaAtlas::Planets) return false;
    if (Ar.IsLoading()) World=AquilaAtlas::Describe(World.Galaxy,World.System,World.Planet);
    Ar << Fit.Tier;
    for (auto& N : Fit.Gear)
    {
        Ar << N;
        if (N<0 || N>11) return false;
    }
    if (Fit.Tier<0 || Fit.Tier>3 || Fit.Bays()>8+Fit.Tier) return false;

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
        (bExtracted && EscapeLeft>0.f) || (Locked() && (bMiner || bShuttle || bSalvaging || bHarvesting)) ||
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
    if (Tag!=Original)
    {
        // Replay the bounded surface clock and accepted orders only. The
        // cargo handoff belongs to GroundStep and must never run here.
        int32 At=Landing.Tick;
        Ar << At << ShoreCargo;
        if (Ar.IsError() || !World.HasColony() || At<1 || At>FAquilaLanding::End ||
            ShoreCargo<0 || ShoreCargo>2 || ShoreCargo>Delivered[World.Danger]) return false;
        if (Ar.IsLoading()) Landing.Begin(World.Danger,Tag==WithLanding,Tag==MixedLanding);
        if (Tag==Walkers)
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
                if (Ar.IsLoading())
                {
                    if (Cmd.Tick<Landing.Tick) return false;
                    while (Landing.Tick<Cmd.Tick) Landing.Step();
                    if (!Landing.Command(Cmd.Slot,EAquilaWalkerOrder(Job))) return false;
                }
            }
        }
        if (Ar.IsLoading()) while (Landing.Tick<At) Landing.Step();
        if (Landing.Tick!=At || (ShoreCargo && (At!=FAquilaLanding::End || !Landing.bWon))) return false;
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
