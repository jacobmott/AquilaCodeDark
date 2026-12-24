#include "AquilaCarrierStores.h"
#include "AquilaDuelContact.h"
#include "AquilaFighterHull.h"
#include "AquilaSimulation.h"

namespace
{
FTransform FighterBay(const FAquilaCampaign& C,bool Glacier)
{
    const auto& Gate=AquilaHulls::Layout(Glacier).HangarGate;
    const auto& Wreck=C.Wrecks[int32(Glacier)];
    const FVector Center=Wreck ? Wreck->Origin+Wreck->Velocity*Wreck->Age : (Glacier ? C.EnemyPosition : C.ShipPosition);
    const FQuat Facing=(Wreck ? FRotator(0.,Wreck->Yaw,0.) : C.HullFacing(Glacier)).Quaternion();
    return FTransform(Facing*Gate.GetRotation(),Center+Facing.RotateVector(Gate.GetLocation())/AquilaHulls::DuelScale,
        Gate.GetScale3D()*(100./AquilaHulls::DuelScale));
}

const FVector Berth(0.,-137.,10.), Threshold(0.,85.,10.), Departure(0.,310.,190.);
constexpr double DoorSeconds=3., LaunchSeconds=6.;
constexpr double OrbitRate=.216; // One circuit in about 29 seconds of game time.

FVector GateExit(double Age)
{
    const FVector GateSpeed(0.,78.,0.);
    const FVector ExitSpeed(0.,45.,85.);
    if (Age<DoorSeconds)
        return FMath::CubicInterp(Berth,FVector::ZeroVector,Threshold,GateSpeed*DoorSeconds,Age/DoorSeconds);
    // Keep the exit tangent through the fraction of a tick beyond the last control point.
    if (Age>=LaunchSeconds) return Departure+ExitSpeed*(Age-LaunchSeconds);
    return FMath::CubicInterp(Threshold,GateSpeed*3.,Departure,ExitSpeed*3.,(Age-DoorSeconds)/3.);
}

FVector HoldingPoint(int32 BerthIndex,double Seconds,bool ByWreck)
{
    const int32 Pair=(BerthIndex+1)/2, Sign=BerthIndex%2 ? -1 : 1;
    const double Angle=Seconds*(2.*PI/(ByWreck ? 15. : 11.))+BerthIndex*.65;
    return FVector(Sign*(46.*Pair+55.*FMath::Sin(Angle)),(ByWreck ? 203. : 146.)+30.*(1.-FMath::Cos(Angle)),
        56.+Pair*12.+6.*FMath::Sin(Angle));
}

FVector AttackPoint(int32 BerthIndex,double Angle)
{
    const int32 Lane=BerthIndex%5;
    const double Along=(9400.+260.*Lane)*FMath::Cos(Angle);
    const double Across=(5050.+210.*Lane)*FMath::Sin(Angle);
    return {Along,Across,2000.+440.*Lane+320.*(BerthIndex/5)+470.*FMath::Sin(2.*Angle+.7*BerthIndex)};
}

void StartTransit(FAquilaFighter& F,EAquilaEscortLeg Leg,double Now,const FVector& Destination)
{
    F.Leg=Leg; F.LegStarted=Now; F.LandingAt=-1.; F.CoverTarget=INDEX_NONE;
    F.GuidePosition=F.TransitFrom=F.Position; F.TransitVelocity=F.Velocity;
    F.TransitTime=FMath::Clamp(FVector::Dist(F.Position,Destination)/2850.,5.,55.);
}

// Join a moving endpoint with its own tangent. The raised middle clears the carrier when its door faces away.
FVector JoinedPath(const FAquilaFighter& F,const FVector& Destination,double Age)
{
    if (Age>=F.TransitTime) return Destination;
    const double U=FMath::Clamp(Age/F.TransitTime,0.,1.);
    const FVector From=F.TransitFrom+F.TransitVelocity*(Age*FMath::Exp(-Age/3.));
    const double Rise=FMath::Min(FVector::Dist(F.TransitFrom,Destination)*.20,5600.);
    return FMath::Lerp(From,Destination,FMath::SmoothStep(0.,1.,U))+FVector::UpVector*(Rise*16.*FMath::Square(U*(1.-U)));
}

void FollowCurve(FAquilaFighter& F,double Seconds)
{
    const FVector Guide=F.Position;
    const FVector Desired=(Guide-F.GuidePosition)/Seconds+(F.GuidePosition-F.PreviousPosition)*1.4;
    F.GuidePosition=Guide;
    const FVector Wanted=Desired.GetSafeNormal(UE_SMALL_NUMBER,F.Forward);
    const FVector Course=F.Velocity.GetSafeNormal(UE_SMALL_NUMBER,Wanted);
    const double Limit=FMath::DegreesToRadians(66.)*Seconds;
    const double Dot=FMath::Clamp(FVector::DotProduct(Course,Wanted),-1.,1.);
    FVector Heading=Wanted;
    if (Dot<FMath::Cos(Limit))
    {
        FVector Across=Wanted-Course*Dot;
        if (!Across.Normalize()) Across=Course.Rotation().Quaternion().GetRightVector();
        Heading=Course*FMath::Cos(Limit)+Across*FMath::Sin(Limit);
    }
    const double Speed=FMath::FInterpConstantTo(F.Velocity.Size(),FMath::Min(7500.,Desired.Size()),Seconds,4400.);
    F.Position=F.PreviousPosition+Heading*Speed*Seconds;
}

int32 NearbyFighter(const FAquilaCarrierStores& Enemy,const FAquilaFighter& F,int32 BerthIndex)
{
    const double Range2=FMath::Square(10500.);
    auto Nearby=[&](int32 I) {
        const auto& Target=Enemy.Fighters[I];
        return Target.bExposed && FVector::DistSquared(F.Position,Target.Position)<Range2;
    };
    if (F.CoverTarget!=INDEX_NONE && Nearby(F.CoverTarget)) return F.CoverTarget;
    for (int32 K=0; K<Enemy.MaxFighters; ++K)
    {
        const int32 I=(BerthIndex+K)%Enemy.MaxFighters;
        if (Nearby(I)) return I;
    }
    return INDEX_NONE;
}

bool OwnHullBlocks(const FAquilaCampaign& C,bool Glacier,const FVector& From,const FVector& To)
{
    const FVector Center=Glacier ? C.EnemyPosition : C.ShipPosition;
    const FQuat Facing=C.HullFacing(Glacier).Quaternion();
    AquilaDuelContact::FSurface Surface;
    return AquilaDuelContact::Sweep(C,Glacier,Facing.UnrotateVector(From-Center)*AquilaHulls::DuelScale,
        Facing.UnrotateVector(To-Center)*AquilaHulls::DuelScale,Surface);
}

}

