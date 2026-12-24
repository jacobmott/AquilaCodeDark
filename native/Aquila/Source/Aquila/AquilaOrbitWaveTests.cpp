#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaOrbitBattle.h"
#include "AquilaWood.h"
#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaOrbitWaveTest,"Aquila.Combat.OrbitWaves",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FAquilaOrbitWaveTest::RunTest(const FString&)
{
    auto FindSite=[](int32 Danger)
    {
        for (int32 I=0; I<1024; ++I)
            if (AquilaAtlas::Risk(0,I)==Danger) return AquilaAtlas::Describe(0,I,1);
        return FAquilaAtlasWorld{};
    };
    auto Save=[](FAquilaOrbitBattle Battle,TArray<uint8>& Bytes)
    {
        Bytes.Reset();
        FMemoryWriter Writer(Bytes,true);
        return Battle.SerializeRaid(Writer);
    };
    auto Restore=[](FAquilaOrbitBattle& Battle,TArray<uint8>& Bytes)
    {
        FMemoryReader Reader(Bytes,true);
        return Battle.SerializeRaid(Reader) && Reader.AtEnd();
    };
    TArray<uint8> Bytes, Other;
    FAquilaOrbitBattle B,Copy;
    const auto Easy=FindSite(1);
    {
        int32 Sites[5]={},Prime[5]={};
        for (int32 Star=0;Star<32768;++Star)
        {
            const int32 Band=AquilaAtlas::Risk(0,Star);
            const auto Site=AquilaAtlas::Describe(0,Star,(7-Star%6)%6);
            const int32 Kind=AquilaWood::Kind(Site);
            if (!Site.HasColony() || Site.Danger!=Band || Kind<FMath::Max(0,Band-2) || Kind>=Band ||
                Kind!=AquilaWood::Kind(AquilaAtlas::Describe(0,Star,Site.Planet)))
                return false;
            ++Sites[Band-1];
            if (Kind==Band-1) ++Prime[Band-1];
        }
        for (int32 Band=1;Band<=5;++Band)
        {
            const int32 N=Sites[Band-1],K=Prime[Band-1];
            UE_LOG(LogTemp,Display,TEXT("Forest survey | danger %d | %d sites | %d %s | %.1fx"),
                Band,N,K,AquilaWood::Name(Band-1),AquilaWood::Area(Band));
            if (!TestTrue(TEXT("Starter pine and an increasing wood range across the chart"),
                N>5000 && (Band==1 ? K==N && AquilaWood::Area(Band)==1. :
                    FMath::Abs(100.*K/N-AquilaWood::PrimeChance(Band))<3. &&
                    AquilaWood::Area(Band)>AquilaWood::Area(Band-1)))) return false;
        }
    }
    const FAquilaRaidFit Stock;

    // Keep orbital fighting, mining and salvage out of the surface manifest.
    auto Coast=[&FindSite](int32 Danger)
    {
        const int32 System=FindSite(Danger).System;
        for (int32 P=0;P<AquilaAtlas::Planets;++P)
        {
            const auto World=AquilaAtlas::Describe(0,System,P);
            if (World.HasColony()) return World;
        }
        return FAquilaAtlasWorld{};
    };
    auto StartCoast=[&](int32 Danger)
    {
        B.BeginRaid(Coast(Danger),Stock);
        B.Ships.Reset();
        B.bHarvesting=B.bSalvaging=false;
    };
    auto RaidTag=[](TArray<uint8>& Data)
    {
        FMemoryReader Reader(Data,true);
        uint32 Tag=0;
        Reader << Tag;
        return Tag;
    };
    const auto Ocean=Coast(1);
#include "AquilaContactTests.inl"
    B.BeginRaid(AquilaAtlas::Describe(0,Ocean.System,(Ocean.Planet+1)%AquilaAtlas::Planets),Stock);
    TestTrue(TEXT("Inland deployment refused without spending stores"),
        !B.World.HasColony() && !B.DeployGuards() && B.Fit.Gear[0]==1 && !B.Landing.Tick);
    StartCoast(1);
    B.Fit.Gear[0]=0;
    TestTrue(TEXT("No guard sortie without a fighter pack"),!B.DeployGuards() && !B.Landing.Tick);
    Copy.BeginRaid(Ocean,Stock);
    if (!TestTrue(TEXT("Legacy WVE1 restores without an active landing or new fields"),
        Copy.DeployGuards() && Save(B,Bytes) && RaidTag(Bytes)==0x31455657 &&
        Restore(Copy,Bytes) && !Copy.Landing.Tick && Copy.Landing.Units.IsEmpty() &&
        !Copy.ShoreCargo && Save(Copy,Other) && Bytes==Other)) return false;

    auto SameLanding=[](const FAquilaLanding& Live,const FAquilaLanding& Resumed)
    {
        if (Live.bMixed!=Resumed.bMixed || Live.Tick!=Resumed.Tick || Live.bWon!=Resumed.bWon ||
            Live.bSecondRun!=Resumed.bSecondRun || Live.TimberLoads!=Resumed.TimberLoads ||
            Live.CoverTick!=Resumed.CoverTick || Live.CoverHP[0]!=Resumed.CoverHP[0] ||
            Live.CoverHP[1]!=Resumed.CoverHP[1] || Live.CoverHit[0]!=Resumed.CoverHit[0] ||
            Live.CoverHit[1]!=Resumed.CoverHit[1] || !Live.CoverImpact[0].Equals(Resumed.CoverImpact[0]) ||
            !Live.CoverImpact[1].Equals(Resumed.CoverImpact[1]) ||
            Live.MineSlots!=Resumed.MineSlots || Live.MineCoverTicks!=Resumed.MineCoverTicks || Live.MineOrders[0]!=Resumed.MineOrders[0] ||
            Live.MineOrders[1]!=Resumed.MineOrders[1] ||
            Live.Harvesters!=Resumed.Harvesters || Live.BookedLoads!=Resumed.BookedLoads ||
            Live.bRecalled!=Resumed.bRecalled || Live.RecallTick!=Resumed.RecallTick ||
            Live.TransportHP!=Resumed.TransportHP || Live.TransportHit!=Resumed.TransportHit ||
            Live.bTransportLost!=Resumed.bTransportLost || Live.TransportLostTick!=Resumed.TransportLostTick ||
            Live.Wave!=Resumed.Wave || Live.LastWaveTick!=Resumed.LastWaveTick ||
            !Live.TransportImpact.Equals(Resumed.TransportImpact) ||
            Live.Units.Num()!=Resumed.Units.Num()) return false;
        for (int32 I=0;I<Live.Units.Num();++I)
        {
            const auto& A=Live.Units[I];
            const auto& C=Resumed.Units[I];
            if (A.Role!=C.Role || A.Run!=C.Run || A.Bank!=C.Bank || A.FallenTicks!=C.FallenTicks ||
                !A.At.Equals(C.At) || A.Pace!=C.Pace || A.Yaw!=C.Yaw || A.Pitch!=C.Pitch ||
                A.HP!=C.HP || A.Target!=C.Target || A.Flash!=C.Flash || A.Hit!=C.Hit ||
                A.bBreach!=C.bBreach || A.ArrivalTick!=C.ArrivalTick || A.Lane!=C.Lane ||
                !A.Impact.Equals(C.Impact) || A.bVisible!=C.bVisible || A.bEnemy!=C.bEnemy) return false;
        }
        return true;
    };

    // Continue a pre-mixed landing under its original rules, including its original losses.
    StartCoast(1);
    if (!TestTrue(TEXT("Deploy for the WVE2 checkpoint"),B.DeployGuards())) return false;
    B.Landing.Begin(1,true);
    B.Tick(20.01f);
    if (!TestTrue(TEXT("Legacy WVE2 restores twelve tracked machines in combat"),
        Save(B,Bytes) && RaidTag(Bytes)==0x32455657 && Restore(Copy,Bytes) &&
        !Copy.Landing.bMixed && Copy.Landing.Units.Num()==12 && SameLanding(B.Landing,Copy.Landing) &&
        !Copy.Landing.Units.ContainsByPredicate([](const auto& U){return U.Role!=EAquilaGroundRole::Armor;})))
        return false;
    B.Tick(20.f);
    Copy.Tick(20.f);
    TestTrue(TEXT("Resumed WVE2 keeps five guards and two crates at danger one"),
        SameLanding(B.Landing,Copy.Landing) && Copy.Landing.bWon && Copy.Landing.FriendlyAlive()==5 &&
        !Copy.Landing.EnemyAlive() && Copy.ShoreCargo==2 && Copy.Landed==2 && Copy.Delivered[1]==2 &&
        Save(B,Bytes) && Save(Copy,Other) && Bytes==Other && RaidTag(Other)==0x32455657);

    for (int32 Band=1;Band<=5;++Band)
    {
        StartCoast(Band);
        B.Fit.Gear[0]=2;
        if (!TestTrue(TEXT("Only one landing per deployment even with spare packs"),
            B.World.Danger==Band && B.DeployGuards() && !B.DeployGuards() &&
            B.Fit.Gear[0]==1 && B.Landing.Tick==1 && B.Landing.bMixed && B.Landing.Units.Num()==12 &&
            B.Landing.FriendlyAlive()==6 && B.Landing.EnemyAlive()==6)) return false;
        // A suspended WVE3 raid must retain the six older machines on each side.
        B.Landing.Begin(Band,false,true);
        int32 Roster[2][3]={};
        for (const auto& U : B.Landing.Units)
        {
            if (!TestTrue(TEXT("Known ground role"),int32(U.Role)<3)) return false;
            ++Roster[U.bEnemy ? 1 : 0][int32(U.Role)];
        }
        for (const auto& Side : Roster)
            TestTrue(TEXT("Each squad deploys two armor, two infantry and two drones"),
                Side[0]==2 && Side[1]==2 && Side[2]==2);

        // Observe a live sortie frame by frame. Capture movement and a falling
        // drone while their animation state is still nonzero on the save tick.
        if (Band==1 || Band==5)
        {
            auto Patrol=B;
            bool Fired[2][3]={}, Hit[2]={}, Ran[12]={}, Stopped[12]={}, Aloft[12]={};
            bool SavedRun=false, SavedFall=false;
            for (int32 Frame=2;Frame<=FAquilaLanding::End;++Frame)
            {
                Patrol.Tick(1.f/30.f);
                bool Running=false, Banking=false, Falling=false;
                for (int32 I=0;I<Patrol.Landing.Units.Num();++I)
                {
                    const auto& U=Patrol.Landing.Units[I];
                    if (!U.bVisible) continue;
                    const int32 Team=U.bEnemy ? 1 : 0;
                    if (U.Flash==6 && !U.Muzzle().Equals(U.Impact)) Fired[Team][int32(U.Role)]=true;
                    if (U.Hit && !U.FallenTicks) Hit[Team]=true;
                    if (U.Role==EAquilaGroundRole::Infantry && U.HP>0)
                    {
                        if (U.Run>.5 && U.Pace>1.) Ran[I]=Running=true;
                        if (Ran[I] && U.Run<.01) Stopped[I]=true;
                    }
                    if (U.Role==EAquilaGroundRole::Drone)
                    {
                        if (U.HP>0 && U.At.Z>5.)
                        {
                            Aloft[I]=true;
                            if (FMath::Abs(U.Bank)>1.) Banking=true;
                        }
                        if (Aloft[I] && !U.HP && U.FallenTicks>0 && U.At.Z>0. && U.At.Z<5.) Falling=true;
                    }
                }
                if ((!SavedRun && Running && Banking) || (!SavedFall && Falling))
                {
                    if (!TestTrue(TEXT("WVE3 rebuilds active strides, bank angles and falls"),
                        Save(Patrol,Bytes) && Restore(Copy,Bytes) && SameLanding(Patrol.Landing,Copy.Landing)))
                        return false;
                    SavedRun|=Running && Banking;
                    SavedFall|=Falling;
                }
            }
            TestTrue(TEXT("Observed both a running formation and a drone falling from flight"),SavedRun && SavedFall);
            for (int32 Team=0;Team<2;++Team)
                TestTrue(TEXT("Each side takes hits and fires from all three classes"),
                    Hit[Team] && Fired[Team][0] && Fired[Team][1] && Fired[Team][2]);
            for (int32 I=0;I<Patrol.Landing.Units.Num();++I)
            {
                const auto& U=Patrol.Landing.Units[I];
                if (U.Role==EAquilaGroundRole::Infantry)
                    TestTrue(TEXT("Infantry run and settle into position"),Ran[I] && Stopped[I]);
                if (U.Role==EAquilaGroundRole::Drone)
                    TestTrue(TEXT("Drones fly high and disabled drones reach the ground"),
                        Aloft[I] && (U.HP ? U.At.Z>5. : U.FallenTicks>0 && U.At.Z==0.));
            }
        }
        B.Tick(20.01f);
        if (!TestTrue(TEXT("WVE3 restores roles, movement, aim and active rounds before any payout"),
            B.Landing.Tick==601 && !B.ShoreCargo && !B.Landed && Save(B,Bytes) &&
            RaidTag(Bytes)==0x33455657 && Restore(Copy,Bytes) && SameLanding(B.Landing,Copy.Landing) &&
            Copy.Fit.Gear[0]==1)) return false;
        B.Tick(19.94f);
        Copy.Tick(19.94f);
        if (!TestTrue(TEXT("Holding the mine earns nothing until the final return tick"),
            B.Landing.Tick==FAquilaLanding::End-1 && !B.Landing.bWon && !B.Landed && !B.ShoreCargo))
            return false;
        if (Band==1)
        {
            auto Leaving=B;
            Leaving.Extract();
            Leaving.Tick(5.f);
            TestTrue(TEXT("Jumping one tick early abandons the cargo"),Leaving.bExtracted &&
                !Leaving.ShoreCargo && !Leaving.Landed && !Leaving.DeployGuards());
            for (int32 Free=0;Free<=1;++Free)
            {
                auto Loaded=B;
                Loaded.Landed=Loaded.Delivered[0]=Loaded.Fit.Capacity()-Free;
                Loaded.Tick(.04f);
                TestTrue(TEXT("A successful landing respects a full or nearly full hold"),
                    Loaded.Landing.bWon && Loaded.Landed==Loaded.Fit.Capacity() &&
                    Loaded.ShoreCargo==Free && Loaded.Delivered[Band]==Free && Save(Loaded,Bytes));
            }
        }
        B.Tick(.04f);
        Copy.Tick(.04f);
        const int32 Guards=B.Landing.FriendlyAlive(), Raiders=B.Landing.EnemyAlive();
        const bool Held=Guards>0 && Raiders==0;
        const int32 Cargo=Held ? 2 : 0;
        TestTrue(TEXT("Danger changes real combat losses and the surviving side decides the payout"),
            B.Landing.Tick==FAquilaLanding::End && Guards<6 && Raiders<6 &&
            (Band>2 || Held) && (Band<5 || (!Guards && Raiders>0)) && B.Landing.bWon==Held &&
            B.ShoreCargo==Cargo && B.Landed==Cargo && B.Delivered[Band]==Cargo && !B.Ore);
        if (!TestTrue(TEXT("Uninterrupted and resumed sorties finish identically"),
            SameLanding(B.Landing,Copy.Landing) &&
            Save(B,Bytes) && Save(Copy,Other) && Bytes==Other && Restore(Copy,Bytes))) return false;
        Copy.Tick(5.f);
        TestTrue(TEXT("Restoring a completed landing cannot pay or deploy twice"),
            !Copy.DeployGuards() && Copy.Fit.Gear[0]==1 && Copy.Landing.bWon==Held &&
            Copy.Landed==Cargo && Copy.ShoreCargo==Cargo && Copy.Delivered[Band]==Cargo);
    }

#include "AquilaWalkerTests.inl"
    auto AdvanceTo=[](FAquilaOrbitBattle& Run,int32 Frame)
    {
        const int32 Steps=Frame-Run.Landing.Tick;
        for (int32 I=0;I<Steps;++I) Run.Tick(1.f/30.f);
        return Run.Landing.Tick==Frame;
    };
    // One berth for both tools. Keep its occupant through replay even
    // halfway through the fall, without issuing a new order or award.
    StartCoast(1);
    B.Opening.Roles[0]=EAquilaWalkerOrder::Siege;
    B.Opening.Roles[1]=EAquilaWalkerOrder::Flight;
    if (!TestTrue(TEXT("A forester needs the guard landing"),
        !B.StartLogging() && B.DeployGuards() && B.ToolBerthOpen())) return false;
    Copy=B;
    Copy.Extract();
    TestFalse(TEXT("No logging during a jump"),Copy.StartLogging());
    Copy=B;
    Copy.Landed=Copy.Delivered[0]=Copy.Fit.Capacity()-6;
    Copy.Wrecks.Add({Copy.Flagship,true,4});
    Copy.Salvage();
    if (!TestTrue(TEXT("Logging respects a loaded salvage shuttle before and after reload"),
        AdvanceTo(Copy,2) && Copy.ShuttleLoad()==4 && Copy.StartLogging() &&
        Copy.Landing.TimberLoads==2 && !Copy.FreeSlots() && Save(Copy,Bytes) && Restore(Copy,Bytes) &&
        AdvanceTo(Copy,2190) && Copy.Landed==Copy.Fit.Capacity() && Copy.HarvestedTimber()==4)) return false;
    if (!TestTrue(TEXT("Dispatch window includes tick 300"),AdvanceTo(B,300))) return false;
    Copy=B;
    Copy.Tick(1.f/30.f);
    TestFalse(TEXT("No worker after descent"),Copy.StartLogging());
    Copy=B;
    TestTrue(TEXT("A drill fills the only berth"),Copy.StartDrill() && !Copy.StartLogging());
    Copy=B;
    Copy.Landed=Copy.Delivered[0]=Copy.Fit.Capacity();
    TestTrue(TEXT("A full hold leaves the berth unclaimed"),
        !Copy.StartLogging() && !Copy.bLogging && !Copy.Landing.TimberLoads && Copy.ToolBerthOpen());
    // A legacy WVEA save contains no trip count. It must keep the original
    // 40-second clock and two-timber reward even when resumed during a cut.
    Copy=B;
    Copy.bLogging=true;
    if (!TestTrue(TEXT("WVEA single cut survives a save before the fall and after pickup"),
        AdvanceTo(Copy,555) && Save(Copy,Bytes) && RaidTag(Bytes)==0x41455657 &&
        Restore(Copy,Bytes) && Copy.bLogging && !Copy.Landing.TimberLoads &&
        Copy.Landing.FinishTick()==1200 && AdvanceTo(Copy,1199) && !Copy.HarvestedTimber() &&
        AdvanceTo(Copy,1200) && Copy.ShoreCargo==2 && Copy.HarvestedTimber()==2 &&
        Save(Copy,Bytes) && Restore(Copy,Bytes) && Copy.HarvestedTimber()==2 &&
        Save(Copy,Other) && Bytes==Other)) return false;
    if (!TestTrue(TEXT("Logging locks the berth without another pack"),B.StartLogging() &&
        !B.StartDrill() && !B.StartLogging() && !B.Fit.Gear[0] && B.Landing.TimberLoads==3 &&
        B.FreeSlots()==B.Fit.Capacity()-3 && B.Landing.FinishTick()==3090)) return false;
    Copy=B;
    Copy.bDrilling=true;
    TestFalse(TEXT("Cannot save two workers"),Save(Copy,Other));
    Copy=B;
    Copy.Landing.bSecondRun=true;
    TestFalse(TEXT("Cannot combine a second mine order with logging"),Save(Copy,Other));
    Copy=B;
    Copy.Landing.TimberLoads=4;
    TestFalse(TEXT("Cannot exceed the logging rack"),Save(Copy,Other));
    Copy=B;
    Copy.bLogging=false;
    TestFalse(TEXT("Cannot reserve timber without the forester"),Save(Copy,Other));
    Copy=B;
    Copy.Landed=Copy.Delivered[0]=Copy.Fit.Capacity()-2;
    TestFalse(TEXT("Cannot save three promised loads in two slots"),Save(Copy,Other));
    Copy=B;
    Copy.Landed=Copy.Delivered[0]=Copy.Fit.Capacity()-4;
    Copy.Wrecks.Add({Copy.Flagship,true,4});
    Copy.Salvage();
    if (!TestTrue(TEXT("Salvage leaves three slots free for the returning dropship"),
        AdvanceTo(Copy,1000) && !Copy.FreeSlots() && Copy.Unclaimed()==3 && !Copy.ShuttleLoad() &&
        Copy.Landed==Copy.Fit.Capacity()-3 && AdvanceTo(Copy,3090) &&
        Copy.Landed==Copy.Fit.Capacity() && Copy.ShoreCargo==3 && Copy.HarvestedTimber()==6)) return false;
    for (int32 Checkpoint : {590,1010,1490,1910,2390,2810})
    {
        if (!TestTrue(TEXT("Every cut and unload resumes with the same defenders, reservation and ramp"),
            AdvanceTo(B,Checkpoint) && Save(B,Bytes) && RaidTag(Bytes)==0x42455657 &&
            Restore(Copy,Bytes) && Copy.bLogging && !Copy.bDrilling && !Copy.DrilledIron() &&
            !Copy.HarvestedTimber() && !Copy.ShoreCargo && !Copy.Landed && !Copy.OrderSecondRun() &&
            Copy.FreeSlots()==Copy.Fit.Capacity()-3 && Copy.Landing.Ramp()==1. &&
            Copy.Landing.Units.Num()==(Checkpoint<960 ? 12 : 16) &&
            SameLanding(B.Landing,Copy.Landing) && Save(Copy,Other) && Bytes==Other)) return false;
    }
    if (!TestTrue(TEXT("No cargo until the last tick of pickup"),
        AdvanceTo(B,3089) && AdvanceTo(Copy,3089) && !B.HarvestedTimber() && !B.Landed &&
        Copy.Landing.PickupTick()==1199 && !Copy.HarvestedTimber() && !Copy.Landed)) return false;
    Copy.Extract();
    Copy.Tick(5.f);
    TestTrue(TEXT("Leaving one tick early forfeits the whole rack"),
        Copy.bExtracted && !Copy.HarvestedTimber() && !Copy.ShoreCargo && !Copy.Landed);
    if (!TestTrue(TEXT("Timber and forest crates arrive once after three trips"),
        AdvanceTo(B,3090) && B.HarvestedTimber()==6 && !B.DrilledIron() && B.ShoreCargo==3 &&
        Save(B,Bytes) && Restore(Copy,Bytes) && SameLanding(B.Landing,Copy.Landing))) return false;
    Copy.Tick(4.f);
    TestTrue(TEXT("Restoring a full rack cannot pay twice"),
        Copy.HarvestedTimber()==6 && Copy.Landed==3 && !Copy.StartLogging() &&
        Copy.FreeSlots()==Copy.Fit.Capacity()-3);
    Copy.ShoreCargo=2;
    TestFalse(TEXT("Reject a short receipt on a successful three-trip landing"),Save(Copy,Other));
    Bytes[3]=0x41;
    TestFalse(TEXT("A legacy forest cannot claim a three-trip pickup"),Restore(Copy,Bytes));
    StartCoast(5);
    if (!TestTrue(TEXT("Logging under heavy fire"),B.DeployGuards() && B.StartLogging())) return false;
    TestTrue(TEXT("Overrun guards lose timber and release all slots"),
        AdvanceTo(B,3090) && !B.Landing.bWon && !B.HarvestedTimber() && B.FreeSlots()==B.Fit.Capacity());
    UE_LOG(LogTemp,Display,TEXT("Forest | legacy cut | three cuts and unloads | salvage | early jump | loss | replay verified"));
    // Compare a previously saved logging run with a new one at exactly
    // the same ocean address. No orbit damage in this surface comparison.
    {
        const auto Rare=AquilaAtlas::Describe(0,1,0);
        FAquilaRaidFit CapitalFit;
        CapitalFit.Tier=3;
        if (!TestTrue(TEXT("Starwood on the surveyed danger-five coast"),
            Rare.Danger==5 && AquilaWood::Kind(Rare)==4)) return false;
        B.BeginRaid(Rare,CapitalFit);
        B.Ships.Reset();
        B.bHarvesting=B.bSalvaging=false;
        B.Opening.Roles[0]=EAquilaWalkerOrder::Assault;
        if (!B.DeployGuards() || !AdvanceTo(B,300)) return false;
        Copy=B;
        Copy.bLogging=true;
        Copy.Landing.TimberLoads=3;
        if (!TestTrue(TEXT("WVEB keeps the original combat and ungraded timber on a high danger site"),
            Save(Copy,Bytes) && RaidTag(Bytes)==0x42455657 && Restore(Copy,Bytes) &&
            !Copy.ForestKind() &&
            Copy.Landing.Units[2].HP==B.Landing.Units[2].HP && AdvanceTo(Copy,3090) &&
            !Copy.Landing.bWon && !Copy.HarvestedTimber())) return false;
        if (!TestTrue(TEXT("Ship armor applies once even on the last dispatch tick"),
            B.StartLogging() && B.ForestKind()==4 && !B.StartLogging() &&
            B.Landing.Units[2].HP==220 && Save(B,Bytes) && RaidTag(Bytes)==0x43455657 &&
            Restore(Copy,Bytes) && Copy.ForestKind()==4 && SameLanding(B.Landing,Copy.Landing) &&
            AdvanceTo(B,1190) && Save(B,Bytes) && Restore(Copy,Bytes) &&
            SameLanding(B.Landing,Copy.Landing) && AdvanceTo(Copy,3090) &&
            Copy.HarvestedTimber()==6 && Copy.Delivered[5]==3)) return false;
        UE_LOG(LogTemp,Display,TEXT("Starwood defense | research battleship | assault and auto | %d guards | 6 starwood | reload"),
            Copy.Landing.FriendlyAlive());
    }

    // WVEF wraps the original guard order. The same infantry take the first
    // volley with and without logs. The dropship gets no extra armor.
    {
        auto ReloadCover=[&]()
        {
            return Save(B,Bytes) && RaidTag(Bytes)==0x46455657 && Restore(Copy,Bytes) &&
                SameLanding(B.Landing,Copy.Landing) && !Copy.CanDeployCover() &&
                Save(Copy,Other) && Bytes==Other;
        };
        StartCoast(1);
        if (!TestTrue(TEXT("Order cover once before choosing a tool"),
            !B.DeployCover() && B.DeployGuards() && B.CanDeployCover() && B.DeployCover() &&
            B.Landing.CoverTick==1 && !B.DeployCover() && B.ToolBerthOpen() && ReloadCover() &&
            B.StartLogging() && ReloadCover() && Copy.bLogging && Copy.Landing.Harvesters==1)) return false;
        Other=Bytes;
        Other[4]=2;
        if (!TestFalse(TEXT("Reject a cover order dated after the landing save"),Restore(Copy,Other))) return false;
        Other=Bytes;
        Other[19]=0x46;
        if (!TestFalse(TEXT("Reject nested barricade records"),Restore(Copy,Other))) return false;
        StartCoast(1);
        if (!B.DeployGuards() || !AdvanceTo(B,300)) return false;
        Copy=B;
        if (!TestTrue(TEXT("Cover closes with the tool berth deadline"),AdvanceTo(Copy,301) && !Copy.DeployCover()))
            return false;
        Copy=B;
        Copy.Extract();
        if (!TestFalse(TEXT("Cannot deploy cover while jumping"),Copy.DeployCover())) return false;
        auto Exposed=B;
        if (!TestTrue(TEXT("The last permitted order leaves guard and dropship health unchanged"),
            B.DeployCover() && B.Landing.CoverTick==300 && !B.DeployCover() &&
            B.Landing.TransportHP==Exposed.Landing.TransportHP &&
            B.Landing.Units[0].HP==Exposed.Landing.Units[0].HP && ReloadCover())) return false;
        const auto& L=B.Landing;
        while (L.Tick<650 && !L.CoverHit[0] && !L.CoverHit[1])
        {
            const int32 Stop=L.Tick+1;
            if (!AdvanceTo(B,Stop) || !AdvanceTo(Exposed,Stop)) return false;
        }
        const int32 Side=L.CoverHit[0] ? 0 : 1;
        const FVector Hit=L.CoverImpact[Side]-L.CoverBase(Side);
        if (!TestTrue(TEXT("The first intercepted volley strikes the logs and spares the infantry behind them"),
            L.CoverHit[Side]==9 && L.CoverHP[Side]<L.CoverMaxHP &&
            FMath::IsNearlyEqual(Hit.X,.5*L.CoverDepth,.0001) && FMath::Abs(Hit.Y)<=.5*L.CoverWidth &&
            Hit.Z>0. && Hit.Z<=L.CoverHeight && L.Units[Side].HP>Exposed.Landing.Units[Side].HP &&
            L.TransportHP==Exposed.Landing.TransportHP && ReloadCover())) return false;
        Other=Bytes;
        Other[8+4*Side]^=1;
        if (!TestFalse(TEXT("Reject invented barricade health on reload"),Restore(Copy,Other))) return false;
        Copy=B;
        --Copy.Landing.CoverHP[Side];
        if (!TestFalse(TEXT("Reject invented barricade damage on save"),Save(Copy,Other))) return false;
        if (!AdvanceTo(B,480)) return false;
        for (int32 I=0;I<2;++I)
        {
            const auto& Guard=L.Units[I];
            if (!TestTrue(TEXT("Both stationary guns sit behind their stacks and clear the top"),
                Guard.At.X==2. && Guard.At.Y==L.CoverBase(I).Y && Guard.CenterHeight()<L.CoverHeight &&
                Guard.Muzzle().X<L.CoverBase(I).X-.5*L.CoverDepth && Guard.Muzzle().Z>L.CoverHeight))
                return false;
        }
        FAquilaRaidFit Capital;
        Capital.Tier=3;
        B.BeginRaid(Coast(3),Capital);
        B.Ships.Reset();
        B.bHarvesting=B.bSalvaging=false;
        if (!TestTrue(TEXT("A covered logging convoy preserves its guard orders and trip reservation"),
            B.DeployGuards() && B.StartConvoy() && AdvanceTo(B,300) && B.DeployCover() &&
            B.Landing.Command(2,EAquilaWalkerOrder::Assault) && AdvanceTo(B,660) && ReloadCover() &&
            Copy.Landing.Convoy() && Copy.FreeSlots()==Copy.Fit.Capacity()-3)) return false;
        for (int32 Band : {1,3})
        {
            for (int32 Use=0;Use<2;++Use)
            {
                B.BeginRaid(Coast(Band),Capital);
                B.Ships.Reset();
                B.bHarvesting=B.bSalvaging=false;
                B.Opening.Roles[0]=EAquilaWalkerOrder::Siege;
                B.Opening.Roles[1]=EAquilaWalkerOrder::Flight;
                if (!B.DeployGuards() || !B.StartDefendedMine() || (Use && !B.DeployCover())) return false;
                const auto& Site=B.Landing;
                int32 FirstHP=0;
                while (Site.Tick<Site.FinishTick())
                {
                    if (Site.Tick==1090) FirstHP=Site.Units[0].HP+Site.Units[1].HP;
                    if (Site.Tick==1090 || Site.Tick==1550) B.OrderSecondRun();
                    if (!AdvanceTo(B,Site.Tick+1)) return false;
                }
                if (Use && !TestTrue(TEXT("Covered mine replays all accepted orders, damage and rewards"),
                    ReloadCover() && Copy.DrilledIron()==B.DrilledIron())) return false;
                UE_LOG(LogTemp,Display,TEXT("Timber cover | D%d | cover %d | infantry at 1090 %d | stopped %d | guards %d | hull %d | trips %d | iron %d"),
                    Band,Use,FirstHP,2*Use*Site.CoverMaxHP-Site.CoverHP[0]-Site.CoverHP[1],
                    Site.FriendlyAlive(),Site.TransportHP,Site.MineTrips(),B.DrilledIron());
            }
        }
    }

    // One defense, two holds. Follow both orders across the same save and
    // fork again after the first lift to check loss and immediate extraction.
    {
        auto DispatchPair=[&](int32 Band,int32 Tier=3)
        {
            FAquilaRaidFit Fit;
            Fit.Tier=Tier;
            B.BeginRaid(Coast(Band),Fit);
            B.Ships.Reset();
            B.bHarvesting=B.bSalvaging=false;
            B.Opening.Roles[0]=EAquilaWalkerOrder::Siege;
            B.Opening.Roles[1]=EAquilaWalkerOrder::Flight;
            return !B.StartFleet() && B.DeployGuards();
        };
        auto ReloadPair=[&]()
        {
            return Save(B,Bytes) && Restore(Copy,Bytes) && Copy.Landing.Fleet() &&
                SameLanding(B.Landing,Copy.Landing) && B.Landing.Wing.TransportHP==Copy.Landing.Wing.TransportHP &&
                B.Landing.Wing.RecallTick==Copy.Landing.Wing.RecallTick && B.FreeSlots()==Copy.FreeSlots() &&
                B.HarvestedTimber()==Copy.HarvestedTimber() && Save(Copy,Other) && Bytes==Other;
        };
        if (!TestTrue(TEXT("A smaller hull retains its single dropship"),
            DispatchPair(1,2) && !B.StartFleet() && B.ToolBerthOpen() && B.StartConvoy())) return false;
        for (int32 Slots=3;Slots<=5;++Slots)
        {
            if (!DispatchPair(1)) return false;
            B.Delivered[1]=B.Landed=B.Fit.Capacity()-Slots;
            if (!TestTrue(TEXT("Two dropships reserve two or three loads each"),
                B.StartFleet()==(Slots>=4) && (Slots==3 ? B.FreeSlots()==3 :
                    B.FreeSlots()==0 && B.Landing.BookedLoads==Slots-2 && B.Landing.Wing.BookedLoads==2 &&
                    ReloadPair()))) return false;
        }
        if (!TestTrue(TEXT("A late two-ship dispatch replays with the original walls"),
            DispatchPair(2) && AdvanceTo(B,191) && B.DeployCover() && AdvanceTo(B,300) && B.StartFleet() &&
            AdvanceTo(B,660) && ReloadPair())) return false;
        for (int32 First=0;First<2;++First)
        {
            const int32 Last=1-First;
            if (!TestTrue(TEXT("Same six guards split between two pads"),
                DispatchPair(1) && B.StartFleet() && !B.StartFleet() && !B.StartDefendedMine() && !B.StartConvoy() &&
                B.FreeSlots()==B.Fit.Capacity()-6 && B.Landing.FriendlyAlive()==6 && AdvanceTo(B,240) &&
                B.Landing.Units[0].At.Y<-30. && B.Landing.Units[1].At.Y>0. && ReloadPair())) return false;
            if (!TestTrue(TEXT("The first lift releases two reservations and the partner continues"),
                AdvanceTo(B,1079) && !B.RecallConvoy(First) && AdvanceTo(B,1170) &&
                !B.RecallConvoy(2) && B.RecallConvoy(First) && !B.RecallConvoy(First) && B.Landing.CanRecall(Last) &&
                B.FreeSlots()==B.Fit.Capacity()-4 && ReloadPair() && AdvanceTo(B,1359) && !B.HarvestedTimber() &&
                AdvanceTo(B,1360) && B.HarvestedTimber()==4 && B.ShoreCargo==1 && ReloadPair() &&
                RaidTag(Bytes)==0x47455657)) return false;
            --Copy.Landing.Lift(Last).TransportHP;
            if (!TestFalse(TEXT("Refuse damage that did not happen on either pad"),Save(Copy,Other))) return false;
            Copy=B;
            Copy.Extract();
            for (int32 I=0;I<150 && !Copy.bExtracted;++I) Copy.Tick(1.f/30.f);
            if (!TestTrue(TEXT("Jumping early keeps only the logs already in orbit"),
                Copy.bExtracted && Copy.HarvestedTimber()==4 && Copy.Landed==1)) return false;
            auto Risk=B;
            for (int32 I=0;I<1850 && Risk.Landing.Tick<Risk.Landing.FinishTick();++I) Risk.Tick(1.f/30.f);
            UE_LOG(LogTemp,Display,TEXT("Fleet risk | first %d | last hull %d | logs %d | tick %d"),
                First,Risk.Landing.Lift(Last).TransportHP,Risk.HarvestedTimber(),Risk.Landing.Tick);
            if (!TestTrue(TEXT("An escaped crew never loses its cargo to a later breach"),
                Risk.Landing.LiftRecovered(First) && Risk.HarvestedTimber()==(Risk.Landing.Lift(Last).bTransportLost ? 4 : 16) &&
                Save(Risk,Bytes) && Restore(Copy,Bytes) && Copy.HarvestedTimber()==Risk.HarvestedTimber())) return false;
            if (!TestTrue(TEXT("Recall the partner after a second load without crediting the first twice"),
                AdvanceTo(B,1995) && B.Landing.RecallLead().Get(0)==15 &&
                AdvanceTo(B,2010) && B.Landing.RecallLead().Get(1)==0 &&
                AdvanceTo(B,2025) && B.Landing.RecallLead().Get(0)==-15 &&
                B.RecallConvoy(Last) && !B.Landing.RecallLead().IsSet() && ReloadPair() && AdvanceTo(B,2215) &&
                B.Landing.bWon && B.HarvestedTimber()==12 && B.Landed==3 && B.ShoreCargo==3 && ReloadPair())) return false;
        }
        UE_LOG(LogTemp,Display,TEXT("Fleet verified | two pads | both recall orders | 4 then 12 logs | early jump | reloaded"));
    }

    // WVED. Fork the same landing at both stows. A recall releases unused
    // cargo slots immediately, but nothing arrives until the ship clears fire.
    {
        auto Muster=[&](int32 Band,int32 Tier)
        {
            FAquilaRaidFit Fit;
            Fit.Tier=Tier;
            B.BeginRaid(Coast(Band),Fit);
            B.Ships.Reset();
            B.bHarvesting=B.bSalvaging=false;
            if (Band==1)
            {
                B.Opening.Roles[0]=EAquilaWalkerOrder::Siege;
                B.Opening.Roles[1]=EAquilaWalkerOrder::Flight;
            }
            return !B.StartConvoy() && B.DeployGuards();
        };
        auto ReloadCrew=[&]()
        {
            return Save(B,Bytes) && RaidTag(Bytes)==0x44455657 && Restore(Copy,Bytes) &&
                SameLanding(B.Landing,Copy.Landing) && B.ForestKind()==Copy.ForestKind() &&
                B.FreeSlots()==Copy.FreeSlots() && B.HarvestedTimber()==Copy.HarvestedTimber() &&
                Save(Copy,Other) && Bytes==Other;
        };
        if (!TestTrue(TEXT("A cutter keeps its single worker and the original logging route"),
            Muster(1,0) && !B.StartConvoy() && B.StartLogging() && !B.Landing.Convoy() &&
            !B.RecallConvoy() && Save(B,Bytes) && RaidTag(Bytes)==0x42455657)) return false;
        if (!Muster(1,0)) return false;
        B.bHarvester=true;
        if (!TestTrue(TEXT("The shipyard machine survives a reload before the landing order"),
            Save(B,Bytes) && RaidTag(Bytes)==0x48455657 && Restore(Copy,Bytes) &&
            Copy.bHarvester && Copy.ConvoySize()==2 && Copy.StartLogging() &&
            Copy.Landing.Harvesters==1 && !Copy.Landing.Convoy())) return false;
        if (!TestTrue(TEXT("An upgraded cutter can recall two foresters with four logs in one crate"),
            B.StartConvoy() && B.Landing.Harvesters==2 && !B.StartFleet() &&
            AdvanceTo(B,1080) && B.RecallConvoy() && Save(B,Bytes) && Restore(Copy,Bytes) &&
            Copy.bHarvester && SameLanding(B.Landing,Copy.Landing) && Save(Copy,Other) && Bytes==Other &&
            AdvanceTo(Copy,Copy.Landing.FinishTick()) && Copy.HarvestedTimber()==4 && Copy.ShoreCargo==1)) return false;
        B.bHarvester=false;
        if (!TestFalse(TEXT("A cutter cannot save an unowned second machine"),Save(B,Other))) return false;
        for (int32 HullTier=1;HullTier<=3;++HullTier)
        {
            if (!Muster(1,HullTier) || B.bHarvester) return false;
            B.bHarvester=true;
            if (HullTier==3)
            {
                Copy=B;
                if (!TestTrue(TEXT("Two dropships still carry two machines each"),
                    Copy.StartFleet() && Copy.Landing.Harvesters==2 && Copy.Landing.Wing.Harvesters==2)) return false;
            }
            if (!TestTrue(TEXT("A single upgraded dropship never exceeds three bays"),
                B.StartConvoy() && B.Landing.Harvesters==3 && B.DeployCover() &&
                Save(B,Bytes) && Restore(Copy,Bytes) && Copy.bHarvester && SameLanding(B.Landing,Copy.Landing))) return false;
        }
        if (!Muster(1,2)) return false;
        B.Landed=B.Delivered[0]=B.Fit.Capacity();
        if (!TestTrue(TEXT("A full hold cannot dispatch the frigate crew"),
            !B.StartConvoy() && !B.bLogging && B.ToolBerthOpen())) return false;
        --B.Landed;
        --B.Delivered[0];
        if (!TestTrue(TEXT("One free slot accepts one two-machine trip, then automatic pickup"),
            AdvanceTo(B,300) && B.StartConvoy() && B.Landing.Harvesters==2 && !B.FreeSlots() &&
            AdvanceTo(B,1080) && B.Landing.StowedLoads()==1 && !B.RecallConvoy() && ReloadCrew() &&
            AdvanceTo(Copy,1290) && Copy.HarvestedTimber()==4 && Copy.ShoreCargo==1 &&
            Copy.Landed==Copy.Fit.Capacity())) return false;
        if (!TestTrue(TEXT("Corvette keeps guard orders, armor and reservations through the second wave"),
            Muster(2,1) && B.StartConvoy() && B.Landing.Harvesters==2 && B.Landing.BookedLoads==3 &&
            !B.StartLogging() && !B.StartConvoy() && !B.StartDrill() && AdvanceTo(B,300))) return false;
        Copy=B;
        if (!TestTrue(TEXT("A live role change and later reinforcements replay together"),
            Copy.Landing.Command(2,EAquilaWalkerOrder::Assault) && Copy.Landing.NextWaveTick()==1020 &&
            AdvanceTo(Copy,1019) && Copy.Landing.Wave==1 && AdvanceTo(Copy,1020) && Copy.Landing.Wave==2 &&
            AdvanceTo(Copy,1021) && Save(Copy,Bytes) &&
            Restore(Copy,Bytes) && Copy.Landing.Orders.Num()==1 && Copy.Landing.Wave==2 &&
            Copy.Landing.Units[2].Order==EAquilaWalkerOrder::Assault)) return false;
        if (!TestTrue(TEXT("First and last frame of the recall window"),
            AdvanceTo(B,1079) && !B.RecallConvoy() && AdvanceTo(B,1080) && B.Landing.CanRecall() &&
            AdvanceTo(B,1199) && ReloadCrew() && Copy.RecallConvoy() && !Copy.RecallConvoy() &&
            Copy.FreeSlots()==Copy.Fit.Capacity()-1 && !Copy.HarvestedTimber() &&
            AdvanceTo(Copy,1389) && Copy.ShoreCargo==1 && Copy.HarvestedTimber()==4 &&
            AdvanceTo(B,1200) && !B.RecallConvoy())) return false;
        if (!TestTrue(TEXT("Two full loads stowed. No reward or transfer before liftoff"),
            AdvanceTo(B,2050) && B.Landing.StowedLoads()==2 && !B.HarvestedTimber() &&
            !B.Landed && B.FreeSlots()==B.Fit.Capacity()-3 && ReloadCrew())) return false;
        auto Stay=B;
        if (!TestTrue(TEXT("A second recall survives a save during the climb"),
            B.RecallConvoy() && B.Landing.TimberLoads==2 && B.FreeSlots()==B.Fit.Capacity()-2 &&
            AdvanceTo(B,2160) && B.Landing.Ship().Z>0. && ReloadCrew() && !Copy.RecallConvoy() &&
            AdvanceTo(Copy,2239) && !Copy.ShoreCargo && !Copy.HarvestedTimber())) return false;
        Copy.Extract();
        Copy.Tick(5.f);
        if (!TestTrue(TEXT("Jumping before pickup forfeits even a recalled load"),
            Copy.bExtracted && !Copy.HarvestedTimber() && !Copy.Landed)) return false;
        // Locate the crew record by its actual field values, independent of
        // the orbital prefix. Try a too-late recall and an invented hull hit.
        const int32 Record[]={2160,0,2,2,3,2050,B.Landing.TransportHP,0};
        int32 Offset=0;
        while (Offset+int32(sizeof(Record))<=Bytes.Num() &&
            FMemory::Memcmp(Bytes.GetData()+Offset,Record,sizeof(Record))) ++Offset;
        if (Offset+int32(sizeof(Record))>Bytes.Num()) return false;
        Other=Bytes;
        const int32 Closed=2100;
        FMemory::Memcpy(Other.GetData()+Offset+5*sizeof(int32),&Closed,sizeof(Closed));
        if (!TestFalse(TEXT("No replay of a recall outside the window"),Restore(Copy,Other))) return false;
        Other=Bytes;
        Other[Offset+6*int32(sizeof(int32))]^=1;
        if (!TestFalse(TEXT("Reject a forged hull value"),Restore(Copy,Other))) return false;
        if (!TestTrue(TEXT("One crate per trip credits both machines exactly once"),
            AdvanceTo(B,2240) && B.ShoreCargo==2 && B.Landed==2 && B.Delivered[2]==2 &&
            B.HarvestedTimber()==8 && ReloadCrew())) return false;
        Copy.Tick(1.f);
        if (!TestTrue(TEXT("No duplicate convoy delivery"),Copy.Landed==2 && Copy.HarvestedTimber()==8)) return false;
        B=Stay;
        if (!TestTrue(TEXT("Overstaying destroys the dropship and releases the whole reservation"),
            AdvanceTo(B,2184) && B.Landing.bTransportLost && !B.Landing.TransportHP && !B.bLost &&
            !B.RecallConvoy() && !B.Landing.StowedLoads() && B.FreeSlots()==B.Fit.Capacity() &&
            !B.ShoreCargo && !B.HarvestedTimber() && ReloadCrew())) return false;
        ++Copy.Landing.TransportLostTick;
        if (!TestFalse(TEXT("Reject a forged destruction time"),Save(Copy,Other))) return false;
        if (!TestTrue(TEXT("The wreck animation finishes without a surface award or orbital defeat"),
            AdvanceTo(B,B.Landing.FinishTick()) && !B.bLost && !B.Landing.bWon && !B.Landed &&
            !B.HarvestedTimber() && ReloadCrew())) return false;
        Copy.SkipBreak();
        if (!TestTrue(TEXT("Still able to engage a fresh orbital wave"),Copy.Threats()>0)) return false;
        B.Extract();
        B.Tick(5.f);
        if (!TestTrue(TEXT("Flagship can jump after a dropship loss"),B.bExtracted && !B.HarvestedTimber())) return false;
        if (!TestTrue(TEXT("Research battleship sends three foresters to the same road"),
            Muster(3,3) && B.StartConvoy() && B.Landing.Harvesters==3 &&
            AdvanceTo(B,1150) && ReloadCrew() && Copy.RecallConvoy() && AdvanceTo(Copy,1340) &&
            Copy.HarvestedTimber()==6 && Copy.ShoreCargo==1 && Copy.Landed==1)) return false;
        Copy=B;
        Copy.Landing.Harvesters=2;
        if (!TestFalse(TEXT("Reject crew size inconsistent with hull"),Save(Copy,Other))) return false;
        if (!TestTrue(TEXT("A late recall stays exposed. Damage and loss replay through extraction"),
            AdvanceTo(B,2050) && B.RecallConvoy() && B.Landing.TransportHP>0 &&
            B.Landing.TransportHP<B.Landing.TransportMaxHP && ReloadCrew() &&
            AdvanceTo(Copy,2066) && Copy.Landing.bTransportLost && !Copy.HarvestedTimber() &&
            !Copy.bLost && !Copy.Landed && Save(Copy,Bytes) && Restore(Copy,Bytes) &&
            Copy.Landing.bRecalled && Copy.Landing.bTransportLost && !Copy.HarvestedTimber())) return false;
        UE_LOG(LogTemp,Display,TEXT("Logging convoy | crew 2/3 | recalls | hull damage | breach | safe flagship | replay verified"));
    }

    // WVEE. A drill can refill its own bins while the same guards hold the road.
    {
        auto ReloadMine=[&]()
        {
            return Save(B,Bytes) && RaidTag(Bytes)==0x45455657 && Restore(Copy,Bytes) &&
                Copy.bDrilling && !Copy.bLogging && !Copy.Landing.bSecondRun &&
                SameLanding(B.Landing,Copy.Landing) && B.FreeSlots()==Copy.FreeSlots() &&
                B.DrilledIron()==Copy.DrilledIron() && Save(Copy,Other) && Bytes==Other;
        };
        StartCoast(1);
        B.Opening.Roles[0]=EAquilaWalkerOrder::Siege;
        B.Opening.Roles[1]=EAquilaWalkerOrder::Flight;
        if (!TestTrue(TEXT("Defended mine needs guards and a free bin"),
            !B.StartDefendedMine() && B.DeployGuards() && AdvanceTo(B,300))) return false;
        Copy=B;
        Copy.Landed=Copy.Delivered[0]=Copy.Fit.Capacity();
        if (!TestTrue(TEXT("No dispatch with a full hold"),
            !Copy.StartDefendedMine() && !Copy.Landing.MineSlots && Copy.ToolBerthOpen())) return false;
        --Copy.Landed;
        --Copy.Delivered[0];
        if (!TestTrue(TEXT("The drill reserves one remaining slot. No order after the first window"),
            Copy.StartDefendedMine() && Copy.Landing.MineSlots==1 && !Copy.FreeSlots() &&
            AdvanceTo(Copy,1130) && !Copy.OrderSecondRun() && !Copy.RecallConvoy() &&
            AdvanceTo(Copy,1319) && !Copy.DrilledIron() && Save(Copy,Bytes) && Restore(Copy,Bytes) &&
            AdvanceTo(Copy,1320) && Copy.DrilledIron()==1 && Copy.ShoreCargo==1 &&
            Copy.Landed==Copy.Fit.Capacity() && !Copy.HarvestedTimber())) return false;
        B.Landed=B.Delivered[0]=B.Fit.Capacity()-2;
        if (!TestTrue(TEXT("Two reserved bins share one tool berth"),
            B.StartDefendedMine() && !B.FreeSlots() && B.Landing.MineSlots==2 && !B.StartDrill() &&
            !B.StartLogging() && !B.StartDefendedMine() && AdvanceTo(B,689) &&
            !B.OrderSecondRun() && ReloadMine())) return false;
        Copy.Landing.MineOrders[0]=689;
        if (!TestFalse(TEXT("Reject drill orders before the window"),Save(Copy,Other))) return false;
        Copy=B;
        if (!TestTrue(TEXT("An order and recall can share the last frame of the first window"),
            AdvanceTo(Copy,1129) && Copy.OrderSecondRun() && Copy.RecallConvoy() &&
            !Copy.OrderSecondRun() && Copy.Landing.MineTrips()==1 && Save(Copy,Bytes) &&
            Restore(Copy,Bytes) && Copy.Landing.MineOrders[0]==1129 && Copy.Landing.RecallTick==1129 &&
            AdvanceTo(Copy,1319) && Copy.DrilledIron()==2 && Copy.ShoreCargo==2)) return false;
        if (!TestTrue(TEXT("First order at 690 extends pickup without a third slot"),
            AdvanceTo(B,690) && B.OrderSecondRun() && !B.OrderSecondRun() && !B.FreeSlots() &&
            B.Landing.FinishTick()==2160 && AdvanceTo(B,1009) && !B.RecallConvoy() &&
            AdvanceTo(B,1010) && B.Landing.StowedLoads()==1 && !B.DrilledIron() && ReloadMine() &&
            Copy.RecallConvoy() && Copy.Landing.MineTrips()==1 && AdvanceTo(Copy,1200) &&
            Copy.DrilledIron()==2 && Copy.Landed==Copy.Fit.Capacity())) return false;
        if (!TestTrue(TEXT("Second order opens at 1530. No payout while the drill is out"),
            AdvanceTo(B,1529) && !B.OrderSecondRun() && AdvanceTo(B,1530) &&
            B.CanOrderSecondRun() && !B.DrilledIron() && ReloadMine())) return false;
        auto Stay=B;
        if (!TestTrue(TEXT("The third trip keeps both order times and its original reservation"),
            Stay.OrderSecondRun() && !Stay.OrderSecondRun() && Stay.Landing.FinishTick()==3000 &&
            AdvanceTo(Stay,1849) && !Stay.RecallConvoy() && AdvanceTo(Stay,1850) &&
            Stay.Landing.StowedLoads()==2 && Save(Stay,Bytes) && Restore(Copy,Bytes) &&
            Copy.Landing.MineOrders[0]==690 && Copy.Landing.MineOrders[1]==1530 &&
            Copy.RecallConvoy() && Copy.Landing.MineTrips()==2 && Save(Copy,Bytes) &&
            Restore(Copy,Bytes) && AdvanceTo(Copy,2040) && Copy.DrilledIron()==4)) return false;
        if (!TestTrue(TEXT("At the last return the captain can still override another order"),
            AdvanceTo(B,1969) && ReloadMine() && Copy.OrderSecondRun() && Copy.RecallConvoy() &&
            !Copy.RecallConvoy() && Save(Copy,Bytes) && Restore(Copy,Bytes) &&
            AdvanceTo(Copy,2159) && Copy.DrilledIron()==4)) return false;
        if (!TestTrue(TEXT("At 1970 both windows close. Pickup remains exposed until 2160"),
            AdvanceTo(B,1970) && !B.OrderSecondRun() && !B.RecallConvoy() &&
            AdvanceTo(B,2159) && !B.ShoreCargo && !B.DrilledIron() && ReloadMine())) return false;
        Copy.Extract();
        Copy.Tick(5.f);
        if (!TestTrue(TEXT("An early jump forfeits stowed iron"),
            Copy.bExtracted && !Copy.DrilledIron() && !Copy.ShoreCargo)) return false;
        if (!TestTrue(TEXT("One crate per bin. Iron paid for both loads, exactly once"),
            AdvanceTo(B,2160) && B.DrilledIron()==4 && B.ShoreCargo==2 && B.Delivered[1]==2 &&
            B.Landed==B.Fit.Capacity() && ReloadMine())) return false;
        Copy.Tick(1.f);
        if (!TestTrue(TEXT("Restoring a pickup cannot add a third crate"),
            Copy.DrilledIron()==4 && Copy.Landed==Copy.Fit.Capacity())) return false;
        Copy.Landing.MineSlots=1;
        if (!TestFalse(TEXT("Reject a short bin manifest"),Save(Copy,Other))) return false;
        B=Stay;
        while (!B.Landing.bTransportLost && B.Landing.Tick<B.Landing.FinishTick())
            if (!AdvanceTo(B,B.Landing.Tick+1)) return false;
        if (!TestTrue(TEXT("Staying under fire destroys the dropship. The flagship keeps its other cargo"),
            B.Landing.bTransportLost && !B.Landing.TransportHP && !B.Landing.StowedLoads() &&
            !B.ShoreCargo && !B.DrilledIron() && B.FreeSlots()==2 && !B.bLost && ReloadMine() &&
            AdvanceTo(Copy,Copy.Landing.FinishTick()) && !Copy.DrilledIron())) return false;
        Copy.Extract();
        Copy.Tick(5.f);
        if (!TestTrue(TEXT("The flagship can leave after a mine loss"),
            Copy.bExtracted && !Copy.DrilledIron() && Copy.Landed==Copy.Fit.Capacity()-2)) return false;
        UE_LOG(LogTemp,Display,TEXT("Defended mine | one/two bins | both orders | recall | pickup | loss | replay verified"));
        FAquilaRaidFit Heavy;
        Heavy.Tier=3;
        B.BeginRaid(Coast(5),Heavy);
        B.Ships.Reset();
        B.bHarvesting=B.bSalvaging=false;
        if (!TestTrue(TEXT("Defended mine replays the deployed armor and live guard order exactly once"),
            B.DeployGuards() && AdvanceTo(B,300) && B.StartDefendedMine() &&
            B.Landing.Units[2].HP==220 && B.Landing.Command(2,EAquilaWalkerOrder::Assault) &&
            AdvanceTo(B,690) && B.OrderSecondRun() && AdvanceTo(B,1010) &&
            ReloadMine() && Copy.Landing.Orders.Num()==1)) return false;
        for (int32 Tier : {0,3})
        {
            int32 Booked=0, Wins=0, Example=INDEX_NONE;
            Heavy.Tier=Tier;
            for (int32 Pair=0;Pair<16;++Pair)
            {
                B.BeginRaid(Ocean,Heavy);
                B.Opening.Roles[0]=EAquilaWalkerOrder(Pair/4);
                B.Opening.Roles[1]=EAquilaWalkerOrder(Pair%4);
                if (!B.DeployGuards() || !B.StartDefendedMine()) return false;
                auto& Ground=B.Landing;
                while (Ground.Tick<Ground.FinishTick())
                {
                    if (Ground.Tick==690 || Ground.Tick==1530) B.OrderSecondRun();
                    Ground.Step();
                }
                if (Ground.MineTrips()!=3) continue;
                ++Booked;
                if (!Ground.bWon || Ground.StowedLoads()!=3) continue;
                if (!Wins) Example=Pair;
                ++Wins;
            }
            UE_LOG(LogTemp,Display,TEXT("Mine third load | danger 1 | tier %d | 16 pairs | booked %d | wins %d | example %s / %s"),
                Tier,Booked,Wins,Example<0 ? TEXT("none") : FAquilaLandingPlan::Name(EAquilaWalkerOrder(Example/4)),
                Example<0 ? TEXT("none") : FAquilaLandingPlan::Name(EAquilaWalkerOrder(Example%4)));
        }
    }

    // WVE8 records only opted-in drills. The landing and its earned cargo
    // stay on the existing 30 Hz clock, whether or not the miner is visible.
    StartCoast(1);
    if (!TestTrue(TEXT("Drill requires a walker deployment"),!B.StartDrill() && B.DeployGuards())) return false;
    Copy=B;
    Copy.Landing.Begin(1,false,true);
    TestFalse(TEXT("A legacy tank landing cannot dispatch a drill"),Copy.StartDrill());
    Copy=B;
    Copy.Extract();
    TestFalse(TEXT("Jump blocks a new drill"),Copy.StartDrill());
    for (int32 I=1;I<FAquilaOrbitBattle::DrillDeadline;++I) B.Tick(1.f/30.f);
    if (!TestTrue(TEXT("Undrilled automatic landing still uses WVE4"),
        B.Landing.Tick==300 && Save(B,Bytes) && RaidTag(Bytes)==0x34455657 &&
        Restore(Copy,Bytes) && !Copy.bDrilling)) return false;
    Copy.Tick(1.f/30.f);
    TestFalse(TEXT("Drill cannot start after tick 300"),Copy.StartDrill());
    if (!TestTrue(TEXT("Drill accepted exactly once at tick 300"),B.StartDrill() && !B.StartDrill())) return false;
    B.Tick(10.f);
    if (!TestTrue(TEXT("Restore an active drill with no early iron"),Save(B,Bytes) &&
        RaidTag(Bytes)==0x38455657 && Restore(Copy,Bytes) && Copy.bDrilling &&
        SameLanding(B.Landing,Copy.Landing) && !Copy.DrilledIron() && Save(Copy,Other) && Bytes==Other)) return false;
    Copy.Extract();
    Copy.Tick(4.1f);
    TestTrue(TEXT("Leaving before pickup yields no iron"),Copy.bExtracted && !Copy.DrilledIron());
    for (int32 Free=0;Free<=2;++Free)
    {
        Copy=B;
        Copy.Landed=Copy.Delivered[0]=Copy.Fit.Capacity()-Free;
        Copy.Tick(21.f);
        if (!TestTrue(TEXT("Each returned shore crate carries one iron without extra slots"),
            Copy.Landing.bWon && Copy.ShoreCargo==Free && Copy.Landed==Copy.Fit.Capacity() &&
            Copy.DrilledIron()==Free && Save(Copy,Bytes) && Restore(Copy,Bytes) &&
            Copy.DrilledIron()==Free && !Copy.StartDrill())) return false;
    }
    StartCoast(5);
    if (!TestTrue(TEXT("Dispatch drill under heavy fire"),B.DeployGuards() && B.StartDrill())) return false;
    B.Tick(40.1f);
    TestTrue(TEXT("An overrun mine yields no iron"),!B.Landing.bWon && !B.DrilledIron());
    {
        for (int32 Band=1;Band<=5;++Band)
        {
            FAquilaLandingPlan Defense;
            Defense.Roles[0]=EAquilaWalkerOrder::Siege;
            Defense.Roles[1]=EAquilaWalkerOrder::Flight;
            FAquilaLanding Ground;
            Ground.Begin(Band,false,false,Defense);
            while (Ground.Tick<Ground.SecondOpen) Ground.Step();
            auto Single=Ground;
            while (Single.Tick<Single.FinishTick()) Single.Step();
            Ground.bSecondRun=true;
            while (Ground.Tick<Ground.FinishTick()) Ground.Step();
            UE_LOG(LogTemp,Display,TEXT("Mine defense | danger %d | single %d guards %d foes | double %d guards %d foes"),
                Band,Single.FriendlyAlive(),Single.EnemyAlive(),Ground.FriendlyAlive(),Ground.EnemyAlive());
            TestTrue(TEXT("Reinforcements never restore a lost guard"),Ground.FriendlyAlive()<=Single.FriendlyAlive());
            int32 FirstWins=0,SecondWins=0,Overruns=0,WithScouts=0;
            for (int32 Pair=0;Pair<16;++Pair)
            {
                Defense.Roles[0]=EAquilaWalkerOrder(Pair/4);
                Defense.Roles[1]=EAquilaWalkerOrder(Pair%4);
                Ground.Begin(Band,false,false,Defense);
                while (Ground.Tick<Ground.SecondOpen) Ground.Step();
                Single=Ground;
                while (Single.Tick<Single.FinishTick()) Single.Step();
                Ground.bSecondRun=true;
                // Compare the same surviving squad with and without live support orders.
                auto Supported=Ground;
                while (Supported.Tick<960) Supported.Step();
                for (int32 Slot=0;Slot<6;++Slot)
                {
                    const auto& Unit=Supported.Units[Slot];
                    if (Unit.HP && Unit.Scout.Mode==EAquilaScoutMode::Docked &&
                        (Unit.Heavy() || Unit.Role==EAquilaGroundRole::Infantry))
                        Supported.Command(Slot,EAquilaWalkerOrder::Scout);
                }
                while (Supported.Tick<Supported.FinishTick()) Supported.Step();
                WithScouts+=int32(Supported.bWon);
                while (Ground.Tick<Ground.FinishTick()) Ground.Step();
                FirstWins+=int32(Single.bWon);
                SecondWins+=int32(Ground.bWon);
                Overruns+=int32(Single.bWon && !Ground.bWon);
                if (Single.bWon && !Ground.bWon)
                    UE_LOG(LogTemp,Display,TEXT("Overrun | danger %d | roles %d %d"),Band,Pair/4,Pair%4);
            }
            UE_LOG(LogTemp,Display,TEXT("Patrol test | danger %d | 16 pairs | single %d double %d lost %d scouts %d"),
                Band,FirstWins,SecondWins,Overruns,WithScouts);
        }
        StartCoast(1);
        B.Opening.Roles[0]=EAquilaWalkerOrder::Siege;
        B.Opening.Roles[1]=EAquilaWalkerOrder::Flight;
        if (!TestTrue(TEXT("Hold the first load"),B.DeployGuards() && B.StartDrill())) return false;
        if (!TestTrue(TEXT("Second order opens only once the bin fills"),
            AdvanceTo(B,689) && !B.OrderSecondRun() && Save(B,Bytes))) return false;
        Bytes[3]=0x39;
        TestFalse(TEXT("Reject a second order before its window"),Restore(Copy,Bytes));
        if (!AdvanceTo(B,690)) return false;
        Copy=B;
        Copy.Landed=Copy.Delivered[0]=Copy.Fit.Capacity();
        TestFalse(TEXT("No room for either load"),Copy.OrderSecondRun());
        Copy=B;
        Copy.Extract();
        TestFalse(TEXT("Departure blocks the second load"),Copy.OrderSecondRun());
        Copy=B;
        if (!TestTrue(TEXT("Last decision tick and saved second order"),
            AdvanceTo(Copy,889) && Copy.OrderSecondRun() && !Copy.OrderSecondRun() &&
            Save(Copy,Bytes) && RaidTag(Bytes)==0x39455657 && Restore(Copy,Bytes) &&
            Copy.Landing.bSecondRun && !Copy.OrderSecondRun())) return false;
        Copy=B;
        if (!TestTrue(TEXT("Declining keeps the original landing and exact save format"),
            AdvanceTo(Copy,890) && !Copy.OrderSecondRun() && AdvanceTo(Copy,1200) &&
            Copy.DrilledIron()==2 && Save(Copy,Bytes) && RaidTag(Bytes)==0x38455657)) return false;
        if (!TestTrue(TEXT("Four attackers arrive after the first load and a second order cannot stack"),
            B.OrderSecondRun() && !B.OrderSecondRun() && B.Landing.FinishTick()==1920 &&
            AdvanceTo(B,959) && B.Landing.Units.Num()==12 && AdvanceTo(B,960) &&
            B.Landing.Units.Num()==16 && B.Landing.EnemyAlive()>=4 &&
            AdvanceTo(B,1090) && Save(B,Bytes) && Restore(Copy,Bytes) &&
            SameLanding(B.Landing,Copy.Landing))) return false;
        Copy.Extract();
        Copy.Tick(4.1f);
        TestTrue(TEXT("Leaving during the second trip costs both loads"),
            Copy.bExtracted && !Copy.DrilledIron() && !Copy.ShoreCargo && !Copy.Landed);
        if (!TestTrue(TEXT("Guards stay on duty past the original extraction time"),
            AdvanceTo(B,1201) && !B.ShoreCargo && !B.DrilledIron() && B.Landing.Ramp()==1. &&
            B.Landing.Command(2,EAquilaWalkerOrder::Assault) && Save(B,Bytes) &&
            Restore(Copy,Bytes) && SameLanding(B.Landing,Copy.Landing))) return false;
        if (!TestTrue(TEXT("Neither load pays until the delayed pickup"),
            AdvanceTo(B,1919) && !B.DrilledIron() && AdvanceTo(B,1920) && AdvanceTo(Copy,1920))) return false;
        if (!TestTrue(TEXT("Resumed defenders and uninterrupted defenders agree"),
            SameLanding(B.Landing,Copy.Landing))) return false;
        if (!TestTrue(TEXT("Second load doubles iron only"),
            B.DrilledIron()==4 && B.ShoreCargo==2 && B.Landed==2)) return false;
        if (!TestTrue(TEXT("After extraction both saves have identical cargo"),
            Save(B,Bytes) && Save(Copy,Other) && Bytes==Other && Restore(Copy,Bytes))) return false;
        Copy.Tick(4.f);
        TestTrue(TEXT("No repeat payout"),Copy.Landed==2 && Copy.DrilledIron()==4 && !Copy.OrderSecondRun());
        Bytes[3]=0x38;
        TestFalse(TEXT("Older drill cannot outlive its landing clock"),Restore(Copy,Bytes));
        UE_LOG(LogTemp,Display,TEXT("Second pickup | both deadlines | four attackers | delayed pickup | four iron | replay verified"));
    }
    for (int32 Risk=1;Risk<=5;++Risk)
    {
        const auto Site=FindSite(Risk);
        B.BeginRaid(Site,Stock);
        auto Big=Stock;
        Big.Tier=3;
        Copy.BeginRaid(Site,Big);
        TestTrue(TEXT("Hazard belongs to system, not player hull"),Site.Danger==Risk &&
            B.Threats()==Copy.Threats() && B.Wave==1 && B.Threats()>=5);
        TestTrue(TEXT("Forecast agrees with first wave in next band"),Risk==5 ||
            B.Forecast(Risk,2)==B.Forecast(Risk+1,1));
        if (Risk==5)
        {
            for (int32 Class=0;Class<4;++Class)
                TestTrue(TEXT("Highest band has all four classes"),B.Ships.ContainsByPredicate(
                    [Class](const auto& S){return !S.bFriendly && S.ClassIndex==Class;}));
        }
    }

    // Each ship class resumes its own magazine, wing strength and local weapon. Exercise
    // automatic and manual reload separately with no spare gear created on restore.
    for (int32 Tier=0;Tier<4;++Tier)
    {
        auto Packed=Stock;
        Packed.Tier=Tier;
        Packed.bRefit=true;
        B.BeginRaid(Easy,Packed);
        B.Ammo=0;
        B.Tick(5.f);
        const int32 Size=22+4*Tier;
        if (!TestTrue(TEXT("Auto reload spends one pack"),B.Fit.Gear[1]==1 && B.Ammo>0 && B.Ammo<Size))
            return false;
        B.Ships.Reset();
        B.Tick(.1f);
        B.Service(0);
        B.Service(1);
        if (!TestTrue(TEXT("Resume after servicing a larger hull"),Save(B,Bytes) && Restore(Copy,Bytes) &&
            Copy.Fit.Tier==Tier && Copy.bUpgraded && Copy.Ammo==Size && !Copy.Fit.Gear[1] &&
            Copy.WingHealth()==100.f && Copy.Ships.Num()==1+Tier/2 && Copy.BreakLeft>79.f)) return false;
        Copy.SkipBreak();
        TestTrue(TEXT("Skipping the lull starts just one group"),Copy.Wave==2 && Copy.Threats()==7);
        Copy.SkipBreak();
        TestEqual(TEXT("Cannot skip a live fight"),Copy.Wave,2);
    }

    // Play an untouched starter fight. Pausing salvage must not interrupt the mining crew.
    B.BeginRaid(Easy,Stock);
    TestTrue(TEXT("Five scouts, both crews working"),B.Threats()==5 && B.bMiner && B.bSalvaging);
    B.Salvage();
    B.Service(1);
    B.SkipBreak();
    TestTrue(TEXT("No service or wave skip under fire"),B.Fit.Gear[1]==2 && B.Wave==1 &&
        !B.bSalvaging && B.bHarvesting);
    for (int32 I=0; I<900 && !B.BreakLeft && !B.bLost; ++I) B.Tick(.1f);
    if (!TestTrue(TEXT("Starter can clear wave one"),B.BreakLeft>119.f && !B.Threats() &&
        !B.bLost && B.Unclaimed()>=5 && B.Ammo<22)) return false;
    const int32 FirstWrecks=B.Unclaimed();
    const float FirstBreak=B.BreakLeft;
    B.Hunt();
    B.Tick(10.f);
    TestTrue(TEXT("Unclaimed cargo and hunt cannot spawn a surprise raid"),B.Raids==0 &&
        B.Unclaimed()==FirstWrecks && B.BreakLeft>109.f && B.BreakLeft<=110.f && !B.Threats());

    // Isolate each service, including replacing a destroyed escort, and check time spent.
    B.Ships.Reset();
    B.Hull=25.f;
    B.Shield=10.f;
    B.Ammo=3;
    auto Window=B;
    Window.BreakLeft=20.f;
    TestTrue(TEXT("A job cannot consume the opening tick"),Window.ServiceBudget()==0 &&
        Window.ServiceState(1)==FAquilaOrbitBattle::EService::Late && Window.ServiceMargin().IsEmpty());
    Window.BreakLeft=601.f/30.f;
    TestTrue(TEXT("A single spare tick makes the same repair legal"),Window.ServiceBudget()==1 &&
        Window.ServiceState(1)==FAquilaOrbitBattle::EService::Ready && Window.ServiceMargin()==TEXT("<0.1 s"));
    Window.BreakLeft=603.f/30.f;
    TestTrue(TEXT("A full tenth remains visible"),Window.ServiceMargin()==TEXT("0.1 s"));
    for (int32 I=0; I<4; ++I) B.Service(I);
    TestTrue(TEXT("Finite spares cost 20 seconds each, miners keep working"),B.WingHealth()==100.f &&
        B.Hull==85.f && B.Shield==90.f && B.Ammo==22 && B.Fit.Gear[0]==0 && B.Fit.Gear[1]==1 &&
        B.Fit.Gear[2]==0 && B.Fit.Gear[3]==0 && B.Ore>=Easy.OrePerTrip &&
        FMath::IsNearlyEqual(B.BreakLeft,FirstBreak-90.f,.04f));
    B.Service(1);
    B.Service(2);
    TestTrue(TEXT("Full magazine or spent pack cannot waste time"),B.Fit.Gear[1]==1 && B.BreakLeft>29.f);
    B.Tick(11.f);
    B.Ammo=0;
    B.Service(1);
    TestTrue(TEXT("Late service refused"),B.Ammo==0 && B.Fit.Gear[1]==1 && B.Wave==1);
    auto Jump=B;
    Jump.Extract();
    Jump.Tick(4.1f);
    TestTrue(TEXT("Leave in the break without a new arrival"),Jump.bExtracted && !Jump.bLost && Jump.Wave==1);
    B.Tick(20.f);
    TestTrue(TEXT("Scheduled new group includes scavengers"),B.Wave==2 && B.Threats()==7 && B.Raids>0 &&
        B.Ships.ContainsByPredicate([](const auto& S){return S.ClassIndex==1;}));

    // Compare the full simulation payload after resuming a moving shuttle and a partly charged jump.
    B.BeginRaid(Easy,Stock);
    for (int32 I=0; I<1200 && !B.ShuttleLoad(); ++I) B.Tick(.05f);
    if (!TestTrue(TEXT("Shuttle in transit saves and loads"),B.ShuttleLoad()>0 && Save(B,Bytes) &&
        Restore(Copy,Bytes) && Copy.ShuttleLoad()==B.ShuttleLoad())) return false;
    B.Tick(46.1f);
    Copy.Tick(46.1f);
    TestTrue(TEXT("Both crews deliver after resume with identical grades and cooldowns"),B.Landed>=6 &&
        B.Ore>0 && Save(B,Bytes) && Save(Copy,Other) && Bytes==Other);
    B.Extract();
    B.Tick(2.f);
    const int32 Manifest=B.Landed;
    if (!TestTrue(TEXT("Resume jump once"),B.EscapeLeft>0.f && !B.bExtracted && Save(B,Bytes) &&
        Restore(Copy,Bytes))) return false;
    Copy.Extract();
    Copy.Tick(2.1f);
    Copy.Tick(90.f);
    TestTrue(TEXT("No delivery during departure or after arrival"),Copy.bExtracted &&
        !Copy.bLost && Copy.Landed==Manifest && Copy.Wave==1 && Save(Copy,Bytes));
    Bytes.Pop();
    TestFalse(TEXT("Truncated raid refused"),Restore(Copy,Bytes));

    // Force lethal fire during the spool. No dry-dock recovery and no delivery.
    B.BeginRaid(Easy,Stock);
    B.Ships.RemoveAll([](const auto& S){return S.bFriendly;});
    for (auto& S : B.Ships) S.Position=B.Flagship+FVector(250.,0.,0.);
    B.Shield=0.f;
    B.Hull=1.f;
    B.Delivered[0]=B.Landed=3;
    B.Extract();
    B.Tick(5.f);
    B.Return();
    B.Tick(60.f);
    TestTrue(TEXT("Destruction beats escape and retains loss receipt"),B.bLost && !B.bExtracted &&
        B.Hull==0.f && !B.bAway && B.Landed==3 && Save(B,Bytes) && Restore(Copy,Bytes) && Copy.bLost);
    B.bExtracted=true;
    TestFalse(TEXT("Mutually exclusive outcomes"),Save(B,Bytes));

    B.BeginRaid(Easy,Stock);
    B.Landed=B.Delivered[0]=B.Fit.Capacity()-1;
    B.Wrecks.Add({B.Flagship,true,20});
    B.Tick(45.f);
    TestTrue(TEXT("One remaining slot cannot be filled twice"),B.Landed==B.Fit.Capacity() &&
        B.Ore==0 && B.ShuttleLoad()==0 && Save(B,Bytes));
    ++B.Delivered[0];
    TestFalse(TEXT("Manifest mismatch rejected"),Save(B,Bytes));
    UE_LOG(LogTemp,Display,TEXT("Orbit waves | 5 bands, 4 services, %d starter wreck crates, %d returned, loss and resume checked"),
        FirstWrecks,Manifest);
    return true;
}
#endif
