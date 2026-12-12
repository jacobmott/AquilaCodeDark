#include "AquilaCarrierProtection.h"
#include "AquilaSimulation.h"

namespace AquilaArmorSections
{
EAquilaHullSide FromContact(FVector Point)
{
    if (Point.IsNearlyZero()) return EAquilaHullSide::None;
    // Compare fractions of the long keel and narrow beam in the ship's own frame.
    if (FMath::Abs(Point.Y) > .32 * FMath::Abs(Point.X))
        return Point.Y < 0. ? EAquilaHullSide::Port : EAquilaHullSide::Starboard;
    return Point.X < 0. ? EAquilaHullSide::Stern : EAquilaHullSide::Bow;
}

FVector Axis(EAquilaHullSide Side)
{
    switch (Side)
    {
    case EAquilaHullSide::Bow: return FVector::ForwardVector;
    case EAquilaHullSide::Stern: return -FVector::ForwardVector;
    case EAquilaHullSide::Port: return -FVector::RightVector;
    case EAquilaHullSide::Starboard: return FVector::RightVector;
    default: return FVector::ZeroVector;
    }
}

const TCHAR* Name(EAquilaHullSide Side)
{
    switch (Side)
    {
    case EAquilaHullSide::Bow: return TEXT("bow");
    case EAquilaHullSide::Stern: return TEXT("stern");
    case EAquilaHullSide::Port: return TEXT("port");
    case EAquilaHullSide::Starboard: return TEXT("starboard");
    default: return TEXT("none");
    }
}
}

namespace
{
constexpr double ExtraBelt = 140.;
constexpr double ReservePlate = 210.; // Each carrier has two replacements for worn sections.
constexpr double StructurePerHullPercent = 3.;

double BasePlate(EAquilaHullSide Side)
{
    if (Side == EAquilaHullSide::Bow) return 95.;
    if (Side == EAquilaHullSide::Stern) return 55.;
    return 80.;
}
}

double FAquilaCarrierProtection::PlateLeft(const FAquilaShipLoadout& Fit, EAquilaHullSide Side) const
{
    if (Fit.Armor == EAquilaArmor::BareHull || Side == EAquilaHullSide::None) return 0.;
    const double Base = FMath::Max(0., BasePlate(Side) - PlateWear[int32(Side) - 1]);
    return Base + ReserveLeft[int32(Side)-1] + (Fit.ReinforcedSide == Side ? FMath::Max(0., ExtraBelt - BeltWear) : 0.);
}

bool FAquilaCarrierProtection::DeployPlate(const FAquilaShipLoadout& Fit,EAquilaHullSide Side,double Now)
{
    if (!Fit.bReservePlates || Fit.Armor==EAquilaArmor::BareHull || Side==EAquilaHullSide::None ||
        PlatesUsed>=SpareCount || Now-LastPlateAt<8.) return false;
    const int32 Index=int32(Side)-1;
    if (ReserveLeft[Index]>0. || PlateLeft(Fit,Side)>BasePlate(Side)*.55) return false;
    ReserveLeft[Index]=ReservePlate;
    ++PlatesUsed;
    LastPlateSide=Side;
    LastPlateAt=Now;
    return true;
}

const TCHAR* FAquilaCarrierProtection::BeltCondition() const
{
    if (BeltWear>=ExtraBelt) return TEXT("spent");
    return BeltWear>0. ? TEXT("worn") : TEXT("intact");
}

double FAquilaCarrierProtection::ResolveHullHit(const FAquilaShipLoadout& Fit, EAquilaHullSide Side, double Damage,
    double MaterialMultiplier, bool bExposedFitting)
{
    // A hit on an exposed turret can still break its actual barrel or receiver.
    if (!bExposedFitting && Damage > 0. && Fit.Armor != EAquilaArmor::BareHull && Side != EAquilaHullSide::None)
    {
        double& Reserve=ReserveLeft[int32(Side)-1];
        const double Caught=FMath::Min(Reserve,Damage*.90);
        Reserve-=Caught;
        Damage-=Caught;
        if (Fit.ReinforcedSide == Side)
        {
            const double Absorbed = FMath::Min(FMath::Max(0., ExtraBelt - BeltWear), .85 * Damage);
            BeltWear += Absorbed;
            Damage -= Absorbed;
        }
        double& Wear = PlateWear[int32(Side) - 1];
        const double Absorbed = FMath::Min(FMath::Max(0., BasePlate(Side) - Wear), Damage * (1. - .35 * MaterialMultiplier));
        Wear += Absorbed;
        Damage -= Absorbed;
    }
    return Damage / StructurePerHullPercent;
}

EAquilaHullSide FAquilaCarrierProtection::CoverFor(const FAquilaShipLoadout& Fit, EAquilaHullSide Damaged, FVector LocalBearing) const
{
    EAquilaHullSide Best = EAquilaHullSide::None;
    double BestPlate = 0., BestAlignment = -2.;
    for (const auto Side : AquilaArmorSections::Sides)
    {
        if (Side == Damaged) continue;
        const double Plate = PlateLeft(Fit, Side);
        const double Alignment = AquilaArmorSections::Axis(Side) | LocalBearing;
        if (Plate > 0. && (Plate > BestPlate || (FMath::IsNearlyEqual(Plate, BestPlate) && Alignment > BestAlignment)))
        {
            Best = Side;
            BestPlate = Plate;
            BestAlignment = Alignment;
        }
    }
    return Best;
}

void FAquilaCarrierProtection::Recharge(const FAquilaShipLoadout& Fit, double Now, double Seconds, double& Shield)
{
    if (!Fit.bShield || !Fit.bShieldRecharger || Shield >= 100.) { Charging = 0.; return; }
    // The generator banks a visible pulse. A lull in shield impacts lets it refill faster.
    Charging += Seconds * (Now - LastShieldPressure >= 4. ? 3. : 1.25);
    if (Charging >= PulseSize)
    {
        Shield = FMath::Min(100., Shield + PulseSize);
        Charging -= PulseSize;
        LastPulse = Now;
    }
}
