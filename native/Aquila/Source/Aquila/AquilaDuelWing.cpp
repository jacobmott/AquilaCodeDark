#include "AquilaDuelWing.h"
#include "AquilaSimulation.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

namespace
{
using Leg=EAquilaEscortLeg;
bool Whole(const FJsonObject& Row,const TCHAR* Key,int32 Limit,int32& Number)
{
    double Value;
    if (!Row.HasTypedField<EJson::Number>(Key) || !Row.TryGetNumberField(Key,Value) ||
        !FMath::IsFinite(Value) || Value<0. || Value>Limit || Value!=int32(Value)) return false;
    Number=int32(Value);
    return true;
}

TOptional<FAquilaDuelWing> ReadWing(const FString& Path,bool Glacier)
{
    const int64 Bytes=IFileManager::Get().FileSize(*Path);
    if (Bytes<=0 || Bytes>16384) return {};
    FAquilaDuelWing Wing;
    Wing.bGlacier=Glacier;
    FString Json,Name;
    int32 Version=0,Capacity=0;
    TSharedPtr<FJsonObject> Root;
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    if (!FFileHelper::LoadFileToString(Json,*Path) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root) || !Root ||
        !Whole(*Root,TEXT("nextDuel"),3,Version) || Version<1 ||
        !Root->TryGetStringField(TEXT("carrier"),Name) || Name!=Wing.Carrier() ||
        !Whole(*Root,TEXT("capacity"),FAquilaCarrierStores::MaxFighters,Capacity) ||
        !Root->TryGetArrayField(TEXT("berths"),Rows) || Rows->Num()!=Capacity) return {};
    for (const auto& Value : *Rows)
    {
        const TSharedPtr<FJsonObject>* Row=nullptr;
        int32 Id=0;
        bool Empty=false;
        if (!Value || !Value->TryGetObject(Row) || !Row || !Row->IsValid() ||
            !Whole(**Row,TEXT("berth"),Capacity,Id) || Id!=Wing.Slots.Num()+1 ||
            !(*Row)->HasTypedField<EJson::Boolean>(TEXT("empty")) || !(*Row)->TryGetBoolField(TEXT("empty"),Empty)) return {};
        auto& F=Wing.Slots.AddDefaulted_GetRef();
        if (Empty)
        {
            if ((*Row)->Values.Num()!=2) return {};
            F.Leg=Leg::Vacant;
            F.Hull=F.Shield=0.;
            F.ShotsLeft=F.SeekersLeft=0;
        }
        else if (!(*Row)->HasTypedField<EJson::Number>(TEXT("hull")) || !(*Row)->TryGetNumberField(TEXT("hull"),F.Hull)
            || !(F.Hull>0. && F.Hull<=F.FullHull)
            || !(*Row)->HasTypedField<EJson::Number>(TEXT("shield")) || !(*Row)->TryGetNumberField(TEXT("shield"),F.Shield)
            || !(F.Shield>=0. && F.Shield<=F.FullShield)
            || !Whole(**Row,TEXT("rounds"),F.Magazine,F.ShotsLeft)
            || !Whole(**Row,TEXT("guided"),F.SeekerCapacity,F.SeekersLeft)) return {};
    }
    // Round 9 checkpoints contain only berths. They precede the first parts allocation.
    Wing.Supply.Duel=2;
    FString Winner;
    if (Root->TryGetStringField(TEXT("winnerId"),Winner))
        FGuid::ParseExact(Winner,EGuidFormats::Digits,Wing.Supply.Winner);
    if (Version>=2)
    {
        int32 Target=0,Elapsed=0;
        if (!Whole(*Root,TEXT("duel"),MAX_int32,Wing.Supply.Duel) || Wing.Supply.Duel<2 ||
            !Whole(*Root,TEXT("partsMask"),3,Wing.Supply.PartsMask) ||
            !Root->HasTypedField<EJson::Boolean>(TEXT("shop")) || !Root->TryGetBoolField(TEXT("shop"),Wing.bShop) ||
            !Whole(*Root,TEXT("jobBerth"),Capacity,Target) ||
            !Whole(*Root,TEXT("elapsedMs"),int32(Wing.DeliverySeconds*1000),Elapsed)) return {};
        Wing.Job=Target-1;
        Wing.Work=Elapsed*.001;
        if (Version==3)
        {
            const TArray<TSharedPtr<FJsonValue>>* Empty=nullptr;
            int32 Mount=0;
            constexpr int32 Limit=FAquilaTurret::MountCount;
            if (!Whole(*Root,TEXT("jobMount"),Limit,Mount) || !Root->TryGetArrayField(TEXT("emptyMounts"),Empty) ||
                Empty->Num()>Limit || (Mount && Target)) return {};
            int32 Last=0;
            for (const auto& Id : *Empty)
            {
                double N=0.;
                if (!Id || Id->Type!=EJson::Number || !Id->TryGetNumber(N) || !FMath::IsFinite(N) ||
                    N<=Last || N>Limit || N!=int32(N)) return {};
                Last=int32(N);
                Wing.EmptyMounts.Add(Last-1);
            }
            Wing.MountJob=Mount-1;
            if (Mount && Wing.EmptyMounts.Contains(Wing.MountJob)!=Wing.InProgress()) return {};
        }
        if ((!Wing.HasOrder() && Elapsed) || (Wing.HasOrder() && Wing.HasParts()) ||
            (Wing.InProgress() && !Wing.bShop)) return {};
        if (Target)
        {
            const bool Empty=Wing.Slots[Wing.Job].Leg==Leg::Vacant;
            if (Empty!=Wing.InProgress()) return {};
        }
    }
    return Wing;
}
}

