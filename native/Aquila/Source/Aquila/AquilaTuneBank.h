#pragma once
#include "AquilaTune.h"

#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
class FJsonObject;
namespace AquilaTune
{
    struct FRow
    {
        const TCHAR *Key,*Group,*Name,*Hint,*Unit;
        float Min,Max,Step,Stock;
        int32 Steps() const { return FMath::RoundToInt((Max-Min)/Step); }
        int32 Home() const { return FMath::RoundToInt((Stock-Min)/Step); }
        float Value(int32 Stop) const { return Stop==Home() ? Stock : Min+Stop*Step; }
        FString Format(float V) const;
    };
    extern const FRow Rows[Count];

    // A bypass keeps the trial value. A global comparison is never saved.
    struct FSetup
    {
        int32 Stop[Count]={};
        bool Bypass[Count]={};
        FSetup();
        bool Same(const FSetup& Other) const;
        TSharedRef<FJsonObject> Write() const;
        bool Read(const FJsonObject& Data);
    };

    struct FBank
    {
        FSetup Current;
        TOptional<FSetup> Slots[3];
        int32 Selected=0;
        bool bStock=false;
        FString Note;
        double NoteEnd=0.;
        float Read(int32 I) const;
        int32 First(int32 I) const;
        int32 End(int32 I) const;
        void Page(int32 Dir);
        void Select(int32 I);
        void Adjust(int32 Stop);
        void Toggle();
        void Reset(bool Group);
        void Slot(int32 I,bool Store);
        void Message(const FString& Line);
        void Open(const FString& Directory);
        bool Flush();
        void Tick();
        bool Locked() const { return File.IsEmpty(); }
    private:
        void Changed();
        bool Decode(const FString& Text);
        FString File,Previous;
        bool bDirty=false;
        double Due=0.;
    };
    FBank& Bank();
}
#endif
