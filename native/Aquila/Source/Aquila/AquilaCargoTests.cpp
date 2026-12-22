#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaCargo.h"
#include "AquilaBattleRecord.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaCargoTest,"Aquila.Combat.Cargo",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FAquilaCargoTest::RunTest(const FString&)
{
    const FString Root=FPaths::ProjectSavedDir()/TEXT("Automation")/FGuid::NewGuid().ToString();
    const FString Folder=Root/TEXT("Cargo"), Mirror=Root/TEXT("Mirror");
    FAquilaCargo C;
    if (!TestTrue(TEXT("Empty profile"),C.Load(Folder) && !C.Total() && C.Job==INDEX_NONE)) return false;
    TestTrue(TEXT("No free equipment, invalid sources or unearned salvage"),
        !C.FitSuit() && !C.Dispatch(-1) && !C.Dispatch(3) && !C.Dispatch(1) && !C.Dispatch(2) &&
        !C.Open(0) && !C.Open(-1) && !C.Open(6));
    const FGuid Wreck=FGuid::NewGuid();
    if (!TestTrue(TEXT("Dispatch reserves a single salvage run"),C.Dispatch(2,Wreck) && !C.Dispatch(0) &&
        C.Remaining==15. && !C.Advance(-1.) && C.Advance(4.) && C.Save())) return false;
    FAquilaCargo Resumed;
    if (!TestTrue(TEXT("Paused trip restored"),Resumed.Load(Folder) && Resumed.Remaining==11. &&
        Resumed.Job==2 && Resumed.Recovered.Contains(Wreck))) return false;
    if (!TestTrue(TEXT("One completed delivery"),Resumed.Advance(11.) && Resumed.Advance(90.) &&
        Resumed.Job==INDEX_NONE && !Resumed.Dispatch(2,Wreck))) return false;
    TestTrue(TEXT("Stale delivery rolled back"),!C.Advance(11.) && C.Remaining==11. && C.Boxes[0]==0);
    for (int32 N : Resumed.Boxes) TestEqual(TEXT("One sealed box per grade"),N,1);
    TestTrue(TEXT("No resources before opening"),!Resumed.Total() && Resumed.LastTier==INDEX_NONE);

    // A second isolated fixture begins from the identical saved seed.
    for (const TCHAR* Leaf : {TEXT("Cargo0.aqc"),TEXT("Cargo1.aqc")})
    {
        TArray<uint8> Bytes;
        if (!FFileHelper::LoadFileToArray(Bytes,*(Folder/Leaf)) ||
            !FFileHelper::SaveArrayToFile(Bytes,*(Mirror/Leaf))) return false;
    }
    FAquilaCargo Twin;
    // The twin receives timber before opening its crates. Its original rolls
    // must still match the first hold, down to every grade and quantity.
    const int32 Logs[FAquilaCargo::Tiers]={0,2};
    const FGuid Forest=FGuid::NewGuid();
    if (!TestTrue(TEXT("Only valid timber with a fresh receipt updates a legacy hold"),
        Twin.Load(Mirror) && !Twin.Timber && !Twin.Deposit(Logs,FGuid(),0,2) &&
        !Twin.Deposit(Logs,Forest,0,-1) && !Twin.Deposit(Logs,Forest,0,3) &&
        !Twin.Deposit(Logs,Forest,2,2) && !Twin.Recovered.Contains(Forest) &&
        Twin.Deposit(Logs,Forest,0,2) && Twin.Load(Mirror) && Twin.Deposit(Logs,Forest,0,2) &&
        Twin.Timber==2 && !Twin.Total() && Twin.Boxes[1]==3 && Twin.Recovered.Contains(Forest))) return false;
    for (int32 T=5; T>=0; --T)
    {
        if (!C.Load(Folder)) return false;
        auto Stale=C;
        const int32 Before=C.Total();
        if (!TestTrue(TEXT("Each grade opens exactly once"),C.Open(T) && !C.Open(T) && Twin.Open(T) &&
            C.LastTier==T && !C.Boxes[T])) return false;
        TestTrue(TEXT("Stale opening cannot spend a crate"),!Stale.Open(T) && Stale.Boxes[T]==1 && Stale.Total()==Before);
        if (!Resumed.Load(Folder)) return false;
        int32 Granted=0;
        for (int32 Grade=0; Grade<C.Tiers; ++Grade)
        {
            const int32 Type=C.LastType[Grade], N=C.LastAmount[Grade];
            TestTrue(TEXT("Independent grade roll survives reload"),Resumed.LastType[Grade]==Type &&
                Resumed.LastAmount[Grade]==N && Twin.LastType[Grade]==Type && Twin.LastAmount[Grade]==N);
            TestTrue(TEXT("Exactly one stack at each covered grade"),Grade>T ? (Type==INDEX_NONE && !N) :
                (Type>=0 && Type<C.Types && N>0 && (!Grade || N>C.LastAmount[Grade-1])));
            for (int32 I=0; I<C.Types; ++I)
                TestEqual(TEXT("Only the revealed stack changes"),Resumed.Stock[Grade][I],Stale.Stock[Grade][I]+(I==Type ? N : 0));
            Granted+=N;
        }
        TestEqual(TEXT("Cargo total persisted"),Resumed.Total(),Before+Granted);
    }
    if (!TestTrue(TEXT("A timber balance survives opening crates without changing their rolls"),
        Twin.Load(Mirror) && Twin.Timber==2 && Twin.Total()==C.Total() && Twin.Boxes[1]==2)) return false;
    Twin.Timber=MAX_int32;
    if (!TestTrue(TEXT("Overflow rejects both crates and timber"),
        !Twin.Deposit(Logs,FGuid::NewGuid(),0,1) && Twin.Boxes[1]==2 && Twin.Load(Mirror) && Twin.Timber==2)) return false;
    TestEqual(TEXT("Gray box is fixed"),C.LastAmount[0],10);
    int32 Gray=0;
    for (int32 N : C.Stock[0]) Gray+=N;
    const int32 Before=C.Total();
    if (!TestTrue(TEXT("Fit suit once"),C.FitSuit() && !C.FitSuit() && C.Total()==Before-5)) return false;
    for (int32 N : C.Stock[0]) Gray-=N;
    TestEqual(TEXT("Lowest grade spent first"),Gray,5);
    TestTrue(TEXT("Claim and suit persist"),Resumed.Load(Folder) && Resumed.bSuit && !Resumed.Dispatch(2,Wreck));
    TestTrue(TEXT("Airless planet"),Resumed.Dispatch(1) && Resumed.Duration==12. && Resumed.Advance(12.) &&
        Resumed.Boxes[2]+Resumed.Boxes[3]+Resumed.Boxes[4]==1);
    TestTrue(TEXT("Gentle planet"),Resumed.Dispatch(0) && Resumed.Duration==9. && Resumed.Advance(9.) &&
        Resumed.Boxes[0]+Resumed.Boxes[1]==1);
    TArray<FString> Slots;
    IFileManager::Get().FindFiles(Slots,*(Folder/TEXT("*.aqc")),true,false);
    TestEqual(TEXT("Two alternating snapshots"),Slots.Num(),2);
    const FString Broken=Root/TEXT("Broken");
    const TArray<uint8> Partial={0,1,2,3};
    TestTrue(TEXT("Invalid profile blocks further writes"),FFileHelper::SaveArrayToFile(Partial,*(Broken/TEXT("Cargo1.aqc"))) &&
        !C.Load(Broken) && !C.Dispatch(0) && !C.Save());

    // One contested site per battle, even if both sides die. Entering the
    // site excludes the old salvage dispatch but grants no free crates.
    const FString Orbit=Root/TEXT("Orbit");
    TArray<FAquilaBattleRecord> History;
    History.SetNum(4);
    for (auto& Fight : History) Fight.Id=FGuid::NewGuid();
    History[1].Lost=3;
    History[1].bArena=true;
    History[2].Lost=1;
    History[3].Lost=2;
    const FGuid Arena=History[1].Id, Carrier=History[2].Id;
    if (!TestTrue(TEXT("Only actual losses yield sites"),C.Load(Orbit) && Resumed.Load(Orbit) &&
        C.NextSite(History)==1 && !C.ClaimSite(FGuid()) && C.ClaimSite(Arena) && C.NextSite(History)==2 &&
        !C.ClaimSite(Arena) && !C.Dispatch(2,Arena))) return false;
    TestTrue(TEXT("Stale reservation rolls back"),!Resumed.ClaimSite(Arena) && Resumed.Recovered.IsEmpty());
    if (!TestTrue(TEXT("Existing dispatch excludes claimed carrier and keeps its clock"),
        Resumed.Load(Orbit) && Resumed.NextSite(History)==2 && Resumed.Dispatch(2,Carrier) &&
        !Resumed.ClaimSite(Carrier) && Resumed.NextSite(History)==3 && Resumed.Advance(3.))) return false;
    for (int32 N : Resumed.Boxes) TestEqual(TEXT("No site reward on entry"),N,0);
    const int32 Shipment[6]={8,0,3,1,0,2}, Empty[6]={}, Negative[6]={1,0,0,0,0,-1};
    const int32 Full[6]={0,0,0,0,0,MAX_int32};
    if (!TestTrue(TEXT("Reject empty, invalid and overbooked grades before crediting any"),
        !Resumed.Deposit(Empty) && !Resumed.Deposit(Negative) && !Resumed.Deposit(Full) &&
        !Resumed.Boxes[0] && !Resumed.Boxes[5] && Resumed.Deposit(Shipment))) return false;
    TestTrue(TEXT("No overflow or stale second credit"),!Resumed.Deposit(Full) &&
        !C.Deposit(Shipment) && !C.Boxes[0] && !C.Boxes[5]);
    if (!TestTrue(TEXT("Deposit and old trip resume together"),C.Load(Orbit) && C.Remaining==12. &&
        C.Job==2 && !C.Total() && C.LastTier==INDEX_NONE && C.Advance(12.))) return false;
    for (int32 T=0; T<C.Tiers; ++T)
        TestEqual(TEXT("Exactly one docked shipment plus legacy delivery"),C.Boxes[T],Shipment[T]+1);
    TestTrue(TEXT("Can open the shipment and exhaust all remaining sites"),
        C.Open(5) && C.Boxes[5]==2 && C.Total()>0 && C.ClaimSite(History[3].Id) &&
        Resumed.Load(Orbit) && Resumed.NextSite(History)==INDEX_NONE && Resumed.Boxes[5]==2);
    const FGuid Receipt=FGuid::NewGuid();
    TestTrue(TEXT("An interrupted shipyard acknowledgment cannot duplicate a deposit"),
        Resumed.Deposit(Shipment,Receipt) && C.Load(Orbit) && C.Deposit(Shipment,Receipt) &&
        C.Boxes[0]==17 && C.Boxes[5]==4 && C.Recovered.Contains(Receipt));
    if (!TestTrue(TEXT("Original hold and idle presses"),Resumed.Load(Orbit) &&
        !C.HasRobot(C.Scout) && !C.HasRobot(C.Hauler) && !C.FinishRobot(-1) && !C.FinishRobot(C.RobotCount))) return false;
    const int32 Supplies=C.Total();
    if (!TestTrue(TEXT("One kit per press with stale write protection"),C.FinishRobot(C.Hauler) &&
        !C.FinishRobot(C.Hauler) && !Resumed.FinishRobot(C.Scout) && !Resumed.HasRobot(C.Scout) &&
        Resumed.Load(Orbit) && Resumed.HasRobot(C.Hauler) && !Resumed.HasRobot(C.Scout))) return false;
    if (!TestTrue(TEXT("Assembly preserves a real delivery and prior kit purchases"),Resumed.Dispatch(0) &&
        Resumed.Advance(2.) && Resumed.FinishRobot(C.Scout) && C.Load(Orbit) && C.HasRobot(C.Scout) &&
        C.HasRobot(C.Hauler) && C.Remaining==7. && !C.Dispatch(0) && C.Total()==Supplies &&
        C.Boxes[0]==17 && C.Boxes[5]==4 && C.Recovered.Contains(Receipt))) return false;
    if (!TestTrue(TEXT("Original vacuum kit survives first robot"),C.Load(Folder) && C.bSuit &&
        C.FinishRobot(C.Scout) && Resumed.Load(Folder) && Resumed.bSuit && Resumed.HasRobot(C.Scout))) return false;
    UE_LOG(LogTemp,Display,TEXT("Robots | saved both kits, pending delivery, original vacuum kit and old stock"));
    UE_LOG(LogTemp,Display,TEXT("Atlas cargo | both wreck classes | exclusive claims | atomic shipments"));
    UE_LOG(LogTemp,Display,TEXT("Cargo | six tiers | all sources | seed, rollback and reload checked"));
    return true;
}
#endif
