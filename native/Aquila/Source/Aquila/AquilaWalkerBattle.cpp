#include "AquilaLanding.h"

namespace AquilaWalkers
{
using Job=EAquilaWalkerOrder;
using Role=EAquilaGroundRole;
using Mode=EAquilaScoutMode;

constexpr int32 FirstReserve=12, Counterattack=960;
constexpr Role Reserves[]={Role::Drone,Role::Drone,Role::Walker,Role::Infantry};
// The convoy has its own predictable pressure curve. Each gate opening is
// earlier on more dangerous worlds. The opening squad is wave one.
constexpr int32 GateTicks[]={1040,1870,2200,2490,2730,2950};
constexpr int32 GateAdvance[]={20,115,110,105,100,95};
static_assert(UE_ARRAY_COUNT(GateAdvance)==UE_ARRAY_COUNT(GateTicks));

static void OpenGate(FAquilaLanding& L)
{
    ++L.Wave;
    L.LastWaveTick=L.Tick;
    // Let the first patrol probe the line. On the next wave the gate sends
    // more armor, and flankers go straight for the waiting ship.
    const int32 Count=L.Wave==2 ? 4 : FMath::Min(8,L.Wave+2+(L.Difficulty-1)/2);
    const int32 Strength=L.Wave==2 ? 29+2*(L.Difficulty-1) : 57+7*(L.Difficulty-1)+17*(L.Wave-3);
    for (int32 I=0;I<Count;++I)
    {
        auto& U=L.Units.AddDefaulted_GetRef();
        U.bEnemy=true;
        U.ArrivalTick=L.Tick;
        U.Lane=-11.+22.*I/(Count-1);
        U.At=FVector(65.,U.Lane,0.);
        U.Yaw=180.;
        const bool Flank=!I || I==Count-1;
        U.Role=Flank ? Role::Drone : I==Count/2 || (Count>=7 && I==1) ? Role::Walker : Role::Infantry;
        U.Size=Flank ? .68 : .78;
        if (U.Heavy()) U.MountRole(Job::Assault);
        const int32 Armor=U.Heavy() ? 228 : Flank ? 82 : 92;
        U.HP=Armor*Strength/100;
        // The first patrol engages the guards. Later patrols send fast
        // flanking drones through the line while the walkers pin it down.
        U.bBreach=Flank && (L.Wave>=4 || (L.Wave==3 && !I));
    }
}

static FVector Body(const FAquilaGroundUnit& U)
{
    return U.At+FVector(0.,0.,U.CenterHeight());
}

static void SetScout(FAquilaScout& Pod,Mode Next)
{
    Pod.Mode=Next;
    Pod.Age=0;
    Pod.bLaunched=true;
}

// Left flankers take the wide approach. If their target cleared the road or
// went down, they turn on the remaining lift without gaining another shot.
static int32 BreachPad(const FAquilaLanding& L,const FAquilaGroundUnit& U,int32 I)
{
    if (!U.bBreach) return INDEX_NONE;
    if (!L.Fleet()) return L.bTransportLost ? INDEX_NONE : 0;
    const int32 Preferred=(U.ArrivalTick ? U.Lane<0. : I<9) ? 1 : 0;
    if (L.LiftExposed(Preferred)) return Preferred;
    return L.LiftExposed(1-Preferred) ? 1-Preferred : INDEX_NONE;
}

static void Move(FAquilaGroundUnit& U,int32 I,int32 Tick,bool HasCover=false,int32 FleetTick=0,int32 Pad=INDEX_NONE)
{
    if (!U.HP)
    {
        ++U.FallenTicks;
        if (U.At.Z>0.)
        {
            U.At.Z=FMath::Max(0.,U.At.Z-9.81*(U.FallenTicks-.5)/900.);
            U.Bank+=8.;
            if (U.At.Z==0.) U.Hit=9;
        }
        return;
    }
    const bool Drone=U.Role==Role::Drone;
    const bool Reserve=I>=FirstReserve;
    const int32 Launch=236+39*(I/2);
    const int32 Age=Tick-(U.ArrivalTick ? U.ArrivalTick : Reserve ? Counterattack : U.bEnemy ? 240 : Launch);
    if (!U.bEnemy && Age<0) return;
    U.bVisible=true;
    FVector Before=U.At;
    const double Side=(U.bEnemy && !Reserve ? I<9 : I%2==0) ? -1. : 1.;
    const double Dir=U.bEnemy ? -1. : 1.;
    if (U.Heavy())
    {
        // Automatic gunners redeploy as air cover once their siege work ends.
        // A pilot assigned before the drop walks clear of the ramp before unfolding.
        const bool Air=(U.Order==Job::Flight && (!U.bRampLaunch || U.At.X>=-25.)) ||
            (U.Order==Job::Auto && U.bHeavyFrame && Tick>=551 && Tick<783);
        const bool Siege=U.Order==Job::Siege || (U.Order!=Job::Assault && U.bHeavyFrame);
        if (U.ModeTicks>0)
        {
            --U.ModeTicks;
            if (U.ModeTicks==10)
            {
                U.bSiege=Siege;
                U.Size=(U.bHeavyFrame ? 8. : 6.2)/(Siege ? 8. : 6.2);
            }
        }
        else if (Siege!=U.bSiege && !Air && U.Flight==0.)
        {
            U.ModeTicks=20;
            U.Swing=0;
        }
        U.Flight=FMath::Clamp(U.Flight+(Air ? 1. : -1.)/38.,0.,1.);
        if (U.Flight<.001) U.Flight=0.;
        const double Lift=FMath::SmoothStep(.15,1.,U.Flight);
        const double Arc=I*1.2+Tick*.031;
        U.At.Z=Lift*(10.+1.6*FMath::Sin(Arc));
        // Keep the heavy lanes separate even after exchanging weapon roles.
        const double Stop=U.bSiege ? -6.5 : 6.9;
        const double Goal=FMath::Lerp(Stop,3.+4.5*FMath::Cos(Arc),Lift);
        const double Speed=Lift>0. ? .39 : U.bSiege ? .204 : .231;
        if (Age>0) U.At.X+=FMath::Clamp((U.bBreach ? -18. : U.bEnemy ? 19.-Goal : Goal)-U.At.X,-Speed,Speed);
        // The reserve walker uses the centre lane between the two original wrecks.
        U.At.Y=U.ArrivalTick ? U.Lane : Reserve ? 0. : Side*(3.7+3.3*(U.bEnemy ? 1. : FMath::SmoothStep(-28.,-14.,U.At.X))+Lift*2.*FMath::Sin(Arc));
        U.Bank=Lift*12.*FMath::Sin(Arc);
    }
    else
    {
        const double Stop=Drone ? -.4 : 2.;
        const double Travel=FMath::Max(0,Age)*(Drone ? .245 : .169);
        const double X=U.bBreach ? FMath::Max(-18.,Before.X-(Drone ? .245 : .169)) :
            U.bEnemy ? FMath::Max(19.-Stop,65.-Travel) : FMath::Min(Stop,-34.84+Travel);
        const double Fan=U.bEnemy ? 1. : FMath::SmoothStep(-31.,-14.,X);
        U.At.X=X;
        U.At.Y=U.ArrivalTick ? U.Lane : Side*(Reserve ? (Drone ? 6. : 9.8) : FMath::Lerp(3.6,Drone ? 2.6 : 12.5,Fan));
        if (Drone)
        {
            const double Rise=U.bEnemy ? 1. : FMath::SmoothStep(7.,72.,double(Age));
            const double Phase=Tick*.038+Side*1.4+(U.bEnemy ? UE_DOUBLE_PI : 0.);
            if (!U.bBreach) U.At.X+=Dir*Rise*2.3*FMath::Cos(Phase*.84);
            U.At.Y+=Side*Rise*1.4*FMath::Sin(Phase);
            U.At.Z=.5+Rise*(8.2+1.2*FMath::Sin(Phase*1.13));
            U.Bank=16.*Rise*Side*FMath::Sin(Phase);
        }
    }
    // One guard of each class rides the second ship. Late orders never
    // move an already visible guard across the road. Both groups converge
    // on their usual firing lanes, including the two infantry barricades.
    if (FleetTick && !U.bEnemy && I%2==0 && FleetTick<Launch)
    {
        const double Door=FAquilaLanding::PadOffset(1).Y+(U.Heavy() ? 3.7 : 3.6);
        U.At.Y=FMath::Lerp(Door,U.At.Y,FMath::SmoothStep(-30.,-8.,U.At.X));
        if (!Age) Before.Y=U.At.Y;
    }
    // Ground pursuers pass through the central gap after the guards fall.
    // The remains of a broken stack still occupy its lane.
    if (HasCover && U.bBreach && !Drone)
    {
        const double Across=FMath::Abs(U.At.X-FAquilaLanding::CoverBase(0).X);
        const double Clear=FMath::Clamp(U.At.Y,-7.4,7.4);
        U.At.Y=FMath::Lerp(Clear,U.At.Y,FMath::SmoothStep(2.5,9.,Across));
    }
    if (FleetTick && U.bBreach && Pad==INDEX_NONE)
    {
        U.At.X=Before.X;
        U.At.Y=Before.Y;
    }
    else if (FleetTick && U.bBreach)
    {
        // Drones peel off early. Ground attackers turn only once past the
        // stacks. Limit lateral motion even if a recall changes their target.
        const double Turn=Drone ? 1.-FMath::SmoothStep(5.,55.,U.At.X) :
            1.-FMath::SmoothStep(-18.,-2.,U.At.X);
        const double Lane=FMath::Lerp(U.At.Y,FAquilaLanding::PadOffset(Pad).Y*.8+U.At.Y*.35,Turn);
        const double Speed=Drone ? .24 : U.Heavy() ? .20 : .16;
        U.At.Y=Before.Y+FMath::Clamp(Lane-Before.Y,-Speed,Speed);
    }
    const FVector Delta=U.At-Before;
    const double Step=Delta.Size2D();
    U.Pace+=Step/U.Size;
    U.Run+=FMath::Clamp(FMath::Clamp(Step/.17,0.,1.)-U.Run,-.115,.20);
    if (!U.bEnemy && U.At.X<-14. && Step>.001) U.Yaw=Delta.Rotation().Yaw;
}

static double GunRange(const FAquilaGroundUnit& U)
{
    return U.Role==Role::Infantry ? 38. : U.Role==Role::Drone ? 54. : 49.;
}

static int32 Pick(const TArray<FAquilaGroundUnit>& Units,const FAquilaGroundUnit& U,
    int32 Priority=0,int32* Switches=nullptr)
{
    int32 Choice=INDEX_NONE,Interceptor=INDEX_NONE;
    double Best=1.e12,BestIntercept=1.e12;
    for (int32 J=0;J<Units.Num();++J)
    {
        const auto& V=Units[J];
        if (!V.bVisible || !V.HP || V.bEnemy==U.bEnemy) continue;
        const FVector Gap=Body(V)-Body(U);
        const double Score=Gap.SizeSquared()+5.*Gap.Y*Gap.Y+(U.Role==V.Role ? 0. : 800.);
        if (Score<Best) { Best=Score; Choice=J; }
        if (Priority<=0 || !V.bBreach || V.Role!=Role::Drone) continue;
        if (!(U.bSiege && U.Flight==0.) && Gap.SizeSquared()>FMath::Square(GunRange(U))) continue;
        // Value threats by progress from the gate to the pad. A small lock
        // bonus keeps a turret from oscillating between two close scores.
        const double Progress=FMath::Clamp((65.-V.At.X)/83.,0.,1.);
        const double Urgency=1.+2.*Progress+(U.Target==J ? .2 : 0.);
        const double Cost=Score/(1.+Priority*.01*Urgency);
        if (Cost<BestIntercept) { BestIntercept=Cost; Interceptor=J; }
    }
    if (BestIntercept<Best)
    {
        if (Switches && Interceptor!=Choice && Interceptor!=U.Target) ++*Switches;
        return Interceptor;
    }
    return Choice;
}

static bool Aim(FAquilaGroundUnit& U,FVector End,double Extra=0.)
{
    const double Turn=FMath::FindDeltaAngleDegrees(U.Yaw,(End-U.Pivot()).Rotation().Yaw);
    U.Yaw+=FMath::Clamp(Turn,-5.,5.);
    U.Pitch=(End-U.Pivot()).Rotation().Pitch+Extra;
    return FMath::Abs(Turn)<=5.;
}

static int32 InfantryCover(FAquilaLanding& L,FAquilaGroundUnit& Gun,int32 Damage)
{
    if (!L.CoverTick || L.Tick-L.CoverTick<L.CoverRise || !Gun.bEnemy ||
        L.Units[Gun.Target].Role!=Role::Infantry) return Damage;
    // Intersect the actual muzzle-to-torso segment with the hostile face.
    // Shots over the top, from behind or through the central gap miss both.
    const FVector Start=Gun.Muzzle();
    const double Face=L.CoverBase(0).X+.5*L.CoverDepth;
    if (Start.X<=Face || Gun.Impact.X>=Face) return Damage;
    const FVector Stop=FMath::Lerp(Start,Gun.Impact,(Start.X-Face)/(Start.X-Gun.Impact.X));
    const int32 Side=Stop.Y>0. ? 1 : 0;
    if (Stop.Z<0. || Stop.Z>L.CoverHeight || FMath::Abs(Stop.Y-L.CoverBase(Side).Y)>.5*L.CoverWidth ||
        !L.CoverHP[Side]) return Damage;
    // Spend durability in firing order, so the breaking volley cannot absorb
    // more than the wood left on this side. Excess damage reaches the guard.
    const int32 Blocked=FMath::Min(Damage,L.CoverHP[Side]);
    L.CoverHP[Side]-=Blocked;
    L.CoverHit[Side]=9;
    Gun.Impact=L.CoverImpact[Side]=Stop;
    return Damage-Blocked;
}

static int32 AttackTransport(FAquilaGroundUnit& U,FAquilaLanding& L,int32 Pad)
{
    U.Target=INDEX_NONE;
    U.Swing=0;
    auto& Craft=L.Lift(Pad);
    const double Center=-4.*(Craft.Harvesters-1);
    const double Side=U.At.Y<L.PadOffset(Pad).Y+Center ? -1. : 1.;
    const bool Air=U.Role==Role::Drone;
    const FVector Goal=L.Ship(Pad)+FVector(14.,Center+(Air ? 0. : 9.*Side),Air ? 9.8 : 4.5);
    const double Range=Air ? 43. : U.Heavy() ? 33. : 30.;
    if (!Aim(U,Goal) || U.Cool || FVector::DistSquared(Body(U),Goal)>Range*Range) return 0;
    U.Cool=U.Heavy() ? 29 : Air ? 18 : 16;
    U.Flash=6;
    U.Impact=Craft.TransportImpact=Goal;
    return (U.Heavy() ? 18 : Air ? 10 : 6)+L.Difficulty;
}

static void Support(FAquilaGroundUnit& U,const TArray<FAquilaGroundUnit>& Units,int32 Tick,int32* Damage)
{
    auto& P=U.Scout;
    if (P.Flash>0) --P.Flash;
    if (P.Mode==Mode::Spent) return;
    if (!U.HP) { SetScout(P,Mode::Spent); return; }
    const FVector Dock=U.Dock();
    if (P.Mode==Mode::Docked)
    {
        P.At=Dock;
        if (P.bLaunched || Tick<(U.bHeavyFrame ? 335 : U.Heavy() ? 362 : 421)) return;
        SetScout(P,Mode::Survey);
    }
    ++P.Age;
    P.Target=Pick(Units,U);
    if (P.Mode==Mode::Survey)
    {
        const double Side=U.Heavy() ? (U.bHeavyFrame ? -1. : 1.) : (U.At.Y<0. ? -1. : 1.);
        const FVector Watch(9.5+5.*FMath::Sin(Tick*.045+Side),Side*(12.+3.*FMath::Sin(Tick*.063)),13.+Side);
        const FVector Mark=U.Heavy() ? Watch : FVector(U.At.X+(U.bEnemy ? -6. : 6.),Side*14.,5.6+.5*FMath::Sin(Tick*.13));
        P.At+=(Mark-P.At).GetClampedToMaxSize(.81);
        if (P.Age>28) P.bSpotted=true;
        if (P.bSpotted && P.Target!=INDEX_NONE && P.Age%24==0)
        {
            P.Flash=5;
            P.Impact=Body(Units[P.Target]);
            Damage[P.Target]+=U.Heavy() ? 2 : 1;
        }
        if (P.Age>=126) SetScout(P,U.bHeavyFrame || !U.Heavy() ? Mode::Returning : Mode::Dive);
    }
    if (P.Mode==Mode::Dive)
    {
        if (P.Target==INDEX_NONE) SetScout(P,Mode::Returning);
        else
        {
            P.Impact=Body(Units[P.Target]);
            P.At+=(P.Impact-P.At).GetClampedToMaxSize(.91);
            if (FVector::DistSquared(P.At,P.Impact)<1.)
            {
                Damage[P.Target]+=U.Heavy() ? 28 : 10;
                P.Flash=9;
                SetScout(P,Mode::Spent);
            }
        }
    }
    if (P.Mode==Mode::Returning)
    {
        P.At+=(Dock-P.At).GetClampedToMaxSize(.87);
        if (FVector::DistSquared(P.At,Dock)<.16) { P.At=Dock; SetScout(P,Mode::Docked); }
    }
}
}

