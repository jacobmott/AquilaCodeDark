#pragma once

#include "AquilaAtlasData.h"

// Stable save indices. Pine also covers timber harvested before species were tracked.
namespace AquilaWood
{
    constexpr int32 Count=5;
    inline const TCHAR* Name(int32 Kind)
    {
        static const TCHAR* const Names[Count]={TEXT("Pine"),TEXT("Cedar"),TEXT("Redwood"),
            TEXT("Silverwood"),TEXT("Starwood")};
        return Names[FMath::Clamp(Kind,0,Count-1)];
    }

    inline double Area(int32 Danger)
    {
        constexpr double Scale[]={1.,1.5,2.,3.,4.};
        return Scale[FMath::Clamp(Danger,1,5)-1];
    }

    inline int32 PrimeChance(int32 Danger)
    {
        return Danger<=1 ? 0 : 35+10*(FMath::Min(Danger,5)-2);
    }

    int32 Kind(const FAquilaAtlasWorld& World);

    // The site selects scenery. The recovered haul has its own sealed roll.
    inline int32 RareChance(int32 Danger)
    {
        return Danger<=1 ? 10 : PrimeChance(Danger);
    }

    // Larger hulls can land heavier guard armor with the forestry module.
    inline int32 GuardArmor(int32 Danger,int32 Tier)
    {
        constexpr int32 Percent[]={0,5,15,20};
        return Danger>1 ? Percent[FMath::Clamp(Tier,0,3)] : 0;
    }

    inline FString Protection(const FAquilaAtlasWorld& World,int32 Tier)
    {
        const int32 Extra=GuardArmor(World.Danger,Tier);
        if (Extra) return FString::Printf(TEXT("\nForest guard health +%d%%"),Extra);
        return World.Danger>2 ? FString(TEXT("\nLarger ships armor forest guards.")) : FString();
    }

    inline FString Survey(const FAquilaAtlasWorld& World)
    {
        return FString::Printf(TEXT("Forest  /  %.1fx  /  Sealed timber"),Area(World.Danger));
    }
}
