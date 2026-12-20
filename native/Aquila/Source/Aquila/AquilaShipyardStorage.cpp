#include "AquilaShipyard.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Crc.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace AquilaShipyard
{
constexpr int32 MaxBytes=16*1024*1024;
constexpr uint32 LegacyMagic=0x31595141; // AQY1
constexpr uint32 Magic=0x32595141; // AQY2 adds recovered hardware and production per base.
FString Slot(const FString& Folder,uint32 Number)
{
    return Folder/((Number&1u) ? TEXT("Shipyard1.aqy") : TEXT("Shipyard0.aqy"));
}
}

bool FAquilaShipyard::Valid() const
{
    using namespace AquilaShipyard;
    if (Days<0 || Days>2 || (Days ? (From==To || !Bases.Contains(From) || !Bases.Contains(To)) :
        (From!=INDEX_NONE || To!=INDEX_NONE))) return false;
    if (bActive ? (!Battle.bRaid || !Bases.Contains(Battle.World.Galaxy) || Serial<1 ||
        (Battle.bExtracted && Battle.bLost) || DeliveryId.IsValid()) : Serial!=0) return false;
    for (const auto& Pair : Bases)
    {
        const auto& B=Pair.Value;
        if (!RegionValid(Pair.Key) || B.City<1 || B.City>3 || B.Stock<0 || B.Stock>MaxStock ||
            B.NextSerial<2 || B.Losses<0 || B.Trips<0 || B.Trips==MAX_int32 || B.Secured<0 ||
            B.Secured>1000000000 || !TierValid(B.Unlocked) || !TierValid(B.Fit.Tier) ||
            B.Fit.Tier>B.Unlocked || B.Fit.bRefit!=(B.City==3) ||
            (B.Unlocked && B.Secured<FAquilaRaidFit::Price(B.Unlocked))) return false;
        if ((B.Recovered&~(Recycler|Relay)) || (B.Installed&~B.Recovered) ||
            (B.Recovered && (!(B.Recovered&Recycler) || !B.Trips || !B.Secured)) ||
            B.StoredSeconds<0 || B.StoredSeconds>BufferSeconds || B.RunningSince<0 ||
            (B.RunningSince && !(B.Recovered&Recycler)) ||
            (!B.RunningSince && (B.StoredSeconds || (B.Installed&Recycler)))) return false;
        for (int32 N : B.Fit.Gear) if (N<0 || N>11) return false;
        if (B.Fit.Bays()>B.Bays()) return false;
        const bool Deployed=bActive && Battle.World.Galaxy==Pair.Key;
        TSet<int32> Ids;
        for (int32 I=0; I<4; ++I)
        {
            if (B.Fleet[I]!=B.Berths[I].Num() || B.Fleet[I]>MaxFleet || (I>B.Unlocked && B.Fleet[I])) return false;
            for (int32 Id : B.Berths[I])
            {
                if (Id<1 || Id>=B.NextSerial || Ids.Contains(Id)) return false;
                Ids.Add(Id);
            }
        }
        if (B.Docked()+int32(Deployed)>MaxFleet ||
            int64(B.Losses)+B.Docked()+int32(Deployed)!=B.NextSerial-1) return false;
        if (!Deployed)
        {
            if (B.Docked() && !B.Fleet[B.Fit.Tier]) return false;
            continue;
        }
        if (Ids.Contains(Serial) || Serial>=B.NextSerial || Battle.Fit.Tier!=B.Fit.Tier ||
            Battle.Fit.bRefit!=B.Fit.bRefit || Battle.Ore<0 || Battle.Ore>325) return false;
        for (int32 I=0; I<5; ++I)
            if (Battle.Fit.Gear[I]<0 || Battle.Fit.Gear[I]>B.Fit.Gear[I]) return false;
        if (Battle.Fit.Gear[4]!=B.Fit.Gear[4]) return false;
        int32 Cargo=0;
        for (int32 N : Battle.Delivered)
        {
            if (N<0 || N>Battle.Fit.Capacity()) return false;
            Cargo+=N;
        }
        if (Cargo>Battle.Fit.Capacity() || Cargo!=Battle.Landed || Battle.Ore>5*Cargo) return false;
    }
    if (LastGalaxy!=INDEX_NONE)
    {
        const auto* Base=Bases.Find(LastGalaxy);
        if (!Base || !TierValid(LastTier) || LastSerial<=0 || LastSerial>=Base->NextSerial ||
            LastHaul<0 || LastHaul>65 || LastGain<0 || LastGain>6*LastHaul || (bLastLost && LastGain)) return false;
    }
    int32 Count=0;
    for (int32 N : Delivery)
    {
        if (N<0 || N>65) return false;
        Count+=N;
    }
    if (DeliveryId.IsValid()) return !bLastLost && LastGalaxy!=INDEX_NONE && Count>0 && Count==LastHaul;
    return Count==0;
}