FVector FAquilaCarrierStores::BayPoint(const FAquilaCampaign& C,bool Glacier,FVector FromSillMetres)
{
    return FighterBay(C,Glacier).TransformPosition(FromSillMetres);
}

double FAquilaCarrierStores::FighterMetre(bool Glacier)
{
    return AquilaHulls::Layout(Glacier).HangarGate.GetScale3D().GetAbsMax()*100./AquilaHulls::DuelScale;
}

FVector FAquilaFighter::GunPort(bool Glacier) const
{
    const FVector Port(Glacier ? 9. : 10.,(GunShots%2 ? 1. : -1.)*(Glacier ? 7.4 : 10.3),1.);
    return Position+Attitude.RotateVector(Port)*FAquilaCarrierStores::FighterMetre(Glacier);
}

void FAquilaFighter::Recharge(double Now,double Seconds,double Capacity)
{
    if (Shield<Capacity && Now-LastPressure>=RechargeDelay)
        Shield=FMath::Min(Capacity,Shield+3.*Seconds);
}

void FAquilaFighter::Turn(FVector Aim,double Bank,double Seconds)
{
    if (Aim.IsNearlyZero()) return;
    FRotator Target=Aim.Rotation();
    Target.Roll=Bank;
    const FQuat Goal=Target.Quaternion();
    const double Angle=Attitude.AngularDistance(Goal);
    if (Angle>UE_SMALL_NUMBER)
        Attitude=FQuat::Slerp(Attitude,Goal,FMath::Min(1.,FMath::DegreesToRadians(52.)*Seconds/Angle)).GetNormalized();
    Forward=Attitude.GetForwardVector();
}