bool FAquilaDuelWing::HasWinner(const FAquilaCampaign& C)
{
    return C.DuelStats && C.DuelStats->Flight && ((C.Hull>0.)!=(C.EnemyHull>0.));
}

bool FAquilaDuelWing::Recovered(const FAquilaCampaign& C)
{
    // A late hit may still destroy the apparent winner. The other wing stays at its own wreck.
    if (!HasWinner(C) || C.CoreFailing(false) || C.CoreFailing(true) ||
        !C.Rounds.IsEmpty() || !C.DuelStats->ScreenShots.IsEmpty()) return false;
    for (const auto& F : C.DuelStats->Flight->Stores[int32(C.EnemyHull>0.)].Fighters)
        if (F.Flying()) return false;
    return true;
}

FString FAquilaDuelWing::File(const FString& Directory,bool Glacier)
{
    return Directory / (Glacier ? TEXT("Glacier.json") : TEXT("Delta.json"));
}

TOptional<FAquilaDuelWing> FAquilaDuelWing::Load(const FString& Directory,bool Glacier)
{
    if (FPaths::GetCleanFilename(Directory)!=TEXT("NextDuel")) return {};
    return ReadWing(File(Directory,Glacier),Glacier);
}

TOptional<FAquilaDuelWing> FAquilaDuelWing::Save(const FString& Directory,const FAquilaCampaign& C,
    FAquilaShopStock Stock,bool Visit)
{
    if (!Recovered(C) || FPaths::GetCleanFilename(Directory)!=TEXT("NextDuel")) return {};
    FAquilaDuelWing Wing;
    Wing.bGlacier=C.EnemyHull>0.;
    const int32 Size=C.Loadout.ForShip(Wing.bGlacier).EmbarkedFighters();
    if (Stock.Duel==MAX_int32) return {};
    Wing.Supply=Stock;
    Wing.Supply.Duel++;
    Wing.bShop=Visit;
    Wing.Slots.Append(C.DuelStats->Flight->Stores[int32(Wing.bGlacier)].Fighters,Size);
    // Remember numbered vacancies, never transient inventory indices or partial wear.
    const auto& Rack=C.Loadout.ForShip(Wing.bGlacier).Rack;
    const auto& State=C.Guns[int32(Wing.bGlacier)];
    if (Rack)
    {
        for (int32 Slot=0;Slot<FAquilaTurret::MountCount;++Slot)
        {
            const int32 Item=Rack->At(Slot);
            const auto* Lost=State.Receivers.Find(Item);
            if (Item<0 || Item>=FAquilaTurret::MountCount || (Lost && Lost->PowerLostAt>=0.) || State.BrokenBarrels[Item]==3)
                Wing.EmptyMounts.Add(Slot);
        }
    }
    if (!Wing.Write(Directory)) return {};
    return Load(Directory,Wing.bGlacier);
}

