#include "AquilaOrbitBattle.h"

namespace AquilaOrbit
{
    constexpr double StepSeconds=1./30.;
    constexpr float Delta=float(StepSeconds);

    bool Move(FVector& Body,FVector& Direction,const FVector& Goal,double Speed)
    {
        const FVector Gap=Goal-Body;
        const double Distance=Gap.Size();
        if (Distance>0.01)
        {
            Direction=Gap/Distance;
            Body+=Direction*FMath::Min(Distance,Speed*StepSeconds);
        }
        return Distance<=Speed*StepSeconds;
    }

    void Strike(float& Shield,float& Hull,float Force)
    {
        Hull=FMath::Max(0.f,Hull-FMath::Max(0.f,Force-Shield));
        Shield=FMath::Max(0.f,Shield-Force);
    }
}

void FAquilaOrbitBattle::Begin(const FAquilaAtlasWorld& Site)
{
    FAquilaOrbitBattle Fresh;
    Fresh.World=Site;
    *this=MoveTemp(Fresh);
    World.Danger=FMath::Clamp(World.Danger,1,5);
    Stream.Initialize(int32(uint32(World.Galaxy)*0x9e3779b9u ^ uint32(World.System)*7u ^ uint32(World.Planet)));
    Spawn(false,true,false,0);
    Status=TEXT("Quiet orbit. Hunt a patrol or mine the planet.");
}

int32 FAquilaOrbitBattle::Threats() const
{
    int32 Count=0;
    for (const auto& S : Ships) if (!S.bFriendly) ++Count;
    return Count;
}

int32 FAquilaOrbitBattle::Unclaimed() const
{
    int32 Count=0;
    for (const auto& W : Wrecks) Count+=W.Crates;
    return Count;
}

int32 FAquilaOrbitBattle::NearestWreck(const FVector& Position) const
{
    int32 Result=INDEX_NONE;
    double Best=MAX_dbl;
    for (int32 I=0; I<Wrecks.Num(); ++I)
    {
        const double Distance=FVector::DistSquared(Position,Wrecks[I].Position);
        if (Distance<Best && Wrecks[I].Crates>0) { Best=Distance; Result=I; }
    }
    return Result;
}

void FAquilaOrbitBattle::Drop(const FVector& Position,bool bLarge,int32 Extra)
{
    const int32 Amount=(bLarge ? 24+4*World.Danger : 1+World.Danger/3)+Extra;
    Wrecks.Add({Position,bLarge,Amount});
    Status=FString::Printf(TEXT("%s lost. %d crates exposed."), bLarge ? TEXT("Carrier") : TEXT("Fighter"), Amount);
}

void FAquilaOrbitBattle::SeedWreck(bool bLarge)
{
    if (bRaid) return;
    Drop(FVector(100.,200.,-35.),bLarge);
}

void FAquilaOrbitBattle::Spawn(bool bLarge,bool bFriendly,bool bRaider,int32 Slot)
{
    auto& S=Ships.AddDefaulted_GetRef();
    S.bLarge=bLarge;
    S.bFriendly=bFriendly;
    S.bRaider=bRaider;
    S.Phase=Stream.FRandRange(0.f,6.28f);
    S.Facing=bFriendly ? Facing : -FVector::RightVector;
    if (bFriendly) S.Position=Flagship+FVector(Slot ? -265. : 265.,60.,110.);
    else if (bRaider) S.Position=FVector(Stream.FRandRange(-390.f,390.f),930.,90.);
    else S.Position=FVector(320.*(Slot%3-1),680.+Slot%2*150.,(Slot-1)*85.);
}

void FAquilaOrbitBattle::Navigate(FVector Goal)
{
    if (Locked() || Goal.ContainsNaN()) return;
    Goal.Z=0.;
    Waypoint=Goal.GetClampedToMaxSize(960.);
    if (Assisting()) Transfer=0;
    bMoving=true;
    bHunting=false;
    Status=TEXT("Moving to waypoint. Weapons free.");
}

