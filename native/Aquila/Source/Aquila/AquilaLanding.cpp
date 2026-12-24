#include "AquilaLanding.h"

namespace AquilaLandingSim
{
constexpr int32 Squad=6;
constexpr double Range=46.;

// A normal repeat trip spends 120 ticks at the pad and 780 working.
// A full ship closes up for 20 ticks before the same climb as a recall.
constexpr int32 RepeatWork=100*(FAquilaLift::LoggingCycle-FAquilaLift::RecallWindow);
constexpr int32 ClimbStart=1010, ClimbWork=100*(FAquilaLift::End-ClimbStart);
constexpr int32 CloseUp=ClimbStart-(FAquilaLift::StowTick-FAquilaLift::UnloadDelay);
static int32 DurationAt(int32 Remaining,int32 Percent)
{
    return FMath::DivideAndRoundUp(Remaining,FMath::Clamp(Percent,25,300));
}

void Advance(FAquilaGroundUnit& U,int32 Slot,int32 Tick)
{
    const FVector Previous=U.At;
    if (U.bEnemy)
    {
        U.At.X=FMath::Max(18.,65.-.19*FMath::Max(0,Tick-240));
    }
    else
    {
        // Let the preceding pair clear the gate. Split into six lanes only
        // beyond the ramp, outermost pair first, with no crossing paths.
        const int32 Pair=Slot/2;
        const int32 Age=Tick-236-30*Pair;
        if (Age<0) return;
        U.bVisible=true;
        U.At.X=FMath::Min(1.,-41.+.2*Age);
        const double Fan=FMath::SmoothStep(-33.,-13.,U.At.X);
        U.At.Y=(Slot%2 ? 1. : -1.)*(2.8+(9.2-4.6*Pair)*Fan);
    }
    U.Pace+=FVector::Dist(Previous,U.At);
    if (!U.bEnemy && U.At.X<-13.)
        U.Yaw=(U.At-Previous).Rotation().Yaw;
}

int32 Acquire(const TArray<FAquilaGroundUnit>& Units,const FAquilaGroundUnit& U)
{
    int32 Target=INDEX_NONE, Best=MAX_int32;
    for (int32 J=0;J<Units.Num();++J)
    {
        const FAquilaGroundUnit& Other=Units[J];
        if (!Other.bVisible || Other.HP<=0 || Other.bEnemy==U.bEnemy) continue;
        // Prefer the closest threat in this lane. Whole scores and slot
        // order break ties consistently when two lanes mirror one another.
        const FVector Offset=Other.At-U.At;
        const int32 Score=FMath::RoundToInt(Offset.SizeSquared()+12.*Offset.Y*Offset.Y);
        if (Score<Best)
        {
            Best=Score;
            Target=J;
        }
    }
    return Target;
}
}

void FAquilaLanding::Begin(int32 Danger,bool bLegacy,bool bPriorMix,const FAquilaLandingPlan& Plan)
{
    using namespace AquilaLandingSim;
    Tick=1;
    bMixed=!bLegacy;
    bWalkers=bMixed && !bPriorMix;
    Orders.Reset();
    Shells.Reset();
    bWon=false;
    bSecondRun=false;
    CoverTick=0;
    Practice=FAquilaPracticeTuning{};
    for (int32 Side=0;Side<2;++Side)
    {
        Clocks[Side]=FAquilaPracticeLift{};
        CoverHP[Side]=CoverHit[Side]=0;
        CoverImpact[Side]=FVector::ZeroVector;
    }
    MineSlots=MineCoverTicks=0;
    for (int32& Order : MineOrders) Order=0;
    Lift(0)=FAquilaLift{};
    Wing=FAquilaLift{};
    FleetTick=0;
    Wave=LastWaveTick=1;
    Units.Reset(2*Squad);
    for (int32 I=0;I<Squad;++I)
    {
        FAquilaGroundUnit& Guard=Units.AddDefaulted_GetRef();
        Guard.At=FVector(-41.,I%2 ? 2.8 : -2.8,0.);
    }
    for (int32 I=0;I<Squad;++I)
    {
        FAquilaGroundUnit& Raider=Units.AddDefaulted_GetRef();
        Raider.bEnemy=Raider.bVisible=true;
        Raider.At=FVector(65.,-12.+24.*I/(Squad-1),0.);
        Raider.Yaw=180.;
        // Two sections of light, medium and heavy armor.
        Raider.HP=88+3*FMath::Clamp(Danger,1,5)+8*(I%3);
    }
    if (bMixed) FormUp(Danger);
    if (bWalkers) DeployWalkers(Danger,Plan);
}

