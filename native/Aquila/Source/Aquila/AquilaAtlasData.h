#pragma once

#include "CoreMinimal.h"

// Addresses stay stable across visits. Generate only the sector being inspected.
struct FAquilaAtlasWorld
{
    int32 Galaxy = 0, System = 0, Planet = 0, Danger = 1, Tech = 0;
    int32 Traits[6] = {}; // speed, radius, density, kinetic, explosive, shield
    FString Name, Resource, Weapon, Hull, Terrain;
    // Salt Reach is the prototype colony on each ocean world.
    bool HasColony() const { return (System+Planet)%6==1; }
    // A visiting delegation at the mine, not ownership of a galaxy.
    bool LinkedEnvoy() const { return (Galaxy+(System+Planet)/6)%2==0; }
    int32 OrePerTrip=3;
    float MiningSpeed=380.f;
    FLinearColor Surface=FLinearColor::White;
    FLinearColor Hue = FLinearColor::White;
};

namespace AquilaAtlas
{
    constexpr int32 Galaxies = 2048;
    constexpr int32 Sectors = 1024;
    constexpr int32 Stars = 1024;
    constexpr int32 Planets = 6;
    FAquilaAtlasWorld Describe(int32 Galaxy, int32 System = 0, int32 Planet = 0);
    FString Region(int32 Galaxy);
    FString StarName(int32 Galaxy, int32 System);
    int32 Risk(int32 Galaxy, int32 System);
    int32 Match(const FAquilaAtlasWorld& Site, const int32 (&Filters)[6]);
}
