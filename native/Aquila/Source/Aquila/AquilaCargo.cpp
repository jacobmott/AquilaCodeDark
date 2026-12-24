#include "AquilaCargo.h"
#include "AquilaBattleRecord.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Math/RandomStream.h"
#include "Misc/Crc.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace AquilaCargo
{
constexpr double Times[]={9.,12.,15.};
constexpr int32 MaxWrecks=1048576;
constexpr uint32 Magic=0x31435141, WithRobots=0x32435141; // AQC1 and AQC2
constexpr uint32 Workshop=0x33435141; // AQC3 distinguishes spent starter kits and paid orders.
constexpr uint32 WithTimber=0x34435141; // AQC4 adds a timber balance to the workshop layout.
constexpr uint32 WithWoodKinds=0x35435141; // AQC5 preserves the total and five balances together.
constexpr uint32 WithHauls=0x36435141; // AQC6 includes unopened hauls and the last wood reveal.
constexpr uint32 WithCover=0x37435141; // AQC7 uses the AQC6 layout and owns the reusable guard kit.
static_assert(AquilaWood::Count==5,"Version the cargo layout before changing the number of wood kinds.");
constexpr int32 HaulBytes=16+2, MaxBytes=512+(16+HaulBytes)*MaxWrecks;

FString Slot(const FString& Folder,uint32 Revision)
{
    return Folder/((Revision&1u) ? TEXT("Cargo1.aqc") : TEXT("Cargo0.aqc"));
}

int32 Minimum(int32 Grade) { return 6+5*Grade; }

// A solo ship carries two logs per harvester for up to three trips.
int32 MinimumTrips(int32 Logs)
{
    // Kestrel packs a partial load or a full rack into one sealed timber crate.
    if (Logs==3 || Logs==5) return 1;
    for (int32 Trips=1;Trips<=3;++Trips)
        if (Logs==2*Trips || Logs==4*Trips || Logs==6*Trips) return Trips;
    // Two teams of two share a sealed receipt. Each completed trip uses one crate.
    if (Logs==16 || Logs==20 || Logs==24) return Logs/4;
    return 0;
}

int32 CommonKind(int32 Danger) { return FMath::Max(0,Danger-2); }

bool ValidHaul(int32 Tier,int32 Logs,int32 Kind)
{
    return Tier>0 && Tier<FAquilaCargo::Tiers && MinimumTrips(Logs) &&
        (Kind==CommonKind(Tier) || Kind==CommonKind(Tier)+1);
}
}

const TCHAR* FAquilaCargo::Resource(int32 Type)
{
    static const TCHAR* const Names[]={TEXT("IRON"),TEXT("COPPER"),TEXT("SILICA"),TEXT("TITANIUM"),TEXT("WATER"),TEXT("NUTRIENTS")};
    return Type>=0 && Type<Types ? Names[Type] : TEXT("");
}

const TCHAR* FAquilaCargo::Grade(int32 Tier)
{
    static const TCHAR* const Names[]={TEXT("GRAY"),TEXT("GREEN"),TEXT("BLUE"),TEXT("PURPLE"),TEXT("ORANGE"),TEXT("YELLOW")};
    return Tier>=0 && Tier<Tiers ? Names[Tier] : TEXT("");
}

int32 FAquilaCargo::Total() const
{
    int64 Units=0;
    for (const auto& Row : Stock) for (int32 N : Row) Units+=N;
    return int32(FMath::Clamp<int64>(Units,0,MAX_int32));
}

int32 FAquilaCargo::SealedTimber(int32 Tier) const
{
    return Tier>0 && Tier<Tiers && !Hauls[Tier].IsEmpty() ? Hauls[Tier][0].Logs : 0;
}

