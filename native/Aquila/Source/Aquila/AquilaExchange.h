#pragma once

#include "CoreMinimal.h"
#include "Async/Future.h"

// One exchange has two turns and one audio clock. No UObject crosses to the speech worker.
struct FAquilaExchange
{
    struct FMix
    {
        static constexpr int32 Rate=22050;
        TArray<int16> Stereo;
        double Reply=0.;
        double Length() const { return double(Stereo.Num())/(Rate*2); }
        double Energy(double At) const;
    };
    TFuture<FMix> Pending;
    FMix Sound;
    double Elapsed=0.;
    bool bStarted=false;
    bool bDelegateFirst=false;
    void Start(const FString& First,const FString& Answer,bool Linked,bool Incoming=false);
    bool Finished() const { return bStarted && Elapsed>=Sound.Length()+.1; }
};
