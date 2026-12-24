#include "AquilaTune.h"
#include "AquilaTuneBank.h"

#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Windows/WindowsHWrapper.h"

namespace AquilaTune
{
#define AQ_DIAL(Id, Group, Name, Hint, Unit, Min, Max, Step, Stock) \
    {TEXT(#Id),TEXT(Group),TEXT(Name),TEXT(Hint),TEXT(Unit),float(Min),float(Max),float(Step),float(Stock)},
const FRow Rows[Count]={
#include "AquilaTuneRows.inl"
};
#undef AQ_DIAL

FString FRow::Format(float V) const
{
    const FString N=FMath::IsNearlyEqual(V,float(FMath::RoundToInt(V))) ?
        FString::FromInt(FMath::RoundToInt(V)) : FString::Printf(TEXT("%.1f"),V);
    return N+(Unit[0]=='%' ? TEXT("") : TEXT(" "))+Unit;
}

FSetup::FSetup()
{
    for (int32 I=0;I<Count;++I) Stop[I]=Rows[I].Home();
}

bool FSetup::Same(const FSetup& Other) const
{
    for (int32 I=0;I<Count;++I)
        if (Stop[I]!=Other.Stop[I] || Bypass[I]!=Other.Bypass[I]) return false;
    return true;
}

TSharedRef<FJsonObject> FSetup::Write() const
{
    auto Data=MakeShared<FJsonObject>();
    auto Disabled=MakeShared<FJsonObject>();
    for (int32 I=0;I<Count;++I)
    {
        Data->SetNumberField(Rows[I].Key,Rows[I].Value(Stop[I]));
        Disabled->SetBoolField(Rows[I].Key,Bypass[I]);
    }
    Data->SetObjectField(TEXT("bypass"),Disabled);
    return Data;
}

bool FSetup::Read(const FJsonObject& Data)
{
    const TSharedPtr<FJsonObject>* Disabled=nullptr;
    if (!Data.TryGetObjectField(TEXT("bypass"),Disabled) || !Disabled || !Disabled->IsValid() ||
        Data.Values.Num()!=(*Disabled)->Values.Num()+1) return false;
    // Accept exactly the 50-row and 51-row predecessors by key. A partial
    // setting (value without bypass, or vice versa) is never a missing row.
    auto Absent=[&](EDial Id){ return !Data.HasField(Rows[Id].Key) && !(*Disabled)->HasField(Rows[Id].Key); };
    const bool PreFlight=Absent(PortFlyby);
    const bool PreWeld=PreFlight && Absent(PortWeld);
    if (Data.Values.Num()!=Count+1-int32(PreFlight)-int32(PreWeld)) return false;
    for (int32 I=0;I<Count;++I)
    {
        const FRow& R=Rows[I];
        if ((PreWeld && I==PortWeld) || (PreFlight && I==PortFlyby)) { Stop[I]=R.Home(); Bypass[I]=false; continue; }
        double Number;
        if (!Data.HasTypedField(R.Key,EJson::Number) || !Data.TryGetNumberField(R.Key,Number) ||
            !FMath::IsFinite(Number) || Number<R.Min || Number>R.Max ||
            !(*Disabled)->HasTypedField(R.Key,EJson::Boolean) ||
            !(*Disabled)->TryGetBoolField(R.Key,Bypass[I])) return false;
        Stop[I]=FMath::RoundToInt32((Number-R.Min)/R.Step);
        if (!FMath::IsNearlyEqual(Number,double(R.Value(Stop[I])),.00001)) return false;
    }
    return true;
}

// Only the local Windows player and the isolated tour activate a bank.
// The same preferences follow the player through map changes.
FBank& Bank()
{
    static FBank Local;
    return Local;
}

float Get(EDial Id) { return Bank().Read(Id); }
float FBank::Read(int32 I) const
{
    return bStock || Current.Bypass[I] ? Rows[I].Stock : Rows[I].Value(Current.Stop[I]);
}

int32 FBank::First(int32 I) const
{
    while(I>0 && FCString::Strcmp(Rows[I-1].Group,Rows[I].Group)==0) --I;
    return I;
}

int32 FBank::End(int32 I) const
{
    while(I+1<Count && FCString::Strcmp(Rows[I+1].Group,Rows[I].Group)==0) ++I;
    return I+1;
}

void FBank::Select(int32 I)
{
    Selected=FMath::Clamp(I,0,int32(Count)-1);
    Note.Reset();
}

void FBank::Page(int32 Dir)
{
    Select(Dir>0 ? End(Selected)%Count : First((First(Selected)+Count-1)%Count));
}

void FBank::Message(const FString& Line)
{
    Note=Line;
    NoteEnd=FPlatformTime::Seconds()+2.8;
}

void FBank::Changed()
{
    bStock=false;
    Note.Reset();
    bDirty=true;
    Due=FPlatformTime::Seconds()+.4;
}

void FBank::Adjust(int32 Stop)
{
    Current.Stop[Selected]=FMath::Clamp(Stop,0,Rows[Selected].Steps());
    Current.Bypass[Selected]=false;
    Changed();
}

void FBank::Toggle()
{
    Current.Bypass[Selected]=!Current.Bypass[Selected];
    Changed();
}

void FBank::Reset(bool Group)
{
    const int32 From=Group ? First(Selected) : Selected;
    const int32 To=Group ? End(Selected) : Selected+1;
    for (int32 I=From;I<To;++I)
    {
        Current.Stop[I]=Rows[I].Home();
        Current.Bypass[I]=false;
    }
    Changed();
    Message(Group ? TEXT("Group reset") : TEXT("Dial reset"));
}

void FBank::Slot(int32 I,bool Store)
{
    if (I<0 || I>=3) return;
    if (Store)
    {
        const auto Before=Slots[I];
        Slots[I]=Current;
        Changed();
        if (!Flush()) { Slots[I]=Before; return; }
        Message(FString::Printf(TEXT("Saved setup %d"),I+1));
    }
    else if (Slots[I])
    {
        Current=Slots[I].GetValue();
        Changed();
        Message(FString::Printf(TEXT("Loaded setup %d"),I+1));
    }
    else Message(TEXT("Empty. Hold Shift and select to save."));
}

bool FBank::Decode(const FString& Text)
{
    TSharedPtr<FJsonObject> Doc;
    double Schema=0.;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Doc) || !Doc ||
        !Doc->HasTypedField(TEXT("schema"),EJson::Number) || !Doc->TryGetNumberField(TEXT("schema"),Schema) || Schema!=1.) return false;
    int32 Fields=1;
    for (int32 I=-1;I<3;++I)
    {
        const FString Name=I<0 ? TEXT("current") : FString::FromInt(I+1);
        if (I>=0 && !Doc->HasField(Name)) continue;
        const TSharedPtr<FJsonObject>* Data=nullptr;
        FSetup Value;
        if (!Doc->TryGetObjectField(Name,Data) || !Data || !Data->IsValid() || !Value.Read(**Data)) return false;
        if (I<0) Current=Value;
        else Slots[I]=Value;
        ++Fields;
    }
    return Doc->Values.Num()==Fields;
}

static bool LoadFile(const FString& Path,FString& Data)
{
    const int64 N=IFileManager::Get().FileSize(*Path);
    return N>0 && N<=65536 && FFileHelper::LoadFileToString(Data,*Path);
}

void FBank::Open(const FString& Directory)
{
    *this=FBank();
    if (Directory.IsEmpty()) return;
    const FString Path=Directory/TEXT("game-dials.json");
    if (IFileManager::Get().FileExists(*Path) && (!LoadFile(Path,Previous) || !Decode(Previous)))
    {
        *this=FBank();
        return;
    }
    File=Path;
}

bool FBank::Flush()
{
    if (!bDirty) return true;
    bDirty=false;
    auto Fail=[&]()
    {
        File.Reset();
        Message(TEXT("Session only. Old file preserved."));
        return false;
    };
    if (Locked()) return Fail();
    auto Doc=MakeShared<FJsonObject>();
    Doc->SetNumberField(TEXT("schema"),1);
    Doc->SetObjectField(TEXT("current"),Current.Write());
    for (int32 I=0;I<3;++I) if (Slots[I]) Doc->SetObjectField(FString::FromInt(I+1),Slots[I]->Write());
    FString Json;
    if (!FJsonSerializer::Serialize(Doc,TJsonWriterFactory<>::Create(&Json))) return Fail();
    auto& Files=IFileManager::Get();
    if (!Files.MakeDirectory(*FPaths::GetPath(File),true)) return Fail();
    FString Existing;
    if ((Files.FileExists(*File) && !LoadFile(File,Existing)) ||
        !Existing.Equals(Previous,ESearchCase::CaseSensitive)) return Fail();
    if (Json.Equals(Previous,ESearchCase::CaseSensitive)) return true;
    const FString Temp=File+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".pending");
    if (!FFileHelper::SaveStringToFile(Json,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
        &Files,FILEWRITE_NoReplaceExisting) ||
        !::MoveFileExW(*Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp),
            *Files.ConvertToAbsolutePathForExternalAppForWrite(*File),
            MOVEFILE_WRITE_THROUGH | (Previous.IsEmpty() ? 0 : MOVEFILE_REPLACE_EXISTING)))
    {
        Files.Delete(*Temp,false,false,true);
        return Fail();
    }
    Previous=MoveTemp(Json);
    return true;
}

void FBank::Tick()
{
    if (bDirty && FPlatformTime::Seconds()>=Due) Flush();
    if (!Note.IsEmpty() && FPlatformTime::Seconds()>=NoteEnd) Note.Reset();
}
}
#else
float AquilaTune::Get(EDial Id)
{
#define AQ_DIAL(Id, Group, Name, Hint, Unit, Min, Max, Step, Stock) float(Stock),
    static constexpr float Defaults[]={
#include "AquilaTuneRows.inl"
    };
#undef AQ_DIAL
    return Defaults[Id];
}
#endif