void FAquilaFighter::FireGun(FAquilaRound& Shot,uint64 Id,bool Glacier,FVector Mark,double Now)
{
    ++GunShots; --ShotsLeft;
    Shot.Id=Id; Shot.bEnemy=Glacier; Shot.bFighterGun=true; Shot.Weapon=EAquilaWeapon::KineticCannon;
    Shot.Position=GunPort(Glacier); Shot.Velocity=(Mark-Shot.Position).GetSafeNormal()*18500.;
    Shot.DamageScale=.036;
    LastGunShot=Now; NextShot=Now+(ShotsLeft%3==0 ? 1.38 : .18);
}

void FAquilaFighter::FireEcho(FAquilaRound& Orb,uint64 Id,bool Glacier,FVector Mark,double Now,int32 BerthIndex)
{
    const bool Intercept=CoverTarget!=INDEX_NONE;
    Orb.Id=Id; Orb.bEnemy=Glacier; Orb.bEchoSeeker=true; Orb.Weapon=EAquilaWeapon::KineticCannon;
    Orb.FighterTarget=CoverTarget;
    Orb.DamageScale=Intercept ? .80 : .68;
    Orb.Position=Position+Forward*(20.*FAquilaCarrierStores::FighterMetre(Glacier));
    Orb.Velocity=(Mark-Orb.Position).GetSafeNormal()*(Intercept ? 15000. : 3500.);
    --SeekersLeft; NextEcho=Now+17.+.7*(BerthIndex%3);
}

void FAquilaFighter::GuideEcho(FAquilaRound& Orb) const
{
    if (bExposed && Flying())
        Orb.Velocity=(Position-Orb.Position).GetSafeNormal(UE_SMALL_NUMBER,Orb.Velocity.GetSafeNormal())*15000.;
}

