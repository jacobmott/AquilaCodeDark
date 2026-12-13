#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaDuelWing.h"
#include "AquilaSimulation.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaPartsTest,"Aquila.Combat.SharedParts",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FAquilaPartsTest::RunTest(const FString&)
{
    const FString Base=FPaths::ProjectSavedDir()/TEXT("Automation")/FGuid::NewGuid().ToString();
    for (bool Glacier : {false,true})
    {
        const int32 Slot=Glacier ? 40 : 23;
        const auto Dir=Base/(Glacier ? TEXT("Glacier") : TEXT("Delta"))/TEXT("NextDuel");
        auto State=MakeUnique<FAquilaCampaign>();
        State->BeginDuel(FAquilaDuelLoadout::Carriers(),true);
        State->DuelStats->Flight.Emplace(State->ShipPosition,State->EnemyPosition);
        (Glacier ? State->Hull : State->EnemyHull)=0.;
        auto& Rack=*State->Loadout.ForShip(Glacier).Rack;
        const auto Path=FAquilaDuelWing::File(Dir,Glacier);
        auto& Store=State->DuelStats->Flight->Stores[int32(Glacier)];
        auto& Status=State->Guns[int32(Glacier)];
        // Complete loss, partial damage and a second empty slot. Inventory indices differ from slot numbers.
        Rack.Stock.Swap(2,Slot);
        Status.Receivers.FindOrAdd(2).PowerLostAt=4.;
        Status.BrokenBarrels[4]=1;
        Rack.Stock.Pop();
        auto Start=FAquilaDuelWing::Save(Dir,*State,{},true);
        if (!TestTrue(TEXT("Full wing, two numbered losses"),Start && Start->Count()==2 &&
            Start->EmptyMounts.Num()==2 && Start->EmptyMounts[0]==Slot &&
            Start->EmptyMounts[1]==FAquilaTurret::MountCount-1 && Start->CanOrder(true) && !Start->CanOrder(false))) return false;
        Status.Receivers.Reset();
        Status.BrokenBarrels[2]=3;
        Store.Fighters[1].Leg=EAquilaEscortLeg::Destroyed;
        for (int32 Choice=0; Choice<3; ++Choice)
        {
            auto W=FAquilaDuelWing::Save(Dir,*State,{},true);
            if (!TestTrue(TEXT("Both jobs available"),W && W->Count()==1 && W->CanOrder(true) && W->CanOrder(false) &&
                W->EmptyMounts.Num()==2 && W->EmptyMounts[0]==Slot)) return false;
            const bool Turret=Choice==1, Keep=Choice==2;
            if (!Keep)
            {
                TestFalse(TEXT("Write failure does not charge"),W->Order(Base,Turret));
                if (!TestTrue(TEXT("One of two orders"),W->HasParts() && W->Order(Dir,Turret) &&
                    !W->Order(Dir,true) && !W->Order(Dir) && !W->SetShop(Dir,false))) return false;
                TestTrue(TEXT("Restart at last second"),W->AdvanceJob(Dir,25.,true));
                W=FAquilaDuelWing::Load(Dir,Glacier);
                if (!TestTrue(TEXT("No early delivery"),W && W->InProgress() && W->Work==25. &&
                    W->Count()==1 && W->EmptyMounts.Num()==2 && !W->HasParts())) return false;
                TestFalse(TEXT("Failed handoff leaves both empty"),W->AdvanceJob(Base,1.,true));
                TestTrue(TEXT("Rollback and retry"),W->Work==25. && W->EmptyMounts.Num()==2 && W->Count()==1 &&
                    W->AdvanceJob(Dir,1.,true) && !W->InProgress() && !W->Order(Dir,!Turret));
            }
            if (!TestTrue(TEXT("Departure"),W->SetShop(Dir,false))) return false;
            W=FAquilaDuelWing::Load(Dir,Glacier);
            if (!TestTrue(TEXT("Exactly one or neither"),W && W->HasParts()==Keep && W->Count()==(Choice==0 ? 2 : 1) &&
                W->Supply.PartsMask==(Keep ? 3 : Glacier ? 1 : 2) && W->EmptyMounts.Num()==(Turret ? 1 : 2))) return false;
            auto Fresh=FAquilaDuelLoadout::Carriers();
            W->Fit(Fresh);
            const auto& Next=*Fresh.ForShip(Glacier).Rack;
            TestTrue(TEXT("Other losses persist, opposite carrier untouched"),(Next.At(Slot)!=INDEX_NONE)==Turret &&
                Next.At(FAquilaTurret::MountCount-1)==INDEX_NONE && Next.Stock.Num()==Next.Installed() &&
                Fresh.ForShip(!Glacier).Rack->Installed()==FAquilaTurret::MountCount);
        }
        FString Original;
        if (!FFileHelper::LoadFileToString(Original,*Path)) return false;
        for (const TCHAR* Invalid : {TEXT("jobMount"),TEXT("emptyMounts"),TEXT("jobBerth")})
        {
            FString Damaged=Original.Replace(Invalid,TEXT("missing"));
            TestTrue(TEXT("Write invalid fixture"),FFileHelper::SaveStringToFile(Damaged,*Path));
            TestFalse(TEXT("Reject bad checkpoint"),FAquilaDuelWing::Load(Dir,Glacier).IsSet());
            TestFalse(TEXT("Preserve invalid file"),FAquilaDuelWing::Save(Dir,*State,{},true).IsSet());
        }
    }
    return true;
}
#endif