bool FAquilaCargo::Valid() const
{
    if (Timber<0 || !WorkshopValid() || Job<INDEX_NONE || Job>2 || LastTier<INDEX_NONE || LastTier>=Tiers ||
        Recovered.Num()>AquilaCargo::MaxWrecks || Recovered.Contains(FGuid())) return false;
    int64 WoodTotal=0;
    for (int32 N : WoodStock) { if (N<0) return false; WoodTotal+=N; }
    if (WoodTotal!=Timber) return false;
    // The last reveal records what the box granted, including any logs since used for cover.
    const int32 Spent=bCover ? CoverCost : 0;
    if (!LastTimber ? LastWoodKind!=INDEX_NONE :
        (!AquilaCargo::ValidHaul(LastTier,LastTimber,LastWoodKind) || LastTimber-Spent>WoodUnits(LastWoodKind))) return false;
    if (Job==INDEX_NONE)
    {
        if (Remaining!=0. || Duration!=0. || Delivery!=INDEX_NONE) return false;
    }
    else if (Duration!=AquilaCargo::Times[Job] || !(Remaining>0. && Remaining<=Duration) ||
        (Job==0 && (Delivery<0 || Delivery>1)) || (Job==1 && (!bSuit || Delivery<2 || Delivery>4)) ||
        (Job==2 && (Delivery!=5 || Recovered.IsEmpty()))) return false;
    TSet<FGuid> Sealed;
    int64 Units=0;
    for (int32 T=0; T<Tiers; ++T)
    {
        if (Boxes[T]<Hauls[T].Num() || (Boxes[T]==MAX_int32 && (Job==2 || Delivery==T))) return false;
        for (const auto& Haul : Hauls[T])
        {
            if (!AquilaCargo::ValidHaul(T,Haul.Logs,Haul.Kind) || !Recovered.Contains(Haul.Receipt) ||
                Sealed.Contains(Haul.Receipt)) return false;
            Sealed.Add(Haul.Receipt);
            WoodTotal+=Haul.Logs;
        }
        for (int32 N : Stock[T]) { if (N<0) return false; Units+=N; }
        if (T>LastTier)
        {
            if (LastType[T]!=INDEX_NONE || LastAmount[T]) return false;
        }
        else if (LastType[T]<0 || LastType[T]>=Types || (LastTier==0 && LastAmount[T]!=10) ||
            LastAmount[T]<AquilaCargo::Minimum(T) || LastAmount[T]>AquilaCargo::Minimum(T)+4) return false;
    }
    return Units<=MAX_int32 && WoodTotal<=MAX_int32;
}

