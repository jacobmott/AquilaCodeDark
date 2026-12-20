#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaOrbitBattle.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaOrbitBattleTest,"Aquila.Combat.OrbitBattle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FAquilaOrbitBattleTest::RunTest(const FString&)
{
    // All six specialties occur. Score by the weakest requested trait as well as the mean.
    bool Tech[6]={};
    int32 Wanted[6]={};
    Wanted[1]=90;
    int32 Brightest=0,Dimmest=100;
    for (int32 G=0;G<AquilaAtlas::Galaxies;++G)
    {
        const auto D=AquilaAtlas::Describe(G,1048575,5);
        Tech[D.Tech]=true;
        const int32 Score=AquilaAtlas::Match(D,Wanted);
        Brightest=FMath::Max(Brightest,Score);
        Dimmest=FMath::Min(Dimmest,Score);
        if (D.Danger<1 || D.Danger>5 || (D.Traits[1]>=90)!=(Score>=75))
            return TestTrue(TEXT("Bad risk or trait match"),false);
    }
    // One shortfall must stay dim, even when every other trait is exceptional.
    int32 Hard[6]={90,90,90,90,90,90};
    FAquilaAtlasWorld Edge;
    for (auto& V : Edge.Traits) V=100;
    Edge.Traits[5]=89;
    TestTrue(TEXT("Minimum applies to every trait"),AquilaAtlas::Match(Edge,Hard)<75);
    Edge.Traits[5]=90;
    TestTrue(TEXT("Inclusive limit"),AquilaAtlas::Match(Edge,Hard)>=75);
    for (bool Present : Tech) TestTrue(TEXT("Specialty present"),Present);
    TestTrue(TEXT("Full brightness range"),Brightest==100 && Dimmest<20);
    const auto Volcanic=AquilaAtlas::Describe(0,0,0);
    const auto Ocean=AquilaAtlas::Describe(0,0,1);
    TestTrue(TEXT("Planet tradeoff within local economy"),Volcanic.Resource==Ocean.Resource &&
        Volcanic.Resource!=AquilaAtlas::Describe(1,0,0).Resource && Volcanic.OrePerTrip>Ocean.OrePerTrip &&
        Volcanic.MiningSpeed<Ocean.MiningSpeed);
    FAquilaAtlasWorld Site;
    Site.Weapon=TEXT("Slip lance");
    FAquilaOrbitBattle B;
    B.Begin(Site);
    B.Navigate(FVector(1.e5,0.,0.));
    B.Tick(12.f);
    TestTrue(TEXT("Waypoint clamped to patrol zone"),!B.bMoving && FMath::IsNearlyEqual(B.Flagship.Size(),960.,1.));
    B.Begin(Site);
    B.Upgrade();
    TestTrue(TEXT("Quiet arrival, no free refit"),!B.bUpgraded && !B.Threats() && !B.Unclaimed());
    B.Harvest();
    B.Tick(3.f);
    TestTrue(TEXT("No ore before return"),B.bShuttle && !B.Landed && !B.Ore);
    B.Harvest();
    B.Tick(5.f);
    TestTrue(TEXT("Stop completes loaded trip only"),!B.bShuttle && B.Landed==1 && B.Ore==3 &&
        B.Delivered[0]+B.Delivered[1]==1);
    B.Upgrade();
    B.Upgrade();
    TestTrue(TEXT("Mine and spend local ore once"),B.bUpgraded && B.Ore==0);
    B.Begin(Site);
    B.Hunt();
    TestEqual(TEXT("Single fighter patrol"),B.Threats(),1);
    B.Tick(8.f);
    TestTrue(TEXT("Fighter leaves a small wreck"),!B.Threats() && B.Wrecks.Num()==1 &&
        !B.Wrecks[0].bLarge && B.Unclaimed()==1 && B.Landed==0);
    B.Salvage();
    B.Tick(5.f);
    TestTrue(TEXT("Fighter salvage recovered once"),B.Landed==1 && !B.Unclaimed());
    B.Begin(Site);
    B.SeedWreck(true);
    const int32 Cache=B.Unclaimed();
    B.Salvage();
    B.Tick(3.f);
    TestTrue(TEXT("Four crates in transit, none granted"),B.bShuttle && B.Unclaimed()==Cache-4 && !B.Landed);
    auto Ambush=B;
    Ambush.ShuttleHull=0.f;
    Ambush.Tick(.1f);
    TestTrue(TEXT("Lost shuttle releases its hold and a wreck"),
        !Ambush.bShuttle && Ambush.Unclaimed()==Cache+1 && Ambush.Landed==0);
    B.Retreat();
    TestTrue(TEXT("Retreat drops cargo, no instant delivery"),B.bAway && !B.bShuttle &&
        B.Unclaimed()==Cache && !B.Landed);
    B.Harvest();
    B.Hunt();
    B.Tick(14.f);
    int32 Carried=0;
    for (const auto& S : B.Ships) Carried+=S.Haul;
    TestTrue(TEXT("Site runs while away, theft needs a completed escape"),B.Stolen>=5 && !B.Landed &&
        !B.bHarvesting && !B.bHunting && B.Stolen+B.Unclaimed()+Carried==Cache);
    B.Return();
    TestTrue(TEXT("Return to same depleted field"),!B.bAway && B.Unclaimed()>0 && B.Unclaimed()<Cache);
    FAquilaOrbitBattle Small;
    Small.Begin(Site);
    Small.SeedWreck(false);
    Small.Tick(6.f);
    B.Begin(Site);
    B.SeedWreck(true);
    B.Salvage();
    B.Tick(6.f);
    TestTrue(TEXT("Capital hull takes many trips and draws a raid sooner"),B.Landed==4 &&
        B.Unclaimed()>=20 && B.Raids==1 && !Small.Raids);
    Site.Danger=5;
    B.Begin(Site);
    B.Hunt();
    B.Defend();
    TestTrue(TEXT("Hostile fleet remains after switching tactics"),!B.bHunting && B.Threats()==4);
    B.Shield=0.f;
    B.Hull=1.f;
    B.Tick(12.f);
    TestTrue(TEXT("Loss of flagship also creates salvage"),B.bAway &&
        B.Wrecks.ContainsByPredicate([](const auto& W){return W.bLarge && W.Crates>=25;}));
    B.Tick(25.f);
    B.Return();
    TestTrue(TEXT("Repair then return"),!B.bAway && B.Hull==100.f && B.Shield==100.f);

    // A thief killed before escape returns stolen cargo on top of its own drop.
    B.Begin(Site);
    B.SeedWreck(true);
    B.Retreat();
    for (int32 I=0; I<140 && B.Unclaimed()==44; ++I) B.Tick(.1f);
    if (!TestTrue(TEXT("Raid reached wreck"),B.Unclaimed()==39)) return false;
    for (auto& S : B.Ships) if (S.Haul>0) S.Hull=0.f;
    B.Tick(.05f);
    TestTrue(TEXT("A kill adds loot to the same site"),B.Unclaimed()==46 && B.Stolen==0);
    UE_LOG(LogTemp,Display,TEXT("Orbit battle | mining, loss, cargo, theft, return and refit checked"));
    return true;
}
#endif