FVector FAquilaGroundUnit::Dock() const
{
    const FVector Socket=Heavy() ? FVector(-1.87,0.,bSiege ? 6.08 : 4.85) : FVector(-.68,0.,1.87);
    return At+FRotator(0.,Yaw,0.).RotateVector(Socket*Size);
}

FVector FAquilaShell::Position(double Frame) const
{
    const double U=Frame/Duration;
    return FMath::Lerp(From,To,U)+FVector(0.,0.,26.*U*(1.-U));
}

const TCHAR* FAquilaLandingPlan::Name(EOrder Role)
{
    switch (Role)
    {
    case EOrder::Siege: return TEXT("Siege");
    case EOrder::Assault: return TEXT("Assault");
    case EOrder::Flight: return TEXT("Air support");
    default: return TEXT("Auto");
    }
}

FString FAquilaLandingPlan::Summary() const
{
    return FString::Printf(TEXT("8 m  %s   /   6.2 m  %s"),Name(Roles[0]),Name(Roles[1]));
}

void FAquilaGroundUnit::MountRole(EAquilaWalkerOrder Job)
{
    Order=Job;
    bRampLaunch=Job==EAquilaWalkerOrder::Flight;
    bSiege=Job==EAquilaWalkerOrder::Siege || (bHeavyFrame && Job!=EAquilaWalkerOrder::Assault);
    Size=(bHeavyFrame ? 8. : 6.2)/(bSiege ? 8. : 6.2);
}