bool FAquilaDuelWing::Write(const FString& Directory) const
{
    if (FPaths::GetCleanFilename(Directory)!=TEXT("NextDuel")) return false;
    auto Root=MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("nextDuel"),3);
    Root->SetStringField(TEXT("carrier"),Carrier());
    Root->SetNumberField(TEXT("capacity"),Slots.Num());
    Root->SetNumberField(TEXT("duel"),Supply.Duel);
    if (Supply.Winner.IsValid()) Root->SetStringField(TEXT("winnerId"),Supply.Winner.ToString(EGuidFormats::Digits));
    Root->SetNumberField(TEXT("partsMask"),Supply.PartsMask);
    Root->SetBoolField(TEXT("shop"),bShop);
    Root->SetNumberField(TEXT("jobBerth"),Job+1);
    Root->SetNumberField(TEXT("jobMount"),MountJob+1);
    TArray<TSharedPtr<FJsonValue>> Empty;
    for (int32 Slot : EmptyMounts) Empty.Add(MakeShared<FJsonValueNumber>(Slot+1));
    Root->SetArrayField(TEXT("emptyMounts"),Empty);
    Root->SetNumberField(TEXT("elapsedMs"),FMath::FloorToInt(Work*1000.));
    TArray<TSharedPtr<FJsonValue>> Rows;
    for (int32 I=0; I<Slots.Num(); ++I)
    {
        const auto& F=Slots[I];
        auto Row=MakeShared<FJsonObject>();
        Row->SetNumberField(TEXT("berth"),I+1);
        Row->SetBoolField(TEXT("empty"),F.Leg!=Leg::Berthed);
        if (F.Leg==Leg::Berthed)
        {
            Row->SetNumberField(TEXT("hull"),F.Hull);
            Row->SetNumberField(TEXT("shield"),F.Shield);
            Row->SetNumberField(TEXT("rounds"),F.ShotsLeft);
            Row->SetNumberField(TEXT("guided"),F.SeekersLeft);
        }
        Rows.Add(MakeShared<FJsonValueObject>(Row));
    }
    Root->SetArrayField(TEXT("berths"),Rows);
    FString Json;
    const auto Writer=TJsonWriterFactory<>::Create(&Json);
    const FString Final=File(Directory,bGlacier);
    auto& Files=IFileManager::Get();
    if (Files.FileExists(*Final) && !ReadWing(Final,bGlacier)) return false;
    if (!Files.MakeDirectory(*Directory,true) || !FJsonSerializer::Serialize(Root,Writer)) return {};
    const FString Temp=Final+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".pending");
    if (!FFileHelper::SaveStringToFile(Json,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&Files,FILEWRITE_NoReplaceExisting)) return {};
    if (!ReadWing(Temp,bGlacier) || !Files.Move(*Final,*Temp,true,false,false,true))
    {
        Files.Delete(*Temp);
        return {};
    }
    return true;
}

int32 FAquilaDuelWing::Vacancy() const
{
    return Slots.IndexOfByPredicate([](const FAquilaFighter& F){return F.Leg==Leg::Vacant;});
}

bool FAquilaDuelWing::CanOrder(bool Turret) const
{
    return bShop && !HasOrder() && HasParts() && (Turret ? !EmptyMounts.IsEmpty() : Vacancy()!=INDEX_NONE);
}

bool FAquilaDuelWing::Order(const FString& Directory,bool Turret)
{
    if (!CanOrder(Turret)) return false;
    FAquilaDuelWing Next=*this;
    Next.Supply.PartsMask &= ~(1<<int32(bGlacier));
    if (Turret) Next.MountJob=EmptyMounts[0];
    else Next.Job=Vacancy();
    if (!Next.Write(Directory)) return false;
    *this=MoveTemp(Next);
    return true;
}

