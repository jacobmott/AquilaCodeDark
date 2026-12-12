#include "AquilaTurretSupply.h"

int32 FAquilaTurretSupply::AvailableBarrel(int32 Preferred) const
{
    if (!bPower) return INDEX_NONE;
    const int32 First = Preferred % 2;
    for (int32 Barrel : {First, 1 - First})
        if (BarrelWorks[Barrel] && Loaded[Barrel] && ClearBore[Barrel]) return Barrel;
    return INDEX_NONE;
}

void FAquilaTurretSupply::UseRound(int32 Barrel)
{
    check(bPower && BarrelWorks[Barrel] && Loaded[Barrel] && ClearBore[Barrel]);
    Loaded[Barrel] = false;
    ++Fired[Barrel];
}

void FAquilaTurretSupply::Advance(double Seconds)
{
    if (!bFeed || !bPower || !bLoader || Seconds <= 0) return;
    // A delivery remains in the tube when interrupted. Retain it if its original barrel breaks.
    while (Seconds > 0)
    {
        if (Destination == INDEX_NONE)
        {
            if (!Reserve) return;
            if (!Loaded[0] && BarrelWorks[0]) Destination = 0;
            else if (!Loaded[1] && BarrelWorks[1]) Destination = 1;
            else return;
            --Reserve;
        }
        const double Travel = FMath::Min(Seconds, (1. - Progress) * DeliverySeconds);
        Progress += Travel / DeliverySeconds;
        Seconds -= Travel;
        if (Progress < 1. - UE_DOUBLE_SMALL_NUMBER) return;
        if (!BarrelWorks[Destination])
        {
            const int32 Other = 1 - Destination;
            if (!BarrelWorks[Other] || Loaded[Other]) { Progress = 1.; return; }
            Destination = Other;
        }
        Loaded[Destination] = true;
        ++Delivered;
        Destination = INDEX_NONE;
        Progress = 0.;
    }
}

void FAquilaTurretSupply::SpillLocalRounds()
{
    bLoader = false;
    for (bool& Round : Loaded)
    {
        Spilled += int32(Round);
        Round = false;
    }
}