// Each queued haul needs one receipt. Bound both counts before allocating on load.
bool FAquilaCargo::Serialize(FArchive& Ar,FAquilaCargo& S)
{
    bool HasHauls=S.LastTimber!=0;
    for (const auto& Queue : S.Hauls) if (!Queue.IsEmpty()) HasHauls=true;
    uint32 Tag=S.bCover ? AquilaCargo::WithCover : HasHauls ? AquilaCargo::WithHauls :
        S.Timber!=S.WoodStock[0] ? AquilaCargo::WithWoodKinds : S.Timber ? AquilaCargo::WithTimber :
        (S.Lost || S.Work!=INDEX_NONE || S.Rack!=Empty) ? AquilaCargo::Workshop :
        S.Robots ? AquilaCargo::WithRobots : AquilaCargo::Magic;
    uint8 Suit=uint8(S.bSuit)|(S.Robots<<1);
    Ar << Tag << S.Revision << S.Seed << S.Delivery << Suit << S.Job << S.Remaining << S.Duration << S.LastTier;
    if (!S.Revision || Suit>7) return false;
    S.bCover=Tag==AquilaCargo::WithCover;
    const bool Sealed=S.bCover || Tag==AquilaCargo::WithHauls;
    const bool Kinds=Sealed || Tag==AquilaCargo::WithWoodKinds;
    if (Tag==AquilaCargo::Workshop || Tag==AquilaCargo::WithTimber || Kinds)
    {
        uint8 State=S.Rack;
        Ar << S.Lost << S.Work << S.Elapsed << State << S.Magazine;
        if (Ar.IsError() || State>Deployed) return false;
        S.Rack=ELoad(State);
        if (Tag==AquilaCargo::WithTimber || Kinds)
        {
            Ar << S.Timber;
            if (Ar.IsError() || S.Timber<(Sealed ? 0 : 1)) return false;
            if (Kinds)
            {
                for (int32& N : S.WoodStock) Ar << N;
                if (Ar.IsError() || (!Sealed && S.WoodStock[0]>=S.Timber)) return false;
            }
            else if (Ar.IsLoading()) S.WoodStock[0]=S.Timber;
        }
    }
    else if (Tag==AquilaCargo::Magic ? Suit>1 : (Tag!=AquilaCargo::WithRobots || Suit<2)) return false;
    S.bSuit=(Suit&1)!=0;
    S.Robots=Suit>>1;
    for (int32 T=0; T<Tiers; ++T)
    {
        Ar << S.Boxes[T] << S.LastType[T] << S.LastAmount[T];
        for (auto& N : S.Stock[T]) Ar << N;
    }
    int32 Count=S.Recovered.Num();
    Ar << Count;
    if (Ar.IsError() || Count<0 || Count>AquilaCargo::MaxWrecks) return false;
    if (Sealed)
    {
        Ar << S.LastWoodKind << S.LastTimber;
        int32 Pending=0;
        for (int32 T=1;T<Tiers;++T)
        {
            auto& Queue=S.Hauls[T];
            int32 N=Queue.Num();
            Ar << N;
            if (Ar.IsError() || N<0 || N>Count-Pending || N>S.Boxes[T]) return false;
            Pending+=N;
            if (Ar.IsLoading())
            {
                if (Ar.TotalSize()-Ar.Tell()<N*AquilaCargo::HaulBytes+Count*16+4) return false;
                Queue.SetNum(N);
            }
            for (auto& Haul : Queue) Ar << Haul.Receipt << Haul.Logs << Haul.Kind;
        }
        if (!Pending && !S.LastTimber && !S.bCover) return false;
    }
    if (Ar.IsLoading())
    {
        if (Ar.TotalSize()-Ar.Tell()!=Count*16+4) return false;
        for (int32 I=0; I<Count; ++I)
        {
            FGuid Id;
            Ar << Id;
            if (!Id.IsValid() || S.Recovered.Contains(Id)) return false;
            S.Recovered.Add(Id);
        }
    }
    else for (auto Id : S.Recovered) Ar << Id;
    return !Ar.IsError() && S.Valid();
}

bool FAquilaCargo::ReadSlot(const FString& File,FAquilaCargo& State)
{
    TUniquePtr<IFileHandle> In(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*File));
    if (!In || In->Size()<=4 || In->Size()>AquilaCargo::MaxBytes) return false;
    TArray<uint8> Bytes;
    Bytes.SetNumUninitialized(int32(In->Size()));
    if (!In->Read(Bytes.GetData(),Bytes.Num())) return false;
    FMemoryReader Reader(Bytes,true);
    if (!Serialize(Reader,State)) return false;
    Reader << State.Checksum;
    return !Reader.IsError() && Reader.AtEnd() && State.Checksum==FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()-4);
}

bool FAquilaCargo::Load(const FString& Directory)
{
    // Invalid data leaves no writable path, even if the other slot looks usable.
    *this=FAquilaCargo{};
    auto& Files=IFileManager::Get();
    if (Directory.IsEmpty() || Files.FileExists(*Directory)) return false;
    FAquilaCargo Latest;
    for (uint32 I=0; I<2; ++I)
    {
        const FString File=AquilaCargo::Slot(Directory,I);
        if (!Files.FileExists(*File)) continue;
        FAquilaCargo Candidate;
        if (!ReadSlot(File,Candidate) || (Candidate.Revision&1u)!=I) return false;
        if (Latest.Revision && (FMath::Max(Latest.Revision,Candidate.Revision)-
            FMath::Min(Latest.Revision,Candidate.Revision)!=1)) return false;
        if (Candidate.Revision>Latest.Revision) Latest=MoveTemp(Candidate);
    }
    if (!Latest.Revision) Latest.Seed=int32(FGuid::NewGuid().A);
    Latest.Folder=Directory;
    *this=MoveTemp(Latest);
    return true;
}

