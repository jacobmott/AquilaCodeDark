#include "AquilaLanding.h"

namespace AquilaWalkers
{
using Job=EAquilaWalkerOrder;
using Role=EAquilaGroundRole;
using Mode=EAquilaScoutMode;

constexpr int32 FirstReserve=12, Counterattack=960;
constexpr Role Reserves[]={Role::Drone,Role::Drone,Role::Walker,Role::Infantry};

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

static void Move(FAquilaGroundUnit& U,int32 I,int32 Tick)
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
    const int32 Age=Tick-(Reserve ? Counterattack : U.bEnemy ? 240 : 236+39*(I/2));
    if (!U.bEnemy && Age<0) return;
    U.bVisible=true;
    const FVector Before=U.At;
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
        if (Age>0) U.At.X+=FMath::Clamp((U.bEnemy ? 19.-Goal : Goal)-U.At.X,-Speed,Speed);
        // The reserve walker uses the centre lane between the two original wrecks.
        U.At.Y=Reserve ? 0. : Side*(3.7+3.3*(U.bEnemy ? 1. : FMath::SmoothStep(-28.,-14.,U.At.X))+Lift*2.*FMath::Sin(Arc));
        U.Bank=Lift*12.*FMath::Sin(Arc);
    }
    else
    {
        const double Stop=Drone ? -.4 : 2.;
        const double Travel=FMath::Max(0,Age)*(Drone ? .245 : .169);
        const double X=U.bEnemy ? FMath::Max(19.-Stop,65.-Travel) : FMath::Min(Stop,-34.84+Travel);
        const double Fan=U.bEnemy ? 1. : FMath::SmoothStep(-31.,-14.,X);
        U.At.X=X;
        U.At.Y=Side*(Reserve ? (Drone ? 6. : 9.8) : FMath::Lerp(3.6,Drone ? 2.6 : 12.5,Fan));
        if (Drone)
        {
            const double Rise=U.bEnemy ? 1. : FMath::SmoothStep(7.,72.,double(Age));
            const double Phase=Tick*.038+Side*1.4+(U.bEnemy ? UE_DOUBLE_PI : 0.);
            U.At.X+=Dir*Rise*2.3*FMath::Cos(Phase*.84);
            U.At.Y+=Side*Rise*1.4*FMath::Sin(Phase);
            U.At.Z=.5+Rise*(8.2+1.2*FMath::Sin(Phase*1.13));
            U.Bank=16.*Rise*Side*FMath::Sin(Phase);
        }
    }
    const FVector Delta=U.At-Before;
    const double Step=Delta.Size2D();
    U.Pace+=Step/U.Size;
    U.Run+=FMath::Clamp(FMath::Clamp(Step/.17,0.,1.)-U.Run,-.115,.20);
    if (!U.bEnemy && U.At.X<-14. && Step>.001) U.Yaw=Delta.Rotation().Yaw;
}

static int32 Pick(const TArray<FAquilaGroundUnit>& Units,const FAquilaGroundUnit& U)
{
    int32 Choice=INDEX_NONE;
    double Best=1.e12;
    for (int32 J=0;J<Units.Num();++J)
    {
        const auto& V=Units[J];
        if (!V.bVisible || !V.HP || V.bEnemy==U.bEnemy) continue;
        const FVector Gap=Body(V)-Body(U);
        const double Score=Gap.SizeSquared()+5.*Gap.Y*Gap.Y+(U.Role==V.Role ? 0. : 800.);
        if (Score<Best) { Best=Score; Choice=J; }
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
    if (!bWalkers || Tick>=FinishTick() || Orders.Num()>=128 || !Units.IsValidIndex(Slot)) return false;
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

void FAquilaLanding::WalkerStep()
{
    using namespace AquilaWalkers;
    // Append instead of reviving the first wave. Shell targets, fallen units,
    // spent scouts and the surviving guards all keep their original slots.
    if (bSecondRun && Tick==Counterattack)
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
            // A light pursuit patrol at every mine. Danger already determines
            // how much of the squad survives the first fight to face it.
            U.HP=Armor*37/100;
            if (U.Heavy()) U.MountRole(Job::Assault);
        }
    }
    TArray<int32,TInlineAllocator<FirstReserve+UE_ARRAY_COUNT(Reserves)>> Damage;
    Damage.SetNumZeroed(Units.Num());
    for (int32 I=0;I<Units.Num();++I)
    {
        auto& U=Units[I];
        if (U.Flash>0) --U.Flash;
        if (U.Hit>0) --U.Hit;
        if (U.Cool>0) --U.Cool;
        if (U.Swing && ++U.Swing>36) U.Swing=0;
        Move(U,I,Tick);
        if (I>=FirstReserve && Tick==Counterattack) U.Run=U.Pace=0.;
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
        U.Target=Pick(Units,U);
        if (U.ModeTicks || (U.Flight>0. && U.Flight<.94)) continue;
        const auto& Fort=Forts[U.bEnemy ? 0 : 1];
        const bool Cannon=U.bSiege && U.Flight==0.;
        const bool Bombard=Cannon && Fort.HP>0 && (U.Scout.bSpotted || Tick>=482);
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
            U.Cool=48;
        }
        else
        {
            const bool Foot=U.Role==Role::Infantry;
            const bool Air=U.Role==Role::Drone;
            if (Distance>(Foot ? 38. : Air ? 54. : 49.)) continue;
            U.Cool=Foot ? 13 : Air ? 18 : U.Flight>0. ? 10 : 8;
            Damage[U.Target]+=Foot ? 4 : Air ? 5 : 7;
        }
        U.Impact=Goal;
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
    if (Tick==FinishTick()) bWon=FriendlyAlive()>0 && !EnemyAlive();
}
