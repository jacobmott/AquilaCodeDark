#pragma once

#include "CoreMinimal.h"

struct FAquilaBattleRecord;

// Stock and the last reveal use [grade][resource]. A sealed box has only a grade.
struct FAquilaCargo
{
    static constexpr int32 Tiers=6, Types=6;
    static const TCHAR* Resource(int32 Type);
    static const TCHAR* Grade(int32 Tier);

    int32 Boxes[Tiers]={};
    int32 Stock[Tiers][Types]={};
    int32 LastTier=INDEX_NONE;
    int32 LastType[Tiers]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
    int32 LastAmount[Tiers]={};
    bool bSuit=false;
    int32 Job=INDEX_NONE;
    double Remaining=0., Duration=0.;
    TSet<FGuid> Recovered;

    bool Load(const FString& Directory);
    bool Save() const;
    bool Dispatch(int32 Source,FGuid Wreck=FGuid());
    // Atlas sites and the Treasure Room draw from the same one-use battle IDs.
    int32 NextSite(const TArray<FAquilaBattleRecord>& History) const;
    bool ClaimSite(FGuid WreckId);
    bool Deposit(const int32 (&Delivered)[Tiers],FGuid Receipt=FGuid());
    bool Advance(double Seconds);
    bool Open(int32 Tier);
    bool FitSuit();
    enum ERobot { Scout, Hauler, RobotCount };
    bool HasRobot(int32 Slot) const { return Slot>=0 && Slot<RobotCount && (Robots&(1u<<Slot)); }
    bool FinishRobot(int32 Slot);
    int32 Total() const;

private:
    FString Folder;
    uint8 Robots=0;
    int32 Seed=0;
    int32 Delivery=INDEX_NONE;
    mutable uint32 Revision=0, Checksum=0;
    bool Valid() const;
    bool Commit(FAquilaCargo& Next);
    static bool Serialize(FArchive& Ar,FAquilaCargo& State);
    static bool ReadSlot(const FString& File,FAquilaCargo& State);
};
