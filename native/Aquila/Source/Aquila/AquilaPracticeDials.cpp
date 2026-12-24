#include "AquilaPracticeDials.h"

#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
#include "AquilaLanding.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Windows/WindowsHWrapper.h"

namespace AquilaPracticeRows
{
struct FRow
{
    const TCHAR* Key;
    const TCHAR* Label;
    const TCHAR* Watch;
    int32 Baseline, Min, Max, Step;
    bool bSeconds;
    int32 FAquilaPracticeTuning::* Field;
};

// Raw time values are whole combat ticks. Keys survive reordering and relabeling.
using FTuning=FAquilaPracticeTuning;
constexpr FRow Rows[]={
    {TEXT("threat"), TEXT("Guard priority"), TEXT("Watch guards turn toward drones near the pads."), 0,0,300,10,false,&FTuning::Threat},
    {TEXT("fire"), TEXT("Guard fire"), TEXT("Watch the gaps between shots on the road."), 100,25,300,5,false,&FTuning::Fire},
    {TEXT("warning"), TEXT("Gate warning"), TEXT("Watch the gate before the next wave arrives."), 0,0,360,15,true,&FTuning::Warning},
    {TEXT("effects"), TEXT("Impact marks"), TEXT("Watch the point where a shot hits."), 0,0,300,10,false,&FTuning::Effects},
    {TEXT("lift"), TEXT("Climb speed"), TEXT("Watch the ship climb away from incoming fire."), 100,25,300,5,false,&FTuning::LiftSpeed},
    {TEXT("crew"), TEXT("Crew speed"), TEXT("Follow the machines on their second trip."), 100,25,300,5,false,&FTuning::CrewSpeed},
    {TEXT("window"), TEXT("Pickup window"), TEXT("Watch how long the next pickup stays open."), 120,0,300,15,true,&FTuning::Window},
    {TEXT("buffer"), TEXT("Early orders"), TEXT("Try calling a ship before the rack fills."), 0,0,120,3,true,&FTuning::Buffer},
    {TEXT("wave"), TEXT("Wave pace"), TEXT("Watch the time left before the gate opens."), 100,25,300,5,false,&FTuning::WavePace},
    {TEXT("delay"), TEXT("Kestrel delay"), TEXT("Auto only. Watch Kestrel after the second load."), 45,0,240,3,true,nullptr}
};
static_assert(UE_ARRAY_COUNT(Rows)==FAquilaPracticeDials::Count);
constexpr int32 PersonalKeys[]={8,9,0};
static int32 PersonalIndex(int32 Slot)
{
    for (int32 I=0;I<3;++I) if (PersonalKeys[I]==Slot) return I;
    return INDEX_NONE;
}

static bool ReadInt(const FJsonObject& Row,const FString& Key,int32 Min,int32 Max,int32& Out)
{
    double Number;
    if (!Row.HasTypedField(Key,EJson::Number) || !Row.TryGetNumberField(Key,Number) ||
        !FMath::IsFinite(Number) || Number<Min || Number>Max || Number!=int32(Number)) return false;
    Out=int32(Number);
    return true;
}

static bool ReadFileText(const FString& Path,FString& Out)
{
    const int64 Bytes=IFileManager::Get().FileSize(*Path);
    return Bytes>0 && Bytes<=32768 && FFileHelper::LoadFileToString(Out,*Path);
}
}

FAquilaPracticeDials::FAquilaPracticeDials()
{
    Reset();
}

void FAquilaPracticeDials::Reset()
{
    Current={};
    for (int32 I=0;I<Count;++I) Current.Values[I]=AquilaPracticeRows::Rows[I].Baseline;
    bAuto=true;
    ActiveSlot=1;
}

bool FAquilaPracticeDials::Has(int32 Slot) const
{
    const int32 Index=AquilaPracticeRows::PersonalIndex(Slot);
    return Index!=INDEX_NONE ? Personal[Index].IsSet() : Slot>=1 && Slot<=7;
}

bool FAquilaPracticeDials::Use(int32 Slot)
{
    if (!Has(Slot)) return false;
    Reset();
    ActiveSlot=Slot;
    switch (Slot)
    {
        case 1: break;
        case 2: Current.Values[9]=15; break;
        case 3: Current.Values[2]=90; Current.Values[3]=100; break;
        case 4: Current.Values[0]=100; break;
        case 5: Current.Values[5]=135; break;
        case 6: Current.Values[8]=120; break;
        case 7: bAuto=false; Current.Values[7]=30; break;
        default:
        {
            const auto& Saved=Personal[AquilaPracticeRows::PersonalIndex(Slot)].GetValue();
            Current=Saved.Controls;
            bAuto=Saved.bAuto;
            break;
        }
    }
    return true;
}

