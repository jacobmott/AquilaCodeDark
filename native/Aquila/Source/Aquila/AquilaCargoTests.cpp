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

    // Branch an isolated fixture with the same seed and both journal revisions.
    auto CopySlots=[](const FString& Source,const FString& Destination)
    {
        for (const TCHAR* Leaf : {TEXT("Cargo0.aqc"),TEXT("Cargo1.aqc")})
        {
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes,*(Source/Leaf)) ||
                !FFileHelper::SaveArrayToFile(Bytes,*(Destination/Leaf))) return false;
        }
        return true;
    };
    if (!CopySlots(Folder,Mirror)) return false;
    FAquilaCargo Twin;
    // The twin receives timber before opening its crates. Its original rolls
    // must still match the first hold, down to every grade and quantity.
    const int32 Logs[FAquilaCargo::Tiers]={0,2};
    const int32 Single[FAquilaCargo::Tiers]={0,1};
    const int32 Rack[FAquilaCargo::Tiers]={0,3};
    const int32 Split[FAquilaCargo::Tiers]={3,2,1};
    const int32 Mined[FAquilaCargo::Tiers]={0,0,0,0,2};
    const int32 Mismatched[FAquilaCargo::Tiers]={6,0,0,0,1,1};
    const int32 GrayOnly[FAquilaCargo::Tiers]={6};
    for (int32 Iron=-1;Iron<=7;++Iron)
    {
        const bool One=Iron>=0 && Iron<=3;
        const bool Two=One || Iron==4 || Iron==6;
        if (!TestTrue(TEXT("Iron uses one or two matching shore crates across at most three loads"),
            FAquilaCargo::FitsHarvest(Single,Iron,0)==One && FAquilaCargo::FitsHarvest(Mismatched,Iron,0)==One &&
            FAquilaCargo::FitsHarvest(Mined,Iron,0)==Two && FAquilaCargo::FitsHarvest(GrayOnly,Iron,0)==(Iron==0)))
            return false;
    }
    if (!TestTrue(TEXT("Mined iron cannot share a shipment with direct or sealed timber"),
        !FAquilaCargo::FitsHarvest(Mined,3,2) && !FAquilaCargo::FitsHarvest(Mined,6,2,0,4) &&
        !FAquilaCargo::FitsHarvest(Mined,6,0,0,4))) return false;
    if (!TestTrue(TEXT("One legacy timber or two per matching crate, up to three loads"),
        FAquilaCargo::FitsHarvest(Single,0,1) && FAquilaCargo::FitsHarvest(Single,0,2) &&
        !FAquilaCargo::FitsHarvest(Single,0,4) && FAquilaCargo::FitsHarvest(Logs,0,4) &&
        !FAquilaCargo::FitsHarvest(Split,0,6) && FAquilaCargo::FitsHarvest(Rack,0,6) &&
        !FAquilaCargo::FitsHarvest(Rack,0,5) && !FAquilaCargo::FitsHarvest(Rack,0,8))) return false;
    const FGuid Forest=FGuid::NewGuid();
    if (!TestTrue(TEXT("Only valid timber with a fresh receipt updates a legacy hold"),
        Twin.Load(Mirror) && !Twin.Timber && !Twin.Deposit(Logs,FGuid(),0,2) &&
        !Twin.Deposit(Logs,Forest,0,-1) && !Twin.Deposit(Logs,Forest,0,3) &&
        !Twin.Deposit(Logs,Forest,2,2) && !Twin.Deposit(Logs,Forest,0,6) && !Twin.Recovered.Contains(Forest) &&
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
        Twin.Load(Mirror) && Twin.Timber==2 && Twin.WoodUnits(0)==2 && !Twin.WoodUnits(1) &&
        Twin.Total()==C.Total() && Twin.Boxes[1]==2)) return false;
    if (!TestTrue(TEXT("Two logs cannot buy cover"),!Twin.BuildCover() && !Twin.HasCover() && Twin.Timber==2)) return false;
    Twin.Timber=MAX_int32;
    if (!TestTrue(TEXT("Overflow rejects both crates and timber"),
        !Twin.Deposit(Logs,FGuid::NewGuid(),0,1) && Twin.Boxes[1]==2 && Twin.Load(Mirror) && Twin.Timber==2)) return false;
    const int32 Rare[FAquilaCargo::Tiers]={0,0,0,0,0,3};
    const FGuid InvalidWood=FGuid::NewGuid();
    if (!TestTrue(TEXT("A wood kind requires an actual matching shipment"),
        !Twin.Deposit(Rare,InvalidWood,0,0,1) && !Twin.Deposit(Rare,InvalidWood,2,0,4) &&
        !Twin.Deposit(Rare,InvalidWood,0,1,4) && !Twin.Deposit(Rare,InvalidWood,0,6,-1) &&
        !Twin.Deposit(Rare,InvalidWood,0,6,AquilaWood::Count) && !Twin.Deposit(Rare,InvalidWood,0,6,2) &&
        !Twin.Recovered.Contains(InvalidWood) && !Twin.WoodUnits(-1) && !Twin.WoodUnits(AquilaWood::Count)))
        return false;
    // The first non-pine delivery upgrades the existing pine-only save. Both
    // slots must still read, and subsequent receipts must preserve every kind.
    for (int32 Kind=1;Kind<AquilaWood::Count;++Kind)
    {
        int32 Batch[FAquilaCargo::Tiers]={};
        Batch[Kind+1]=3;
        const FGuid Id=FGuid::NewGuid();
        if (!TestTrue(TEXT("Each wood survives a retry under the same receipt"),
            Twin.Deposit(Batch,Id,0,6,Kind) && Twin.Load(Mirror) && Twin.Deposit(Batch,Id,0,6,Kind) &&
            Twin.Timber==2+6*Kind && Twin.WoodUnits(0)==2 && Twin.Boxes[Kind+1]==3)) return false;
        for (int32 K=1;K<=Kind;++K) TestEqual(TEXT("Earlier balances are unchanged"),Twin.WoodUnits(K),6);
    }
    Twin.Timber=MAX_int32-1;
    if (!TestTrue(TEXT("Total overflow cannot grant wood, crates or a receipt"),
        !Twin.Deposit(Rare,InvalidWood,0,6,4) && Twin.Load(Mirror) && !Twin.Recovered.Contains(InvalidWood) &&
        Twin.Timber==26 && Twin.WoodUnits(4)==6 && Twin.Boxes[5]==3)) return false;
    ++Twin.Timber;
    if (!TestTrue(TEXT("A timber total inconsistent with the kinds cannot be saved"),
        !Twin.Save() && Twin.Load(Mirror) && Twin.Timber==26)) return false;
    UE_LOG(LogTemp,Display,TEXT("Wood stock | pine migration | five kinds | retries | grades | overflow verified"));

    // Preserve a copy of the five-species hold to compare its ordinary crate rolls.
    const FString PlainPath=Root/TEXT("Plain"), ReplayPath=Root/TEXT("Replay");
    FAquilaCargo Plain, Replay;
    const FGuid First=FGuid::NewGuid(), Second=FGuid::NewGuid(), High=FGuid::NewGuid();
    if (!TestTrue(TEXT("A sealed haul needs a receipt, matching grade and enough trips"),
        CopySlots(Mirror,PlainPath) && Plain.Load(PlainPath) &&
        !Twin.Deposit(Logs,FGuid(),0,8,0,1) && !Twin.Deposit(Logs,First,0,8,0,2) &&
        !Twin.Deposit(Logs,First,0,8,0,6) && !Twin.Deposit(Logs,First,0,8,0,-1) &&
        !Twin.Deposit(Logs,First,0,8,1,1) && !Twin.Deposit(Logs,First,2,8,0,1) &&
        !Twin.Deposit(Single,First,0,8,0,1) && !Twin.Deposit(Logs,First,0,18,0,1) &&
        !Twin.Recovered.Contains(First) && !Twin.SealedTimber(-1) && !Twin.SealedTimber(6))) return false;
    if (!TestTrue(TEXT("Kestrel returns a single sealed crate for either fitting"),
        FAquilaCargo::FitsHarvest(Single,0,3,0,1) && FAquilaCargo::FitsHarvest(Single,0,5,0,1) &&
        !FAquilaCargo::FitsHarvest(Logs,0,3,0,1) && !FAquilaCargo::FitsHarvest(Single,0,5,0,2))) return false;
    for (int32 N=-1;N<=20;++N)
    {
        const bool Possible=N==2 || N==4 || N==6 || N==8 || N==12 || N==18;
        TestEqual(TEXT("One to three trips by one to three harvesters"),FAquilaCargo::FitsHarvest(Rack,0,N,0,1),Possible);
    }
    if (!TestTrue(TEXT("Two green hauls and a yellow haul survive reload without crediting any timber"),
        Twin.Deposit(Logs,First,0,8,0,1) && Twin.Deposit(Rack,Second,0,18,0,1) &&
        Twin.Deposit(Rare,High,0,12,0,5) && Twin.Load(Mirror) && Twin.Deposit(Logs,First,0,8,0,1) &&
        Twin.Boxes[1]==7 && Twin.Boxes[5]==6 && Twin.SealedTimber(1)==8 && Twin.SealedTimber(5)==12 &&
        !Twin.LastTimber && Twin.LastWoodKind==INDEX_NONE && Twin.Timber==26 &&
        CopySlots(Mirror,ReplayPath) && Replay.Load(ReplayPath))) return false;
    for (int32 K=0;K<AquilaWood::Count;++K)
        TestEqual(TEXT("Sealing leaves existing stock untouched"),Twin.WoodUnits(K),Plain.WoodUnits(K));
    Twin.Stock[0][0]=MAX_int32;
    if (!TestTrue(TEXT("A full stockroom rejects the whole reveal"),
        !Twin.Open(1) && Twin.Boxes[1]==7 && Twin.SealedTimber(1)==8 && !Twin.LastTimber &&
        Twin.Timber==26 && Twin.Load(Mirror))) return false;

    // Replay the yellow box first. Its wood and the two green rolls must stay
    // fixed even though this changes the ordinary resource stream.
    if (!TestTrue(TEXT("Opening yellow leaves the green queue sealed"),
        Replay.Open(5) && Replay.LastTimber==12 && Replay.SealedTimber(1)==8)) return false;
    const int32 YellowKind=Replay.LastWoodKind;
    auto CheckReveal=[&](int32 Grade,int32 Amount,int32 Next)
    {
        auto Stale=Twin;
        if (!TestTrue(TEXT("One whole haul per box in delivery order"),
            Twin.SealedTimber(Grade)==Amount && Twin.Open(Grade) && Plain.Open(Grade) &&
            Twin.LastTimber==Amount && Twin.SealedTimber(Grade)==Next && Twin.Boxes[Grade]==Stale.Boxes[Grade]-1 &&
            !Stale.Open(Grade) && Stale.SealedTimber(Grade)==Amount)) return false;
        const int32 Kind=Twin.LastWoodKind;
        if (!TestTrue(TEXT("Species persists across reload and alternate opening order"),
            (Grade==5 ? (Kind==3 || Kind==4) && Kind==YellowKind :
                (Kind==0 || Kind==1) && Replay.Open(Grade) && Replay.LastWoodKind==Kind && Replay.LastTimber==Amount) &&
            Twin.Load(Mirror) && Twin.LastWoodKind==Kind && Twin.LastTimber==Amount &&
            Twin.Timber==Stale.Timber+Amount && Twin.SealedTimber(Grade)==Next)) return false;
        for (int32 K=0;K<AquilaWood::Count;++K)
            TestEqual(TEXT("Only the revealed species increases"),Twin.WoodUnits(K),Stale.WoodUnits(K)+(K==Kind ? Amount : 0));
        for (int32 T=0;T<FAquilaCargo::Tiers;++T)
            TestTrue(TEXT("Regular loot rolls are unchanged"),Twin.LastType[T]==Plain.LastType[T] && Twin.LastAmount[T]==Plain.LastAmount[T]);
        return TestTrue(TEXT("Regular loot also reached stock"),Twin.Total()==Plain.Total());
    };
    if (!CheckReveal(1,8,18) || !CheckReveal(1,18,0) || !CheckReveal(5,12,0)) return false;
    if (!TestTrue(TEXT("Spent receipts cannot reseal timber and ordinary crates clear the last bonus"),
        Twin.Deposit(Logs,First,0,8,0,1) && Twin.Deposit(Rack,Second,0,18,0,1) && Twin.Boxes[1]==5 &&
        !Twin.SealedTimber(1) && Twin.Open(1) && Twin.Load(Mirror) && !Twin.LastTimber &&
        Twin.LastWoodKind==INDEX_NONE && Twin.Timber==64 && !Twin.SealedTimber(5))) return false;
    UE_LOG(LogTemp,Display,TEXT("Sealed timber | whole hauls | ordered reveals | fixed species | ordinary loot | retries checked"));

    // The ordinary-roll control still has its AQC5 balance of two pine and six of each other wood.
    if (!TestTrue(TEXT("Older stock starts without cover"),Plain.Load(PlainPath) && !Plain.HasCover() &&
        Plain.Timber==26 && FAquilaCargo::CoverCost==4)) return false;
    auto StaleKit=Plain;
    if (!TestTrue(TEXT("Cover spends pine then cedar once, without touching ordinary loot"),
        Plain.BuildCover() && Plain.HasCover() && !Plain.BuildCover() && !StaleKit.BuildCover() &&
        !StaleKit.HasCover() && StaleKit.Timber==26 && Plain.Load(PlainPath) && Plain.HasCover() &&
        !Plain.BuildCover() && Plain.Timber==22 && !Plain.WoodUnits(0) && Plain.WoodUnits(1)==4 &&
        Plain.WoodUnits(2)==6 && Plain.WoodUnits(3)==6 && Plain.WoodUnits(4)==6 &&
        Plain.Total()==StaleKit.Total())) return false;

    for (int32 Crates=4;Crates<=6;++Crates)
    {
        const FString FleetPath=Root/FString::Printf(TEXT("Fleet%d"),Crates);
        FAquilaCargo FleetHold;
        const FGuid Receipt=FGuid::NewGuid();
        int32 Manifest[FAquilaCargo::Tiers]={0,Crates-1};
        if (!TestTrue(TEXT("Each two-worker trip requires a matching slot"),
            FleetHold.Load(FleetPath) && !FleetHold.Deposit(Manifest,Receipt,0,4*Crates,0,1))) return false;
        ++Manifest[1];
        if (!TestTrue(TEXT("Two ships return one sealed haul and retries cannot duplicate it"),
            FleetHold.Deposit(Manifest,Receipt,0,4*Crates,0,1) && FleetHold.Load(FleetPath) &&
            FleetHold.Deposit(Manifest,Receipt,0,4*Crates,0,1) && FleetHold.Boxes[1]==Crates &&
            !FleetHold.Timber && FleetHold.SealedTimber(1)==4*Crates && FleetHold.Open(1) &&
            FleetHold.Load(FleetPath) && !FleetHold.SealedTimber(1) && FleetHold.Timber==4*Crates)) return false;
    }
    const FString KitPath=Root/TEXT("GuardCover");
    FAquilaCargo Kit;
    const FGuid KitReceipt=FGuid::NewGuid();
    if (!TestTrue(TEXT("Sealed timber cannot pay for guard cover"),
        Kit.Load(KitPath) && Kit.Deposit(Logs,KitReceipt,0,4,0,1) && Kit.Deposit(Rare,FGuid::NewGuid(),0,6,0,5) &&
        Kit.Load(KitPath) && !Kit.HasCover() && !Kit.BuildCover() && !Kit.Timber &&
        Kit.SealedTimber(1)==4 && Kit.SealedTimber(5)==6 && Kit.Open(1) && Kit.Timber==4)) return false;
    const int32 KitWood=Kit.LastWoodKind;
    if (!TestTrue(TEXT("Spend the entire reveal and retain its history, unopened haul and receipt"),
        Kit.BuildCover() && Kit.Load(KitPath) && Kit.HasCover() && !Kit.Timber && !Kit.WoodUnits(KitWood) &&
        Kit.LastTimber==4 && Kit.LastWoodKind==KitWood && Kit.SealedTimber(5)==6 &&
        Kit.Deposit(Logs,KitReceipt,0,4,0,1) && Kit.Boxes[1]==1 && !Kit.SealedTimber(1))) return false;
    if (!TestTrue(TEXT("New timber stays in stock after a kit is built"),
        Kit.Open(5) && Kit.Open(1) && Kit.Load(KitPath) && Kit.HasCover() && !Kit.BuildCover() &&
        !Kit.LastTimber && !Kit.SealedTimber(5) && Kit.Timber==6)) return false;
    UE_LOG(LogTemp,Display,TEXT("Guard cover | 4 open logs | cheapest first | stale purchase | sealed haul | reload verified"));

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