void FAquilaCarrierStores::FlyEscort(FAquilaCampaign& C,bool Glacier,double Seconds)
{
    using enum EAquilaEscortLeg;
    if (!AquilaHulls::Layout(Glacier).bHasHangarGate || Seconds<=0.) return;
    auto& Lab=C.DuelStats.GetValue();
    const int32 Count=C.Loadout.ForShip(Glacier).EmbarkedFighters();
    const bool Powered=(Glacier ? C.EnemyHull : C.Hull)>0.;
    const bool Engaged=C.bBattle && Powered && (Glacier ? C.Hull : C.EnemyHull)>0. && (Glacier || !C.bHoldFire);
    const double Now=C.BattleTime;
    const FTransform Bay=FighterBay(C,Glacier);
    const FVector Outward=Bay.TransformVector(FVector::RightVector).GetSafeNormal();
    const FVector Opponent=Glacier ? C.ShipPosition : C.EnemyPosition;
    const FQuat EnemyFacing=C.HullFacing(!Glacier).Quaternion();
    const auto& Enemy=Lab.Flight->Stores[int32(!Glacier)];
    if (Powered && Now>=GateFree)
    {
        int32 Inbound=INDEX_NONE;
        for (int32 I=0; I<MaxFighters; ++I)
        {
            const auto& F=Fighters[I];
            const double HoldAge=Now-F.LegStarted-F.TransitTime;
            if (F.Leg==Returning && F.LandingAt<0. && HoldAge>=0. &&
                FVector::DistSquared(Bay.InverseTransformPosition(F.Position),HoldingPoint(I,HoldAge,false))<FMath::Square(12.) &&
                (Inbound==INDEX_NONE || F.LegStarted<Fighters[Inbound].LegStarted)) Inbound=I;
        }
        if (Inbound!=INDEX_NONE)
        {
            auto& F=Fighters[Inbound];
            const double HoldAge=Now-F.LegStarted-F.TransitTime;
            F.LandingFrom=Bay.InverseTransformPosition(F.Position+F.Velocity*Seconds);
            F.LandingVelocity=(HoldingPoint(Inbound,HoldAge+.01,false)-HoldingPoint(Inbound,HoldAge-.01,false))/.02;
            F.LandingAt=Now; GateFree=Now+8.35;
        }
        else if (Engaged && Lab.Shots[int32(Glacier)].Hits+Lab.Shots[int32(Glacier)].Blocked>0)
        {
            for (int32 K=0; K<Count; ++K)
            {
                const int32 I=(NextBerth+K)%Count;
                auto& F=Fighters[I];
                if (F.Leg!=Berthed || F.NextLaunch>Now || F.Hull<F.FullHull*.35) continue;
                F.Leg=Launching; F.LegStarted=Now; F.Position=Bay.TransformPosition(Berth);
                F.Attitude=Outward.Rotation().Quaternion(); F.Forward=Outward;
                F.ShotsLeft=F.Magazine; F.SeekersLeft=F.SeekerCapacity; F.NextShot=Now; F.NextEcho=Now+LaunchSeconds+2.; F.CoverTarget=INDEX_NONE;
                ++F.Sorties; ++Sorties; GateFree=Now+DoorSeconds+.45;
                NextBerth=(I+1)%Count;
                break;
            }
        }
    }

    for (int32 I=0; I<MaxFighters; ++I)
    {
        auto& F=Fighters[I];
        if (F.Leg==Destroyed || F.Leg==Vacant || (I>=Count && F.Leg==Berthed)) continue;
        F.PreviousPosition=F.Position; F.PreviousAttitude=F.Attitude;
        F.Recharge(Now,Seconds);
        if (F.Leg==Berthed)
        {
            F.Position=Bay.TransformPosition(Berth); F.Forward=Outward; F.Attitude=Outward.Rotation().Quaternion(); F.bExposed=false;
            continue;
        }
        const double Sign=I%2 ? -1. : 1.;
        const bool Ready=Engaged && I<Count && F.ShotsLeft>0 && F.Hull>=F.FullHull*.35;
        const bool CanRecall=F.Leg==Outbound || F.Leg==OnStation || (F.Leg==Launching && Now-F.LegStarted>=LaunchSeconds);
        const bool InGate=F.Leg==Returning && F.LandingAt>=0. && Now-F.LandingAt>=4.;
        if ((!Powered && F.Leg!=Regrouping && F.Leg!=Launching && !InGate) || (CanRecall && !Ready))
        {
            const bool Wreck=!Powered;
            const FVector Hold=Bay.TransformPosition(HoldingPoint(I,0.,Wreck));
            StartTransit(F,Wreck ? Regrouping : Returning,Now,Hold);
        }
        const double Age=Now-F.LegStarted;
        bool FreeFlight=false;
        if (F.Leg==Launching)
        {
            F.Position=Bay.TransformPosition(GateExit(Age));
            if (Age>=LaunchSeconds)
            {
                if (Ready)
                {
                    const FVector Near=EnemyFacing.UnrotateVector(F.Position-Opponent);
                    F.EntryAngle=FMath::Atan2(Near.Y/5050.,Near.X/9400.)+Sign*(.42+.22*(I/2));
                    StartTransit(F,Outbound,Now,Opponent+EnemyFacing.RotateVector(AttackPoint(I,F.EntryAngle)));
                }
                else StartTransit(F,Powered ? Returning : Regrouping,Now,Bay.TransformPosition(HoldingPoint(I,0.,!Powered)));
            }
        }
        else if (F.Leg==Outbound || F.Leg==OnStation)
        {
            FreeFlight=true;
            const double RunAge=F.Leg==Outbound ? Age-F.TransitTime : Age;
            // The crossing joins the same moving orbit that continues after arrival.
            const double OrbitAge=RunAge<0. ? 2.*(FMath::Exp(RunAge*.5)-1.) : RunAge;
            const double Angle=F.EntryAngle+Sign*OrbitRate*OrbitAge;
            const FVector Point=Opponent+EnemyFacing.RotateVector(AttackPoint(I,Angle));
            F.Position=F.Leg==Outbound ? JoinedPath(F,Point,Age) : Point;
            if (F.Leg==Outbound && Age>=F.TransitTime) {F.Leg=OnStation; F.LegStarted+=F.TransitTime;}
        }
        else if (F.LandingAt<0.)
        {
            FreeFlight=true;
            const bool Wreck=F.Leg==Regrouping;
            const FVector Hold=Bay.TransformPosition(HoldingPoint(I,Age-F.TransitTime,Wreck));
            F.Position=JoinedPath(F,Hold,Age);
        }
        else
        {
            const double DockAge=Now-F.LandingAt;
            const FVector In(0.,-57.,0.);
            const FVector Local=DockAge<4. ?
                FMath::CubicInterp(F.LandingFrom,F.LandingVelocity*4.,Threshold,In*4.,DockAge/4.) :
                FMath::CubicInterp(Threshold,In*4.,Berth,FVector::ZeroVector,FMath::Min(1.,(DockAge-4.)/4.));
            F.Position=Bay.TransformPosition(Local);
            if (DockAge>=8.)
            { F.Leg=Berthed; F.LegStarted=Now; F.LandingAt=-1.; F.NextLaunch=Now+13.; ++F.Dockings; ++Dockings; }
        }

        if (FreeFlight) FollowCurve(F,Seconds);
        else F.GuidePosition=F.Position;
        F.Velocity=(F.Position-F.PreviousPosition)/Seconds;
        const bool GateFlight=F.Leg==Launching || (F.Leg==Returning && F.LandingAt>=0.);
        F.bExposed=F.Flying() && (!GateFlight || Bay.InverseTransformPosition(F.Position).Y>24.);
        const bool Fighting=Ready && (F.Leg==Outbound || F.Leg==OnStation);
        F.CoverTarget=Fighting ? NearbyFighter(Enemy,F,I) : INDEX_NONE;
        const bool Intercept=F.CoverTarget!=INDEX_NONE;
        const FVector Mark=Intercept ? Enemy.Fighters[F.CoverTarget].Position+Enemy.Fighters[F.CoverTarget].Velocity*
            FMath::Min(.45,FVector::Dist(F.Position,Enemy.Fighters[F.CoverTarget].Position)/18500.) :
            Opponent+EnemyFacing.RotateVector(FVector(2150.*FMath::Sin(.16*Now+I*1.7),0.,130.));
        const bool GunsInRange=Fighting && (Intercept || F.Leg==OnStation);
        const FVector Aim=Mark-F.Position;
        const FVector Moving=GateFlight ? (F.Leg==Returning ? -Outward : Outward) : F.Velocity;
        F.Turn(GunsInRange ? Aim : Moving,F.Leg==OnStation ? -Sign*13. : 0.,Seconds);
        if (!Fighting || C.Rounds.Num()>=C.RoundLimit()) continue;
        const bool GunReady=GunsInRange && Now>=F.NextShot && FVector::DotProduct(F.Forward,Aim.GetSafeNormal())>.989;
        const bool EchoReady=F.SeekersLeft>0 && Now>=F.NextEcho;
        if ((GunReady || EchoReady) && OwnHullBlocks(C,Glacier,F.Position,Mark))
        {
            if (GunReady) F.NextShot=Now+.20;
            if (EchoReady) F.NextEcho=Now+.20;
            continue;
        }
        if (GunReady)
        {
            F.FireGun(C.Rounds.AddDefaulted_GetRef(),++Lab.NextRoundId,Glacier,Mark,Now);
        }
        if (EchoReady && C.Rounds.Num()<C.RoundLimit())
        {
            F.FireEcho(C.Rounds.AddDefaulted_GetRef(),++Lab.NextRoundId,Glacier,Mark,Now,I);
            ++SeekersLaunched;
        }
    }
}