bool FAquilaPracticeDials::SetFraction(float Position)
{
    if (Selected<0 || Selected>=Count) return false;
    const auto& Row=AquilaPracticeRows::Rows[Selected];
    const int32 Offset=FMath::RoundToInt(FMath::Clamp(Position,0.f,1.f)*(Row.Max-Row.Min)/Row.Step);
    const int32 Steps=Offset-(Current.Values[Selected]-Row.Min)/Row.Step;
    if (!Steps && !Current.Bypass[Selected]) return false;
    Turn(Steps);
    Current.Bypass[Selected]=false;
    ActiveSlot=INDEX_NONE;
    return true;
}

void FAquilaPracticeDials::Turn(int32 Steps)
{
    if (Selected<0 || Selected>=Count || !Steps) return;
    const auto& Row=AquilaPracticeRows::Rows[Selected];
    const int64 Next=int64(Current.Values[Selected])+int64(Steps)*Row.Step;
    Current.Values[Selected]=int32(FMath::Clamp<int64>(Next,Row.Min,Row.Max));
    Current.Bypass[Selected]=false;
    ActiveSlot=INDEX_NONE;
}

void FAquilaPracticeDials::Toggle()
{
    if (Selected<0 || Selected>=Count) return;
    Current.Bypass[Selected]=!Current.Bypass[Selected];
    ActiveSlot=INDEX_NONE;
}

int32 FAquilaPracticeDials::Effective(int32 I) const
{
    return Current.Bypass[I] ? AquilaPracticeRows::Rows[I].Baseline : Current.Values[I];
}

void FAquilaPracticeDials::Apply(FAquilaPracticeTuning& Out) const
{
    // Preserve the active clocks, pending orders and counters during a live edit.
    Out.bActive=true;
    for (int32 I=0;I<Count;++I)
        if (const auto Field=AquilaPracticeRows::Rows[I].Field) Out.*Field=Effective(I);
}

int32 FAquilaPracticeDials::DelayTicks() const { return Effective(9); }
bool FAquilaPracticeDials::Bypassed(int32 I) const { return I>=0 && I<Count && Current.Bypass[I]; }
FString FAquilaPracticeDials::Name(int32 I) const { return I>=0 && I<Count ? AquilaPracticeRows::Rows[I].Label : TEXT(""); }
FString FAquilaPracticeDials::Hint(int32 I) const { return I>=0 && I<Count ? AquilaPracticeRows::Rows[I].Watch : TEXT(""); }

FString FAquilaPracticeDials::Value(int32 I) const
{
    if (I<0 || I>=Count) return {};
    return AquilaPracticeRows::Rows[I].bSeconds ? FString::Printf(TEXT("%.1f s"),Effective(I)/30.)
        : FString::Printf(TEXT("%d%%"),Effective(I));
}

float FAquilaPracticeDials::Fraction(int32 I) const
{
    if (I<0 || I>=Count) return 0.f;
    const auto& Row=AquilaPracticeRows::Rows[I];
    return float(Effective(I)-Row.Min)/float(Row.Max-Row.Min);
}

TSharedRef<FJsonObject> FAquilaPracticeDials::FControls::Write(bool Auto) const
{
    auto Row=MakeShared<FJsonObject>();
    auto Off=MakeShared<FJsonObject>();
    Row->SetBoolField(TEXT("auto"),Auto);
    for (int32 I=0;I<Count;++I)
    {
        const FString Key=AquilaPracticeRows::Rows[I].Key;
        Row->SetNumberField(Key,Values[I]);
        Off->SetBoolField(Key,Bypass[I]);
    }
    Row->SetObjectField(TEXT("bypass"),Off);
    return Row;
}

bool FAquilaPracticeDials::FControls::Read(const FJsonObject& Row,bool& Auto)
{
    const TSharedPtr<FJsonObject>* Off=nullptr;
    if (!Row.HasTypedField(TEXT("auto"),EJson::Boolean) || !Row.TryGetBoolField(TEXT("auto"),Auto) ||
        !Row.TryGetObjectField(TEXT("bypass"),Off) || !Off || !Off->IsValid()) return false;
    for (int32 I=0;I<Count;++I)
    {
        const auto& Spec=AquilaPracticeRows::Rows[I];
        const FString Key=Spec.Key;
        if (!AquilaPracticeRows::ReadInt(Row,Key,Spec.Min,Spec.Max,Values[I]) ||
            !(*Off)->HasTypedField(Key,EJson::Boolean) || !(*Off)->TryGetBoolField(Key,Bypass[I])) return false;
    }
    return true;
}

