#pragma once

#include "CoreMinimal.h"
#include "AquilaHullLayout.h"
#include "AquilaCarrierProtection.h"
#include "AquilaCarrierStores.h"

struct FAquilaCampaign;
struct FAquilaImpact;

struct FAquilaEnginePort
{
    FVector Mount;       // Same local hull coordinates used to draw the nozzle.
    FVector Direction;   // Force on the hull. Exhaust travels the other way.
    double Acceleration; // Full thrust divided by game hull mass, m/s².
    double Radius;
};

struct FAquilaHelmDemand
{
    double Ahead = 0, Sideways = 0, Turn = 0;
};

struct FAquilaDrive
{
    static constexpr int32 MaxPorts = 13;
    FVector Velocity = FVector::ZeroVector;
    double YawRate = 0; // Radians per second.
    double Output[MaxPorts] = {};
    uint32 DisabledPorts = 0;
    bool bPowered = true;

    static TConstArrayView<FAquilaEnginePort> Ports(bool bGlacier);
    void Step(bool bGlacier, const FAquilaHelmDemand& Demand, double Dt, FVector& Position, double& Yaw);
};

enum class EAquilaHelmIntent : uint8 { KeepRange, ClearView, Shelter, SeekOpening, GiveRoom, Hold, Withdraw, Coast };

struct FAquilaHelmMark
{
    EAquilaHullSide Side=EAquilaHullSide::None;
    int32 Mount=INDEX_NONE;
    double At=-1.;
    bool Recent(double Now,double Lifetime) const { return Side!=EAquilaHullSide::None && Now-At<=Lifetime; }
};

// Encounter observations. A sight report describes an actual attempt against the other ship.
struct FAquilaHelmReports
{
    struct FSight { double At=-1.; bool bClear=false; };
    FSight Guns[AquilaHulls::GunCount];
    FAquilaHelmMark HullHit, ExposedTurret;
    void ObserveHit(const FAquilaCampaign& Campaign, const FAquilaImpact& Hit);
};

struct FAquilaHelmDecision
{
    EAquilaHelmIntent Intent=EAquilaHelmIntent::KeepRange;
    EAquilaHullSide Side=EAquilaHullSide::None;
    EAquilaHullSide PresentedSide=EAquilaHullSide::None;
    int32 Mount=INDEX_NONE;
    int32 Clear=0, Sampled=0;
    double NextReview=0, Since=0;
    FString Description() const;
};

struct FAquilaCarrierFlight
{
    FAquilaDrive Drives[2];
    FAquilaCarrierProtection Protection[2];
    FAquilaCarrierStores Stores[2];
    FAquilaHelmDecision Helms[2];
    double GlacierYaw = UE_DOUBLE_PI;

    FAquilaCarrierFlight(FVector Delta, FVector Glacier);
    FAquilaHelmDemand Steer(const FAquilaCampaign& Campaign,bool bGlacier,bool bManeuver);
};