void FAquilaLanding::RaiseCover()
{
    CoverTick=Tick;
    CoverHP[0]=CoverHP[1]=CoverMaxHP;
}

int32 FAquilaLanding::MineTrips() const
{
    if (!DefendedMine()) return 0;
    if (bRecalled) return 1+(RecallTick-MineStow)/MineCycle;
    return 1+int32(MineOrders[0]>0)+int32(MineOrders[1]>0);
}

int32 FAquilaLanding::MineIndex() const
{
    // Change strokes only once the empty drill leaves the hold.
    const int32 Now=bTransportLost ? TransportLostTick : Tick;
    return DefendedMine() ? FMath::Clamp((Now-310)/MineCycle,0,MineTrips()-1) : 0;
}

bool FAquilaLanding::CanOrderMineLoad() const
{
    const int32 Trips=MineTrips();
    if (!Trips || Trips>=MaxMineTrips || bRecalled || bTransportLost || !FriendlyAlive()) return false;
    const int32 At=Tick-(Trips-1)*MineCycle;
    return At>=SecondOpen && At<MineStow+RecallWindow;
}

bool FAquilaLanding::OrderMineLoad()
{
    if (!CanOrderMineLoad()) return false;
    MineOrders[MineTrips()-1]=Tick;
    return true;
}

void FAquilaLanding::StartFleet(int32 First,int32 Second)
{
    if (Fleet() || !bWalkers || DefendedMine() || bSecondRun || Tick<1 ||
        First<1 || First>MaxTimberLoads || Second<1 || Second>MaxTimberLoads) return;
    FleetTick=Tick;
    Harvesters=Wing.Harvesters=2;
    BookedLoads=TimberLoads=First;
    Wing.BookedLoads=Wing.TimberLoads=Second;
}

int32 FAquilaLanding::LastStow(int32 Side) const
{
    return Practice.bActive && Fleet() && HasLift(Side) ? Clocks[Side].Filled : 0;
}

int32 FAquilaLanding::WindowLeft(int32 Side) const
{
    if (!CanRecall(Side)) return 0;
    if (Practice.bActive && Fleet()) return Clocks[Side].Close-Tick;
    const int32 Age=DefendedMine() ? (Tick-MineStow)%MineCycle : (Tick-StowTick)%LoggingCycle;
    return RecallWindow-Age;
}

FAquilaLanding::EPickup FAquilaLanding::PickupState(int32 Side,bool Held) const
{
    if (!HasLift(Side) || !Tick || !Defended()) return EPickup::Working;
    const auto& ShipData=Lift(Side);
    if (ShipData.bTransportLost) return EPickup::Lost;
    if (LiftRecovered(Side)) return EPickup::Recovered;
    const int32 Motion=PickupTick(Side);
    if (Motion>1060) return EPickup::Airborne;
    if (ShipData.bRecalled) return EPickup::Accepted;
    if (CanRecall(Side)) return EPickup::Ready;
    if (Held || RecallQueued(Side)) return EPickup::Queued;
    const int32 Loads=StowedLoads(Side);
    if (!Loads) return EPickup::Working;
    if (Loads==(DefendedMine() ? MineTrips() : ShipData.TimberLoads)) return EPickup::Closing;
    // Briefly explain why a ready crew went back to work. Do not
    // report a declined recall if no window was offered in practice.
    const int32 Closed=Practice.bActive && Fleet() ? Clocks[Side].Close :
        RecallWindow+(DefendedMine() ? MineStow+(Loads-1)*MineCycle : StowTick+(Loads-1)*LoggingCycle);
    if (Tick>=Closed && Tick-Closed<45 && (!Practice.bActive || Clocks[Side].Filled<Closed))
        return EPickup::Continuing;
    return EPickup::Working;
}

