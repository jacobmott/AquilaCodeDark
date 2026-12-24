#pragma once
#include "CoreMinimal.h"
#include "AquilaBurst.h"

struct FAquilaCampaign;
struct FAquilaRound;
enum class EAquilaEscortLeg : uint8 { Berthed, Launching, Outbound, OnStation, Returning, Regrouping, Destroyed, Vacant };

struct FAquilaFighterImpact
{
    FVector Local;
    double At;
    EAquilaBurst Kind;
};

struct FAquilaFighter
{
    static constexpr double FullShield=12., FullHull=20.;
    static constexpr double RechargeDelay=8.;
    static constexpr int32 Magazine=120, SeekerCapacity=4;
    EAquilaEscortLeg Leg=EAquilaEscortLeg::Berthed;
    double LegStarted=0., NextLaunch=12., LandingAt=-1., NextShot=0., NextEcho=0.;
    double TransitTime=0., EntryAngle=0., LastGunShot=-100.;
    FVector Position=FVector::ZeroVector, Forward=FVector::ForwardVector;
    FVector TransitFrom=FVector::ZeroVector, TransitVelocity=FVector::ZeroVector;
    FVector GuidePosition=FVector::ZeroVector;
    FVector LandingFrom=FVector::ZeroVector, LandingVelocity=FVector::ZeroVector; // In the moving side gate's frame.
    FVector PreviousPosition=FVector::ZeroVector, Velocity=FVector::ZeroVector;
    FQuat Attitude=FQuat::Identity, PreviousAttitude=FQuat::Identity;
    double Shield=FullShield, Hull=FullHull, LastPressure=-100., LastShieldHit=-100., LastHullHit=-100., LastPass=-100.;
    FVector ShieldContact=FVector::ZeroVector, HullContact=FVector::ZeroVector, PassContact=FVector::ZeroVector;
    double WreckAge=0.;
    TArray<FAquilaFighterImpact> Impacts;
    int32 ShotsLeft=Magazine, SeekersLeft=SeekerCapacity, GunShots=0, Sorties=0, Dockings=0;
    int32 CoverTarget=INDEX_NONE;
    bool bExposed=false;
    FVector GunPort(bool Glacier) const;
    void Recharge(double Now,double Seconds,double Capacity=FullShield);
    void Turn(FVector Aim,double Bank,double Seconds);
    void FireGun(FAquilaRound& Shot,uint64 Id,bool Glacier,FVector Mark,double Now);
    void FireEcho(FAquilaRound& Orb,uint64 Id,bool Glacier,FVector Mark,double Now,int32 BerthIndex);
    void GuideEcho(FAquilaRound& Orb) const;
    bool Flying() const { return Leg!=EAquilaEscortLeg::Berthed && Leg!=EAquilaEscortLeg::Destroyed && Leg!=EAquilaEscortLeg::Vacant; }
    FString Activity(bool Glacier,double Now,bool CarrierPowered) const;
};

struct FAquilaFighterContact
{
    int32 Index=INDEX_NONE;
    double Fraction=2.;
    FVector Local=FVector::ZeroVector;
    bool bShield=false;
};

// Each berth keeps its identity, including damage, through flight, recall and live refits.
struct FAquilaCarrierStores
{
    static constexpr int32 DecoyCapacity=2;
    static constexpr int32 MaxFighters=10;
    static constexpr double CoreWarningSeconds=6.;
    FAquilaFighter Fighters[MaxFighters];
    double GateFree=0.;
    int32 NextBerth=0;
    int32 Sorties=0, Dockings=0, SeekersLaunched=0, SeekerHits=0, DecoysUsed=0, DecoyHits=0;
    int32 GunCarrierHits=0, GunFighterHits=0;
    double DecoyUntil=-1., LastDecoyHit=-100.;
    FVector DecoyPosition=FVector::ZeroVector;
    double BreakupAt=-1.;
    FVector BreachPoint=FVector::ZeroVector, BreachNormal=FVector::UpVector; // Display coordinates in the failing hull.
    bool bDetonated=false;

    bool CoreFailing() const { return BreakupAt>=0. && !bDetonated; }
    static FVector BayPoint(const FAquilaCampaign& C,bool Glacier,FVector FromSillMetres);
    static double FighterMetre(bool Glacier);
    void FlyEscort(FAquilaCampaign& C,bool Glacier,double Seconds);
    FAquilaFighterContact TraceFighters(bool Glacier,const FAquilaRound& Round,const FVector& From,
        const FVector& To,double Before,double Now);
    void StrikeFighter(const FAquilaFighterContact& Hit,double Damage,double Now,double* Armor=nullptr);
    bool GuideSeeker(FAquilaCampaign& C,FAquilaRound& Round,double Seconds);
    FString Status(int32 Fitted) const;
};
