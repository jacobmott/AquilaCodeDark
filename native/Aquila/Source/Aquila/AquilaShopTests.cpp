#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaDuelWing.h"
#include "AquilaSimulation.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaShopTest,"Aquila.Combat.MachineShop",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FAquilaShopTest::RunTest(const FString&)
{
    const FString Base=FPaths::ProjectSavedDir()/TEXT("Automation")/FGuid::NewGuid().ToString();
    for (bool Glacier : {false,true})
    for (int32 Loss : {0,1,2,3,512})
    {
        auto State=MakeUnique<FAquilaCampaign>();
        auto Fit=FAquilaDuelLoadout::Carriers();
        const int32 Size=Loss==512 ? 10 : 2;
        Fit.ForShip(Glacier).FighterBerths=Size;
        State->BeginDuel(Fit,true);
        State->DuelStats->Flight.Emplace(State->ShipPosition,State->EnemyPosition);
        (Glacier ? State->Hull : State->EnemyHull)=0.;
        auto& Wing=State->DuelStats->Flight->Stores[int32(Glacier)];
        for (int32 I=0;I<Size;++I) if (Loss & (1<<I)) Wing.Fighters[I].Leg=EAquilaEscortLeg::Destroyed;
        const FString Dir=Base/FString::FromInt(Loss)/TEXT("NextDuel");
        auto Job=FAquilaDuelWing::Save(Dir,*State,{},true);
        if (!TestTrue(TEXT("Shop opens from victory"),Job && Job->bShop && Job->HasParts())) return false;
        const int32 Before=Job->Mask();
        if (!Loss)
        {
            TestFalse(TEXT("Full wing cannot spend"),Job->Order(Dir));
            continue;
        }
        TestFalse(TEXT("A failed order keeps all parts"),Job->Order(Base));
        TestTrue(TEXT("Keep parts and depart"),Job->HasParts() && Job->SetShop(Dir,false));
        TestFalse(TEXT("No order outside shop"),Job->Order(Dir));
        TestTrue(TEXT("Order in first empty berth"),Job->SetShop(Dir,true) && Job->Order(Dir));
        const int32 Berth=Loss==512 ? 9 : Loss==2 ? 1 : 0;
        TestTrue(TEXT("One charge only"),Job->Job==Berth && !Job->HasParts() && !Job->Order(Dir));
        TestFalse(TEXT("No early departure"),Job->SetShop(Dir,false));
        for (const double Time : {3.125,9.,15.25,25.75})
        {
            if (!TestTrue(TEXT("Save in progress"),Job->AdvanceJob(Dir,Time-Job->Work,true))) return false;
            Job=FAquilaDuelWing::Load(Dir,Glacier);
            if (!TestTrue(TEXT("Precise reload, still vacant"),Job && Job->Work==Time && Job->Mask()==Before &&
                Job->InProgress() && !Job->HasParts() && !Job->Order(Dir))) return false;
        }
        TestFalse(TEXT("Failed delivery is reversible"),Job->AdvanceJob(Base,2.));
        TestTrue(TEXT("Still working after save failure"),Job->Work==25.75 && Job->Mask()==Before);
        TestTrue(TEXT("Successful delivery"),Job->AdvanceJob(Dir,1.));
        Job=FAquilaDuelWing::Load(Dir,Glacier);
        if (!TestTrue(TEXT("New fighter arrived exactly once"),Job && !Job->InProgress() && !Job->HasParts() &&
            Job->Mask()==(Before|(1<<Berth)) && !Job->Order(Dir))) return false;
        TestTrue(TEXT("Can depart after delivery"),Job->SetShop(Dir,false));
        auto Third=FAquilaDuelWing::Save(Dir,*State,Job->Supply,true);
        TestTrue(TEXT("No refill on the next win"),Third && Third->Supply.Duel==3 && !Third->HasParts() && !Third->Order(Dir));
        const auto Path=FAquilaDuelWing::File(Dir,Glacier);
        FString Text;
        FFileHelper::LoadFileToString(Text,*Path);
        Text.ReplaceInline(TEXT("elapsedMs"),TEXT("unknown"));
        FFileHelper::SaveStringToFile(Text,*Path);
        TestFalse(TEXT("Damaged checkpoint stays closed"),FAquilaDuelWing::Load(Dir,Glacier).IsSet());
    }
    return true;
}
#endif
