#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaOrbitBattle.h"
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
            Live.Units.Num()!=Resumed.Units.Num()) return false;
        for (int32 I=0;I<Live.Units.Num();++I)
        {
            const auto& A=Live.Units[I];
            const auto& C=Resumed.Units[I];
            if (A.Role!=C.Role || A.Run!=C.Run || A.Bank!=C.Bank || A.FallenTicks!=C.FallenTicks ||
                !A.At.Equals(C.At) || A.Pace!=C.Pace || A.Yaw!=C.Yaw || A.Pitch!=C.Pitch ||
                A.HP!=C.HP || A.Target!=C.Target || A.Flash!=C.Flash || A.Hit!=C.Hit ||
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
