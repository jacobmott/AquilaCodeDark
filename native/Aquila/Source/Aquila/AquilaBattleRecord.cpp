#include "AquilaBattleRecord.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Crc.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace AquilaDemo
{
constexpr uint32 Magic=0x4D445141; // AQDM
constexpr uint16 Format=1;
// Bump when simulation, step timing, or combat geometry changes. Keep old files untouched.
constexpr uint16 Rules=1;
constexpr int32 MaxBytes=1024;
static_assert(AquilaHulls::GunCount<255 && FAquilaCarrierStores::MaxFighters<16);

FString Leaf(const FGuid& Id)
{
    return Id.ToString(EGuidFormats::Digits)+TEXT(".aqdemo");
}

template<class T>
bool Field(FArchive& Ar,T& Value,int32 Min,int32 Max)
{
    // Validate before narrowing in either direction. Unassigned mounts use zero on disk.
    if (Ar.IsSaving() && (int32(Value)<Min || int32(Value)>Max)) return false;
    uint8 Byte=Ar.IsSaving() ? uint8(int32(Value)-Min) : 0;
    Ar << Byte;
    if (Ar.IsError() || int32(Byte)>Max-Min) return false;
    Value=static_cast<T>(int32(Byte)+Min);
    return true;
}

bool ArenaFit(FArchive& Ar,FAquilaArenaFit& Fit)
{
    for (auto& Mount : Fit.Mount)
        if (!Field(Ar,Mount,0,int32(EAquilaArenaTurret::Echo))) return false;
    return Field(Ar,Fit.bShieldPlus,0,1) && Field(Ar,Fit.bHullPlus,0,1) &&
        Field(Ar,Fit.Armor,0,16) && Fit.Armor%8==0;
}

bool CarrierFit(FArchive& Ar,FAquilaShipLoadout& Fit,bool Glacier,int32& Vacancies)
{
    if (!Field(Ar,Fit.Weapon,0,int32(EAquilaWeapon::PulseRepeater)) || !Field(Ar,Fit.bPiercing,0,1) ||
        !Field(Ar,Fit.Armor,0,int32(EAquilaArmor::BareHull)) || !Field(Ar,Fit.bShield,0,1) ||
        !Field(Ar,Fit.bWeave,0,1) || !Field(Ar,Fit.bReserveCapacitor,0,1) || !Field(Ar,Fit.bShieldRecharger,0,1) ||
        !Field(Ar,Fit.ReinforcedSide,0,int32(EAquilaHullSide::Port)) || !Field(Ar,Fit.bReservePlates,0,1) ||
        !Field(Ar,Fit.bEchoDecoys,0,1) || !Field(Ar,Fit.bEscort,0,1) ||
        !Field(Ar,Fit.FighterBerths,1,FAquilaCarrierStores::MaxFighters)) return false;
    if (Ar.IsSaving() && (Vacancies<0 || Vacancies>=(1<<Fit.EmbarkedFighters()))) return false;
    uint16 Mask=uint16(Vacancies);
    Ar << Mask;
    if (Ar.IsError() || Mask>=(1<<Fit.EmbarkedFighters())) return false;
    Vacancies=Mask;

    // Preserve inventory order and unassigned spares. A missing rack selects starter weapons.
    const int32 Slots=AquilaHulls::Layout(Glacier).NumGuns;
    int32 Count=Fit.Rack ? Fit.Rack->Stock.Num() : INDEX_NONE;
    if (!Field(Ar,Count,INDEX_NONE,Slots)) return false;
    if (Count==INDEX_NONE) return true;
    if (Ar.IsLoading()) Fit.Rack.Emplace().Stock.SetNum(Count);
    bool Used[FAquilaTurret::MountCount]={};
    for (auto& Gun : Fit.Rack->Stock)
    {
        if (!Field(Ar,Gun.Mount,INDEX_NONE,Slots-1) || !Field(Ar,Gun.Weapon,0,int32(EAquilaWeapon::PulseRepeater)) ||
            !Field(Ar,Gun.Ammo,0,int32(EAquilaAmmo::Phase)) || !Field(Ar,Gun.bIntercept,0,1)) return false;
        if (Gun.Mount!=INDEX_NONE)
        {
            if (Used[Gun.Mount]) return false;
            Used[Gun.Mount]=true;
        }
    }
    return true;
}

bool Recipe(FArchive& Ar,FAquilaBattleRecord& R)
{
    uint32 Signature=Magic, Build=FEngineVersion::Current().GetChangelist();
    uint16 Version=Format, Combat=Rules;
    Ar << Signature << Version << Combat << Build;
    if (Ar.IsError() || Signature!=Magic || Version!=Format || Combat!=Rules ||
        Build!=FEngineVersion::Current().GetChangelist()) return false;
    int64 When=R.Date.GetTicks();
    Ar << R.Id << R.Ship[0] << R.Ship[1] << When << R.Ticks << R.Lost << R.Checksum;
    if (Ar.IsError() || !R.Id.IsValid() || !R.Ship[0].IsValid() || !R.Ship[1].IsValid() ||
        R.Ship[0]==R.Ship[1] || R.Id==R.Ship[0] || R.Id==R.Ship[1] ||
        When<=0 || When>FDateTime::MaxValue().GetTicks() || R.Lost>3 || !Field(Ar,R.bArena,0,1) ||
        !Field(Ar,R.bSwap,0,1) || R.Ticks<=0 || R.Ticks>120*(R.bArena ? 93 : 86400)) return false;
    R.Date=FDateTime(When);
    if (R.bArena) return ArenaFit(Ar,R.Fighters.Side[0]) && ArenaFit(Ar,R.Fighters.Side[1]);
    return !R.bSwap && CarrierFit(Ar,R.Carriers.Resolute,false,R.Vacant[0]) &&
        CarrierFit(Ar,R.Carriers.Sentinel,true,R.Vacant[1]);
}

bool Encode(FAquilaBattleRecord Copy,TArray<uint8>& Bytes)
{
    FMemoryWriter Writer(Bytes,true);
    if (!Recipe(Writer,Copy)) return false;
    uint32 Crc=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());
    Writer << Crc;
    return !Writer.IsError() && Bytes.Num()<=MaxBytes;
}

