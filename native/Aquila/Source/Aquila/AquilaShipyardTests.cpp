#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaShipyard.h"
#include "AquilaCargo.h"
#include "AquilaWood.h"
#include "AquilaRefitTrial.h"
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
    {
        FAquilaBase Preview;
        TestTrue(TEXT("The route names the crate gate before the price"),Preview.NextHull().Contains(TEXT("8 more crates")));
        Preview.Secured=7;
        TestTrue(TEXT("One remaining crate"),Preview.NextHull().EndsWith(TEXT("1 more crate")));
        Preview.Secured=8;
        Preview.Stock=7;
        TestTrue(TEXT("One short and no stock already deducted"),Preview.NextHull().EndsWith(TEXT("1 more supply")) &&
            Preview.StockAfter(8)==TEXT("Need 1 more") && Preview.Stock==7);
        Preview.Stock=26;
        TestTrue(TEXT("Ready to build with eighteen left"),Preview.StockAfter(8)==TEXT("18 left") &&
            Preview.FleetBrief().Contains(TEXT("Corvette ready")));
        Preview.Fleet[0]=AquilaShipyard::MaxFleet;
        TestFalse(TEXT("A full yard offers no empty berth"),Preview.HasBerth());
    }
    const auto Site=AquilaAtlas::Describe(0,0,0);
    {
        constexpr int64 Ordered=1700000000;
        constexpr int32 Machine=AquilaShipyard::HarvesterTier;
        const FString Bay=Root/TEXT("Commissions");
        FAquilaShipyard Port,Other;
        if (!TestTrue(TEXT("Check home port, class, local crates, clock and stock before payment"),
            Port.Load(Bay) && Port.Found(0) && Port.Found(1) &&
            !Port.Commission(2,0,Ordered) && !Port.Commission(0,INDEX_NONE,Ordered) &&
            !Port.Commission(0,Machine+1,Ordered) && !Port.Commission(0,0,0) &&
            !Port.Commission(0,0,double(MAX_int64)) && !Port.Commission(0,1,Ordered) &&
            !Port.Commission(0,2,Ordered) && Port.Bases[0].Stock==15 && !Port.bFault)) return false;
        Port.Bases[1].Secured=8;
        if (!TestTrue(TEXT("A paid order reserves construction only at this port across reloads"),
            Port.Commission(1,1,Ordered) && Port.Bases[1].Stock==7 &&
            !Port.Commission(1,Machine,Ordered) && !Port.Build(1,0) &&
            Port.Commission(0,Machine,Ordered+.75) && Port.Load(Bay) &&
            Port.Bases[1].OrderTier==1 && Port.Bases[1].ReadyAt==Ordered+8 &&
            Port.Bases[1].Stock==7 && Port.Bases[1].NextSerial==2 && Port.Bases[1].Unlocked==0 &&
            !Port.Pick(1,1) && Port.Bases[0].Stock==11 && !Port.Bases[0].bHarvester &&
            !Port.CollectOrder(1,Ordered-1) && !Port.CollectOrder(1,Ordered+7) &&
            !Port.CollectOrder(0,Ordered+5.74) && Other.Load(Bay))) return false;
        if (!TestTrue(TEXT("Hand off the paid corvette exactly once and reject a stale claimant"),
            Port.CollectOrder(1,Ordered+8) && !Other.CollectOrder(1,Ordered+8) && Other.bFault &&
            !Port.CollectOrder(1,Ordered+9) && Port.Load(Bay) && Port.Bases[1].Stock==7 &&
            Port.Bases[1].Fleet[1]==1 && Port.Bases[1].Berths[1][0]==2 &&
            Port.Bases[1].Fit.Tier==1 && Port.Bases[1].Unlocked==1 && !Port.Bases[1].ReadyAt &&
            !Port.Commission(1,1,Ordered+9) && !Port.bFault)) return false;
        auto Invalid=Port;
        Invalid.Bases[1].ReadyAt=Ordered;
        if (!TestTrue(TEXT("Reject an orphan timer"),!Invalid.Save() && Invalid.bFault)) return false;
        Invalid=Port;
        Invalid.Bases[0].bHarvester=true;
        if (!TestTrue(TEXT("Cannot own and order the same upgrade"),!Invalid.Save() && Invalid.bFault)) return false;
        if (!TestTrue(TEXT("A completed machine waits offline without charging twice or adding a ship"),
            Port.Load(Bay) && Port.CollectOrder(0,Ordered+86400) && Port.Load(Bay) && Port.Bases[0].bHarvester &&
            !Port.Bases[1].bHarvester && !Port.Commission(0,Machine,Ordered+86400) &&
            Port.Bases[0].NextSerial==2 && Port.Bases[0].Stock==11)) return false;
        const auto Ocean=AquilaAtlas::Describe(0,4,3);
        if (!TestTrue(TEXT("The local shipbuilder keeps working while a cutter is away"),
            Port.Commission(0,0,Ordered+86400) && Port.Launch(Ocean) && Port.Load(Bay) &&
            Port.Battle.bHarvester && Port.Bases[0].Stock==0 && Port.Bases[0].OrderTier==0 &&
            !Port.CollectOrder(0,Ordered+86410) && !Port.Commission(1,0,Ordered+86410))) return false;
        Invalid=Port;
        Invalid.Battle.bHarvester=false;
        if (!TestTrue(TEXT("Deployed equipment must match the home port"),!Invalid.Save())) return false;
        if (!TestTrue(TEXT("The cutter carries its second logger through a landing reload"),
            Port.Battle.DeployGuards() && Port.Battle.StartConvoy() && Port.Save() && Port.Load(Bay) &&
            Port.Battle.bHarvester && Port.Battle.Landing.Harvesters==2)) return false;
        UE_LOG(LogTemp,Display,TEXT("Shipyard | paid orders, berth delivery, offline collection, stale claims and local harvester checked"));
    }
