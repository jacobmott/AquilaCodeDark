#pragma once
#include "CoreMinimal.h"

struct FAquilaShipLoadout;
enum class EAquilaHullSide : uint8 { None, Bow, Starboard, Stern, Port };

namespace AquilaArmorSections
{
    inline constexpr EAquilaHullSide Sides[] = {EAquilaHullSide::Bow, EAquilaHullSide::Starboard,
        EAquilaHullSide::Stern, EAquilaHullSide::Port};
    EAquilaHullSide FromContact(FVector Local);
    FVector Axis(EAquilaHullSide Side);
    const TCHAR* Name(EAquilaHullSide Side);
}

// Wear belongs to the section that was struck. The extra belt carries its own wear if refitted.
struct FAquilaCarrierProtection
{
    double PlateWear[4] = {};
    double BeltWear = 0.;
    double Charging = 0.;
    double LastShieldPressure = -100.;
    double LastPulse = -100.;
    double RemovedEmitterCharge = 100.;
    static constexpr int32 SpareCount=2;
    double ReserveLeft[4]={};
    FVector ReserveContact[4]={}, ReserveDirection[4]={};
    double DeployedAt[4]={-100.,-100.,-100.,-100.};
    int32 PlatesUsed=0;
    EAquilaHullSide LastPlateSide=EAquilaHullSide::None;
    double LastPlateAt=-100.;
    bool DeployPlate(const FAquilaShipLoadout& Fit,EAquilaHullSide Side,double Now);
    static constexpr double PulseSize = 20.;

    double PlateLeft(const FAquilaShipLoadout& Fit, EAquilaHullSide Side) const;
    const TCHAR* BeltCondition() const;
    double ResolveHullHit(const FAquilaShipLoadout& Fit, EAquilaHullSide Side, double Damage,
        double MaterialMultiplier, bool bExposedFitting);
    EAquilaHullSide CoverFor(const FAquilaShipLoadout& Fit, EAquilaHullSide Damaged, FVector LocalBearing) const;
    void Recharge(const FAquilaShipLoadout& Fit, double Now, double Seconds, double& Shield);
};