void FAquilaOrbitBattle::Hunt()
{
    if (Locked()) return;
    if (Assisting()) Transfer=0;
    bMoving=false;
    bHunting=true;
    if (!bRaid && !Threats())
    {
        const int32 Capitals=World.Danger<2 ? 0 : FMath::Max(1,World.Danger-2);
        for (int32 I=0; I<Capitals; ++I) Spawn(true,false,false,I);
        if (World.Danger!=2) Spawn(false,false,false,Capitals);
    }
    Status=TEXT("Closing on hostiles. Escort weapons free.");
}

void FAquilaOrbitBattle::Defend()
{
    if (Locked()) return;
    bMoving=false;
    bHunting=false;
    Status=TEXT("Holding position. Covering the shuttle.");
}

void FAquilaOrbitBattle::Harvest()
{
    if (Locked()) return;
    if (!bRaid) bSalvaging=false;
    bHarvesting=!bHarvesting;
    Status=bHarvesting ? TEXT("Mining runs ordered.") : TEXT("Mining paused.");
}

void FAquilaOrbitBattle::Salvage()
{
    if (Locked()) return;
    if (!bRaid) bHarvesting=false;
    bSalvaging=!bSalvaging;
    Status=bSalvaging ? TEXT("Collecting wrecks. Keep watch.") : TEXT("Salvage paused.");
}

void FAquilaOrbitBattle::Retreat()
{
    if (bRaid) { Extract(); return; }
    if (bAway) return;
    bAway=true;
    bMoving=bHunting=bHarvesting=bSalvaging=bShuttle=false;
    if (Payload>0) Wrecks.Add({Shuttle,bHeavy,Payload});
    Payload=0;
    for (int32 I=Ships.Num()-1; I>=0; --I)
        if (Ships[I].bFriendly)
        {
            Escort=Ships[I];
            Ships.RemoveAt(I);
        }
    Status=Hull>0.f ? TEXT("Repairing. Exposed loot left behind.") : TEXT("Flagship lost. Rebuilding at dry dock.");
}

void FAquilaOrbitBattle::Return()
{
    if (!bAway) return;
    if (Hull<35.f) { Status=TEXT("Repair to 35% hull to return."); return; }
    bAway=false;
    Flagship=FVector(0,-540,0);
    Facing=FVector(0,1,0);
    if (Escort.IsSet())
    {
        auto& S=Ships.Add_GetRef(Escort.GetValue());
        S.Position=Flagship+FVector(265.,60.,110.);
        Escort.Reset();
    }
    Status=TEXT("Back in orbit. Survey surviving wrecks.");
}

void FAquilaOrbitBattle::Upgrade()
{
    if (bRaid || bUpgraded || bAway) return;
    if (Ore<3) { Status=TEXT("Mine 3 local ore for a refit."); return; }
    Ore-=3;
    bUpgraded=true;
    Status=World.Weapon+TEXT(" online.");
}

void FAquilaOrbitBattle::Tick(float Seconds)
{
    if (Incoming() || bExtracted || bLost || !FMath::IsFinite(Seconds) || Seconds<=0.f) return;
    Remainder+=FMath::Min(Seconds,120.f);
    while (Remainder>=AquilaOrbit::StepSeconds)
    {
        Remainder-=AquilaOrbit::StepSeconds;
        Step();
        if (bExtracted || bLost) { Remainder=0.; break; }
    }
}