void FAquilaLanding::DeployWalkers(int32 Danger,const FAquilaLandingPlan& Plan)
{
    using namespace AquilaWalkers;
    Difficulty=FMath::Clamp(Danger,1,5);
    for (int32 Side=0;Side<2;++Side)
    {
        Forts[Side]=FAquilaBattery{};
        Forts[Side].At=FVector(Side ? 41. : -22.,18.,0.);
        Forts[Side].Yaw=Side ? 180. : 0.;
    }
    for (int32 I=0;I<Units.Num();++I)
    {
        auto& U=Units[I];
        U.At.X=U.bEnemy ? 65. : -34.84;
        if (U.Role==Role::Armor)
        {
            U.Role=Role::Walker;
            U.bHeavyFrame=I==2 || I==7;
            U.HP=U.bHeavyFrame ? 184 : 228;
            U.MountRole(U.bEnemy ? Job::Auto : Plan.Roles[I-2]);
        }
        else
        {
            U.Size=U.Role==Role::Infantry ? .78 : .68;
            U.HP=U.Role==Role::Infantry ? 92 : 82;
        }
        if (U.bEnemy) U.HP=U.HP*(62+10*Difficulty+(I==6 ? 37 : 0))/100;
        if (U.bEnemy)
        {
            Move(U,I,1);
            U.Pace=U.Run=0.;
            U.Scout.At=U.Dock();
        }
    }
}

