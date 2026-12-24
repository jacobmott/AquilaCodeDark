#pragma once
#include "CoreMinimal.h"

#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING

struct FAquilaPracticeTuning;
class FJsonObject;

// Developer controls, independent of the currently running encounter.
struct FAquilaPracticeDials
{
    static constexpr int32 Count=10;
    int32 Selected=0, ActiveSlot=1;
    bool bAuto=true;

    FAquilaPracticeDials();
    void Load(const FString& Directory);
    bool Remember();
    bool SaveSlot(int32 Slot);
    bool Use(int32 Slot);
    bool Has(int32 Slot) const;
    void Reset();
    void Toggle();
    void Turn(int32 Steps);
    bool SetFraction(float Position);
    void Apply(FAquilaPracticeTuning& Out) const;
    int32 DelayTicks() const;
    FString Name(int32 I) const;
    FString Value(int32 I) const;
    FString Hint(int32 I) const;
    bool Bypassed(int32 I) const;
    float Fraction(int32 I) const;

private:
    struct FControls
    {
        int32 Values[Count]={};
        bool Bypass[Count]={};
        bool Read(const FJsonObject& Row,bool& Auto);
        TSharedRef<FJsonObject> Write(bool Auto) const;
    };
    struct FPersonal
    {
        FControls Controls;
        bool bAuto=true;
    };
    FControls Current;
    TOptional<FPersonal> Personal[3];
    FString File, LastRead;
    int32 Effective(int32 I) const;
    bool Decode(const FString& Json);
};

#endif
