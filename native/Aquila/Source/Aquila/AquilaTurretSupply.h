#pragma once

#include "CoreMinimal.h"

enum class EAquilaTwinAim : uint8 { Barrel, Casing, Power };
enum class EAquilaReceiverContact : uint8 { None, Casing, Power };

namespace AquilaReceiver
{
    // Head-local geometry shared by the fitted game piece and its inspection cutaway.
    inline const FVector PowerAt(-24.,10.,-5.), PowerSize(13.,9.,12.), EmptyAt(-34.,2.,-4.);
}

struct FAquilaReceiverDamage
{
    double PowerLostAt=-1.; // Presence of the record means the casing is open.
};

// One fixed twin fitting in the independent simulator exercise. One token is one game round.
struct FAquilaTurretSupply
{
    static constexpr double DeliverySeconds = .7;
    explicit FAquilaTurretSupply(int32 InMount = 0) : Mount(InMount) {}

    int32 Mount;
    int32 Reserve = 12;
    bool Loaded[2] = {true, true};
    bool BarrelWorks[2] = {true, true};
    bool ClearBore[2] = {true, true}; // Fixed presentation mount on the selected trial carrier.
    FVector2D BarrelBreakTimes{-1.,-1.};
    void BreakBarrel(int32 Barrel,double Time)
    {
        if (BarrelWorks[Barrel]) BarrelBreakTimes[Barrel]=Time;
        BarrelWorks[Barrel]=false;
    }
    bool bPower = true;
    bool bFeed = true;
    bool bLoader = true;
    int32 Destination = INDEX_NONE;
    double Progress = 0;
    int32 Fired[2] = {};
    int32 Delivered = 0;
    int32 Spilled = 0;

    void Advance(double Seconds);
    int32 AvailableBarrel(int32 Preferred) const;
    void UseRound(int32 Barrel);
    void SpillLocalRounds();
};