void FAquilaOrbitBattle::Step()
{
    using namespace AquilaOrbit;
    Time+=StepSeconds;
    Shots.RemoveAll([](FAquilaOrbitShot& S){ S.Life-=Delta; return S.Life<=0.f; });
    if (bRaid) { RaidStep(); return; }
    if (bAway)
    {
        Hull=FMath::Min(100.f,Hull+4.f*Delta);
        Shield=FMath::Min(100.f,Shield+7.f*Delta);
    }
    else if (!Threats() || (bUpgraded && World.Tech==5))
        Shield=FMath::Min(100.f,Shield+Delta*(Threats() ? 2.f : 5.f));

    // More open crates shorten the interval. Cap simultaneous attackers, not wreck value.
    const int32 LooseCargo=Unclaimed();
    if (!LooseCargo) RaidClock=0.;
    else
    {
        RaidClock+=StepSeconds*(1.+FMath::Min(100,LooseCargo)*.025+.15*(World.Danger-1));
        if (RaidClock>=9. && Threats()<7+World.Danger)
        {
            RaidClock=0.;
            ++Raids;
            Spawn(false,false,true,0);
            if (LooseCargo>=18 || World.Danger>=3)
                Spawn(LooseCargo>=48 || World.Danger>=4,false,false,Raids%3);
            Status=TEXT("Salvagers inbound. Wrecks contested.");
        }
    }
    Fight();
    if (!bAway) Recover();
}

bool FAquilaOrbitBattle::OrderRecovery()
{
    if (!bRaid || Locked() || Recovery!=ERecovery::Ready || FreeSlots()<=0) return false;
    Recovery=ERecovery::Ordered;
    Status=TEXT("Wreck marked. One space reserved for the recovery shuttle.");
    return true;
}

bool FAquilaOrbitBattle::RecoveryValid(int32 Grade) const
{
    if (Grade!=RecoveryGrade || FreeSlots()<0) return false;
    if (Grade==INDEX_NONE) return Recovery==ERecovery::None;
    if (!bRaid || Grade<0 || Grade>=6) return false;
    switch (Recovery)
    {
        case ERecovery::Ready: return true;
        case ERecovery::Ordered: return !Locked();
        case ERecovery::Inbound: return !Locked() && bShuttle && Payload==1 && !bHeavy && !bOre;
        case ERecovery::Aboard:
            return Delivered[Grade]>(World.Danger==Grade ? ShoreCargo+int32(bSharedMine) : 0);
        default: return false;
    }
}

void FAquilaOrbitBattle::LeaveBeacon()
{
    // Undelivered cargo stays at the beacon. Never drop a second loose copy.
    if (Recovery==ERecovery::Inbound) Payload=0;
    if (Recovery==ERecovery::Ordered || Recovery==ERecovery::Inbound) Recovery=ERecovery::Ready;
}

void FAquilaOrbitBattle::Recover()
{
    using namespace AquilaOrbit;
    LaunchDelay-=Delta;
    const bool Ordered=Recovery==ERecovery::Ordered;
    if (!bShuttle)
    {
        if (bRaid && Landed>=Fit.Capacity()) return;
        if (LaunchDelay>0.f || !(Ordered || (!bRaid && bHarvesting) || (bSalvaging && !Wrecks.IsEmpty()))) return;
        Shuttle=Flagship;
        ShuttleHull=100.f;
        bShuttle=true;
    }
    // A loaded shuttle always finishes its trip, even after a change of orders.
    if (Ordered && !Payload)
    {
        if (Move(Shuttle,ShuttleFacing,BeaconPosition(),380.f))
        {
            Recovery=ERecovery::Inbound;
            Payload=1;
            bHeavy=false;
            Status=TEXT("Wreck crate inbound. Wait for docking before jumping.");
        }
        return;
    }
    const int32 Index=NearestWreck(Shuttle);
    const bool bMine=!bRaid && !Payload && bHarvesting;
    const bool bPickUp=!Payload && bSalvaging && Index!=INDEX_NONE && (!bRaid || Landed<Fit.Capacity());
    const FVector Goal=bMine ? Port : bPickUp ? Wrecks[Index].Position : Flagship;
    if (!Move(Shuttle,ShuttleFacing,Goal,bMine || (Payload && bOre) ? World.MiningSpeed : 380.f)) return;
    if (bMine)
    {
        Payload=1;
        bOre=true;
        bHeavy=false;
    }
    else if (bPickUp)
    {
        auto& W=Wrecks[Index];
        Payload=FMath::Min(W.Crates,bRaid ? FMath::Min(4,Fit.Capacity()-Landed) : 4);
        bOre=false;
        bHeavy=W.bLarge;
        W.Crates-=Payload;
        if (!W.Crates) Wrecks.RemoveAt(Index);
    }
    else
    {
        if (Recovery==ERecovery::Inbound)
        {
            ++Delivered[RecoveryGrade];
            ++Landed;
            Recovery=ERecovery::Aboard;
            Status=TEXT("Recovered crate aboard. Extract to secure it.");
        }
        else if (Payload)
        {
            if (bOre) Ore+=World.OrePerTrip;
            for (int32 I=0; I<Payload; ++I)
            {
                const int32 High=FMath::Min(5,World.Danger+(bHeavy ? 1 : 0));
                const int32 Low=FMath::Max(0,High-(bHeavy ? 2 : 3));
                ++Delivered[Stream.RandRange(Low,High)];
            }
            Landed+=Payload;
            Status=bOre ? TEXT("Ore and crate aboard.") : TEXT("Salvage aboard.");
        }
        Payload=0;
        bShuttle=false;
        LaunchDelay=1.4f;
    }
}

