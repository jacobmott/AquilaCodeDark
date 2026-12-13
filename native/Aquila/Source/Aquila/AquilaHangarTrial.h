#pragma once
#include "AquilaSimulation.h"

// Opt-in simulator scenario. The checkpoint is a pair of berths, never a campaign revision.
enum class EAquilaHangarStage : uint8 { First, Return, Saved, Reloaded, Repair, Rearm, Ready, Second, Complete, Failed };

struct FAquilaHangarTrial
{
    EAquilaHangarStage Stage=EAquilaHangarStage::First;
    bool bGlacier=false;
    int32 Survivor=INDEX_NONE;
    double Age=0.;
    FString Checkpoint, Failure;
    const TCHAR* Carrier() const { return bGlacier ? TEXT("Glacier Tongue") : TEXT("Delta Tree"); }
    bool InBay() const { return Stage>=EAquilaHangarStage::Saved && Stage<=EAquilaHangarStage::Ready; }
    const FAquilaCarrierStores& Wing(const FAquilaCampaign& C) const;
    void Start(FAquilaCampaign& C,bool Glacier,const FString& Directory,bool Reload);
    void Advance(FAquilaCampaign& C,double Seconds,FAquilaPhasePaths* Paths=nullptr);
    void Fail(const TCHAR* Reason);

private:
    double DamagedHull=0.;
    int32 GunsLeft=0, GuidedLeft=0;
    void Enter(EAquilaHangarStage Next,const FAquilaCampaign& C);
    bool Save(const FAquilaCampaign& C) const;
    bool Reload(FAquilaCampaign& C);
};
