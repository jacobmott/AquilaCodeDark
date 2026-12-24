#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaCargo.h"
#include "AquilaShipyard.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaFabricationTest,"Aquila.Combat.Fabrication",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FAquilaFabricationTest::RunTest(const FString&)
{
    using C=FAquilaCargo;
    const FString Root=FPaths::ProjectSavedDir()/TEXT("Automation")/FGuid::NewGuid().ToString();
    const FString Folder=Root/TEXT("Hold"),Port=Root/TEXT("Port");
    C Hold,Other;
    FAquilaShipyard Yard;
    const auto Site=AquilaAtlas::Describe(0,0,0);
    if (!TestTrue(TEXT("Both starter presses, then shortages and bounds"),
        Hold.Load(Folder) && Yard.Load(Port) && Yard.Found(0) && Hold.FinishRobot(C::Scout) &&
        !Hold.StartWork(C::MagazineJob) && Hold.FinishRobot(C::Hauler) && !Hold.StartWork(C::MagazineJob) &&
        !Hold.StartWork(-1) && !Hold.StartWork(3) && !Hold.StartWork(C::Scout))) return false;
    Hold.Stock[0][0]=1;
    Hold.Stock[2][0]=13;
    Hold.Stock[1][1]=2;
    Hold.Stock[3][2]=2;
    Hold.Stock[4][4]=7;
    if (!TestTrue(TEXT("Pay low grade first, reject concurrent order and early activation"),
        Hold.Save() && Other.Load(Folder) && Hold.StartWork(C::MagazineJob) &&
        !Other.StartWork(C::MagazineJob) && Other.Units(0)==14 &&
        !Hold.StartWork(C::MagazineJob) && !Hold.ToggleEscort() && !Hold.AdvanceWork(-1.) &&
        !Hold.Stock[0][0] && Hold.Stock[2][0]==12 && Hold.Units(4)==7 &&
        Hold.AdvanceWork(8.) && Hold.Load(Folder) && Hold.Order()==C::MagazineJob &&
        Hold.Progress()>.66 && Hold.AdvanceWork(3.99) && Hold.LoadState()==C::Empty &&
        Hold.AdvanceWork(.02) && Hold.Load(Folder) && Hold.LoadState()==C::Parked &&
        !Hold.NextEscort().IsValid() && !Hold.StartWork(C::MagazineJob) &&
        Hold.ToggleEscort() && Hold.ToggleEscort() && Hold.ToggleEscort())) return false;
    const FGuid First=Hold.NextEscort();
    if (!TestTrue(TEXT("Launch interruption, boarding twice, cannot stand down in orbit"),
        Yard.Launch(Site,First) && Yard.Load(Port) && Yard.CrewTicket==First &&
        !Hold.Board(FGuid::NewGuid()) && Hold.Board(First) && Hold.Load(Folder) && Hold.Board(First) &&
        !Hold.ToggleEscort() && !Hold.StartWork(C::MagazineJob))) return false;
    auto& B=Yard.Battle;
    // Only the pilot's shots consume heavy rounds. Check against the same opening without a magazine.
    FAquilaOrbitBattle Stock=B;
    Stock.ScoutRounds=INDEX_NONE;
    int32 Ticks=0;
    while (B.ScoutRounds==C::MagazineSize && ++Ticks<450) { B.Tick(1.f/30.f); Stock.Tick(1.f/30.f); }
    auto Armor=[](const FAquilaOrbitBattle& Battle)
    {
        float Sum=0.f;
        for (const auto& S:Battle.Ships) if (!S.bFriendly) Sum+=S.Shield+S.Hull;
        return Sum;
    };
    if (!TestTrue(TEXT("First shot spends one round and hits harder. Reload cannot refill it."),
        B.ScoutRounds==11 && Armor(Stock)>Armor(B) &&
        Yard.Save() && Yard.Load(Port) && B.ScoutRounds==11)) return false;
    B.bHarvesting=B.bSalvaging=false;
    B.Ships[0].Hull=0.f;
    B.Tick(.1f);
    B.Ships.Reset();
    B.BreakLeft=90.f;
    B.Service(0);
    // Service advances twenty seconds. Keep any load the shuttle already
    // carried, then add exactly one gray crate to both counts.
    ++B.Landed;
    ++B.Delivered[0];
    const int32 Gray=B.Delivered[0];
    B.Extract();
    B.Tick(4.1f);
    if (!TestTrue(TEXT("Replacement fighter has no pilot upgrade"),
        B.ScoutRounds==INDEX_NONE && B.WingHealth()>0.f && B.bExtracted)) return false;
    if (!TestTrue(TEXT("A lost pilot survives a port reload as a casualty"),
        Yard.Resolve() && Yard.Load(Port) &&
        Yard.bScoutLost && !Yard.ShipLost() && !Yard.Launch(Site) &&
        Hold.ReturnCrew(First,true,false,Yard.Delivery) && Hold.Load(Folder) &&
        Hold.ReturnCrew(First,true,false,Yard.Delivery) && Hold.Boxes[0]==Gray && Yard.AckDelivery())) return false;
    if (!TestTrue(TEXT("Replacement scout requires a paid recipe even after restart"),
        !Hold.FinishRobot(C::Scout) && Hold.HasRobot(C::Hauler) && Hold.NeedsReplacement(C::Scout) &&
        Hold.StartWork(C::Scout) && Hold.AdvanceWork(2.) && Hold.Load(Folder) &&
        Hold.Units(0)==10 && Hold.Units(2)==1 && !Hold.HasRobot(C::Scout) && Hold.AdvanceWork(3.) &&
        Hold.HasRobot(C::Scout) && !Hold.StartWork(C::Scout))) return false;
    if (!TestTrue(TEXT("Next paid sortie"),Hold.StartWork(C::MagazineJob) && Hold.AdvanceWork(12.) &&
        Hold.ToggleEscort() && Yard.Launch(Site,Hold.NextEscort()) && Hold.Board(Yard.CrewTicket))) return false;
    const auto Second=Yard.CrewTicket;
    B.Hull=0.f;
    B.Tick(.1f);
    if (!TestTrue(TEXT("Ship loss with no crates still settles both robots once"),
        B.bLost && Yard.Resolve() && Yard.Load(Port) && Yard.ShipLost() && Yard.bScoutLost &&
        Yard.DeliveryId==Second && Hold.ReturnCrew(Second,true,true,Yard.Delivery) && Yard.AckDelivery() &&
        Hold.Load(Folder) && Hold.NeedsReplacement(C::Scout) && Hold.NeedsReplacement(C::Hauler) &&
        !Hold.FinishRobot(C::Hauler) && Hold.StartWork(C::Hauler) && !Hold.StartWork(C::Scout) &&
        Hold.AdvanceWork(5.) && Hold.StartWork(C::Scout) && Hold.AdvanceWork(5.) && Hold.Load(Folder) &&
        Hold.ReturnCrew(Second,true,true,Yard.Delivery) && Hold.HasRobot(C::Scout) && Hold.HasRobot(C::Hauler) &&
        Hold.Units(0)==2 && !Hold.Units(1) && !Hold.Units(2) && Hold.Units(4)==7 && Hold.Boxes[0]==Gray)) return false;
    if (!TestTrue(TEXT("Standby costs nothing and a safe empty jump returns both robots"),
        Hold.StartWork(C::MagazineJob) && Hold.AdvanceWork(12.) && Hold.ToggleEscort() &&
        Yard.Found(1) && Yard.Launch(AquilaAtlas::Describe(1,0,0),Hold.NextEscort()) &&
        Hold.Board(Yard.CrewTicket))) return false;
    B.Ships.SetNum(1);
    B.Extract();
    B.Tick(4.1f);
    if (!TestTrue(TEXT("No crates required for safe crew return"),
        Yard.Resolve() && Yard.Load(Port) && !Yard.ShipLost() && !Yard.bScoutLost &&
        Hold.ReturnCrew(Yard.CrewTicket,false,false,Yard.Delivery) && Yard.AckDelivery() &&
        Hold.Load(Folder) && Hold.HasRobot(C::Scout) && Hold.HasRobot(C::Hauler) &&
        Hold.LoadState()==C::Empty && !Hold.Units(0) && Hold.Boxes[0]==Gray)) return false;
    UE_LOG(LogTemp,Display,TEXT("Fabrication verified | 12 rounds | stronger hit | pilot loss | ship loss | both replacements | safe return"));
    // Use a fresh delivery receipt for the mined ore, then take the same
    // crew back through the return path. Neither retry should feed the mill twice.
    int32 Loads[C::Tiers]={0,2};
    const int32 BeforeGreen=Hold.Boxes[1];
    const FGuid IronReceipt=FGuid::NewGuid();
    if (!TestTrue(TEXT("Mined iron supplies the next magazine without opening a crate"),
        Hold.Deposit(Loads,IronReceipt,2) && Hold.StartWork(C::MagazineJob) &&
        Hold.AdvanceWork(12.) && Hold.Load(Folder) && Hold.Deposit(Loads,IronReceipt,2) &&
        !Hold.Units(0) && Hold.ToggleEscort())) return false;
    const FGuid Pilot=Hold.NextEscort();
    if (!TestTrue(TEXT("Crewed iron and sealed crates share one receipt"),
        Hold.Board(Pilot) && !Hold.ReturnCrew(Pilot,true,true,Loads,2) &&
        Hold.ReturnCrew(Pilot,false,false,Loads,2) && Hold.Load(Folder) &&
        Hold.ReturnCrew(Pilot,false,false,Loads,2) && Hold.Stock[0][0]==2 &&
        Hold.Boxes[1]==BeforeGreen+4 && Hold.CanMake(C::MagazineJob))) return false;
    const int32 MixedGrades[C::Tiers]={4,1,1};
    const int32 Salvage[C::Tiers]={4};
    if (!TestTrue(TEXT("Up to three iron loads require matching shore crates and a surviving ship"),
        !C::FitsHarvest(Salvage,2,0) && !C::FitsHarvest(MixedGrades,4,0) &&
        C::FitsHarvest(Loads,3,0) && C::FitsHarvest(Loads,6,0) && !C::FitsHarvest(Loads,5,0) &&
        Hold.StartWork(C::MagazineJob) && Hold.AdvanceWork(12.) && Hold.ToggleEscort())) return false;
    const FGuid DoublePilot=Hold.NextEscort();
    if (!TestTrue(TEXT("Crew receipt cannot replace iron already spent after the second haul"),
        Hold.Board(DoublePilot) && !Hold.ReturnCrew(DoublePilot,false,false,MixedGrades,4) &&
        !Hold.ReturnCrew(DoublePilot,true,true,Loads,4) && Hold.ReturnCrew(DoublePilot,false,false,Loads,4) &&
        Hold.Load(Folder) && Hold.Stock[0][0]==4 && Hold.StartWork(C::MagazineJob) &&
        Hold.Load(Folder) && Hold.ReturnCrew(DoublePilot,false,false,Loads,4) &&
        Hold.Order()==C::MagazineJob && Hold.Stock[0][0]==2 && Hold.Boxes[1]==BeforeGreen+6)) return false;
    if (!TestTrue(TEXT("A workshop save before the first forest trip has no timber"),
        !Hold.Timber && Hold.AdvanceWork(12.) && Hold.ToggleEscort() && Hold.Load(Folder))) return false;
    const FGuid Logger=Hold.NextEscort();
    const int32 TimberCrates[C::Tiers]={0,0,0,0,0,3};
    const int32 BeforeYellow=Hold.Boxes[5];
    if (!TestTrue(TEXT("A timber receipt requires a safe ship, matching crates and no drill"),
        Hold.Board(Logger) && !Hold.ReturnCrew(Logger,true,true,TimberCrates,0,6,4) &&
        !Hold.ReturnCrew(Logger,false,false,TimberCrates,0,6,1) &&
        !Hold.ReturnCrew(Logger,false,false,MixedGrades,0,4) && !Hold.ReturnCrew(Logger,false,false,Loads,1,1) &&
        Hold.Load(Folder) && Hold.LoadState()==C::Deployed && !Hold.Timber && Hold.Boxes[1]==BeforeGreen+6 &&
        Hold.ReturnCrew(Logger,false,false,TimberCrates,0,6,4) && Hold.Load(Folder) && Hold.LoadState()==C::Empty &&
        Hold.StartWork(C::MagazineJob) && Hold.Load(Folder) && Hold.ReturnCrew(Logger,false,false,TimberCrates,0,6,4) &&
        Hold.Order()==C::MagazineJob && !Hold.Units(0) && Hold.Timber==6 && Hold.WoodUnits(4)==6 &&
        !Hold.WoodUnits(0) && Hold.Boxes[5]==BeforeYellow+3 && Hold.Boxes[1]==BeforeGreen+6)) return false;
    UE_LOG(LogTemp,Display,TEXT("Timber crew | pending magazine | return and retry verified"));
    return true;
}
#endif