FString FAquilaLanding::PickupMessage(int32 Side,bool Held) const
{
    switch (PickupState(Side,Held))
    {
        case EPickup::Queued: return TEXT("Recall queued");
        case EPickup::Ready: return FString::Printf(TEXT("[%s] Recall   %d s"),Side ? TEXT("N") : TEXT("J"),(WindowLeft(Side)+29)/30);
        case EPickup::Continuing: return TEXT("Window closed");
        case EPickup::Accepted: return TEXT("Recall accepted");
        case EPickup::Closing: return TEXT("Auto departure");
        case EPickup::Airborne: return TEXT("Airborne");
        case EPickup::Recovered: return TEXT("In orbit");
        case EPickup::Lost: return TEXT("Lost");
        default: return TEXT("Working");
    }
}

int32 FAquilaLanding::LoadIn(int32 Side) const
{
    using namespace AquilaLandingSim;
    if (!Practice.bActive || !Fleet() || !HasLift(Side)) return 0;
    const auto& Craft=Lift(Side);
    const auto& Clock=Clocks[Side];
    if (Craft.bTransportLost || Craft.bRecalled || Clock.Loads>=Craft.TimberLoads) return 0;
    if (!Clock.Loads) return FMath::Max(0,StowTick-Tick);
    return FMath::Max(0,Clock.Close-Tick)+DurationAt(RepeatWork-Clock.Work,Practice.CrewSpeed);
}

bool FAquilaLanding::RecallQueued(int32 Side) const
{
    return Practice.bActive && Fleet() && LiftExposed(Side) && Clocks[Side].QueuedUntil>=Tick;
}

bool FAquilaLanding::PracticeRecall(int32 Side)
{
    if (!Practice.bActive || !Fleet() || !LiftExposed(Side)) return false;
    if (RecallTransport(Side)) return true;
    // A full hold departs automatically. Only queue for a real decision.
    auto& Clock=Clocks[Side];
    const int32 Early=FMath::Clamp(Practice.Buffer,0,120);
    if (!Early || Practice.Window<=0 || Clock.Loads+1>=Lift(Side).TimberLoads || LoadIn(Side)>Early)
        return false;
    Clock.QueuedUntil=Tick+Early;
    return true;
}

void FAquilaLanding::AdvancePractice(int32 Side)
{
    using namespace AquilaLandingSim;
    auto& Clock=Clocks[Side];
    const auto& Craft=Lift(Side);
    if (Clock.Returned || Craft.bTransportLost) return;
    if (Tick>Clock.QueuedUntil) Clock.QueuedUntil=0;
    if (Craft.bRecalled || Clock.Loads==Craft.TimberLoads)
    {
        if (!Craft.bRecalled && Tick<=Clock.Filled+CloseUp) return;
        Clock.Climb=FMath::Min(ClimbWork,Clock.Climb+FMath::Clamp(Practice.LiftSpeed,25,300));
        if (Clock.Climb==ClimbWork) Clock.Returned=Tick;
        return;
    }
    if (Clock.Loads)
    {
        if (Tick<=Clock.Close) return;
        Clock.Work+=FMath::Clamp(Practice.CrewSpeed,25,300);
        if (Clock.Work<RepeatWork) return;
        Clock.Work=0;
    }
    else if (Tick<StowTick) return;
    ++Clock.Loads;
    Clock.Filled=Tick;
    Clock.Close=Tick+FMath::Clamp(Practice.Window,0,300);
    if (Clock.QueuedUntil>=Tick) RecallTransport(Side);
    Clock.QueuedUntil=0;
}

