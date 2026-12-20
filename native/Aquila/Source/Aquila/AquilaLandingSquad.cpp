#include "AquilaLanding.h"

namespace AquilaSquad
{
using Job=EAquilaGroundRole;
struct FLoadout
{
    int32 Armor,Interval,Damage;
    double Range,Barrel;
};

static FLoadout Loadout(Job Role)
{
    if (Role==Job::Infantry) return {88,13,4,38.,1.53};
    if (Role==Job::Drone) return {78,18,5,54.,1.65};
    return {144,34,14,46.,2.15};
}

static void Move(FAquilaGroundUnit& U,int32 Index,int32 Frame)
{
    const FVector Old=U.At;
    const bool Air=U.Role==Job::Drone,Foot=U.Role==Job::Infantry;
    const double Direction=U.bEnemy ? -1. : 1.;
    const double Side=U.bEnemy ? (Index<9 ? -1. : 1.) : (Index%2 ? 1. : -1.);
    const int32 Age=Frame-(U.bEnemy ? 240 : 236+30*(Index/2));
    if (Age<0 && !U.bEnemy) return;
    U.bVisible=true;
    const double Travel=FMath::Max(0,Age)*(Air ? .285 : Foot ? .195 : .173);
    const double Limit=Foot ? 2.5 : -1.;
    const double X=U.bEnemy ? FMath::Max(19.-Limit,65.-Travel) : FMath::Min(Limit,-41.+Travel);
    U.At.X=X;
    const double Fan=U.bEnemy ? 1. : FMath::SmoothStep(-34.,-13.,X);
    const double Lane=Foot ? 12. : Air ? 3.3 : 7.2;
    U.At.Y=Side*FMath::Lerp(2.8,Lane,Fan);
    if (Air)
    {
        // Exit straight and low. Clear the visor before banking over the column.
        const double Lift=U.bEnemy ? 1. : FMath::SmoothStep(10.,68.,double(Age));
        const double Orbit=FMath::SmoothStep(62.,172.,double(Age));
        const double Phase=Frame*.037+Side*1.4+(U.bEnemy ? UE_DOUBLE_PI : 0.);
        U.At.X+=Direction*Orbit*2.8*FMath::Cos(Phase*.78);
        U.At.Y+=Side*Lift*(2.4+2.1*FMath::Sin(Phase));
        U.At.Z=.42+Lift*(6.45+.98*FMath::Sin(Phase*1.27));
        U.Bank=16.*Lift*Side*FMath::Sin(Phase);
    }
    const FVector Delta=U.At-Old;
    U.Pace+=Delta.Size();
    if (Foot)
    {
        const double Speed=FMath::Clamp(Delta.Size()/.19,0.,1.);
        U.Run+=FMath::Clamp(Speed-U.Run,-.12,.25);
    }
    if (!U.bEnemy && X<-13. && !Delta.IsNearlyZero()) U.Yaw=Delta.Rotation().Yaw;
}

static int32 Pick(const TArray<FAquilaGroundUnit>& Squad,const FAquilaGroundUnit& U)
{
    int32 Best=MAX_int32,Choice=INDEX_NONE;
    for (int32 J=0;J<Squad.Num();++J)
    {
        const auto& V=Squad[J];
        if (!V.bVisible || !V.HP || V.bEnemy==U.bEnemy) continue;
        const FVector D=V.At-U.At;
        // First protect the opposing lane. Retarget when its threat goes down.
        const int32 Score=FMath::RoundToInt(D.SizeSquared()+8.*D.Y*D.Y)+(V.Role==U.Role ? 0 : 1250);
        if (Score<Best) { Best=Score; Choice=J; }
    }
    return Choice;
}
}

FVector FAquilaGroundUnit::Pivot() const
{
    if (Heavy()) return At+FRotator(0.,Yaw,0.).RotateVector(
        (bSiege ? FVector(0.,1.46,6.55) : FVector(.48,1.50,3.85))*Size);
    if (Role==EAquilaGroundRole::Infantry) return At+FRotator(0.,Yaw,0.).RotateVector(FVector(0.,.32,1.9)*Size);
    return At+FVector(0.,0.,Role==EAquilaGroundRole::Drone ? .77 : 1.9)*Size;
}

