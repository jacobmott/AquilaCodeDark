#pragma once
#include "AquilaCarrierStores.h"

struct FAquilaDuelLoadout;

// Trial stock follows the series, even when the winner changes. One part set per side.
struct FAquilaShopStock
{
    int32 Duel=1;
    int32 PartsMask=3;
    FGuid Winner; // An optional link to this hull's history, never a ship class or a berth.
};

// The winner carries vacancies into the next duel. Internal slot indices start at zero.
struct FAquilaDuelWing
{
    bool bGlacier=false;
    TArray<FAquilaFighter> Slots;
    static bool HasWinner(const FAquilaCampaign& C);
    static bool Recovered(const FAquilaCampaign& C);
    static FString File(const FString& Directory,bool Glacier);
    static TOptional<FAquilaDuelWing> Load(const FString& Directory,bool Glacier);
    static TOptional<FAquilaDuelWing> Save(const FString& Directory,const FAquilaCampaign& C,
        FAquilaShopStock Stock={},bool Visit=false);

    FAquilaShopStock Supply;
    static constexpr double DeliverySeconds=26.;
    bool bShop=false;
    TArray<int32> EmptyMounts;
    int32 MountJob=INDEX_NONE;
    int32 Job=INDEX_NONE;
    double Work=0.;
    bool HasParts() const { return (Supply.PartsMask & (1<<int32(bGlacier)))!=0; }
    int32 Vacancy() const;
    bool HasOrder() const { return Job!=INDEX_NONE || MountJob!=INDEX_NONE; }
    bool InProgress() const { return HasOrder() && Work<DeliverySeconds; }
    bool CanOrder(bool Turret) const;
    bool Order(const FString& Directory,bool Turret=false);
    bool AdvanceJob(const FString& Directory,double Seconds,bool Flush=false);
    bool SetShop(const FString& Directory,bool Visit);

    const TCHAR* Carrier() const { return bGlacier ? TEXT("Glacier Tongue") : TEXT("Delta Tree"); }
    int32 Count() const;
    int32 Mask() const;
    void Fit(FAquilaDuelLoadout& Loadout) const;
    // The flight clock stays at zero until the deck has finished servicing every occupied berth.
    enum class EPhase { Inspect, Repair, Rearm, Ready, Depart };
    double Age=0.;
    double RepairTime() const;
    double RearmTime() const;
    EPhase Phase() const;
    void Service(FAquilaCampaign& C,double Elapsed);
private:
    bool Write(const FString& Directory) const;
};