bool Intact(const uint8* Data,int32 Length)
{
    uint32 Crc;
    FMemory::Memcpy(&Crc,Data+Length-4,4);
    return Crc==FCrc::MemCrc32(Data,Length-4);
}

// Called only on a complete CRC-checked payload. Exclude its trailer from the codec.
bool Decode(const uint8* Data,int32 Length,FAquilaBattleRecord& R)
{
    FMemoryReaderView Reader(FMemoryView(Data,Length-4),true);
    return Recipe(Reader,R) && !Reader.IsError() && Reader.Tell()==Length-4;
}

// Choose one of 256 files by immutable battle ID. At 100k random battles an
// append checks ~391 small frames, with no second on-disk index to synchronize.
FString Pack(uint32 Bucket)
{
    return FString::Printf(TEXT("Battles-%02X.aqpack"),Bucket);
}

constexpr int32 Prefix=8;
constexpr int64 PackLimit=64*1024*1024;

// AQP1, little-endian uint16 length and its complement, then the entire AQDM file.
// Check the embedded CRC before trusting a length. If the last write tore, the
// next frame can start inside that claimed span. Never truncate to repair it.
bool Scan(IFileHandle& File,TFunctionRef<bool(const uint8*,int32)> Visit,int32& Unreadable)
{
    int64 Remaining=File.Size();
    if (Remaining<0 || Remaining>PackLimit || !File.Seek(0)) return false;
    TArray<uint8> Buffer;
    Buffer.SetNumUninitialized(FMath::Min(int32(Remaining),64*1024));
    int32 At=0, End=0;
    bool Gap=false;
    while (Remaining || At<End)
    {
        if (Remaining && End-At<Prefix+MaxBytes)
        {
            End-=At;
            if (End) FMemory::Memmove(Buffer.GetData(),Buffer.GetData()+At,End);
            At=0;
            const int32 Count=FMath::Min(Buffer.Num()-End,int32(Remaining));
            if (!File.Read(Buffer.GetData()+End,Count)) return false;
            Remaining-=Count;
            End+=Count;
        }
        const uint8* P=Buffer.GetData()+At;
        if (End-At>=Prefix && FMemory::Memcmp(P,"AQP1",4)==0)
        {
            const int32 Length=P[4]+(P[5]<<8);
            if (Length>4 && Length<=MaxBytes && (P[4]^P[6])==255 && (P[5]^P[7])==255 &&
                Length<=End-At-Prefix && Intact(P+Prefix,Length))
            {
                if (!Visit(P+Prefix,Length)) return false;
                At+=Prefix+Length;
                Gap=false;
                continue;
            }
        }
        if (!Gap) ++Unreadable;
        Gap=true;
        ++At;
    }
    return true;
}
}

bool FAquilaBattleRecord::Write(const FString& Directory) const
{
    auto& Files=IFileManager::Get();
    const FString File=Directory/AquilaDemo::Leaf(Id);
    if (Directory.IsEmpty() || Files.FileExists(*File)) return false;
    TArray<uint8> Bytes;
    if (!AquilaDemo::Encode(*this,Bytes)) return false;
    const FString Pending=File+TEXT(".")+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".pending");
    return FFileHelper::SaveArrayToFile(Bytes,*Pending,&Files,FILEWRITE_NoReplaceExisting) &&
        Files.Move(*File,*Pending,false,false,false,true);
}

