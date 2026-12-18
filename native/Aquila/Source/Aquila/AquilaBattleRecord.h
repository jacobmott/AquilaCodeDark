#pragma once

#include "AquilaFighterArena.h"

// One autonomous duel, referenced by both ships. Camera choices never affect the recipe.
struct FAquilaBattleRecord
{
    FGuid Id;
    FGuid Ship[2];
    FDateTime Date; // UTC
    bool bArena=false, bSwap=false;
    FAquilaArenaLoadout Fighters;
    FAquilaDuelLoadout Carriers;
    int32 Vacant[2]={}; // Per-carrier bitset of empty berths after service.
    int32 Ticks=0; // 120 Hz
    uint8 Lost=0; // One bit per destroyed ship.
    uint32 Checksum=0; // Reconstructed battle outcome, separate from file integrity.

    bool Write(const FString& Directory) const;
    static TOptional<FAquilaBattleRecord> Read(const FString& File);
    // New battles share append-only files. List also accepts the original loose recipes.
    bool Append(const FString& Directory) const;
    static void List(const FString& Directory,TArray<FAquilaBattleRecord>& History,int32& Unreadable);
    void Begin(FAquilaCampaign& C) const;
};