int32 FAquilaLanding::CrewTick(int32 Side) const
{
    using namespace AquilaLandingSim;
    if (!Practice.bActive || !Fleet() || !HasLift(Side)) return Tick;
    const auto& Craft=Lift(Side);
    const auto& Clock=Clocks[Side];
    const int32 Now=Craft.bTransportLost ? Craft.TransportLostTick : Tick;
    if (!Clock.Loads) return Now;
    const int32 Base=StowTick+(Clock.Loads-1)*LoggingCycle;
    const int32 Age=Now-Clock.Filled;
    if (Craft.bRecalled || Clock.Loads==Craft.TimberLoads) return Base+Age;
    // Stretch only the parked part of a long stop. With a short or zero
    // stop, finish the grapple fold on the repeat clock before driving out.
    const int32 Wait=FMath::Min(Clock.Close-Clock.Filled,RecallWindow);
    return Base+FMath::Min(Age,Wait)+Clock.Work*(LoggingCycle-Wait)/RepeatWork;
}

TOptional<int32> FAquilaLanding::RecallLead() const
{
    using namespace AquilaLandingSim;
    const int32 Gate=NextWaveTick();
    if (Gate<=Tick || (!CanRecall() && !(Fleet() && CanRecall(1)))) return {};
    const int32 Duration=Practice.bActive ? DurationAt(ClimbWork,Practice.LiftSpeed) : End-ClimbStart;
    return Gate-Tick-Duration;
}

FString FAquilaLanding::RecallForecast() const
{
    const auto Lead=RecallLead();
    if (!Lead) return {};
    if (!Lead.GetValue()) return FString::Printf(TEXT("Orbit as wave %d opens"),Wave+1);
    const int32 Gap=FMath::Abs(Lead.GetValue());
    const FString Seconds=Gap<3 ? TEXT("<0.1") : FString::Printf(TEXT("%.1f"),Gap/30.);
    return FString::Printf(TEXT("Orbit %s s %s wave %d"),*Seconds,Lead.GetValue()>0 ? TEXT("before") : TEXT("after"),Wave+1);
}

int32 FAquilaLanding::LiftEnd(int32 Side) const
{
    using namespace AquilaLandingSim;
    if (!HasLift(Side)) return 0;
    const auto& Craft=Lift(Side);
    if (Craft.bTransportLost) return Craft.TransportLostTick+WreckTicks;
    if (Practice.bActive && Fleet())
    {
        const auto& Clock=Clocks[Side];
        if (Clock.Returned) return Clock.Returned;
        const int32 Climb=DurationAt(ClimbWork-Clock.Climb,Practice.LiftSpeed);
        if (Craft.bRecalled) return Tick+Climb;
        if (Clock.Loads==Craft.TimberLoads) return FMath::Max(Tick,Clock.Filled+CloseUp)+Climb;
        const int32 Cycle=FMath::Clamp(Practice.Window,0,300)+DurationAt(RepeatWork,Practice.CrewSpeed);
        return Tick+LoadIn(Side)+(Craft.TimberLoads-Clock.Loads-1)*Cycle+CloseUp+Climb;
    }
    if (Craft.bRecalled) return Craft.RecallTick+End-ClimbStart;
    if (DefendedMine()) return End+RecallWindow+(MineTrips()-1)*MineCycle;
    return End+(bSecondRun ? Extra : Craft.LoggingDelay());
}

bool FAquilaLanding::LiftExposed(int32 Side) const
{
    return Tick>0 && HasLift(Side) && !Lift(Side).bTransportLost && Tick<LiftEnd(Side);
}

bool FAquilaLanding::LiftRecovered(int32 Side) const
{
    return HasLift(Side) && (Fleet() || bWon) && !Lift(Side).bTransportLost && Tick>=LiftEnd(Side);
}

int32 FAquilaLanding::ReturnedTimber() const
{
    if (!TimberLoads) return 0;
    const int32 First=LiftRecovered(0) ? 2*Harvesters*StowedLoads() : 0;
    return First+(LiftRecovered(1) ? 2*Wing.Harvesters*StowedLoads(1) : 0);
}

