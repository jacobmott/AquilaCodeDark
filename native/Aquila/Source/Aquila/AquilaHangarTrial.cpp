#include "AquilaHangarTrial.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

namespace
{
void TrialDuel(FAquilaCampaign& C,bool Glacier)
{
    C=FAquilaCampaign();
    auto Fit=FAquilaDuelLoadout::Carriers();
    Fit.ForShip(Glacier).FighterBerths=2;
    Fit.ForShip(!Glacier).bEscort=false; // Observe a single wing against the other carrier.
    C.BeginDuel(Fit,true);
    C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition);
}

bool ReadCount(const FJsonObject& Row,const TCHAR* Field,int32 Limit,int32& Out)
{
    double V;
    if (!Row.TryGetNumberField(Field,V) || !FMath::IsFinite(V) || V<0. || V>Limit || V!=int32(V)) return false;
    Out=int32(V);
    return true;
}
}

const FAquilaCarrierStores& FAquilaHangarTrial::Wing(const FAquilaCampaign& C) const
{
    return C.DuelStats->Flight->Stores[int32(bGlacier)];
}

bool FAquilaHangarTrial::Save(const FAquilaCampaign& C) const
{
    using enum EAquilaEscortLeg;
    const auto& Store=Wing(C);
    auto Record=MakeShared<FJsonObject>();
    Record->SetNumberField(TEXT("schema"),1);
    Record->SetStringField(TEXT("carrier"),Carrier());
    TArray<TSharedPtr<FJsonValue>> Berths;
    for (int32 I=0; I<2; ++I)
    {
        const auto& F=Store.Fighters[I];
        if (I==Survivor ? F.Leg!=Berthed || F.Dockings!=1 : F.Leg!=Destroyed) return false;
        auto Slot=MakeShared<FJsonObject>();
        Slot->SetNumberField(TEXT("berth"),I+1);
        Slot->SetBoolField(TEXT("empty"),F.Leg==Destroyed);
        if (F.Leg==Berthed)
        {
            Slot->SetNumberField(TEXT("hull"),F.Hull);
            Slot->SetNumberField(TEXT("shield"),F.Shield);
            Slot->SetNumberField(TEXT("rounds"),F.ShotsLeft);
            Slot->SetNumberField(TEXT("guided"),F.SeekersLeft);
        }
        Berths.Add(MakeShared<FJsonValueObject>(Slot));
    }
    Record->SetArrayField(TEXT("berths"),Berths);
    FString Json;
    const auto Writer=TJsonWriterFactory<>::Create(&Json);
    if (!FJsonSerializer::Serialize(Record,Writer)) return false;
    auto& Files=IFileManager::Get();
    const FString Pending=Checkpoint+TEXT(".pending");
    return Files.MakeDirectory(*FPaths::GetPath(Checkpoint),true)
        && FFileHelper::SaveStringToFile(Json,*Pending,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&Files,FILEWRITE_NoReplaceExisting)
        && Files.Move(*Checkpoint,*Pending,false,false,false,true);
}

bool FAquilaHangarTrial::Reload(FAquilaCampaign& C)
{
    FString Json,Name;
    TSharedPtr<FJsonObject> Record;
    const TArray<TSharedPtr<FJsonValue>>* Berths=nullptr;
    int32 Version=0;
    if (IFileManager::Get().FileSize(*Checkpoint)>4096 || !FFileHelper::LoadFileToString(Json,*Checkpoint)
        || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Record) || !Record
        || !ReadCount(*Record,TEXT("schema"),1,Version) || Version!=1
        || !Record->TryGetStringField(TEXT("carrier"),Name) || Name!=Carrier()
        || !Record->TryGetArrayField(TEXT("berths"),Berths) || Berths->Num()!=2) return false;

    FAquilaFighter Pair[2];
    int32 Occupied=INDEX_NONE;
    for (int32 I=0; I<2; ++I)
    {
        const TSharedPtr<FJsonObject>* Slot=nullptr;
        int32 Id=0;
        bool Empty=false;
        if (!(*Berths)[I]->TryGetObject(Slot) || !Slot || !Slot->IsValid()
            || !ReadCount(**Slot,TEXT("berth"),2,Id) || Id!=I+1 || !(*Slot)->TryGetBoolField(TEXT("empty"),Empty)) return false;
        auto& F=Pair[I];
        if (Empty)
        {
            if ((*Slot)->Values.Num()!=2) return false;
            F.Leg=EAquilaEscortLeg::Vacant;
            F.Hull=F.Shield=0.;
            F.ShotsLeft=F.SeekersLeft=0;
            continue;
        }
        if (Occupied!=INDEX_NONE
            || !(*Slot)->TryGetNumberField(TEXT("hull"),F.Hull) || !(F.Hull>0. && F.Hull<F.FullHull)
            || !(*Slot)->TryGetNumberField(TEXT("shield"),F.Shield) || !(F.Shield>=0. && F.Shield<=F.FullShield)
            || !ReadCount(**Slot,TEXT("rounds"),F.Magazine-1,F.ShotsLeft)
            || !ReadCount(**Slot,TEXT("guided"),F.SeekerCapacity-1,F.SeekersLeft)) return false;
        Occupied=I;
    }
    if (Occupied==INDEX_NONE) return false;

    // Discard the entire first encounter. Only the validated checkpoint crosses this boundary.
    TrialDuel(C,bGlacier);
    auto& Store=C.DuelStats->Flight->Stores[int32(bGlacier)];
    for (int32 I=0; I<2; ++I) Store.Fighters[I]=Pair[I];
    Survivor=Occupied;
    DamagedHull=Pair[Occupied].Hull;
    GunsLeft=Pair[Occupied].ShotsLeft;
    GuidedLeft=Pair[Occupied].SeekersLeft;
    Enter(EAquilaHangarStage::Reloaded,C);
    return true;
}

