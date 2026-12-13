#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaHangarTrial.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaHangarTrialTest,"Aquila.Combat.TwoBattleHangar",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaHangarTrialTest::RunTest(const FString&)
{
    using enum EAquilaHangarStage;
    using enum EAquilaEscortLeg;
    const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Automation")/FGuid::NewGuid().ToString());
    auto C=MakeUnique<FAquilaCampaign>();
    for (bool Glacier : {false,true})
    {
        const FString Directory=Root/(Glacier ? TEXT("Glacier") : TEXT("Delta"))/TEXT("HangarTrial");
        FAquilaHangarTrial Trial;
        Trial.Start(*C,Glacier,Directory,false);
        const int32 Slot=Glacier ? 0 : 1;
        auto Until=[&](EAquilaHangarStage Stage)
        {
            for (int32 I=0; I<160*30 && Trial.Stage<Stage; ++I) Trial.Advance(*C,1./30.);
            return TestTrue(FString::Printf(TEXT("%s reaches phase %d, %s"),Trial.Carrier(),int32(Stage),*Trial.Failure),Trial.Stage==Stage);
        };
        if (!Until(Return)) return false;
        const auto& Flight=Trial.Wing(*C);
        TestTrue(TEXT("Two launched and fired before the loss"), Flight.Sorties==2 && Flight.Fighters[0].GunShots>0 && Flight.Fighters[1].GunShots>0);
        if (!Until(Saved)) return false;
        const auto Before=Flight.Fighters[Slot];
        TestTrue(TEXT("A loss, one landing and a damaged hull"),Flight.Fighters[1-Slot].Leg==Destroyed &&
            Before.Leg==Berthed && Before.Dockings==1 && Before.Hull>0. && Before.Hull<Before.FullHull*.35);
        FString Checkpoint;
        if (!TestTrue(TEXT("Immutable first fight checkpoint"),FFileHelper::LoadFileToString(Checkpoint,*Trial.Checkpoint))) return false;
        if (!Until(Reloaded)) return false;
        auto CheckDock=[&]()
        {
            const auto& Wing=Trial.Wing(*C);
            const auto& Landed=Wing.Fighters[Slot];
            TestTrue(TEXT("Restore the original berth, damage and both stores before any service"),
                Trial.Survivor==Slot && Wing.Fighters[1-Slot].Leg==Vacant && !Wing.Fighters[1-Slot].Flying() &&
                !Wing.Fighters[1-Slot].bExposed && Landed.Leg==Berthed && Landed.Hull==Before.Hull &&
                Landed.Shield==Before.Shield && Landed.ShotsLeft==Before.ShotsLeft && Landed.SeekersLeft==Before.SeekersLeft &&
                C->BattleTime==0. && C->Rounds.IsEmpty() && Wing.Sorties==0);
        };
        CheckDock();
        C=MakeUnique<FAquilaCampaign>();
        Trial=FAquilaHangarTrial{};
        Trial.Start(*C,Glacier,Directory,true);
        if (!Until(Reloaded)) return false;
        CheckDock();
        if (!Until(Repair)) return false;
        Trial.Advance(*C,3.);
        const auto& Wing=Trial.Wing(*C);
        const auto& F=Wing.Fighters[Slot];
        TestTrue(TEXT("Visible repair takes time with no launch or resupply"),F.Hull>Before.Hull && F.Hull<F.FullHull &&
            F.ShotsLeft==Before.ShotsLeft && F.SeekersLeft==Before.SeekersLeft && Wing.Sorties==0);
        if (!Until(Rearm)) return false;
        Trial.Advance(*C,2.);
        TestTrue(TEXT("Reload in stages with full hull"),F.Hull==F.FullHull && F.ShotsLeft>Before.ShotsLeft && F.ShotsLeft<F.Magazine);
        if (!Until(Ready)) return false;
        TestTrue(TEXT("Full ammunition before the launch routine runs"),F.ShotsLeft==F.Magazine && F.SeekersLeft==F.SeekerCapacity &&
            F.Leg==Berthed && Wing.Sorties==0 && C->BattleTime==0.);
        if (!Until(Complete)) return false;
        TestTrue(TEXT("Only the original survivor clears the gate and engages again"),F.Leg==OnStation && F.GunShots>0 &&
            F.Sorties==1 && Wing.Sorties==1 && Wing.Fighters[1-Slot].Leg==Vacant && Wing.Fighters[1-Slot].Sorties==0);
        AddInfo(FString::Printf(TEXT("%s | survivor %d | saved hull %.1f, rounds %d, guided %d | second %.2fs"),
            Trial.Carrier(),Slot+1,Before.Hull,Before.ShotsLeft,Before.SeekersLeft,C->BattleTime));

        const auto File=Trial.Checkpoint;
        Trial.Start(*C,Glacier,Directory,false);
        FString Unchanged;
        TestTrue(TEXT("No overwrite or second service write"),Trial.Stage==Failed && FFileHelper::LoadFileToString(Unchanged,*File) && Unchanged==Checkpoint);
        const FString Bad=Root/(Glacier ? TEXT("badG") : TEXT("badD"))/TEXT("HangarTrial");
        Trial.Start(*C,Glacier,Bad,true);
        TestTrue(TEXT("A missing checkpoint cannot generate a new wing"),Trial.Stage==Failed);
        IFileManager::Get().MakeDirectory(*Bad,true);
        const auto OtherFile=Trial.Checkpoint;
        for (const auto& Invalid : {FString(TEXT("{}")),Checkpoint.Left(30),
            Checkpoint.Replace(Trial.Carrier(),TEXT("Other ship")),Checkpoint.Replace(TEXT("\"hull\""),TEXT("\"missing\"")),
            Checkpoint.Replace(TEXT("\"guided\""),TEXT("\"omitted\""))})
        {
            if (!FFileHelper::SaveStringToFile(Invalid,*OtherFile)) return false;
            Trial.Start(*C,Glacier,Bad,true);
            TestTrue(TEXT("Invalid saves cannot replace the live wing"),Trial.Stage==Failed && C->BattleTime>0. &&
                C->DuelStats->Flight->Stores[int32(Glacier)].Fighters[Slot].GunShots>0);
        }
        Trial.Start(*C,Glacier,Root,false);
        TestTrue(TEXT("No fallback to campaign folders"),Trial.Stage==Failed);
        C->BeginDuel(FAquilaDuelLoadout::Carriers(),true);
        const auto& Fresh=C->DuelStats->Flight.Emplace(C->ShipPosition,C->EnemyPosition);
        TestTrue(TEXT("A normal fresh duel still starts with both fighters"),
            Fresh.Stores[int32(Glacier)].Fighters[1-Slot].Leg==Berthed && Fresh.Stores[int32(Glacier)].Fighters[Slot].Hull==Before.FullHull);
    }
    return true;
}
#endif
