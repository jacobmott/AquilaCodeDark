#include "AquilaLanding.h"

namespace AquilaLandingSim
{
constexpr int32 Squad=6;
constexpr double Range=46.;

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

FVector FAquilaLanding::Ship() const
{
    const double Inbound=1.-FMath::SmoothStep(1.,180.,double(Tick));
    const double Outbound=FMath::SmoothStep(1060.,double(End),double(PickupTick()));
    // Approach along +X, then lift clear of the ramp before flying over the road.
    return FVector(-48.-90.*Inbound+105.*Outbound*Outbound,0.,42.*Inbound+60.*Outbound);
}

FVector FAquilaLanding::Shipment(int32 Slot) const
{
    // The skimmers lock into the bay before takeoff. Keep the final
    // offsets relative to the moving ship through the entire climb.
    const double U=FMath::SmoothStep(892.+Slot*11.,993.+Slot*11.,double(PickupTick()));
    return Ship()+FVector(47.-50.*U,-19.+19.*FMath::SmoothStep(0.,.78,U)+(Slot ? 2. : -2.),
        1.35+.78*(1.-U)+3.2*FMath::Sin(U*UE_DOUBLE_PI));
}

double FAquilaLanding::Ramp() const
{
    return FMath::SmoothStep(180.,235.,double(Tick))-FMath::SmoothStep(1010.,1060.,double(PickupTick()));
}

void FAquilaLanding::Step()
{
    using namespace AquilaLandingSim;
    if (Tick<=0 || Tick>=FinishTick()) return;
    ++Tick;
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
