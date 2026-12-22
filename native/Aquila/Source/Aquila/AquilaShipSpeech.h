#pragma once
#include "CoreMinimal.h"

namespace AquilaShipSpeech
{
    struct FClip
    {
        TArray<uint8> PCM;
        int32 SampleRate = 0;
        int32 Channels = 0;

        double Duration() const
        {
            return PCM.IsEmpty() ? 0. : double(PCM.Num()) / (sizeof(int16) * Channels * SampleRate);
        }
    };

    // Called off the game thread. A missing recording uses the local Windows voice.
    FClip Render(const FString& Line, bool bGlacier);
    // Off-thread speech for local characters without a carrier performance.
    FClip LocalVoice(const FString& Line, bool Male, int32 Rate);
}
