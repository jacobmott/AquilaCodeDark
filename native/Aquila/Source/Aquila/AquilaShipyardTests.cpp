#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaShipyard.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Crc.h"
#include "Serialization/MemoryWriter.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaShipyardTest,"Aquila.Combat.Shipyard",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FAquilaShipyardTest::RunTest(const FString&)
{
    const FString Root=FPaths::ProjectSavedDir()/TEXT("Automation")/FGuid::NewGuid().ToString();
    const FString Folder=Root/TEXT("Yard");
    FAquilaShipyard Y,Z;
    const auto Site=AquilaAtlas::Describe(0,0,0);
    if (!TestTrue(TEXT("A local yard is mandatory and unique"),
        Y.Load(Folder) && !Y.Launch(Site) && !Y.Found(-1) && !Y.Found(AquilaAtlas::Galaxies) &&
        Y.Found(0) && !Y.Found(0) && !Y.Send(0,1) && Y.Found(1) && !Y.Send(0,0))) return false;
    if (!TestTrue(TEXT("Only a cutter and the stock fit are initially available"),
        Y.Bases[0].Docked()==1 && Y.Bases[0].Bays()==6 && Y.Bases[0].Fit.Cost()==7 &&
        !Y.Pick(0,1) && !Y.Build(0,1) && !Y.Build(0,3) && !Y.Gear(0,4,1) &&
        !Y.Gear(0,-1,1) && !Y.Gear(0,0,2) && Y.Gear(0,4,-1) && !Y.Gear(0,4,-1) &&
        Y.Bases[0].Fit.Capacity()==6 && Y.Gear(0,4,1) && Y.Bases[0].Fit.Capacity()==10 &&
        Z.Load(Folder))) return false;
    if (!TestTrue(TEXT("Only one launch, no concurrent spending, no editing in orbit"),
        Y.Launch(Site) && Y.Serial==1 && Y.Bases[0].Docked()==0 && Y.Bases[0].Stock==8 &&
        !Z.Launch(Site) && Z.bFault && Z.Bases[0].Stock==15 && !Z.Save() &&
        !Y.Launch(Site) && !Y.Found(2) && !Y.Gear(0,0,-1) && !Y.Build(1,0) && !Y.Send(1,0) &&
        !Y.Resolve() && Z.Load(Folder) && Z.bActive && Z.Battle.Threats()==Y.Battle.Threats())) return false;

    // Controlled post-wave manifests exercise the economy independently of weapon tuning.
    auto LoadHold=[](FAquilaOrbitBattle& Battle,int32 Count,int32 Ore,int32 Grade=1)
    {
        Battle.Ships.Reset();
        Battle.BreakLeft=80.f;
        Battle.Landed=Count;
        Battle.Delivered[Grade]=Count;
        Battle.Ore=Ore;
        Battle.Extract();
    };
    LoadHold(Z.Battle,8,3);
    Z.Battle.Fit.Gear[0]=0;
    Z.Battle.Tick(.75f);
    if (!TestTrue(TEXT("Charging jump restores exposed cargo and gear without banking"),
        Z.Save() && Y.Load(Folder) && Y.bActive && Y.Serial==1 && Y.Battle.Landed==8 &&
        Y.Battle.EscapeLeft>0.f && Y.Battle.Fit.Gear[0]==0 && !Y.DeliveryId.IsValid() &&
        !Y.Resolve() && Y.Bases[0].Stock==8 && !Y.Bases[0].Recovered)) return false;
    Y.Battle.Tick(3.5f);
    if (!TestTrue(TEXT("Terminal reload, one credit, unused gear and one pending delivery"),
        Y.Battle.bExtracted && Y.Save() && Z.Load(Folder) && Z.Resolve() && !Z.Resolve() &&
        Z.Bases[0].Berths[0].Num()==1 && Z.Bases[0].Berths[0][0]==1 && Z.Bases[0].Stock==24 &&
        Z.Bases[0].Secured==8 && Z.DeliveryId.IsValid() && Z.Delivery[1]==8 && !Z.Launch(Site) &&
        Y.Load(Folder) && Y.DeliveryId==Z.DeliveryId && Y.AckDelivery() && !Y.AckDelivery() &&
        !Z.AckDelivery() && Z.bFault && !Z.Resolve())) return false;
    if (!TestTrue(TEXT("Green cargo grants only the recycler, uninstalled at its home base"),
        Y.Bases[0].Recovered==AquilaShipyard::Recycler && !Y.Bases[0].Installed &&
        !Y.Bases[1].Recovered)) return false;
    if (!TestTrue(TEXT("Freight debits immediately and arrives once after two work days"),
        Y.Send(0,1) && !Y.Send(0,1) && Y.Bases[0].Stock==18 && Y.Bases[1].Stock==15 &&
        Y.Work(1) && Y.Days==1 && Z.Load(Folder) && Z.From==0 && Z.To==1 && Z.Days==1 &&
        Z.Work(0) && !Z.Days && !Z.Work(1) && Z.Bases[1].Stock==19 &&
        Y.Load(Folder) && Y.Bases[1].Stock==19 && !Y.Bases[1].Secured && !Y.Build(1,1))) return false;
    if (!TestTrue(TEXT("Local upgrades, smaller hull trim, recovery and stock limit"),
        Y.Build(0,1) && Y.Bases[0].Docked()==2 && Y.Gear(0,4,1) && Y.Pick(0,0) &&
        Y.Bases[0].Fit.Bays()==6 && Y.Grow(0) && Y.Bases[0].Bays()==7 && Y.Bases[1].Bays()==6 &&
        !Y.Launch(Site) && Y.Work(0) && Y.Work(0) && Y.Work(0) && Y.Work(0) &&
        Y.Pick(0,1) && Y.Launch(Site) && Y.Serial==2)) return false;
    auto Lost=[&LoadHold](FAquilaShipyard& Yard)
    {
        LoadHold(Yard.Battle,4,3);
        Yard.Battle.EscapeLeft=0.f;
        Yard.Battle.Hull=0.f;
        Yard.Battle.Shield=0.f;
        Yard.Battle.bLost=true;
        return Yard.Save();
    };
    const int32 InPort=Y.Bases[0].Stock;
    if (!TestTrue(TEXT("Loss retires a hull and loadout without touching the spare or crediting cargo"),
        Lost(Y) && Z.Load(Folder) && Z.Resolve() && !Z.DeliveryId.IsValid() &&
        Z.Bases[0].Stock==InPort && Z.Bases[0].Secured==8 && Z.Bases[0].Fit.Tier==0 &&
        Z.Bases[0].Docked()==1 && Z.Bases[0].Losses==1 && Z.Bases[1].Stock==19)) return false;

    const FString Fleet=Root/TEXT("Fleet");
    if (!TestTrue(TEXT("Re-select a class to deploy a specific ship, preserving its sibling"),
        Y.Load(Fleet) && Y.Found(0) && Y.Build(0,0) && Y.Bases[0].Berths[0][0]==2 &&
        Y.Pick(0,0) && Z.Load(Fleet) && Z.Bases[0].Berths[0][0]==1 && Z.Launch(Site) &&
        Z.Serial==1 && Lost(Z) && Z.Resolve() && !Z.Bases[0].Recovered && Z.Bases[0].Docked()==1 &&
        Z.Bases[0].Berths[0][0]==2)) return false;

    const FString Recovery=Root/TEXT("Recovery");
    if (!TestTrue(TEXT("After the last ship sinks, dock scrap can fund a new hull with a new serial"),
        Y.Load(Recovery) && Y.Found(0) && Y.Found(1) && Y.Send(0,1) && Y.Launch(Site) && Lost(Y) &&
        Y.Resolve() && Y.Days==1 && Y.Bases[0].Stock==2 && !Y.Launch(Site) && !Y.Build(0,0) &&
        Y.Work(0) && Y.Bases[1].Stock==19 && Y.Build(0,0) && Y.Bases[0].Stock==0 &&
        Y.Bases[0].Berths[0].Num()==1 && Y.Bases[0].Berths[0][0]==2)) return false;

    const FString Capital=Root/TEXT("Capital");
    if (!Y.Load(Capital) || !Y.Found(0)) return false;
    for (int32 I=0; I<5; ++I)
    {
        if (!Y.Launch(Site)) return false;
        LoadHold(Y.Battle,10,5);
        Y.Battle.Tick(4.5f);
        if (!Y.Resolve() || !Y.AckDelivery()) return false;
    }
    if (!TestTrue(TEXT("Research battleship must be earned through intermediate classes"),
        !Y.Build(0,3) && !Y.Build(0,2) && Y.Build(0,1) && Y.Build(0,2) && Y.Build(0,3) &&
        Y.Grow(0) && Y.Grow(0) && !Y.Grow(0) && Z.Load(Capital) &&
        Z.Bases[0].Fit.bRefit && Z.Bases[0].Bays()==11 && Z.Bases[0].Docked()==4 &&
        Z.Launch(Site) && Z.Battle.bUpgraded && Z.Battle.Fit.Tier==3)) return false;
    Z.Battle.Delivered[1]=1;
    if (!TestTrue(TEXT("Unbalanced manifest blocks writes, original mission recoverable"),
        !Z.Save() && Z.bFault && Y.Load(Capital) && Y.bActive && !Y.Battle.Delivered[1])) return false;

    const FString Modules=Root/TEXT("Modules");
    constexpr int32 Recycler=AquilaShipyard::Recycler, Relay=AquilaShipyard::Relay, Both=Recycler|Relay;
    constexpr int64 Start=1700000000;
    auto ReturnCrate=[&](int32 Grade)
    {
        if (!Y.Launch(Site)) return false;
        LoadHold(Y.Battle,1,0,Grade);
        Y.Battle.Tick(4.5f);
        return Y.Resolve() && Y.Delivery[Grade]==1 && Y.DeliveryId.IsValid();
    };
    if (!TestTrue(TEXT("Gray pays no module. Blue grants both without spending the sealed crate"),
        Y.Load(Modules) && Y.Found(0) && Y.Found(1) && ReturnCrate(0) && Y.AckDelivery() &&
        !Y.Bases[0].Recovered && ReturnCrate(2) && !Y.ToggleModule(0,Recycler,Start) &&
        Y.AckDelivery() && Y.Load(Modules) && Y.Bases[0].Recovered==Both && !Y.Bases[0].Installed &&
        !Y.ToggleModule(1,Recycler,Start) && !Y.ToggleModule(0,Both,Start) &&
        !Y.ToggleModule(0,4,Start) && !Y.ToggleModule(0,Recycler,0) && !Y.CollectSupplies(0,Start))) return false;

    const int32 Initial=Y.Bases[0].Stock;
    if (!TestTrue(TEXT("First collection keeps partial progress. Stale and duplicate claims fail"),
        Y.ToggleModule(0,Recycler,Start) && Z.Load(Modules) && !Y.CollectSupplies(0,Start+59) &&
        Y.CollectSupplies(0,Start+95) && !Y.CollectSupplies(0,Start+95) &&
        !Z.CollectSupplies(0,Start+95) && Z.bFault && Y.Load(Modules) &&
        Y.Bases[0].Stock==Initial+1 && Y.Bases[0].Production(Start+95)==35 &&
        !Y.CollectSupplies(1,Start+600) && Y.Bases[1].Stock==15)) return false;
    if (!TestTrue(TEXT("Removal pauses production across reloads. Offline storage stops at six supplies"),
        Y.ToggleModule(0,Recycler,Start+100) && Y.Load(Modules) && !Y.Bases[0].Installed &&
        Y.Bases[0].Production(Start+500)==40 && Y.ToggleModule(0,Recycler,Start+500) &&
        !Y.CollectSupplies(0,Start+519) && Y.CollectSupplies(0,Start+520) && Y.Load(Modules) &&
        Y.Bases[0].Production(Start+5000)==360 && Y.CollectSupplies(0,Start+5000) &&
        Y.Bases[0].Stock==Initial+8 && Y.Bases[0].Production(Start+5000)==0)) return false;
    if (!TestTrue(TEXT("Turning the clock back cannot reclaim elapsed time"),
        !Y.CollectSupplies(0,Start+200) && Y.ToggleModule(0,Recycler,Start+200) &&
        Y.ToggleModule(0,Recycler,Start+201) && Y.Load(Modules) &&
        !Y.CollectSupplies(0,Start+5000) && Y.Bases[0].Stock==Initial+8)) return false;

    const int32 BeforeFreight=Y.Bases[0].Stock;
    if (!TestTrue(TEXT("Relay changes only future departures at this base. Cost and delivery stay unchanged"),
        Y.Send(0,1) && Y.ToggleModule(0,Relay,Start+5000) && Y.Bases[0].Installed==Both &&
        Y.Days==2 && Y.Work(0) && Y.Work(0) && Y.Bases[1].Stock==19 && Y.Load(Modules) &&
        Y.Bases[1].FreightShifts()==2 && Y.Send(0,1) && Y.Days==1 &&
        Y.ToggleModule(0,Relay,Start+5010) && Y.Bases[0].FreightShifts()==2 && Y.Work(0) &&
        !Y.Days && Y.Bases[1].Stock==23 && Y.Bases[0].Stock==BeforeFreight-12)) return false;
    if (!TestTrue(TEXT("Repeat rewards keep installed equipment. Missions lock both module controls"),
        ReturnCrate(5) && Y.AckDelivery() && Y.Bases[0].Recovered==Both && Y.Bases[0].Installed==Recycler &&
        Y.Launch(Site) && !Y.ToggleModule(0,Relay,Start+5060) && !Y.CollectSupplies(0,Start+5060) &&
        Lost(Y) && Y.Resolve() && Y.Bases[0].Installed==Recycler && Y.CollectSupplies(0,Start+5060))) return false;
    const int32 SavedStock=Y.Bases[0].Stock;
    Y.Bases[0].Stock=AquilaShipyard::MaxStock;
    if (!TestTrue(TEXT("A full stockroom leaves finished supplies in the recycler"),
        !Y.CollectSupplies(0,Start+5120) && !Y.bFault && Y.Bases[0].Production(Start+5120)==60)) return false;
    Y.Bases[0].Stock=SavedStock;
    Y.Bases[1].Installed=Recycler;
    if (!TestTrue(TEXT("An unearned installation blocks the write and leaves the last save intact"),
        !Y.Save() && Y.bFault && Z.Load(Modules) && !Z.Bases[1].Installed &&
        Z.Bases[0].Stock==SavedStock)) return false;
    UE_LOG(LogTemp,Display,TEXT("Shipyard | module recovery, offline cap, rollback, stale collection and relay checked"));

    // Write the original, pre-module layout independently of the live serializer.
    const FString V1=Root/TEXT("OldYard");
    TArray<uint8> Bytes;
    FMemoryWriter Writer(Bytes,true);
    auto Words=[&](std::initializer_list<int32> Values) { for (int32 V : Values) Writer << V; };
    uint8 Zero=0;
    Words({0x31595141,1,0});
    Writer << Zero;
    Words({0,-1,-1,0, 0,0,0,0, 0,0,0,0,0,0, -1,0,0,0,0});
    Writer << Zero;
    Words({1,0, 33,1,0,0,5,12,2,0, 1,2,1,1,1, 1,1,0,0,0});
    uint32 Digest=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());
    Writer << Digest;
    if (!TestTrue(TEXT("Read a legacy base and commit with a legacy parent without retroactive awards"),
        FFileHelper::SaveArrayToFile(Bytes,*(V1/TEXT("Shipyard1.aqy"))) && Y.Load(V1) && Y.Bases.Num()==1 &&
        Y.Bases[0].Stock==33 && !Y.Bases[0].Recovered && Y.Grow(0) && Z.Load(V1) && Z.Bases[0].Stock==23 &&
        Z.Bases[0].City==2 && Z.Bases[0].Trips==5 && Z.Bases[0].Secured==12 && !Z.Bases[0].Installed &&
        ReturnCrate(1) && Y.AckDelivery() && Z.Load(V1) && Z.Bases[0].Recovered==Recycler)) return false;
    UE_LOG(LogTemp,Display,TEXT("Shipyard | prior save and mixed revisions upgraded"));

    const FString Broken=Root/TEXT("Broken");
    const TArray<uint8> Partial={0,1,2,3};
    TestTrue(TEXT("Malformed slot makes the folder read-only"),FFileHelper::SaveArrayToFile(Partial,*(Broken/TEXT("Shipyard1.aqy"))) &&
        !Y.Load(Broken) && Y.bFault && !Y.Found(0) && !Y.Save());
    UE_LOG(LogTemp,Display,TEXT("Shipyard | campaign resume, loss, freight, progression and stale writes checked"));
    return true;
}
#endif