bool FAquilaCargo::Save() const
{
    if (Folder.IsEmpty() || !Valid() || Revision==MAX_uint32) return false;
    auto& Platform=FPlatformFileManager::Get().GetPlatformFile();
    if (!Platform.CreateDirectoryTree(*Folder)) return false;
    // Exclusive Win64 handle spans the revision check and replacement. Stale rooms
    // must reload before spending, opening a box, or granting a delivery.
    TUniquePtr<IFileHandle> Lock(Platform.OpenWrite(*(Folder/TEXT("Cargo.lock")),true,false));
    FAquilaCargo Disk;
    if (!Lock || !Disk.Load(Folder) || Disk.Revision!=Revision || Disk.Checksum!=Checksum) return false;
    FAquilaCargo Next=*this;
    ++Next.Revision;
    TArray<uint8> Bytes;
    FMemoryWriter Writer(Bytes,true);
    if (!Serialize(Writer,Next)) return false;
    Next.Checksum=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());
    Writer << Next.Checksum;
    const FString Final=AquilaCargo::Slot(Folder,Next.Revision);
    const FString Pending=Folder/TEXT("Cargo.pending");
    TUniquePtr<IFileHandle> Out(Platform.OpenWrite(*Pending));
    if (!Out || !Out->Write(Bytes.GetData(),Bytes.Num()) || !Out->Flush(true)) return false;
    Out.Reset();
    // Only replace the inactive slot. An interrupted write leaves the current
    // version intact. Ignore the pending file until a complete transaction commits.
    FAquilaCargo Verified;
    if (!ReadSlot(Pending,Verified) || Verified.Checksum!=Next.Checksum ||
        !IFileManager::Get().Move(*Final,*Pending,true,false,false,true)) return false;
    Revision=Next.Revision;
    Checksum=Next.Checksum;
    return true;
}

bool FAquilaCargo::Commit(FAquilaCargo& Next)
{
    if (!Next.Save()) return false;
    *this=MoveTemp(Next);
    return true;
}

int32 FAquilaCargo::NextSite(const TArray<FAquilaBattleRecord>& History) const
{
    // List returns newest first. One battle can leave either or both ships.
    return History.IndexOfByPredicate([this](const FAquilaBattleRecord& Fight)
    {
        return Fight.Lost>0 && Fight.Lost<=3 && Fight.Id.IsValid() && !Recovered.Contains(Fight.Id);
    });
}

bool FAquilaCargo::ClaimSite(FGuid WreckId)
{
    if (!WreckId.IsValid() || Recovered.Contains(WreckId)) return false;
    FAquilaCargo Next=*this;
    Next.Recovered.Add(WreckId);
    return Commit(Next);
}

bool FAquilaCargo::FitsHarvest(const int32 (&Delivered)[Tiers],int32 Iron,int32 Wood,int32 WoodKind,int32 ForestDanger)
{
    if (ForestDanger)
    {
        // Odd loads belong only to a single Kestrel contract. Fleet manifests still require pairs.
        if (Wood==3 || Wood==5)
        {
            if (ForestDanger<1 || ForestDanger>2 || Iron || WoodKind) return false;
            for (int32 I=0;I<Tiers;++I) if (Delivered[I]!=int32(I==ForestDanger)) return false;
            return true;
        }
        const int32 Trips=AquilaCargo::MinimumTrips(Wood);
        return ForestDanger>0 && ForestDanger<Tiers && !Iron && !WoodKind && Trips && Delivered[ForestDanger]>=Trips;
    }
    // Legacy deliveries already selected their wood and credited it directly.
    if (WoodKind<0 || WoodKind>=AquilaWood::Count || (WoodKind && Wood<2)) return false;
    if (!Iron && !Wood) return true;
    if (Wood ? (Iron || (Wood!=1 && Wood!=2 && Wood!=4 && Wood!=6)) : (Iron<1 || Iron>6 || Iron==5)) return false;
    // A mine reuses one or two matching shore crates for up to three loads.
    // Legacy timber used one crate per pair of logs, or one for a single log.
    const int32 Required=Wood ? (Wood+1)/2 : (Iron>3 ? 2 : 1);
    // A new wood needs a crate from a danger band that can grow it. Older
    // generic timber maps to pine and may have come from any danger band.
    for (int32 I=1;I<Tiers;++I)
        if (Delivered[I]>=Required && (!WoodKind || WoodKind==I-1 || WoodKind==I-2)) return true;
    return false;
}

