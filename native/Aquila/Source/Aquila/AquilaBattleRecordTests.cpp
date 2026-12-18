#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaBattleRecord.h"
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaBattleRecordTest,"Aquila.Combat.BattleRecord",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FAquilaBattleRecordTest::RunTest(const FString&)
{
    const FString Root=FPaths::ProjectSavedDir()/TEXT("Automation")/FGuid::NewGuid().ToString();
    FAquilaBattleRecord R;
    R.Date=FDateTime::UtcNow();
    R.Id=FGuid::NewGuid();
    R.Ship[0]=FGuid::NewGuid();
    R.Ship[1]=FGuid::NewGuid();
    R.Ticks=120*60*60;
    R.Lost=1;
    R.Checksum=0xCE45FE67;
    R.Carriers=FAquilaDuelLoadout::Carriers();
    auto& Fit=R.Carriers.Resolute;
    Fit.bEscort=true;
    Fit.PrepareRack();
    auto& Guns=Fit.Rack->Stock;
    if (!TestTrue(TEXT("At least two fitted items"),Guns.Num()>=2)) return false;
    Guns[0].Mount=INDEX_NONE;
    Guns[1].Ammo=EAquilaAmmo::Phase;
    Guns[1].bIntercept=true;
    R.Vacant[0]=2;
    const FString Leaf=R.Id.ToString(EGuidFormats::Digits)+TEXT(".aqdemo");
    if (!TestTrue(TEXT("Write an hour-length recipe"),R.Write(Root))) return false;
    R.Checksum++;
    TestFalse(TEXT("A repeated ID cannot replace the original"),R.Write(Root));
    const auto Read=FAquilaBattleRecord::Read(Root/Leaf);
    if (!TestTrue(TEXT("Read carrier record"),Read.IsSet())) return false;
    TestTrue(TEXT("Keep both identities, result and length"),!Read->bArena && Read->Ship[0]==R.Ship[0] &&
        Read->Ship[1]==R.Ship[1] && Read->Ticks==R.Ticks && Read->Lost==1 &&
        Read->Date==R.Date && Read->Checksum==0xCE45FE67);
    FAquilaCampaign C;
    Read->Begin(C);
    const auto& Stock=C.Loadout.Resolute.Rack->Stock;
    const auto& Wing=C.DuelStats->Flight->Stores[0];
    TestTrue(TEXT("Unassigned inventory keeps its index"),Stock.Num()==Guns.Num() && Stock[0].Mount==INDEX_NONE &&
        Stock[1].Ammo==EAquilaAmmo::Phase && Stock[1].bIntercept);
    TestTrue(TEXT("Serviced wing preserves vacancies"),Wing.Fighters[0].Leg==EAquilaEscortLeg::Berthed &&
        Wing.Fighters[1].Leg==EAquilaEscortLeg::Vacant && Wing.Fighters[1].Hull==0. && !Wing.Fighters[1].ShotsLeft);

    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes,*(Root/Leaf))) return false;
    const int32 CarrierBytes=Bytes.Num();
    auto Reject=[this,&Root,&Leaf,&Bytes](const TCHAR* Name)
    {
        const FString File=Root/Name/Leaf;
        return TestTrue(Name,FFileHelper::SaveArrayToFile(Bytes,*File) && !FAquilaBattleRecord::Read(File));
    };
    Bytes.Last()^=1;
    Reject(TEXT("Corrupt"));
    Bytes[6]^=1; // Unsupported rules revision with a correct file CRC.
    const uint32 Crc=FCrc::MemCrc32(Bytes.GetData(),CarrierBytes-4);
    FMemory::Memcpy(Bytes.GetData()+CarrierBytes-4,&Crc,sizeof(Crc));
    Reject(TEXT("Incompatible"));
    Bytes.SetNum(24);
    Reject(TEXT("Truncated"));
    Bytes.SetNumZeroed(1025);
    Reject(TEXT("Oversized"));
    R.Id=FGuid::NewGuid();
    Guns[0].Mount=Guns[1].Mount;
    TestFalse(TEXT("Duplicate mounts rejected"),R.Write(Root));
    Guns[0].Mount=INDEX_NONE;
    R.Vacant[0]=1<<FAquilaCarrierStores::MaxFighters;
    TestFalse(TEXT("Nonexistent berth rejected"),R.Write(Root));
    R.Vacant[0]=0;
    R.bArena=R.bSwap=true;
    TestFalse(TEXT("Implausible arena duration rejected"),R.Write(Root));
    R.Ticks=7200;
    R.Id.A=0x2234563a;
    auto& Fighter=R.Fighters.Side[1];
    Fighter.Armor=16;
    Fighter.bHullPlus=true;
    Fighter.Mount[2]=EAquilaArenaTurret::Echo;
    if (!TestTrue(TEXT("Write fighter record"),R.Write(Root))) return false;
    const FString ArenaFile=Root/(R.Id.ToString(EGuidFormats::Digits)+TEXT(".aqdemo"));
    const auto Arena=FAquilaBattleRecord::Read(ArenaFile);
    TestTrue(TEXT("Recreate upgraded fighter"),Arena && Arena->bArena && Arena->bSwap &&
        Arena->Fighters.Side[1].Armor==16 && Arena->Fighters.Side[1].bHullPlus &&
        Arena->Fighters.Side[1].Mount[2]==EAquilaArenaTurret::Echo);
    if (!FFileHelper::LoadFileToArray(Bytes,*ArenaFile)) return false;
    UE_LOG(LogTemp,Display,TEXT("Battle recipes | carrier %d bytes | arena %d bytes"),CarrierBytes,Bytes.Num());

    const FString Packed=Root/TEXT("Packed");
    const FString PackLeaf=TEXT("Battles-3A.aqpack");
    auto Carrier=Read.GetValue();
    Carrier.Id.A=0x1234563a;
    if (!TestTrue(TEXT("Carrier and arena append to the same pack"),Carrier.Append(Packed) && R.Append(Packed))) return false;
    TestFalse(TEXT("Duplicate packed battle rejected"),Carrier.Append(Packed));
    TArray<uint8> Pack;
    if (!FFileHelper::LoadFileToArray(Pack,*(Packed/PackLeaf))) return false;
    if (!TestEqual(TEXT("Eight extra bytes per recipe"),Pack.Num(),CarrierBytes+Bytes.Num()+16)) return false;
    TestTrue(TEXT("Payload stays compatible"),FMemory::Memcmp(Pack.GetData()+CarrierBytes+16,Bytes.GetData(),Bytes.Num())==0);
    TArray<FAquilaBattleRecord> Records;
    int32 Bad=0;
    FAquilaBattleRecord::List(Packed,Records,Bad);
    TestTrue(TEXT("Packed recipes are readable"),Records.Num()==2 && Bad==0 &&
        Records.ContainsByPredicate([&](const auto& B){ return B.Id==Carrier.Id && B.Vacant[0]==2; }) &&
        Records.ContainsByPredicate([&](const auto& B){ return B.Id==R.Id && B.Fighters.Side[1].Mount[2]==EAquilaArenaTurret::Echo; }));
    TestTrue(TEXT("Legacy records stay readable beside packs"),Read->Write(Packed));
    TestFalse(TEXT("Loose ID cannot be appended again"),Read->Append(Packed));
    FAquilaBattleRecord::List(Packed,Records,Bad);
    TestTrue(TEXT("One combined history"),Records.Num()==3 && !Bad);

    // A torn payload can claim part of the next successful append. Recover both
    // neighbors without rewriting any bytes or interpreting the partial recipe.
    const FString Torn=Root/TEXT("Torn");
    TArray<uint8> Partial=Pack;
    Partial.SetNum(Pack.Num()-6);
    if (!FFileHelper::SaveArrayToFile(Partial,*(Torn/PackLeaf))) return false;
    FAquilaBattleRecord::List(Torn,Records,Bad);
    TestTrue(TEXT("Truncated tail is skipped"),Records.Num()==1 && Records[0].Id==Carrier.Id && Bad==1);
    if (!TestTrue(TEXT("Can append after interrupted write"),R.Append(Torn))) return false;
    FAquilaBattleRecord::List(Torn,Records,Bad);
    TestTrue(TEXT("Resynchronize after truncated payload"),Records.Num()==2 && Bad==1);
    if (!FFileHelper::LoadFileToArray(Bytes,*(Torn/PackLeaf))) return false;
    TestTrue(TEXT("Original prefix preserved"),Bytes.Num()>Partial.Num() &&
        FMemory::Memcmp(Bytes.GetData(),Partial.GetData(),Partial.Num())==0);

    const FString Damaged=Root/TEXT("Damaged");
    TArray<uint8> Many;
    for (int32 I=0; I<128; ++I) Many.Append(Pack);
    Many[4]^=1; // Corrupt frame length.
    Many[CarrierBytes+16+12]^=1; // Corrupt next recipe's ID without updating its CRC.
    if (!FFileHelper::SaveArrayToFile(Many,*(Damaged/PackLeaf))) return false;
    FAquilaBattleRecord::List(Damaged,Records,Bad);
    TestTrue(TEXT("Resynchronize and suppress duplicates across read windows"),Records.Num()==2 && Bad>=253);
    UE_LOG(LogTemp,Display,TEXT("Battle packs | carrier and arena %d bytes | damaged and duplicate entries skipped"),Pack.Num());
    return true;
}
#endif
