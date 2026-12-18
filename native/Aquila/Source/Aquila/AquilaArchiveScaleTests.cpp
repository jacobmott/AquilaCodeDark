#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaBattleRecord.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryWriter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaArchiveScaleTest,"Aquila.Combat.ArchiveScale",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FAquilaArchiveScaleTest::RunTest(const FString&)
{
    constexpr int32 Count=100000;
    const FString Root=FPaths::ProjectSavedDir()/TEXT("Automation")/FGuid::NewGuid().ToString();
    auto Path=[&](int32 Bucket){ return Root/FString::Printf(TEXT("Battles-%02X.aqpack"),uint32(Bucket)); };
    auto Key=[](int32 I,int32 Kind){ return FGuid(uint32(I),0x4151444D,1,uint32(Kind)); };
    auto Arena=[](int32 I){ return ((I^(I>>8))&1)!=0; }; // Alternate within each shard.
    const int64 Epoch=FDateTime(2026,1,1).GetTicks();
    auto& Files=IFileManager::Get();

    // Two real codec writes provide the first row of shards 0 and 1. This is
    // synthetic archive data, not a simulation or a playback benchmark.
    TArray<uint8> Samples[2];
    const double Started=FPlatformTime::Seconds();
    for (int32 I=0; I<2; ++I)
    {
        FAquilaBattleRecord R;
        R.Id=Key(I,0);
        R.Ship[0]=Key(I,1);
        R.Ship[1]=Key(I,2);
        R.Date=FDateTime(Epoch+I);
        R.Ticks=7200;
        R.Lost=1;
        R.bArena=Arena(I);
        if (!R.bArena) R.Carriers=FAquilaDuelLoadout::Carriers();
        if (!TestTrue(TEXT("Validated frame"),R.Append(Root) &&
            FFileHelper::LoadFileToArray(Samples[I],*Path(I)) && Samples[I].Num()>=95)) return false;
    }

    int64 Bytes=0;
    for (int32 Bucket=0; Bucket<256; ++Bucket)
    {
        TArray<uint8> Batch;
        Batch.Reserve((Count/256+1)*Samples[0].Num());
        FMemoryWriter Writer(Batch,true);
        for (int32 I=Bucket<2 ? Bucket+256 : Bucket; I<Count; I+=256)
        {
            // AQP1 frame, 12-byte AQDM header, three GUIDs, UTC ticks, recipe, CRC.
            const int32 Payload=Batch.Num()+8;
            Batch.Append(Samples[int32(Arena(I))]);
            Writer.Seek(Payload+12);
            FGuid Battle=Key(I,0), Left=Key(I,1), Right=Key(I,2);
            int64 When=Epoch+I;
            Writer << Battle << Left << Right << When;
            const int32 Trailer=Batch.Num()-4;
            uint32 Crc=FCrc::MemCrc32(Batch.GetData()+Payload,Trailer-Payload);
            Writer.Seek(Trailer);
            Writer << Crc;
        }
        if (!TestTrue(TEXT("Write a complete shard batch"),!Writer.IsError() &&
            FFileHelper::SaveArrayToFile(Batch,*Path(Bucket),&Files,FILEWRITE_Append))) return false;
        Bytes+=Files.FileSize(*Path(Bucket));
    }
    const int64 Expected=int64(Count/2)*(Samples[0].Num()+Samples[1].Num());
    if (!TestEqual(TEXT("All framed bytes accounted for"),Bytes,Expected)) return false;

    TArray<FAquilaBattleRecord> History;
    int32 Bad=0;
    const double BeforeList=FPlatformTime::Seconds();
    FAquilaBattleRecord::List(Root,History,Bad);
    const double Loaded=FPlatformTime::Seconds();
    if (!TestTrue(TEXT("100,000 distinct readable records"),History.Num()==Count && Bad==0)) return false;
    for (int32 I=0; I<Count; ++I)
    {
        const auto& R=History[Count-1-I];
        if (R.Id!=Key(I,0) || R.Ship[0]!=Key(I,1) || R.Ship[1]!=Key(I,2) ||
            R.Date.GetTicks()!=Epoch+I || R.bArena!=Arena(I))
        {
            AddError(FString::Printf(TEXT("Archive identity, ordering or recipe mismatch at %d"),I));
            return false;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Archive scale | 100000 synthetic | 50000 per type | 256 packs | %lld bytes | batch %.3f s | list %.3f s | all IDs and order verified"),
        Bytes,BeforeList-Started,Loaded-BeforeList);
    return true;
}
#endif