bool FAquilaLanding::Command(int32 Slot,EAquilaWalkerOrder Job)
{
    using Mode=EAquilaScoutMode;
    if (!bWalkers || !AnyExposed() || Orders.Num()>=128 || !Units.IsValidIndex(Slot)) return false;
    auto& U=Units[Slot];
    if (U.bEnemy || !U.HP || !U.bVisible) return false;
    if (!U.Heavy() && (U.Role!=EAquilaGroundRole::Infantry || Job<=EAquilaWalkerOrder::Flight)) return false;
    auto& P=U.Scout;
    if (Job<=EAquilaWalkerOrder::Flight)
    {
        if (U.Order==Job) return false;
        U.Order=Job;
        U.bRampLaunch=false;
        U.ModeTicks=0;
        U.Swing=0;
    }
    else
    {
        if (P.Mode==Mode::Spent) return false;
        if (Job==EAquilaWalkerOrder::Recall && P.Mode==Mode::Docked) return false;
        const Mode Next=Job==EAquilaWalkerOrder::Scout ? Mode::Survey :
            Job==EAquilaWalkerOrder::Recall ? Mode::Returning : Mode::Dive;
        if (Next==P.Mode) return false;
        AquilaWalkers::SetScout(P,Next);
    }
    Orders.Add(FAquilaWalkerOrder{Tick,Slot,Job});
    return true;
}