FAquilaFighterContact FAquilaCarrierStores::TraceFighters(bool Glacier,const FAquilaRound& Round,
    const FVector& From,const FVector& To,double Before,double Now)
{
    FAquilaFighterContact First;
    const double Unit=FighterMetre(Glacier);
    const double FieldScale=AquilaHulls::ShieldScale;
    double PassTimes[MaxFighters];
    FVector PassPoints[MaxFighters];
    for (int32 I=0; I<MaxFighters; ++I)
    {
        PassTimes[I]=2.;
        auto& F=Fighters[I];
        if (!F.bExposed || !F.Flying()) continue;
        const FVector A=From-F.PreviousPosition, B=To-F.Position;
        if (FMath::PointDistToSegmentSquared(FVector::ZeroVector,A,B)>FMath::Square(29.*Unit)) continue;
        const FVector LocalA=F.PreviousAttitude.UnrotateVector(A)/Unit;
        const FVector LocalB=F.Attitude.UnrotateVector(B)/Unit;
        const auto& Shape=FAquilaFighterHull::ForShip(Glacier);
        const double Field=F.Shield>0. ? Shape.Entry(LocalA/FieldScale,LocalB/FieldScale) : 2.;
        const bool Stops=Round.HitsShield(F.Shield) && Field<=1.;
        const double T=Stops ? Field : Shape.Entry(LocalA,LocalB);
        if (Field<=1. && Round.Ammo==EAquilaAmmo::Phase)
        {
            PassTimes[I]=Field; PassPoints[I]=FMath::Lerp(LocalA,LocalB,Field);
        }
        if (T<=1. && T<Before && T<First.Fraction)
            First={I,T,FMath::Lerp(LocalA,LocalB,T),Stops};
    }
    for (int32 I=0; I<MaxFighters; ++I)
        if (PassTimes[I]<=1. && PassTimes[I]<=FMath::Min(First.Fraction,Before))
        { Fighters[I].LastPass=Now; Fighters[I].PassContact=PassPoints[I]; }
    return First;
}