bool FAquilaPracticeDials::Decode(const FString& Json)
{
    TSharedPtr<FJsonObject> Root;
    const TSharedPtr<FJsonObject>* Row=nullptr;
    int32 Schema;
    FString Focus;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root) || !Root ||
        !AquilaPracticeRows::ReadInt(*Root,TEXT("schema"),1,1,Schema) ||
        !AquilaPracticeRows::ReadInt(*Root,TEXT("slot"),-1,9,ActiveSlot) ||
        !Root->TryGetStringField(TEXT("selected"),Focus) ||
        !Root->TryGetObjectField(TEXT("current"),Row) || !Row || !Row->IsValid() ||
        !Current.Read(**Row,bAuto)) return false;
    Selected=INDEX_NONE;
    for (int32 I=0;I<Count;++I) if (Focus==AquilaPracticeRows::Rows[I].Key) Selected=I;
    for (int32 I=0;I<3;++I)
    {
        const FString Key=FString::FromInt(AquilaPracticeRows::PersonalKeys[I]);
        if (!Root->HasField(Key)) continue;
        FPersonal Saved;
        if (!Root->TryGetObjectField(Key,Row) || !Row || !Row->IsValid() ||
            !Saved.Controls.Read(**Row,Saved.bAuto)) return false;
        Personal[I]=Saved;
    }
    return Selected>=0 && (ActiveSlot==INDEX_NONE || Has(ActiveSlot));
}

void FAquilaPracticeDials::Load(const FString& Directory)
{
    *this=FAquilaPracticeDials();
    if (Directory.IsEmpty()) return;
    const FString Path=Directory/TEXT("forest-dials.json");
    if (IFileManager::Get().FileExists(*Path))
    {
        // Never replace an unreadable or newer schema with the stock controls.
        if (!AquilaPracticeRows::ReadFileText(Path,LastRead) || !Decode(LastRead))
        {
            *this=FAquilaPracticeDials();
            return;
        }
    }
    File=Path;
}

bool FAquilaPracticeDials::Remember()
{
    if (File.IsEmpty() || Selected<0 || Selected>=Count) return false;
    auto& Files=IFileManager::Get();
    FString Existing;
    if (Files.FileExists(*File) && !AquilaPracticeRows::ReadFileText(File,Existing)) return false;
    if (!Existing.Equals(LastRead,ESearchCase::CaseSensitive)) return false;

    auto Root=MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("schema"),1);
    Root->SetNumberField(TEXT("slot"),ActiveSlot);
    Root->SetStringField(TEXT("selected"),AquilaPracticeRows::Rows[Selected].Key);
    Root->SetObjectField(TEXT("current"),Current.Write(bAuto));
    for (int32 I=0;I<3;++I)
    {
        if (!Personal[I].IsSet()) continue;
        const auto& Saved=Personal[I].GetValue();
        Root->SetObjectField(FString::FromInt(AquilaPracticeRows::PersonalKeys[I]),Saved.Controls.Write(Saved.bAuto));
    }
    FString Json;
    const auto Writer=TJsonWriterFactory<>::Create(&Json);
    if (!FJsonSerializer::Serialize(Root,Writer)) return false;
    if (Json.Equals(LastRead,ESearchCase::CaseSensitive)) return true;
    if (!Files.MakeDirectory(*FPaths::GetPath(File),true)) return false;
    // Generic FileManager::Move deletes the destination before replacing it.
    // Keep the last good setup visible until the sibling file has been written.
    const FString Temp=File+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".pending");
    if (!FFileHelper::SaveStringToFile(Json,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
        &Files,FILEWRITE_NoReplaceExisting) ||
        !::MoveFileExW(*Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp),
            *Files.ConvertToAbsolutePathForExternalAppForWrite(*File),
            MOVEFILE_WRITE_THROUGH | (LastRead.IsEmpty() ? 0 : MOVEFILE_REPLACE_EXISTING)))
    {
        Files.Delete(*Temp,false,false,true);
        return false;
    }
    LastRead=MoveTemp(Json);
    return true;
}

bool FAquilaPracticeDials::SaveSlot(int32 Slot)
{
    const int32 Index=AquilaPracticeRows::PersonalIndex(Slot);
    if (Index==INDEX_NONE) return false;
    const auto Previous=Personal[Index];
    const int32 PreviousSlot=ActiveSlot;
    Personal[Index]=FPersonal{Current,bAuto};
    ActiveSlot=Slot;
    if (Remember()) return true;
    Personal[Index]=Previous;
    ActiveSlot=PreviousSlot;
    return false;
}
#endif