TOptional<FAquilaBattleRecord> FAquilaBattleRecord::Read(const FString& File)
{
    TUniquePtr<FArchive> Source(IFileManager::Get().CreateFileReader(*File, FILEREAD_Silent));
    if (!Source) return {};
    const int64 Size=Source->TotalSize();
    if (Size<=4 || Size>AquilaDemo::MaxBytes) return {};
    TArray<uint8> Bytes;
    Bytes.SetNumUninitialized(int32(Size));
    Source->Serialize(Bytes.GetData(),Size);
    if (!Source->Close() || Source->IsError()) return {};
    FAquilaBattleRecord R;
    if (!AquilaDemo::Intact(Bytes.GetData(),Bytes.Num()) || !AquilaDemo::Decode(Bytes.GetData(),Bytes.Num(),R) ||
        FPaths::GetCleanFilename(File)!=AquilaDemo::Leaf(R.Id)) return {};
    return R;
}

bool FAquilaBattleRecord::Append(const FString& Directory) const
{
    TArray<uint8> Frame;
    if (Directory.IsEmpty() || !AquilaDemo::Encode(*this,Frame)) return false;
    auto& Files=FPlatformFileManager::Get().GetPlatformFile();
    if (Files.FileExists(*(Directory/AquilaDemo::Leaf(Id))) || !Files.CreateDirectoryTree(*Directory)) return false;
    const FString File=Directory/AquilaDemo::Pack(Id.A&255u);
    // Win64 grants one writer, retaining read access on this handle. Check then
    // append without releasing it, so two processes cannot interleave frames.
    TUniquePtr<IFileHandle> Handle(Files.OpenWrite(*File,true,true));
    if (!Handle || Handle->Size()>AquilaDemo::PackLimit-Frame.Num()-AquilaDemo::Prefix) return false;
    int32 Skipped=0;
    auto Unique=[&Frame](const uint8* Data,int32 Length)
    {
        // The immutable ID follows the 12-byte recipe header. Avoid constructing
        // turret inventories just to compare keys, even for older rules.
        return Length<32 || FMemory::Memcmp(Data+12,Frame.GetData()+12,16)!=0;
    };
    if (!AquilaDemo::Scan(*Handle,Unique,Skipped)) return false;
    const int32 Size=Frame.Num();
    Frame.InsertUninitialized(0,AquilaDemo::Prefix);
    FMemory::Memcpy(Frame.GetData(),"AQP1",4);
    Frame[4]=uint8(Size);
    Frame[5]=uint8(Size>>8);
    Frame[6]=uint8(~Frame[4]);
    Frame[7]=uint8(~Frame[5]);
    return Handle->SeekFromEnd() && Handle->Write(Frame.GetData(),Frame.Num()) && Handle->Flush(true);
}

void FAquilaBattleRecord::List(const FString& Directory,TArray<FAquilaBattleRecord>& History,int32& Unreadable)
{
    History.Reset();
    Unreadable=0;
    if (Directory.IsEmpty()) return;
    TArray<FString> Entries;
    IFileManager::Get().FindFiles(Entries,*(Directory/TEXT("*.aqdemo")),true,false);
    TSet<FGuid> Seen;
    auto Add=[&](FAquilaBattleRecord& Record)
    {
        bool Duplicate=false;
        Seen.Add(Record.Id,&Duplicate);
        if (Duplicate) ++Unreadable;
        else History.Add(MoveTemp(Record));
    };
    for (const FString& Entry : Entries)
    {
        auto R=Read(Directory/Entry);
        if (R) Add(*R);
        else ++Unreadable;
    }
    Entries.Reset();
    IFileManager::Get().FindFiles(Entries,*(Directory/TEXT("*.aqpack")),true,false);
    for (const FString& Entry : Entries)
    {
        const uint32 Bucket=uint32(FCString::Strtoi(*Entry.Mid(8,2),nullptr,16));
        if (Entry!=AquilaDemo::Pack(Bucket)) { ++Unreadable; continue; }
        auto& Files=FPlatformFileManager::Get().GetPlatformFile();
        TUniquePtr<IFileHandle> Handle(Files.OpenRead(*(Directory/Entry)));
        auto Visit=[&](const uint8* Data,int32 Length)
        {
            FAquilaBattleRecord R;
            if (AquilaDemo::Decode(Data,Length,R) && (R.Id.A&255u)==Bucket) Add(R);
            else ++Unreadable;
            return true;
        };
        if (!Handle || Handle->Size()==0 || !AquilaDemo::Scan(*Handle,Visit,Unreadable)) ++Unreadable;
    }
    History.Sort([](const auto& A,const auto& B){ return A.Date>B.Date; });
}

void FAquilaBattleRecord::Begin(FAquilaCampaign& C) const
{
    C=FAquilaCampaign();
    C.BeginDuel(Carriers,true);
    auto& Flight=C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition);
    for (int32 Side=0; Side<2; ++Side)
        for (int32 I=0; I<FAquilaCarrierStores::MaxFighters; ++I)
            if (Vacant[Side] & (1<<I))
            {
                auto& F=Flight.Stores[Side].Fighters[I];
                F.Leg=EAquilaEscortLeg::Vacant;
                F.Hull=F.Shield=0.;
                F.ShotsLeft=F.SeekersLeft=0;
            }
}