// Only mutate the copy about to be committed. The same receipt covers the
// sealed cargo, harvest and returning crew when present.
bool FAquilaCargo::AddManifest(const int32 (&Delivered)[Tiers],FGuid Receipt,int32 Iron,int32 Wood,int32 WoodKind,
    int32 ForestDanger,bool AllowEmpty,bool ShipLost)
{
    if (!FitsHarvest(Delivered,Iron,Wood,WoodKind,ForestDanger) || Stock[0][0]>MAX_int32-Iron ||
        Timber>MAX_int32-Wood) return false;
    bool Any=false;
    for (int32 T=0; T<Tiers; ++T)
    {
        if (Delivered[T]<0 || Boxes[T]<0 || Delivered[T]>MAX_int32-Boxes[T]) return false;
        Boxes[T]+=Delivered[T];
        if (Delivered[T]) Any=true;
    }
    if (Any ? ShipLost : !AllowEmpty) return false;
    if (ForestDanger)
    {
        // Roll once per receipt without advancing the normal crate stream.
        FRandomStream Stream{int32(GetTypeHash(Receipt))};
        const bool Rare=Stream.RandRange(0,99)<AquilaWood::RareChance(ForestDanger);
        const int32 Kind=AquilaCargo::CommonKind(ForestDanger)+int32(Rare);
        Hauls[ForestDanger].Add(FHaul{Receipt,uint8(Wood),uint8(Kind)});
    }
    else
    {
        if (WoodStock[WoodKind]>MAX_int32-Wood) return false;
        Stock[0][0]+=Iron;
        Timber+=Wood;
        WoodStock[WoodKind]+=Wood;
    }
    return true;
}

bool FAquilaCargo::Deposit(const int32 (&Delivered)[Tiers],FGuid Receipt,int32 Iron,int32 Wood,int32 WoodKind,int32 ForestDanger)
{
    // Journal the expedition receipt in the same transaction as its boxes.
    // Recovery after an interrupted shipyard acknowledgment must not pay twice.
    if ((Iron || Wood) && !Receipt.IsValid()) return false;
    if (Receipt.IsValid() && Recovered.Contains(Receipt)) return true;
    FAquilaCargo Next=*this;
    if (Receipt.IsValid()) Next.Recovered.Add(Receipt);
    return Next.AddManifest(Delivered,Receipt,Iron,Wood,WoodKind,ForestDanger,false,false) && Commit(Next);
}

bool FAquilaCargo::FinishRobot(int32 Slot)
{
    if (Slot<0 || Slot>=RobotCount || HasRobot(Slot) || NeedsReplacement(Slot)) return false;
    // Each press starts with one matching kit. Only a finished, saved unit
    // consumes the kit. A duplicate or stale order never grants a second one.
    FAquilaCargo Next=*this;
    Next.Robots|=uint8(1u<<Slot);
    return Commit(Next);
}

double FAquilaCargo::TripSeconds(int32 Source)
{
    return Source>=0 && Source<int32(UE_ARRAY_COUNT(AquilaCargo::Times)) ? AquilaCargo::Times[Source] : 0.;
}

