#pragma once

#include "CoreMinimal.h"

// Separate from the level-three regional gun and the consumable fitting plan.
enum class EAquilaCutterKit : uint8 { Stock, Silk, Ice };

// Packed at the local berth. Only unused stores and fitted pods survive a return.
struct FAquilaRaidFit
{
    int32 Tier=0;
    int32 Gear[5]={1,2,1,1,1}; // fighter stores, turret reloads, shield cells, hull patches, cargo pods
    bool bRefit=false;

    int32 Capacity() const { return 6+Tier*5+4*Gear[4]; }
    int32 Bays() const { return Gear[0]+Gear[1]+Gear[2]+Gear[3]+Gear[4]; }
    int32 Cost() const { return Bays()+Gear[0]; }

    static int32 Price(int32 Index)
    {
        constexpr int32 Prices[]={4,8,16,30};
        return Prices[FMath::Clamp(Index,0,3)];
    }
    static const TCHAR* Name(int32 Index)
    {
        static const TCHAR* Names[]={TEXT("Cutter"),TEXT("Corvette"),TEXT("Frigate"),TEXT("Research battleship")};
        return Names[FMath::Clamp(Index,0,3)];
    }
};