bool FAquilaShipyard::Serialize(FArchive& Ar)
{
    uint32 Tag=AquilaShipyard::Magic;
    uint8 Active=uint8(bActive),Lost=uint8(bLastLost);
    int32 Count=Bases.Num();
    Ar << Tag << Revision << Parent << Active << Serial << From << To << Days << DeliveryId;
    for (auto& N : Delivery) Ar << N;
    Ar << LastGalaxy << LastSerial << LastTier << LastHaul << LastGain << Lost << Count;
    const bool Legacy=Ar.IsLoading() && Tag==AquilaShipyard::LegacyMagic;
    if (Ar.IsError() || (!Legacy && Tag!=AquilaShipyard::Magic) || !Revision || (Revision==1 && Parent!=0) ||
        Active>1 || Lost>1 || Count<0 || Count>AquilaAtlas::Galaxies) return false;
    bActive=Active!=0;
    bLastLost=Lost!=0;

    // No generic array deserialization. Bound each count before allocation.
    auto Record=[&Ar,Legacy](FAquilaBase& B)
    {
        Ar << B.Stock << B.City << B.Unlocked << B.Losses << B.Trips << B.Secured << B.NextSerial << B.Fit.Tier;
        for (auto& N : B.Fit.Gear) Ar << N;
        B.Fit.bRefit=B.City==3;
        for (int32 I=0; I<4; ++I)
        {
            Ar << B.Fleet[I];
            if (Ar.IsError() || B.Fleet[I]<0 || B.Fleet[I]>AquilaShipyard::MaxFleet) return false;
            if (Ar.IsLoading()) B.Berths[I].SetNum(B.Fleet[I]);
            for (auto& Id : B.Berths[I]) Ar << Id;
        }
        // Older yards start with empty slots, keeping the original revision
        // and parent checksums intact until the next ordinary save.
        if (!Legacy) Ar << B.Recovered << B.Installed << B.StoredSeconds << B.RunningSince;
        return !Ar.IsError();
    };
    if (Ar.IsLoading())
    {
        for (int32 I=0; I<Count; ++I)
        {
            int32 Key=INDEX_NONE;
            Ar << Key;
            if (Ar.IsError() || !AquilaShipyard::RegionValid(Key) || Bases.Contains(Key)) return false;
            if (!Record(Bases.Add(Key,FAquilaBase{}))) return false;
        }
    }
    else for (auto& Pair : Bases)
    {
        int32 Key=Pair.Key;
        Ar << Key;
        if (!Record(Pair.Value)) return false;
    }
    if (bActive && !Battle.SerializeRaid(Ar)) return false;
    return !Ar.IsError() && Valid();
}

bool FAquilaShipyard::ReadSlot(const FString& Path)
{
    TUniquePtr<IFileHandle> In(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*Path));
    if (!In) return false;
    const int64 Size=In->Size();
    if (Size<64 || Size>AquilaShipyard::MaxBytes) return false;
    TArray<uint8> Bytes;
    Bytes.SetNumUninitialized(int32(Size));
    if (!In->Read(Bytes.GetData(),Size)) return false;
    FMemoryReader Reader(Bytes,true);
    Reader.Seek(Size-4);
    Reader << Checksum;
    if (Reader.IsError() || Checksum!=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()-4)) return false;
    Reader.Seek(0);
    return Serialize(Reader) && Reader.Tell()==Size-4;
}

bool FAquilaShipyard::Load(const FString& Folder)
{
    *this=FAquilaShipyard{};
    auto& Files=IFileManager::Get();
    if (Folder.IsEmpty() || Files.FileExists(*Folder)) return Fault();
    FAquilaShipyard Slots[2];
    for (uint32 I=0; I<2; ++I)
    {
        const FString Path=AquilaShipyard::Slot(Folder,I);
        if (!Files.FileExists(*Path)) continue;
        if (!Slots[I].ReadSlot(Path) || (Slots[I].Revision&1u)!=I) return Fault();
    }
    const int32 Index=Slots[1].Revision>Slots[0].Revision ? 1 : 0;
    const auto& Prior=Slots[1-Index];
    const auto& Current=Slots[Index];
    if (Current.Revision && (Current.Revision-1!=Prior.Revision || Current.Parent!=Prior.Checksum)) return Fault();
    *this=MoveTemp(Slots[Index]);
    Directory=Folder;
    Status=bActive ? TEXT("Expedition in progress.") : Receipt();
    return true;
}

// Only replace the older slot, after a checksummed read-back. Hold an exclusive
// profile lock across the revision check so stale windows cannot spend twice.
bool FAquilaShipyard::Save()
{
    if (bFault || Directory.IsEmpty() || !Valid() || Revision==MAX_uint32) return Fault();
    auto& Platform=FPlatformFileManager::Get().GetPlatformFile();
    if (!Platform.CreateDirectoryTree(*Directory)) return Fault();
    TUniquePtr<IFileHandle> Lock(Platform.OpenWrite(*(Directory/TEXT("Shipyard.lock")),true,false));
    FAquilaShipyard Disk;
    if (!Lock || !Disk.Load(Directory) || Disk.Revision!=Revision || Disk.Checksum!=Checksum) return Fault();
    FAquilaShipyard Next=*this;
    ++Next.Revision;
    Next.Parent=Checksum;
    TArray<uint8> Bytes;
    FMemoryWriter Writer(Bytes,true);
    if (!Next.Serialize(Writer) || Bytes.Num()>AquilaShipyard::MaxBytes-4) return Fault();
    Next.Checksum=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());
    Writer << Next.Checksum;
    const FString Final=AquilaShipyard::Slot(Directory,Next.Revision);
    const FString Pending=Directory/TEXT("Shipyard.pending");
    TUniquePtr<IFileHandle> Out(Platform.OpenWrite(*Pending));
    if (Writer.IsError() || !Out || !Out->Write(Bytes.GetData(),Bytes.Num()) || !Out->Flush(true)) return Fault();
    Out.Reset();
    FAquilaShipyard Check;
    if (!Check.ReadSlot(Pending) || Check.Checksum!=Next.Checksum ||
        !IFileManager::Get().Move(*Final,*Pending,true,false,false,true)) return Fault();
    Revision=Next.Revision;
    Parent=Next.Parent;
    Checksum=Next.Checksum;
    return true;
}