void FAquilaCarrierStores::StrikeFighter(const FAquilaFighterContact& Hit,double Damage,double Now,double* Armor)
{
    auto& F=Fighters[Hit.Index];
    auto Impact=[&](EAquilaBurst Kind)
    {
        // Preserve concurrent hits without keeping a history of the sortie.
        if (F.Impacts.Num()==9) F.Impacts.RemoveAt(0,1,EAllowShrinking::No);
        F.Impacts.Add({Hit.Local,Now,Kind});
    };
    if (Hit.bShield)
    {
        const double Absorbed=FMath::Min(F.Shield,Damage);
        F.Shield-=Absorbed; Damage-=Absorbed;
        F.LastPressure=F.LastShieldHit=Now; F.ShieldContact=Hit.Local;
        if (Absorbed>0.) Impact(EAquilaBurst::Shield);
    }
    if (Damage<=0.) return;
    if (Armor)
    {
        const double Plating=FMath::Min(*Armor,Damage);
        *Armor-=Plating;
        Damage-=Plating;
        if (Plating>0.) Impact(EAquilaBurst::Armor);
    }
    if (Damage<=0.) return;
    F.LastHullHit=Now; F.HullContact=Hit.Local;
    Impact(EAquilaBurst::Hull);
    F.Hull=FMath::Max(0.,F.Hull-Damage);
    if (F.Hull<=0.) { F.Leg=EAquilaEscortLeg::Destroyed; F.bExposed=false; F.WreckAge=0.; }
}