void FAquilaOrbitBattle::Fight()
{
    using namespace AquilaOrbit;
    auto Enemy=[this](const FVector& From,bool bGuard)
    {
        FAquilaOrbitShip* Target=nullptr;
        double Best=MAX_dbl;
        for (auto& S : Ships)
        {
            if (S.bFriendly || S.Hull<=0.f) continue;
            const double Range=FVector::Dist(From,S.Position);
            // Covering a recovery prioritizes escaping thieves within firing range.
            const double Score=Range-(bGuard && S.bRaider && Range<780. ? 750. : 0.);
            if (Score<Best) { Target=&S; Best=Score; }
        }
        return Target;
    };
    auto Fire=[this](const FVector& From,FAquilaOrbitShip& Victim,float Force,bool bPierce)
    {
        constexpr float RaidArmor[]={.57f,.92f,1.4f,2.f};
        const float Plating=bRaid ? RaidArmor[Victim.ClassIndex] : (Victim.bLarge ? 3.3f : 1.f);
        const float Armor=Plating*(1.f+.08f*(World.Danger-1)+.0015f*World.Traits[5]);
        Shots.Add({From,Victim.Position,true,false,Victim.Shield>0.f && !bPierce,.22f});
        if (bPierce) Victim.Hull=FMath::Max(0.f,Victim.Hull-Force/Armor);
        else AquilaOrbit::Strike(Victim.Shield,Victim.Hull,Force/Armor);
    };

    Cooldown-=Delta;
    if (!bAway)
    {
        // Silk changes thrust, never the turret cooldown. City weapons still stack.
        const double Thrust=Kit==EAquilaCutterKit::Silk ? 1.85 : 1.;
        if (Cooling()) Shield=FMath::Min(100.f,Shield+4.f*Delta);
        if (bMoving && Move(Flagship,Facing,Waypoint,Thrust*(bUpgraded && World.Tech==0 ? 286. : 177.)))
        {
            bMoving=false;
            Status=TEXT("Waypoint reached. Defending this position.");
        }
        if (auto* Mark=Enemy(Flagship,!bHunting))
        {
            const int32 Tech=bUpgraded ? World.Tech : INDEX_NONE;
            const double Distance=FVector::Dist(Mark->Position,Flagship);
            if (bHunting && Distance>430.) Move(Flagship,Facing,Mark->Position,Thrust*(Tech==0 ? 200. : 115.));
            else if (!bMoving && Distance>1.) Facing=(Mark->Position-Flagship)/Distance;
            if (Cooldown<=0.f && Distance<=850.)
            {
                if (bRaid && !Ammo && Fit.Gear[1]>0)
                {
                    Ammo=Magazine();
                    --Fit.Gear[1];
                }
                const bool bEmpty=bRaid && !Ammo;
                if (bRaid && !bEmpty) --Ammo;
                const float Force=Tech==2 ? 32.f+.20f*World.Traits[2] :
                    Tech==4 && Mark->bLarge ? 48.f : Tech==3 ? 22.f : 29.f;
                // The nose gun keeps firing after the last magazine. Loaded turrets add the heavy volley.
                const float Output=bRaid ? (bEmpty ? 5.f : Force*(1.f+.48f*Fit.Tier)) : Force;
                Fire(Flagship,*Mark,Output,Tech==3 && !bEmpty);
                Cooldown=bEmpty ? 1.3f : Tech==0 ? .47f : .73f;
                if (!bEmpty && (Tech==1 || Tech==4))
                {
                    const double Radius=160.+World.Traits[1]*(Tech==1 ? 4. : 2.);
                    for (auto& Other : Ships)
                    {
                        if (&Other!=Mark && !Other.bFriendly && Other.Hull>0.f &&
                            FVector::Dist(Other.Position,Mark->Position)<Radius)
                            Fire(Mark->Position,Other,12.f+.1f*World.Traits[4],false);
                    }
                }
            }
        }
    }

    for (int32 I=Ships.Num()-1; I>=0; --I)
    {
        auto& S=Ships[I];
        if (S.Hull<=0.f) continue;
        const double Angle=S.Phase+Time*(S.bLarge ? .38 : .87);
        const FVector Drift(FMath::Sin(Angle),FMath::Cos(Angle),.43*FMath::Cos(Angle*1.3));
        const double Speed=S.bFriendly ? 302. : (S.bLarge ? 76. : 207.)*(1.+.004*World.Traits[0]);
        S.Cooldown-=Delta;
        if (S.bRaider)
        {
            // A thief must fly its spoils out. Killing it before escape releases the cargo.
            const int32 W=NearestWreck(S.Position);
            if (S.Haul || W==INDEX_NONE)
            {
                if (Move(S.Position,S.Facing,FVector(185.,1000.,55.),Speed))
                {
                    Stolen+=S.Haul;
                    if (S.Haul) Status=FString::Printf(TEXT("Raider escaped with %d crates."),S.Haul);
                    Ships.RemoveAt(I);
                }
            }
            else if (Move(S.Position,S.Facing,Wrecks[W].Position,Speed))
            {
                S.Haul=FMath::Min(5,Wrecks[W].Crates);
                Wrecks[W].Crates-=S.Haul;
                if (!Wrecks[W].Crates) Wrecks.RemoveAt(W);
            }
            continue;
        }
        if (bAway)
        {
            if (Move(S.Position,S.Facing,FVector(-300.,960.,110.),Speed)) Ships.RemoveAt(I);
            continue;
        }
        if (S.bFriendly)
        {
            if (auto* Mark=Enemy(S.Position,true))
            {
                Move(S.Position,S.Facing,Mark->Position+Drift*194.,Speed);
                if (S.Cooldown<=0.f && FVector::Dist(S.Position,Mark->Position)<565.)
                {
                    const bool Loaded=I==0 && ScoutRounds>0;
                    if (Loaded) --ScoutRounds;
                    Fire(S.Position,*Mark,Loaded ? 14.f : 8.f,false);
                    S.Cooldown=.61f;
                }
            }
            else Move(S.Position,S.Facing,Flagship+Drift*320.,Speed);
            continue;
        }

        FAquilaOrbitShip* Wing=nullptr;
        for (auto& Ally : Ships)
            if (Ally.bFriendly && Ally.Hull>0.f && FVector::Dist(Ally.Position,S.Position)<
                FVector::Dist(Flagship,S.Position)) Wing=&Ally;
        const FVector Guard=Wing ? Wing->Position : Flagship;
        const bool bIntercept=bShuttle && ShuttleHull>0.f &&
            FVector::DistSquared(Shuttle,S.Position)<FVector::DistSquared(Guard,S.Position);
        const FVector Goal=bIntercept ? Shuttle : Guard;
        const FVector Offset=S.bLarge ? FVector(340.*FMath::Cos(S.Phase),445.,100.*FMath::Sin(S.Phase)) :
            Drift*235.;
        Move(S.Position,S.Facing,Goal+Offset,Speed);
        if (S.Cooldown<=0.f && FVector::Dist(S.Position,Goal)<(S.bLarge ? 835. : 560.))
        {
            float& Barrier=Wing ? Wing->Shield : Shield;
            float& Body=Wing ? Wing->Hull : Hull;
            const bool Cover=bIntercept && CoveringShuttle();
            Shots.Add({S.Position,Goal,false,false,Cover || (!bIntercept && Barrier>0.f),.22f});
            const float Guns=bRaid ? (5.f+1.6f*S.ClassIndex)*(1.f+.055f*(Wave-1)) : S.bLarge ? 8.f : 5.f;
            const float Force=Guns*(1.f+.1f*(World.Danger-1)+.002f*World.Traits[3]);
            const float HullScale=bRaid ? .23f/(1.f+.36f*Fit.Tier) : .29f;
            if (bIntercept)
            {
                // The tether spends one ship shield point per four points blocked.
                // Any overflow hits the shuttle on the same tick.
                const float Blocked=Cover ? FMath::Min(4.f*Shield,Force) : 0.f;
                Shield-=Blocked*.25f;
                ShuttleHull=FMath::Max(0.f,ShuttleHull-(Force-Blocked));
            }
            else Strike(Barrier,Body,Wing ? Force*(bRaid ? .84f : 1.f) : Force*HullScale);
            S.Cooldown=S.bLarge ? .86f : .71f;
        }
    }

    for (int32 I=Ships.Num()-1; I>=0; --I)
    {
        const auto& S=Ships[I];
        if (S.Hull>0.f) continue;
        if (I==0 && S.bFriendly) ScoutRounds=INDEX_NONE;
        Shots.Add({S.Position,S.Position,S.bFriendly,true,false,.8f});
        if (bRaid)
        {
            constexpr int32 Yield[]={1,2,4,8};
            Wrecks.Add({S.Position,S.bLarge,Yield[S.ClassIndex]+S.Haul});
        }
        else Drop(S.Position,S.bLarge,S.Haul);
        Ships.RemoveAt(I);
    }
    if (bShuttle && ShuttleHull<=0.f)
    {
        Shots.Add({Shuttle,Shuttle,true,true,false,.8f});
        if (Recovery==ERecovery::Inbound)
        {
            Payload=0;
            Recovery=ERecovery::Ordered;
        }
        Wrecks.Add({Shuttle,false,1+Payload});
        Payload=0;
        bShuttle=false;
        LaunchDelay=8.f;
        Status=TEXT("Shuttle lost. Replacement in 8 seconds.");
    }
    // Resolve movement before detonation, then loss before jump completion.
    if (Armed() && Fuse()<=0)
    {
        const bool Hit=Exposed();
        Ambush=Hit ? EAmbush::Hit : EAmbush::Evaded;
        if (Hit) Strike(Shield,Hull,MineDamage);
        Status=Hit ? TEXT("Mine blast. Check the hull.") : TEXT("Clear of the blast. Hail the crew [H].");
    }
    if (!bAway && Hull<=0.f)
    {
        Shots.Add({Flagship,Flagship,true,true,false,.8f});
        if (bRaid) LoseShip();
        else
        {
            Drop(Flagship,true);
            Retreat();
        }
    }
}