int32 FAquilaLanding::PickupTick(int32 Side) const
{
    if (!HasLift(Side)) return 0;
    const auto& Craft=Lift(Side);
    // A wreck freezes where it was hit. A successful ship stays beyond
    // the road while the other lift can keep working for several trips.
    const int32 Now=Craft.bTransportLost ? Craft.TransportLostTick : Fleet() ? FMath::Min(Tick,LiftEnd(Side)) : Tick;
    if (Practice.bActive && Fleet())
    {
        using namespace AquilaLandingSim;
        const auto& Clock=Clocks[Side];
        if (Craft.bRecalled) return ClimbStart+Clock.Climb/100;
        if (Clock.Loads==Craft.TimberLoads)
            return ClimbStart-FMath::Max(0,Clock.Filled+CloseUp-Now)+Clock.Climb/100;
        const int32 Frame=CrewTick(Side);
        return Frame-FMath::Clamp(Frame-850,0,Craft.LoggingDelay());
    }
    if (Craft.bRecalled) return 1010+Now-Craft.RecallTick;
    if (DefendedMine()) return Now-FMath::Clamp(Now-MineStow,0,RecallWindow+(MineTrips()-1)*MineCycle);
    if (Craft.TimberLoads) return Now-FMath::Clamp(Now-850,0,Craft.LoggingDelay());
    return bSecondRun ? Tick-FMath::Clamp(Tick-(SecondClose+1),0,Extra) : Tick;
}

int32 FAquilaLanding::StowedLoads(int32 Side) const
{
    if (!HasLift(Side)) return 0;
    if (DefendedMine())
        return bTransportLost || Tick<MineStow ? 0 : FMath::Min(MineTrips(),1+(Tick-MineStow)/MineCycle);
    const auto& Craft=Lift(Side);
    if (Craft.bTransportLost || Tick<StowTick) return 0;
    if (Practice.bActive && Fleet()) return Clocks[Side].Loads;
    return FMath::Min(Craft.TimberLoads,1+(Tick-StowTick)/LoggingCycle);
}

bool FAquilaLanding::CanRecall(int32 Side) const
{
    if (!LiftExposed(Side)) return false;
    const auto& Craft=Lift(Side);
    const int32 Loaded=StowedLoads(Side);
    if (DefendedMine())
        return !bRecalled && Loaded>0 && Loaded<MaxMineTrips && (Tick-MineStow)%MineCycle<RecallWindow;
    if (Practice.bActive && Fleet())
        return !Craft.bRecalled && Loaded>0 && Loaded<Craft.TimberLoads && Tick<Clocks[Side].Close;
    return Convoy() && !Craft.bRecalled && Loaded>0 && Loaded<Craft.TimberLoads &&
        (Tick-StowTick)%LoggingCycle<RecallWindow;
}

bool FAquilaLanding::RecallTransport(int32 Side)
{
    if (!CanRecall(Side)) return false;
    auto& Craft=Lift(Side);
    if (Convoy()) Craft.TimberLoads=StowedLoads(Side);
    Craft.RecallTick=Tick;
    Craft.bRecalled=true;
    if (Practice.bActive && Fleet()) Clocks[Side].QueuedUntil=0;
    return true;
}

int32 FAquilaLanding::FriendlyAlive() const
{
    int32 Count=0;
    for (const FAquilaGroundUnit& U : Units)
        if (!U.bEnemy && U.HP>0) ++Count;
    return Count;
}

int32 FAquilaLanding::EnemyAlive() const
{
    int32 Count=0;
    for (const FAquilaGroundUnit& U : Units)
        if (U.bEnemy && U.HP>0) ++Count;
    return Count;
}

FVector FAquilaLanding::Ship(int32 Side) const
{
    const double Inbound=1.-FMath::SmoothStep(1.,180.,double(Tick));
    const double Outbound=FMath::SmoothStep(1060.,double(End),double(PickupTick(Side)));
    // Approach along +X, then lift clear of the ramp before flying over the road.
    return PadOffset(Side)+FVector(-48.-90.*Inbound+105.*Outbound*Outbound,0.,42.*Inbound+60.*Outbound);
}