int32 FAquilaLanding::NextWaveTick() const
{
    if (!Defended() || !AnyExposed() || Wave<1 || Wave>int32(UE_ARRAY_COUNT(AquilaWalkers::GateTicks)))
        return INDEX_NONE;
    const int32 Cover=DefendedMine() && Wave>=2 ? MineCoverTicks : 0;
    const int32 Due=AquilaWalkers::GateTicks[Wave-1]-AquilaWalkers::GateAdvance[Wave-1]*(Difficulty-1)+Cover;
    if (!Practice.bActive) return Due;
    // Apply the new rate to time still left. Crossing a gate must never skip a wave.
    const int32 Rate=FMath::Max(1,Practice.WavePace);
    return Tick+(FMath::Max(0,Due*100-Practice.WaveClock)+Rate-1)/Rate;
}

void FAquilaLanding::WalkerStep()
{
    using namespace AquilaWalkers;
    const bool Crew=Defended();
    if (TransportHit) --TransportHit;
    if (Wing.TransportHit) --Wing.TransportHit;
    for (int32& Flash : CoverHit) if (Flash>0) --Flash;
    // Append instead of reviving the first wave. Shell targets, fallen units,
    // spent scouts and the surviving guards all keep their original slots.
    if (Crew)
    {
        if (Tick==NextWaveTick()) OpenGate(*this);
    }
    else if ((bSecondRun || TimberLoads>1) && Tick==Counterattack)
    {
        for (Role Kind : Reserves)
        {
            auto& U=Units.AddDefaulted_GetRef();
            U.bEnemy=true;
            U.Role=Kind;
            U.At=FVector(65.,0.,0.);
            U.Yaw=180.;
            U.Size=U.Heavy() ? 1. : Kind==Role::Drone ? .68 : .78;
            const int32 Armor=U.Heavy() ? 228 : Kind==Role::Drone ? 82 : 92;
            // A light pursuit patrol on a repeat trip. Danger already determines
            // how much of the squad survives the first fight to face it.
            U.HP=Armor*37/100;
            if (U.Heavy()) U.MountRole(Job::Assault);
        }
    }
    TArray<int32,TInlineAllocator<FirstReserve+UE_ARRAY_COUNT(Reserves)>> Damage;
    Damage.SetNumZeroed(Units.Num());
    const bool Overrun=Crew && (Fleet() ? AnyExposed() : !bTransportLost) && Tick>=Counterattack && !FriendlyAlive();
    int32 HullDamage[2]={};
    for (int32 I=0;I<Units.Num();++I)
    {
        auto& U=Units[I];
        if (U.Flash>0) --U.Flash;
        if (U.Hit>0) --U.Hit;
        if (U.Cool>0) --U.Cool;
        if (U.Swing && ++U.Swing>36) U.Swing=0;
        if (Overrun && U.bEnemy && !U.bSiege) U.bBreach=true;
        Move(U,I,Tick,CoverTick>0,FleetTick,BreachPad(*this,U,I));
        if (I>=FirstReserve && Tick==(Crew ? U.ArrivalTick : Counterattack)) U.Run=U.Pace=0.;
    }
    for (auto& F : Forts)
    {
        if (F.Hit>0) --F.Hit;
        if (F.Flash>0) --F.Flash;
    }
    for (int32 I=Shells.Num()-1;I>=0;--I)
    {
        auto& Round=Shells[I];
        if (++Round.Age<FAquilaShell::Duration) continue;
        if (Round.Target==INDEX_NONE)
        {
            auto& F=Forts[Round.bEnemy ? 0 : 1];
            F.HP=FMath::Max(0,F.HP-1);
            F.Hit=14;
        }
        else if (FVector::DistSquared(Body(Units[Round.Target]),Round.To)<64.)
            Damage[Round.Target]+=39;
        Shells.RemoveAt(I);
    }
    for (int32 Side=0;Side<2;++Side)
    {
        auto& F=Forts[Side];
        if (!F.HP || Tick<337) continue;
        const int32 Index=Side ? 3 : 10;
        const auto& Target=Units[Index];
        if (Target.HP && Target.bVisible)
        {
            F.Yaw=(Body(Target)-F.At).Rotation().Yaw;
            if ((Tick-337)%51==0)
            {
                F.Impact=Body(Target);
                F.Flash=6;
                Damage[Index]+=6;
            }
        }
    }

    for (int32 I=0;I<Units.Num();++I)
    {
        auto& U=Units[I];
        if (!U.bVisible) continue;
        if (U.Heavy() || U.Role==Role::Infantry) Support(U,Units,Tick,Damage.GetData());
        if (!U.HP || (!U.bEnemy && U.At.X<-20.) || Tick<342) continue;
        if (U.bBreach)
        {
            const int32 Pad=BreachPad(*this,U,I);
            if (Pad!=INDEX_NONE) HullDamage[Pad]+=AttackTransport(U,*this,Pad);
            continue;
        }
        const auto& Fort=Forts[U.bEnemy ? 0 : 1];
        const bool Cannon=U.bSiege && U.Flight==0.;
        const bool Bombard=Cannon && Fort.HP>0 && (U.Scout.bSpotted || Tick>=482);
        const bool Changing=U.ModeTicks || (U.Flight>0. && U.Flight<.94);
        const bool Protect=Practice.bActive && !U.bEnemy && !Changing && !Bombard && !U.Swing && AnyExposed();
        U.Target=Protect ? Pick(Units,U,Practice.Threat,&Practice.Retargets) : Pick(Units,U);
        if (Changing) continue;
        if (U.Target==INDEX_NONE && !Bombard) { U.Pitch*=.89; continue; }
        const FVector Goal=Bombard ? Fort.At+FVector(U.bEnemy ? 2.6 : -2.6,0.,3.3) : Body(Units[U.Target]);
        const double Distance=FVector::Dist(Body(U),Goal);
        const double Elevation=Cannon ? FMath::RadiansToDegrees(FMath::Atan2(26.,FMath::Max(1.,Distance))) : 0.;
        const bool Ready=Aim(U,Goal,Elevation);
        if (U.Heavy() && !U.bSiege && U.Flight==0. && (U.Swing || Distance<6.4))
        {
            if (!U.Swing && Ready && !U.Cool) U.Swing=1;
            // One contact check at the head of the swing. Targets may escape by flying away.
            if (U.Swing==16 && Distance<6.7 && Ready)
            {
                U.Impact=Goal;
                Damage[U.Target]+=42;
            }
            continue;
        }
        if (!Ready || U.Cool || U.Swing) continue;
        if (Cannon)
        {
            if (!Bombard && Fort.HP && Tick<482) continue;
            FAquilaShell& Round=Shells.AddDefaulted_GetRef();
            Round.From=U.Muzzle();
            Round.To=Goal;
            Round.Target=Bombard ? INDEX_NONE : U.Target;
            Round.bEnemy=U.bEnemy;
            U.Impact=Goal;
            U.Cool=48;
        }
        else
        {
            const bool Foot=U.Role==Role::Infantry;
            const bool Air=U.Role==Role::Drone;
            if (Distance>GunRange(U)) continue;
            U.Cool=Foot ? 13 : Air ? 18 : U.Flight>0. ? 10 : 8;
            U.Impact=Goal;
            Damage[U.Target]+=InfantryCover(*this,U,Foot ? 4 : Air ? 5 : 7);
        }
        // A dial change never cancels the reload already in progress.
        if (Practice.bActive && !U.bEnemy)
        {
            const int32 Rate=FMath::Clamp(Practice.Fire,25,300);
            U.Cool=(100*U.Cool+Rate/2)/Rate;
        }
        U.Flash=6;
    }
    for (int32 I=0;I<Units.Num();++I)
    {
        if (!Damage[I]) continue;
        auto& U=Units[I];
        U.Hit=9;
        U.HP=FMath::Max(0,U.HP-Damage[I]);
        if (!U.HP) U.Swing=U.Flash=0;
    }
    for (auto& U : Units)
        if (!U.HP || (U.Target!=INDEX_NONE && !Units[U.Target].HP)) U.Target=INDEX_NONE;
    for (int32 Pad=0;Pad<2;++Pad)
    {
        if (!HullDamage[Pad]) continue;
        auto& Craft=Lift(Pad);
        Craft.TransportHit=9;
        Craft.TransportHP=FMath::Max(0,Craft.TransportHP-HullDamage[Pad]);
        if (!Craft.TransportHP)
        {
            Craft.bTransportLost=true;
            Craft.TransportLostTick=Tick;
        }
    }
    // Escaping the stronghold depends on clearing the field alive, even if
    // more attackers remain. Destruction during the climb still costs all cargo.
    if (Tick==FinishTick())
        bWon=Fleet() ? LiftRecovered(0) || LiftRecovered(1) : Crew ? !bTransportLost : FriendlyAlive()>0 && !EnemyAlive();
}