FVector FAquilaGroundUnit::Muzzle() const
{
    const double Tube=Heavy() ? (bSiege ? 4.7 : 2.32) : AquilaSquad::Loadout(Role).Barrel;
    return Pivot()+FRotator(Pitch,Yaw,0.).Vector()*(Tube*Size);
}

FVector FAquilaGroundUnit::Optic() const
{
    const FVector Socket=Role==EAquilaGroundRole::Drone ? FVector(.95,0.,1.23) :
        Role==EAquilaGroundRole::Infantry ? FVector(.38,0.,2.39) : FVector(.06,0.,2.25);
    const FVector Lens=Heavy() ? (bSiege ? FVector(.99,0.,7.43) : FVector(.92,0.,5.69)) : Socket;
    return At+FRotator(0.,Yaw,0.).RotateVector(Lens*Size);
}

void FAquilaLanding::FormUp(int32 Danger)
{
    using namespace AquilaSquad;
    for (int32 I=0;I<Units.Num();++I)
    {
        auto& U=Units[I];
        const int32 Pair=U.bEnemy ? FMath::Min(I-6,11-I) : I/2;
        U.Role=Pair==0 ? Job::Infantry : Pair==1 ? Job::Armor : Job::Drone;
        U.HP=Loadout(U.Role).Armor;
        if (U.bEnemy)
        {
            // The reinforced lead rifle and lighter second tank face opposite flanks.
            constexpr int32 Plating[]={30,5,-5,5,-10,0};
            const int32 Percent=80+3*FMath::Clamp(Danger,1,5)+Plating[I-6];
            U.HP=U.HP*Percent/100;
            Move(U,I,Tick);
            U.Run=U.Pace=0.;
        }
    }
}

void FAquilaLanding::MixedStep()
{
    using namespace AquilaSquad;
    for (int32 I=0;I<Units.Num();++I)
    {
        auto& U=Units[I];
        if (U.Flash) --U.Flash;
        if (U.Hit) --U.Hit;
        if (U.HP) Move(U,I,Tick);
        else
        {
            ++U.FallenTicks;
            if (U.At.Z>0.)
            {
                // Integrate the same fall on a resumed flight and on a live one.
                U.At.Z=FMath::Max(0.,U.At.Z-9.81*(U.FallenTicks-.5)/900.);
                U.Bank+=8.;
                if (U.At.Z==0.) U.Hit=9;
            }
        }
    }
    int32 Damage[12]={};
    for (int32 I=0;I<Units.Num();++I)
    {
        auto& U=Units[I];
        if (!U.bVisible || !U.HP || (!U.bEnemy && U.At.X<-13.)) continue;
        U.Target=Pick(Units,U);
        if (U.Target==INDEX_NONE)
        {
            U.Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(U.Yaw,U.bEnemy ? 180. : 0.),-4.,4.);
            U.Pitch+=FMath::Clamp(-U.Pitch,-3.,3.);
            continue;
        }
        const auto& Victim=Units[U.Target];
        const auto Gun=Loadout(U.Role);
        const int32 Cycle=Tick+7*I;
        const double Height=Victim.CenterHeight()+.12*((Cycle/Gun.Interval)%3-1);
        const FVector Contact=Victim.At+FVector(0.,0.,Height);
        const double Turn=FMath::FindDeltaAngleDegrees(U.Yaw,(Contact-U.Pivot()).Rotation().Yaw);
        U.Yaw+=FMath::Clamp(Turn,-5.,5.);
        const FVector Range=Contact-U.Pivot();
        U.Pitch=Range.Rotation().Pitch;
        if (Range.SizeSquared()>Gun.Range*Gun.Range || FMath::Abs(Turn)>5. || Cycle%Gun.Interval) continue;
        U.Impact=Contact;
        U.Flash=6;
        Damage[U.Target]+=Gun.Damage;
    }
    // Resolve simultaneous volleys before marking a guard lost or changing cameras.
    for (int32 I=0;I<Units.Num();++I)
    {
        if (!Damage[I]) continue;
        auto& U=Units[I];
        U.Hit=9;
        U.HP=FMath::Max(0,U.HP-Damage[I]);
    }
    for (auto& U : Units)
        if (!U.HP || (U.Target!=INDEX_NONE && !Units[U.Target].HP)) U.Target=INDEX_NONE;
    if (Tick==End) bWon=FriendlyAlive()>0 && !EnemyAlive();
}
