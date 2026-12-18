#pragma once
#include "AquilaSimulation.h"

enum class EAquilaArenaTurret : uint8 { Empty, Pulse, Echo };

struct FAquilaArenaFit
{
    static constexpr int32 Slots=3;
    EAquilaArenaTurret Mount[Slots]={EAquilaArenaTurret::Pulse,EAquilaArenaTurret::Pulse,EAquilaArenaTurret::Empty};
    bool bShieldPlus=false, bHullPlus=false;
    int32 Armor=8;
    double Shield() const { return FAquilaFighter::FullShield+(bShieldPlus ? 6. : 0.); }
    double Hull() const { return FAquilaFighter::FullHull+(bHullPlus ? 10. : 0.); }
};

struct FAquilaArenaLoadout
{
    FAquilaArenaFit Side[2];
    static FAquilaArenaLoadout Original()
    {
        FAquilaArenaLoadout Stock;
        for (auto& Fit : Stock.Side)
        {
            Fit.Armor=0;
            for (auto& Mount : Fit.Mount) Mount=EAquilaArenaTurret::Empty;
        }
        return Stock;
    }
};

struct FAquilaArenaMount
{
    FVector Base=FVector::ZeroVector; // Local fighter metres, including during a bank.
    FVector Aim=FVector::ForwardVector;
    int32 TrackedFighter=INDEX_NONE; // Opposing wing slot, read by spectators only.
    double Next=0., Last=-100., DisabledAt=-1.;
    bool Online() const { return DisabledAt<0.; }
    int32 Shots=0, Hits=0;
    static constexpr int32 Pulses=36;
};

struct FAquilaPulseTrail
{
    FVector From, To;
    double At;
    int32 Side;
    static constexpr double Life=.14;
};

// A single sortie per pilot. No carrier simulation, berth service or campaign state.
struct FAquilaFighterArena
{
    explicit FAquilaFighterArena(bool Swap=false,FAquilaArenaLoadout Equipment={});
    void Advance(double Seconds);
    const FAquilaFighter& Pilot(int32 Side) const { return Wings[Side].Fighters[0]; }
    bool Engaged() const;
    using FTargets=TArray<int32,TInlineAllocator<1+FAquilaArenaFit::Slots>>;
    FTargets SpectatorTargets(int32 Side,int32 Slot=INDEX_NONE) const;
    int32 NextSpectatorTarget(int32 Side,int32 Slot,int32 Current) const;
    FString Result() const;
    int32 PulseShots(int32 Side) const;
    int32 PulseHits(int32 Side) const;
    void Strike(int32 Side,const FAquilaFighterContact& Hit,double Damage);

    FAquilaArenaLoadout Loadout;
    FAquilaArenaMount Mounts[2][FAquilaArenaFit::Slots];
    double Armor[2]={};
    double Thrust[2]={};
    int32 Passes[2]={};
    double CoastUntil[2]={};
    static constexpr double MaxAcceleration=85.;
    static constexpr double PulseRange=670.;
    static constexpr double RippleSeconds=1.35;
    // Retain local breach sites on the intact hull until the duel restarts.
    TArray<FAquilaFighterImpact> Scars[2];
    int32 ShieldHits[2]={}, ArmorHits[2]={}, HullHits[2]={};
    FAquilaCarrierStores Wings[2];
    TArray<FAquilaRound> Rounds;
    TArray<FAquilaPulseTrail> PulseTrails;
    // Short overview trails sampled in simulation time, independent of camera and frame rate.
    static constexpr int32 TrailCount=14;
    FVector Trail[2][TrailCount];
    double Time=0., FinishedAt=-1.;
    double Unit=1.;
    bool bSwap=false;
    static constexpr double Limit=90.;
private:
    void Step();
    void Fly(int32 Side);
    void UpdateMounts(int32 Side,const FVector& Mark,double Distance);
    bool HasPulses(int32 Side) const;
    FVector FlightVelocity(int32 Side);
    double Remainder=0.;
    uint64 NextId=0;
    int32 TrailStep=0;
};