bool FAquilaCargo::Dispatch(int32 Source,FGuid Wreck)
{
    if (Job!=INDEX_NONE || Source<0 || Source>2 || (Source==1 && !bSuit) ||
        (Source==2 && (!Wreck.IsValid() || Recovered.Contains(Wreck)))) return false;
    FAquilaCargo Next=*this;
    Next.Job=Source;
    Next.Remaining=Next.Duration=TripSeconds(Source);
    if (Source==2)
    {
        Next.Recovered.Add(Wreck);
        Next.Delivery=5;
    }
    else
    {
        FRandomStream Stream(Seed);
        const int32 Roll=Stream.RandRange(0,99);
        Next.Delivery=Source==0 ? (Roll<75 ? 0 : 1) : (Roll<60 ? 2 : Roll<90 ? 3 : 4);
        Next.Seed=Stream.GetCurrentSeed();
    }
    return Commit(Next);
}

bool FAquilaCargo::Advance(double Seconds)
{
    if (Job==INDEX_NONE) return true;
    if (!FMath::IsFinite(Seconds) || Seconds<0. || !Valid()) return false;
    if (Seconds<Remaining) { Remaining-=Seconds; return true; }
    FAquilaCargo Next=*this;
    for (int32 T=Job==2 ? 0 : Delivery; T<=Delivery; ++T) ++Next.Boxes[T];
    Next.Job=Next.Delivery=INDEX_NONE;
    Next.Remaining=Next.Duration=0.;
    return Commit(Next);
}

bool FAquilaCargo::Open(int32 Tier)
{
    if (Tier<0 || Tier>=Tiers || Boxes[Tier]<=0) return false;
    FAquilaCargo Next=*this;
    FRandomStream Stream(Seed);
    --Next.Boxes[Tier];
    Next.LastTier=Tier;
    Next.LastWoodKind=INDEX_NONE;
    Next.LastTimber=0;
    if (!Next.Hauls[Tier].IsEmpty())
    {
        const FHaul Haul=Next.Hauls[Tier][0];
        if (Timber>MAX_int32-Haul.Logs || WoodStock[Haul.Kind]>MAX_int32-Haul.Logs) return false;
        Next.Hauls[Tier].RemoveAt(0);
        Next.LastWoodKind=Haul.Kind;
        Next.LastTimber=Haul.Logs;
        Next.Timber+=Haul.Logs;
        Next.WoodStock[Haul.Kind]+=Haul.Logs;
    }
    int32 Capacity=MAX_int32-Total();
    for (int32 T=0; T<Tiers; ++T)
    {
        Next.LastType[T]=INDEX_NONE;
        Next.LastAmount[T]=0;
        if (T>Tier) continue;
        const int32 Type=Stream.RandRange(0,Types-1);
        const int32 Amount=Tier ? Stream.RandRange(AquilaCargo::Minimum(T),AquilaCargo::Minimum(T)+4) : 10;
        if (Amount>Capacity) return false;
        Capacity-=Amount;
        Next.LastType[T]=Type;
        Next.LastAmount[T]=Amount;
        Next.Stock[T][Type]+=Amount;
    }
    Next.Seed=Stream.GetCurrentSeed();
    return Commit(Next);
}

bool FAquilaCargo::BuildCover()
{
    if (bCover || Timber<CoverCost || !Valid()) return false;
    FAquilaCargo Next=*this;
    // Open stock runs from pine to starwood. Leave every sealed haul untouched.
    int32 Left=CoverCost;
    for (int32& N : Next.WoodStock)
    {
        const int32 Spend=FMath::Min(N,Left);
        N-=Spend;
        Left-=Spend;
    }
    Next.Timber-=CoverCost;
    Next.bCover=true;
    return Commit(Next);
}

bool FAquilaCargo::FitSuit()
{
    if (bSuit || Total()<SuitCost) return false;
    FAquilaCargo Next=*this;
    int32 Cost=SuitCost;
    for (auto& Row : Next.Stock) for (int32& N : Row)
    {
        const int32 Spend=FMath::Min(N,Cost);
        N-=Spend;
        Cost-=Spend;
    }
    Next.bSuit=true;
    return Commit(Next);
}