FVector FAquilaLanding::Shipment(int32 Slot) const
{
    // The skimmers lock into the bay before takeoff. Keep the final
    // offsets relative to the moving ship through the entire climb.
    const double U=FMath::SmoothStep(892.+Slot*11.,993.+Slot*11.,double(PickupTick()));
    return Ship()+FVector(47.-50.*U,-19.+19.*FMath::SmoothStep(0.,.78,U)+(Slot ? 2. : -2.),
        1.35+.78*(1.-U)+3.2*FMath::Sin(U*UE_DOUBLE_PI));
}

double FAquilaLanding::Ramp(int32 Side) const
{
    // Give the marshal half a second to clear the hinge. The door
    // locks at the same tick as before and the ship remains exposed.
    const double FoldAt=Convoy() ? 1025. : 1010.;
    return FMath::SmoothStep(180.,235.,double(Tick))-FMath::SmoothStep(FoldAt,1060.,double(PickupTick(Side)));
}

void FAquilaLanding::Step()
{
    using namespace AquilaLandingSim;
    if (Tick<=0 || Tick>=FinishTick()) return;
    ++Tick;
    if (Practice.bActive && Fleet())
    {
        // Resolve arrivals before targeting. A ship is no longer a target
        // on its first tick safely in orbit.
        AdvancePractice(0);
        AdvancePractice(1);
        WalkerStep();
        if (bTransportLost) Clocks[0].QueuedUntil=0;
        if (Wing.bTransportLost) Clocks[1].QueuedUntil=0;
        return;
    }
    if (bWalkers) { WalkerStep(); return; }
    if (bMixed) { MixedStep(); return; }
    // Preserve the exact WVE2 replay for suspended all-tracked deployments.
    for (int32 I=0;I<Units.Num();++I)
    {
        FAquilaGroundUnit& U=Units[I];
        if (U.Flash>0) --U.Flash;
        if (U.Hit>0) --U.Hit;
        if (U.HP>0) Advance(U,I,Tick);
    }

    // Every gun sees the same positions and armor before this volley.
    int32 Damage[2*Squad]={};
    for (int32 I=0;I<Units.Num();++I)
    {
        FAquilaGroundUnit& U=Units[I];
        if (!U.bVisible || U.HP<=0) continue;
        U.Target=Acquire(Units,U);
        if (!U.bEnemy && U.At.X<-13.) continue;
        if (U.Target==INDEX_NONE)
        {
            U.Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(U.Yaw,U.bEnemy ? 180. : 0.),-4.,4.);
            U.Pitch=0.;
            continue;
        }

        const FVector Offset=Units[U.Target].At-U.At;
        const double Turn=FMath::FindDeltaAngleDegrees(U.Yaw,Offset.Rotation().Yaw);
        U.Yaw+=FMath::Clamp(Turn,-4.,4.);
        // Aim from the 1.9 m pivot through the bore at a different armor
        // plate on each shot. Stagger the reloads across the formation.
        const int32 Cycle=Tick+7*I;
        const double Height=.2*((Cycle/26)%3-1);
        U.Pitch=FMath::RadiansToDegrees(FMath::Atan2(Height,Offset.Size()));
        if (Offset.SizeSquared()>Range*Range || FMath::Abs(Turn)>4. || Cycle%26!=0) continue;
        U.Flash=6;
        U.Impact=Units[U.Target].At+FVector(0.,0.,1.9+Height);
        Damage[U.Target]+=U.bEnemy ? 6 : 7;
    }
    for (int32 I=0;I<Units.Num();++I)
    {
        if (Damage[I]==0) continue;
        FAquilaGroundUnit& U=Units[I];
        U.Hit=9;
        U.HP=FMath::Max(0,U.HP-Damage[I]);
    }
    for (FAquilaGroundUnit& U : Units)
        if (U.HP<=0 || (U.Target!=INDEX_NONE && Units[U.Target].HP<=0)) U.Target=INDEX_NONE;
    if (Tick==End) bWon=FriendlyAlive()>0 && EnemyAlive()==0;
}