bool FAquilaCarrierStores::GuideSeeker(FAquilaCampaign& C,FAquilaRound& Round,double Seconds)
{
    if (Round.FighterTarget!=INDEX_NONE)
    {
        Fighters[Round.FighterTarget].GuideEcho(Round);
        return false;
    }
    const bool TargetGlacier=!Round.bEnemy;
    const bool TargetAlive=(TargetGlacier ? C.EnemyHull : C.Hull)>0.;
    const FVector Hull=TargetGlacier ? C.EnemyPosition : C.ShipPosition;
    if (!Round.bDrawnToDecoy && TargetAlive && Round.Age>=.24 && FVector::DistSquared(Round.Position,Hull)<FMath::Square(16000.))
    {
        if (C.BattleTime>=DecoyUntil && C.Loadout.ForShip(TargetGlacier).bEchoDecoys && DecoysUsed<DecoyCapacity)
        {
            const FVector Incoming=(Round.Position-Hull).GetSafeNormal();
            DecoyPosition=Hull+Incoming*6100.+FVector::UpVector*5600.;
            DecoyUntil=C.BattleTime+7.;
            ++DecoysUsed;
        }
        if (C.BattleTime<DecoyUntil)
        {
            Round.bDrawnToDecoy=true;
            Round.EchoTarget=DecoyPosition;
        }
    }
    if (!Round.bDrawnToDecoy && !TargetAlive) return false;
    const FVector Target=Round.bDrawnToDecoy ? Round.EchoTarget : Hull;
    const FVector To=Target-Round.Position;
    // The echo is a fictional beacon. A released orb follows one visible game marker.
    Round.Velocity=FMath::VInterpTo(Round.Velocity,To.GetSafeNormal()*3500.,Seconds,3.);
    if (Round.bDrawnToDecoy && To.Size()<=280.+Round.Velocity.Size()*Seconds)
    {
        ++DecoyHits; LastDecoyHit=C.BattleTime;
        if (Round.EchoTarget.Equals(DecoyPosition)) DecoyUntil=C.BattleTime;
        C.DuelStats->Flashes.Add({Round.EchoTarget});
        return true;
    }
    return false;
}

FString FAquilaFighter::Activity(bool Glacier,double Now,bool CarrierPowered) const
{
    using enum EAquilaEscortLeg;
    const TCHAR* Opponent=Glacier ? TEXT("Delta") : TEXT("Glacier");
    switch (Leg)
    {
    case Berthed:
        if (!CarrierPowered) return TEXT("Hangar lost");
        if (Hull<FullHull*.35) return TEXT("Grounded for hull damage");
        return Dockings>0 && Now<NextLaunch ? TEXT("Rearming in hangar") : TEXT("Waiting for launch");
    case Launching: return TEXT("Leaving hangar");
    case Outbound:
    case OnStation:
        if (CoverTarget!=INDEX_NONE) return FString::Printf(TEXT("Engaging %s fighter %d · %d rounds"),Opponent,CoverTarget+1,ShotsLeft);
        if (Leg==Outbound) return FString::Printf(TEXT("Crossing to %s"),Opponent);
        return FString::Printf(TEXT("Attacking %s · %d rounds"),Opponent,ShotsLeft);
    case Returning:
        if (LandingAt>=0.) return TEXT("Landing");
        return Now-LegStarted>=TransitTime ? TEXT("Circling for a free gate") : TEXT("Returning to hangar");
    case Regrouping: return TEXT("Regrouping by disabled carrier");
    case Destroyed: return TEXT("Fighter destroyed");
    case Vacant: return TEXT("Empty berth");
    }
    return {};
}

FString FAquilaCarrierStores::Status(int32 Fitted) const
{
    int32 Flying=0, Lost=0;
    for (int32 I=0; I<Fitted; ++I)
    {
        Flying+=Fighters[I].Flying();
        Lost+=Fighters[I].Leg==EAquilaEscortLeg::Destroyed || Fighters[I].Leg==EAquilaEscortLeg::Vacant;
    }
    return FString::Printf(TEXT("Fighters %d/%d out  ·  %d lost"),Flying,Fitted,Lost);
}