#include "AquilaVisitTests.inl"
#include "AquilaWreckTests.inl"
#include "AquilaRefitTests.inl"
#include "AquilaDesignTests.inl"
#include "AquilaRescueTests.inl"
    // Original flight first, then second runs with one and two available slots.
    for (int32 ExtraSlots : {0,1,2})
    for (bool LoseShip : {false,true})
    {
        FAquilaShipyard Port;
        const FString Bay=Root/FString::Printf(TEXT("Drill%s%d"),LoseShip ? TEXT("Loss") : TEXT("Return"),ExtraSlots);
        const auto Ocean=AquilaAtlas::Describe(0,4,3);
        FAquilaLandingPlan Plan;
        Plan.Roles[0]=EAquilaWalkerOrder::Siege;
        Plan.Roles[1]=EAquilaWalkerOrder::Flight;
        auto& Raid=Port.Battle;
        const bool Building=ExtraSlots==2 && !LoseShip;
        if (!TestTrue(TEXT("Reload a drill with both opening orders intact"),
            Ocean.Danger==1 && Ocean.HasColony() && Port.Load(Bay) && Port.Found(0) &&
            (!Building || Port.Commission(0,0,100)) &&
            Port.Launch(Ocean,FGuid(),Plan) && Raid.DeployGuards() && Raid.StartDrill() &&
            Port.Save() && Port.Load(Bay) && Raid.bDrilling && !Raid.StartDrill() &&
            Raid.Opening.Roles[0]==Plan.Roles[0] && Raid.Opening.Roles[1]==Plan.Roles[1])) return false;
        Raid.Ships.Reset();
        Raid.bHarvesting=Raid.bSalvaging=false;
        const int32 GrayCrates=ExtraSlots==1 ? Raid.Fit.Capacity()-1 : 0;
        const int32 GroundCrates=ExtraSlots ? ExtraSlots : 2;
        const int32 ExpectedIron=ExtraSlots ? 2*ExtraSlots : 2;
        if (ExtraSlots)
        {
            Raid.Landed=Raid.Delivered[0]=GrayCrates;
            Raid.Tick(25.f);
            if (!TestTrue(TEXT("Second order survives reload and delays all shore cargo"),
                Raid.OrderSecondRun() && Port.Save() && Port.Load(Bay) && Raid.Landing.bSecondRun &&
                !Raid.OrderSecondRun() && !Raid.DrilledIron() && !Raid.ShoreCargo)) return false;
        }
        Raid.Tick(40.1f);
        if (!TestTrue(TEXT("The iron is still at risk until the jump"),
            Raid.Landing.bWon && Raid.DrilledIron()==ExpectedIron && Raid.Landed==GrayCrates+GroundCrates &&
            !Port.DeliveryIron && !Port.Resolve())) return false;
        Raid.Extract();
        if (LoseShip) Raid.Hull=Raid.Shield=0.f;
        Raid.Tick(4.1f);
        if (!TestTrue(TEXT("Only a surviving ship delivers iron"),
            Port.Save() && Port.Load(Bay) && Port.Resolve() && !Port.Resolve() && Port.Load(Bay) &&
            Port.ShipLost()==LoseShip && Port.DeliveryId.IsValid()!=LoseShip &&
            Port.DeliveryIron==(LoseShip ? 0 : ExpectedIron))) return false;
        if (LoseShip) continue;
        if (Building && !TestTrue(TEXT("An iron receipt preserves and temporarily locks the paid order"),
            Port.Bases[0].OrderTier==0 && !Port.CollectOrder(0,106))) return false;
        FAquilaCargo Hold;
        const FString Store=Bay/TEXT("DrillHold");
        auto Transfer=[&](){return Hold.Deposit(Port.Delivery,Port.DeliveryId,Port.DeliveryIron);};
        if (!TestTrue(TEXT("A crash before acknowledgment cannot duplicate crates or gray iron"),
            Hold.Load(Store) && !Hold.Deposit(Port.Delivery,FGuid(),ExpectedIron) &&
            !Hold.Deposit(Port.Delivery,Port.DeliveryId,5) && Transfer() &&
            Hold.Load(Store) && Port.Load(Bay) && Transfer() && Hold.Boxes[1]==GroundCrates && Hold.Boxes[0]==GrayCrates &&
            Hold.Stock[0][0]==ExpectedIron && Hold.Total()==ExpectedIron && Port.AckDelivery() && !Port.AckDelivery() &&
            Port.Load(Bay) && !Port.DeliveryIron && !Port.DeliveryId.IsValid())) return false;

        if (Building && !TestTrue(TEXT("The new cutter arrives after cargo handoff"),
            Port.CollectOrder(0,106) && Port.Load(Bay) && Port.Bases[0].Berths[0][0]==2)) return false;

        // Reuse this saved visit and its crate count to isolate the pending
        // delivery format from combat. A fresh receipt models a third load.
        if (!ExtraSlots) continue;
        Port.Delivery[0]=GrayCrates;
        Port.Delivery[1]=GroundCrates;
        Port.DeliveryId=FGuid::NewGuid();
        Port.DeliveryIron=3*GroundCrates;
        auto Invalid=Port;
        Invalid.DeliveryIron=GroundCrates==1 ? 6 : 5;
        if (!TestTrue(TEXT("Reject six iron in one shore crate and five iron in two"),
            !Invalid.Save() && Invalid.bFault)) return false;
        const FGuid Receipt=Port.DeliveryId;
        const int32 TotalIron=ExpectedIron+Port.DeliveryIron;
        if (!TestTrue(TEXT("Three loads survive both journals and an interrupted acknowledgment"),
            Port.Save() && Port.Load(Bay) && Port.DeliveryIron==3*GroundCrates && Port.DeliveryId==Receipt &&
            Transfer() && Port.Load(Bay) && Hold.Load(Store) && Transfer() && Hold.Recovered.Contains(Receipt) &&
            Hold.Boxes[0]==2*GrayCrates && Hold.Boxes[1]==2*GroundCrates && Hold.Stock[0][0]==TotalIron &&
            Hold.Total()==TotalIron && !Hold.Timber && Port.AckDelivery() && Port.Load(Bay) &&
            !Port.DeliveryIron && !Port.DeliveryId.IsValid())) return false;
    }
    UE_LOG(LogTemp,Display,TEXT("Iron receipts | one and two runs | partial hold | departure loss | retry verified"));
    UE_LOG(LogTemp,Display,TEXT("Iron receipts | synthetic third load | 3 and 6 iron | reload and retry verified"));
    for (int32 Spaces : {1,2,3})
    for (bool LoseShip : {false,true})
    {
        FAquilaShipyard Port;
        const FString Bay=Root/FString::Printf(TEXT("Forest%s%d"),LoseShip ? TEXT("Loss") : TEXT("Return"),Spaces);
        FAquilaLandingPlan Plan;
        Plan.Roles[0]=EAquilaWalkerOrder::Siege;
        Plan.Roles[1]=EAquilaWalkerOrder::Flight;
        auto& Raid=Port.Battle;
        if (!TestTrue(TEXT("Assign guards to a logging site"),
            Port.Load(Bay) && Port.Found(0) && Port.Launch(AquilaAtlas::Describe(0,4,3),FGuid(),Plan) &&
            Raid.DeployGuards())) return false;
        Raid.Ships.Reset();
        Raid.bHarvesting=Raid.bSalvaging=false;
        const int32 GrayCrates=Raid.Fit.Capacity()-Spaces;
        Raid.Landed=Raid.Delivered[0]=GrayCrates;
        const int32 Timber=Spaces*2;
        const int32 Finish=1290+(Spaces-1)*900;
        if (!TestTrue(TEXT("Each free slot reserves one trip before any cargo is credited"),
            Raid.StartLogging() && !Raid.StartDrill() && Raid.Landing.TimberLoads==Spaces &&
            Raid.Landing.FinishTick()==Finish && !Raid.FreeSlots() && Raid.Landed==GrayCrates)) return false;
        Raid.Tick(34.f+(Spaces-1)*30.f);
        if (!TestTrue(TEXT("A forest reload preserves the last unload without crediting cargo"),
            Port.Save() && Port.Load(Bay) && Raid.bLogging && !Raid.bDrilling && !Raid.OrderSecondRun() &&
            Raid.Landing.TimberLoads==Spaces && Raid.Landing.FinishTick()==Finish && !Raid.FreeSlots() &&
            !Raid.HarvestedTimber() && !Raid.ShoreCargo && !Port.DeliveryTimber)) return false;
        Raid.Tick(9.f);
        if (!TestTrue(TEXT("Each trip carries two timber and one matching shore crate"),
            Raid.Landing.Tick==Finish && Raid.Landing.bWon && Raid.ShoreCargo==Spaces && Raid.HarvestedTimber()==Timber &&
            Raid.Landed==GrayCrates+Spaces && !Raid.DrilledIron() && !Port.Resolve())) return false;
        Raid.Extract();
        if (LoseShip) Raid.Hull=Raid.Shield=0.f;
        Raid.Tick(4.1f);
        if (!TestTrue(TEXT("A ship lost on the way home leaves no timber delivery"),
            Port.Save() && Port.Load(Bay) && Port.Resolve() && !Port.Resolve() && Port.Load(Bay) &&
            Port.ShipLost()==LoseShip && Port.DeliveryId.IsValid()!=LoseShip && !Port.DeliveryIron &&
            Port.DeliveryTimber==(LoseShip ? 0 : Timber) && !Port.DeliveryWoodKind)) return false;
        if (LoseShip) continue;
        FAquilaShipyard Invalid=Port;
        Invalid.DeliveryIron=1;
        if (!TestTrue(TEXT("A pending delivery cannot combine both routes or count gray salvage"),
            !Invalid.Save() && Invalid.bFault)) return false;
        FAquilaCargo Hold;
        const FString Store=Bay/TEXT("ForestHold");
        auto Transfer=[&](){return Hold.Deposit(Port.Delivery,Port.DeliveryId,Port.DeliveryIron,
            Port.DeliveryTimber,Port.DeliveryWoodKind,Port.DeliveryForestDanger);};
        if (!TestTrue(TEXT("Reload both sides of the timber delivery before acknowledgment"),
            Hold.Load(Store) && Transfer() && Hold.Load(Store) && Port.Load(Bay) && Transfer() &&
            Hold.Boxes[0]==GrayCrates && Hold.Boxes[1]==Spaces && !Hold.Timber && !Hold.Total() &&
            Port.DeliveryForestDanger==1 && Hold.SealedTimber(1)==Timber && Hold.Open(1) &&
            Hold.Load(Store) && Transfer() && Hold.Timber==Timber && Hold.LastTimber==Timber &&
            Hold.WoodUnits(Hold.LastWoodKind)==Timber && !Hold.SealedTimber(1) && Hold.Boxes[1]==Spaces-1 &&
            Port.AckDelivery() && !Port.AckDelivery() && Port.Load(Bay) && !Port.DeliveryId.IsValid() &&
            !Port.DeliveryTimber && !Port.DeliveryIron && !Port.DeliveryForestDanger)) return false;
    }
    UE_LOG(LogTemp,Display,TEXT("Timber receipts | one, two and three trips | departure loss | retry verified"));
    // Use real coastal addresses. Leave one slot to avoid the repeat-trip
    // patrol. On the same cedar world a suspended WVEA landing still pays pine.
    {
        const FString Store=Root/TEXT("WoodHold");
        FAquilaCargo Hold;
        int32 TotalWood=0;
        struct FStand { int32 System,Planet,Kind; bool Legacy,Loss; };
        const FStand Stands[]={{5,2,1,true,false},{5,2,1,false,true},{5,2,1,false,false},
            {9,4,2,false,false},{3,4,3,false,false}};
        for (const auto& Stand:Stands)
        {
            const auto World=AquilaAtlas::Describe(0,Stand.System,Stand.Planet);
            const FString Bay=Root/FString::Printf(TEXT("Stand%d_%d_%d"),Stand.System,int32(Stand.Legacy),int32(Stand.Loss));
            FAquilaLandingPlan Plan;
            if (World.Danger==4) Plan.Roles[0]=EAquilaWalkerOrder::Assault;
            FAquilaShipyard Port;
            auto& Raid=Port.Battle;
            if (!TestTrue(TEXT("Deploy on the expected forest world"),
                World.HasColony() && World.Danger==Stand.Kind+1 && AquilaWood::Kind(World)==Stand.Kind &&
                Port.Load(Bay) && Port.Found(0) && Port.Launch(World,FGuid(),Plan) && Raid.DeployGuards())) return false;
            Raid.Ships.Reset();
            Raid.bHarvesting=Raid.bSalvaging=false;
            Raid.Landed=Raid.Delivered[0]=Raid.Fit.Capacity()-1;
            if (Stand.Legacy) Raid.bLogging=true;
            else if (!TestTrue(TEXT("Reserve one wood load"),Raid.StartLogging() && Raid.Landing.TimberLoads==1)) return false;
            Raid.Tick(20.f);
            if (!TestTrue(TEXT("Restore the active harvest before pickup"),Port.Save() && Port.Load(Bay))) return false;
            Raid.Tick(24.f);
            const int32 Amount=Stand.Legacy ? 1 : 2;
            const int32 Band=Stand.Legacy || Stand.Loss ? 0 : World.Danger;
            if (!TestTrue(TEXT("Only a successful landing puts timber at risk in orbit"),
                Raid.Landing.bWon && Raid.ShoreCargo==1 && Raid.HarvestedTimber()==Amount)) return false;
            Raid.Extract();
            if (Stand.Loss) Raid.Hull=Raid.Shield=0.f;
            Raid.Tick(4.1f);
            if (!TestTrue(TEXT("Resolve and reload the delivery after the battle is cleared"),
                Port.Resolve() && Port.Load(Bay) && Port.ShipLost()==Stand.Loss &&
                Port.DeliveryId.IsValid()!=Stand.Loss && !Port.DeliveryWoodKind && Port.DeliveryForestDanger==Band &&
                Port.DeliveryTimber==(Stand.Loss ? 0 : Amount))) return false;
            if (Stand.Loss) continue;
            FAquilaShipyard Invalid=Port;
            Invalid.DeliveryWoodKind=AquilaWood::Count;
            if (!TestTrue(TEXT("Reject unknown wood on a pending delivery"),!Invalid.Save() && Invalid.bFault)) return false;
            auto Transfer=[&](){return Hold.Deposit(Port.Delivery,Port.DeliveryId,Port.DeliveryIron,
                Port.DeliveryTimber,Port.DeliveryWoodKind,Port.DeliveryForestDanger);};
            TotalWood+=Amount;
            if (!TestTrue(TEXT("Pending wood arrives once and acknowledgment clears the kind"),
                Hold.Load(Store) && Transfer() && Hold.Load(Store) && Port.Load(Bay) && Transfer() &&
                (Stand.Legacy ? Hold.WoodUnits(0)==1 : (Hold.Timber==TotalWood-Amount &&
                    Hold.SealedTimber(Band)==Amount && Hold.Open(Band) && Hold.Load(Store) &&
                    Hold.LastTimber==Amount && Hold.WoodUnits(Hold.LastWoodKind)>=Amount)) &&
                Hold.Timber==TotalWood && Port.AckDelivery() && Port.Load(Bay) &&
                !Port.DeliveryTimber && !Port.DeliveryWoodKind && !Port.DeliveryForestDanger))
                return false;
        }
        UE_LOG(LogTemp,Display,TEXT("Forest holds | legacy pine | loss | sealed danger 2 to 4 | retry verified"));
    }
    for (bool LostDeal : {false,true})
    {
        FAquilaShipyard Miner;
        const auto Ocean=AquilaAtlas::Describe(0,0,1);
        const FString Bay=Root/(LostDeal ? TEXT("LostDeal") : TEXT("SignedDeal"));
        if (!TestTrue(TEXT("Reload signed cargo before banking it"),
            Miner.Load(Bay) && Miner.Found(0) && Miner.Launch(Ocean) && Miner.Battle.ShareMine() &&
            Miner.Save() && Miner.Load(Bay) && Miner.Battle.bSharedMine && !Miner.Battle.ShareMine() &&
            !Miner.DeliveryId.IsValid() && Miner.Bases[0].Stock==8 && !Miner.Bases[0].Secured)) return false;
        Miner.Battle.Ships.Reset();
        Miner.Battle.Extract();
        if (LostDeal)
        {
            Miner.Battle.EscapeLeft=0.f;
            Miner.Battle.Shield=Miner.Battle.Hull=0.f;
            Miner.Battle.bLost=true;
        }
        else Miner.Battle.Tick(4.1f);
        if (!TestTrue(TEXT("Only a safe return pays and only once"),
            Miner.Save() && Miner.Load(Bay) && Miner.Resolve() && !Miner.Resolve() &&
            Miner.Bases[0].Stock==(LostDeal ? 8 : 17) && Miner.Bases[0].Secured==(LostDeal ? 0 : 1) &&
            Miner.ShipLost()==LostDeal && Miner.DeliveryId.IsValid()!=LostDeal &&
            Miner.LastVisit(Ocean)==FAquilaShipyard::EVisit::Shared &&
            (LostDeal || (Miner.Delivery[Ocean.Danger]==1 && Miner.AckDelivery() && !Miner.AckDelivery())))) return false;
    }
    {
        FAquilaShipyard Port;
        FAquilaLandingPlan Plan;
        Plan.Roles[0]=EAquilaWalkerOrder::Assault;
        Plan.Roles[1]=EAquilaWalkerOrder::Siege;
        const auto Ocean=AquilaAtlas::Describe(0,0,1);
        const FString Bay=Root/TEXT("WalkerBay");
        const FGuid Crew=FGuid::NewGuid();
        if (!TestTrue(TEXT("Reject inland and unfunded orders without charging, then combine a crew and a landing"),
            Port.Load(Bay) && Port.Found(0) && !Port.Launch(Site,Crew,Plan) && Port.Gear(0,0,-1) &&
            !Port.Launch(Ocean,Crew,Plan) && Port.Gear(0,0,1) && Port.Bases[0].Stock==15 &&
            Port.Launch(Ocean,Crew,Plan) && Port.Load(Bay) && Port.CrewTicket==Crew &&
            Port.Bases[0].Stock==8 && Port.Battle.ScoutRounds==12 && Port.Battle.DeployGuards() &&
            Port.Save() && Port.Load(Bay) && Port.Battle.Landing.Units[2].Order==Plan.Roles[0] &&
            Port.Battle.Landing.Units[3].Order==Plan.Roles[1] && !Port.Battle.Fit.Gear[0] &&
            !Port.Battle.DeployGuards() && Port.Battle.ScoutRounds==12 && Port.CrewTicket==Crew)) return false;
    }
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

    // Isolate the hardest road from orbit, then extract and bank the wood.
    {
        const FString YardPath=Root/TEXT("Starwood");
        FAquilaShipyard Port;
        if (!Port.Load(YardPath) || !Port.Found(0)) return false;
        for (int32 I=0; I<5; ++I)
        {
            if (!Port.Launch(Site)) return false;
            LoadHold(Port.Battle,10,5);
            Port.Battle.Tick(4.5f);
            if (!Port.Resolve() || !Port.AckDelivery()) return false;
        }
        FAquilaLandingPlan Defense;
        Defense.Roles[0]=EAquilaWalkerOrder::Assault;
        auto& Raid=Port.Battle;
        if (!TestTrue(TEXT("Take the largest hull to a starwood stand"),
            Port.Build(0,1) && Port.Build(0,2) && Port.Build(0,3) &&
            Port.Launch(AquilaAtlas::Describe(0,1,0),FGuid(),Defense) &&
            Raid.DeployGuards() && Raid.StartLogging() && Raid.ForestKind()==4)) return false;
        Raid.Ships.Reset();
        Raid.bHarvesting=Raid.bSalvaging=false;
        Raid.Tick(40.f);
        if (!Port.Save() || !Port.Load(YardPath)) return false;
        Raid.Tick(64.f);
        if (!TestTrue(TEXT("Protect three loads on the hardest road"),
            Raid.HarvestedTimber()==6 && Raid.ShoreCargo==3 && Raid.Delivered[5]==3)) return false;
        Raid.Extract();
        Raid.Tick(4.5f);
        FAquilaCargo Hold;
        const FString Store=Root/TEXT("StarwoodStock");
        if (!TestTrue(TEXT("Preserve a danger five haul through a jump, port reload and hold reload"),
            Port.Resolve() && Port.Load(YardPath) && Port.DeliveryForestDanger==5 && Port.DeliveryTimber==6 &&
            Hold.Load(Store) && Hold.Deposit(Port.Delivery,Port.DeliveryId,Port.DeliveryIron,
                Port.DeliveryTimber,Port.DeliveryWoodKind,Port.DeliveryForestDanger) && Hold.Load(Store) &&
            !Hold.Timber && Hold.Boxes[5]==3 && Hold.SealedTimber(5)==6 && Port.AckDelivery() &&
            Hold.Open(5) && Hold.Load(Store) && Hold.WoodUnits(3)+Hold.WoodUnits(4)==6 && Hold.Timber==6 &&
            !Hold.SealedTimber(5) && Hold.Boxes[5]==2)) return false;
        UE_LOG(LogTemp,Display,TEXT("Timber revealed | 3 danger-five crates | 6 logs | receipt acknowledged"));
    }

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