void FAquilaHangarTrial::Fail(const TCHAR* Reason)
{
    Stage=EAquilaHangarStage::Failed;
    Failure=Reason;
    UE_LOG(LogTemp,Warning,TEXT("Hangar trial stopped | %s"),Reason);
}

void FAquilaHangarTrial::Enter(EAquilaHangarStage Next,const FAquilaCampaign& C)
{
    Stage=Next;
    Age=0.;
    const auto& S=Wing(C);
    const auto& F=S.Fighters[Survivor];
    static const TCHAR* Names[]={TEXT("first"),TEXT("return"),TEXT("saved"),TEXT("reloaded"),TEXT("repair"),
        TEXT("rearm"),TEXT("ready"),TEXT("second"),TEXT("complete")};
    UE_LOG(LogTemp,Display,TEXT("Hangar trial | %s | %s | berth=%d hull=%.3f rounds=%d guided=%d sorties=%d,%d dockings=%d time=%.2f"),
        Carrier(),Names[int32(Stage)],Survivor+1,F.Hull,F.ShotsLeft,F.SeekersLeft,S.Fighters[0].Sorties,S.Fighters[1].Sorties,F.Dockings,C.BattleTime);
}

void FAquilaHangarTrial::Start(FAquilaCampaign& C,bool Glacier,const FString& Directory,bool Resume)
{
    *this=FAquilaHangarTrial{};
    bGlacier=Glacier;
    FString Root=Directory;
    FPaths::NormalizeDirectoryName(Root);
    if (Root.IsEmpty() || FPaths::IsRelative(Root) || !FPaths::CollapseRelativeDirectories(Root)
        || FPaths::GetCleanFilename(Root)!=TEXT("HangarTrial"))
        return Fail(TEXT("Choose a separate HangarTrial save directory."));
    Checkpoint=Root/(Glacier ? TEXT("Glacier.json") : TEXT("Delta.json"));
    if (Resume)
    {
        if (!Reload(C)) Fail(TEXT("Invalid or missing hangar checkpoint."));
        return;
    }
    if (IFileManager::Get().FileExists(*Checkpoint)) return Fail(TEXT("Save already exists. Reopen it or choose a fresh directory."));
    TrialDuel(C,bGlacier);
    Survivor=Glacier ? 0 : 1; // Exercise both possible gaps, including a lost lead fighter.
    Enter(EAquilaHangarStage::First,C);
}

void FAquilaHangarTrial::Advance(FAquilaCampaign& C,double Seconds,FAquilaPhasePaths* Paths)
{
    using enum EAquilaHangarStage;
    using enum EAquilaEscortLeg;
    if (Stage==Failed || Stage==Complete || Seconds<=0. || !FMath::IsFinite(Seconds)) return;
    Age+=Seconds;
    if (Stage==Saved)
    {
        if (Age>=2. && !Reload(C)) Fail(TEXT("Could not reopen the parked wing."));
        return;
    }

    auto& S=C.DuelStats->Flight->Stores[int32(bGlacier)];
    auto& F=S.Fighters[Survivor];
    auto& Other=S.Fighters[1-Survivor];
    if (InBay())
    {
        if (Stage==Reloaded && Age>=3.) Enter(Repair,C);
        else if (Stage==Repair)
        {
            F.Hull=FMath::Lerp(DamagedHull,F.FullHull,FMath::Min(1.,Age/6.));
            if (Age>=6.) Enter(Rearm,C);
        }
        else if (Stage==Rearm)
        {
            const double T=FMath::Min(1.,Age/4.);
            F.ShotsLeft=GunsLeft+FMath::FloorToInt((F.Magazine-GunsLeft)*T);
            F.SeekersLeft=GuidedLeft+FMath::FloorToInt((F.SeekerCapacity-GuidedLeft)*T);
            if (Age>=4.) Enter(Ready,C);
        }
        else if (Stage==Ready && Age>=2.)
        {
            if (F.Hull!=F.FullHull || F.ShotsLeft!=F.Magazine || F.SeekersLeft!=F.SeekerCapacity || Other.Leg!=Vacant)
                return Fail(TEXT("The wing failed its launch check."));
            Enter(Second,C);
        }
        return;
    }

    // The same fixed-step carrier flight, return gate and launch scheduler run in both fights.
    C.Advance(Seconds,Paths);
    if (C.BattleTime>150. || (bGlacier ? C.EnemyHull : C.Hull)<=0.) return Fail(TEXT("Carrier did not complete the trial."));
    if (Stage==First && F.Leg==OnStation && Other.Leg==OnStation && F.GunShots>=24 && F.SeekersLeft<F.SeekerCapacity)
    {
        // Controlled exercise damage, not a claim about the outcome of a normal duel.
        S.StrikeFighter({1-Survivor,0.,FVector::ZeroVector,true},Other.Shield+Other.FullHull,C.BattleTime);
        S.StrikeFighter({Survivor,0.,FVector(-4.,6.,1.),true},F.Shield+F.Hull-5.,C.BattleTime);
        C.bBattle=false;
        C.Rounds.Reset();
        C.DuelStats->ScreenShots.Reset();
        Enter(Return,C);
    }
    else if (Stage==Return && F.Leg==Berthed)
    {
        if (S.Sorties!=2 || !Save(C)) return Fail(TEXT("Could not save the returned wing."));
        Enter(Saved,C);
    }
    else if (Stage==Second)
    {
        if (Other.Leg!=Vacant || Other.Sorties!=0 || S.Sorties>1) return Fail(TEXT("An empty berth launched."));
        if (F.Leg==OnStation && F.GunShots>0 && F.Sorties==1 && S.Sorties==1) Enter(Complete,C);
    }
}