bool FAquilaDuelWing::AdvanceJob(const FString& Directory,double Seconds,bool Flush)
{
    if (!bShop || !InProgress()) return true;
    const double Old=Work;
    Work=FMath::Min(DeliverySeconds,Work+FMath::Max(Seconds,0.));
    if (!Flush && FMath::FloorToInt(Old)==FMath::FloorToInt(Work)) return true;
    // Persist the completed order and the one changed slot atomically.
    FAquilaDuelWing Next=*this;
    Work=Old;
    if (!Next.InProgress())
    {
        if (MountJob!=INDEX_NONE) Next.EmptyMounts.RemoveSingle(MountJob);
        else Next.Slots[Job]=FAquilaFighter{};
    }
    if (!Next.Write(Directory)) return false;
    *this=MoveTemp(Next);
    return true;
}

bool FAquilaDuelWing::SetShop(const FString& Directory,bool Visit)
{
    if (bShop==Visit) return true;
    if (InProgress()) return false;
    bShop=Visit;
    if (Write(Directory)) return true;
    bShop=!Visit;
    return false;
}

int32 FAquilaDuelWing::Count() const
{
    return FMath::CountBits(uint32(Mask()));
}

int32 FAquilaDuelWing::Mask() const
{
    int32 Result=0;
    for (int32 I=0; I<Slots.Num(); ++I) if (Slots[I].Leg==Leg::Berthed) Result|=1<<I;
    return Result;
}

void FAquilaDuelWing::Fit(FAquilaDuelLoadout& Loadout) const
{
    auto& Ship=Loadout.ForShip(bGlacier);
    Ship.bEscort=!Slots.IsEmpty();
    Ship.FighterBerths=FMath::Max(1,Slots.Num());
    if (Ship.Rack)
        Ship.Rack->Stock.RemoveAll([this](const FAquilaTurret& Entry){return EmptyMounts.Contains(Entry.Mount);});
}

double FAquilaDuelWing::RepairTime() const
{
    return Slots.ContainsByPredicate([](const auto& F){return F.Leg==Leg::Berthed && (F.Hull<F.FullHull || F.Shield<F.FullShield);}) ? 6. : 0.;
}

double FAquilaDuelWing::RearmTime() const
{
    return Slots.ContainsByPredicate([](const auto& F){return F.Leg==Leg::Berthed && (F.ShotsLeft<F.Magazine || F.SeekersLeft<F.SeekerCapacity);}) ? 4. : 0.;
}

FAquilaDuelWing::EPhase FAquilaDuelWing::Phase() const
{
    if (Age<2.) return EPhase::Inspect;
    if (Age<2.+RepairTime()) return EPhase::Repair;
    if (Age<2.+RepairTime()+RearmTime()) return EPhase::Rearm;
    return Age<4.+RepairTime()+RearmTime() ? EPhase::Ready : EPhase::Depart;
}

void FAquilaDuelWing::Service(FAquilaCampaign& C,double Elapsed)
{
    Age+=FMath::Max(0.,Elapsed);
    auto& Store=C.DuelStats->Flight->Stores[int32(bGlacier)];
    const double HullProgress=FMath::Clamp((Age-2.)/6.,0.,1.);
    const double AmmoProgress=FMath::Clamp((Age-2.-RepairTime())/4.,0.,1.);
    for (int32 I=0; I<Slots.Num(); ++I)
    {
        const auto& Saved=Slots[I];
        auto& F=Store.Fighters[I];
        F=Saved;
        if (F.Leg==Leg::Vacant) continue;
        F.Hull=FMath::Lerp(Saved.Hull,F.FullHull,HullProgress);
        F.Shield=FMath::Lerp(Saved.Shield,F.FullShield,HullProgress);
        F.ShotsLeft+=FMath::FloorToInt((F.Magazine-Saved.ShotsLeft)*AmmoProgress);
        F.SeekersLeft+=FMath::FloorToInt((F.SeekerCapacity-Saved.SeekersLeft)*AmmoProgress);
    }
}
