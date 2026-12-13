#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaDuelWing.h"
#include "AquilaSimulation.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaNextWingTest,"Aquila.Combat.NextDuel",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaNextWingTest::RunTest(const FString&)
{
    using enum EAquilaEscortLeg;
    const FString Root=FPaths::ProjectSavedDir()/TEXT("Automation")/FGuid::NewGuid().ToString();
    const FString Dir=Root/TEXT("NextDuel");
    auto Duel=[](FAquilaDuelLoadout Fit)
    {
        auto C=MakeUnique<FAquilaCampaign>();
        C->BeginDuel(Fit,true);
        C->DuelStats->Flight.Emplace(C->ShipPosition,C->EnemyPosition);
        return C;
    };
    auto Both=Duel(FAquilaDuelLoadout::Carriers());
    TestFalse(TEXT("An undecided duel cannot continue"),FAquilaDuelWing::Recovered(*Both));
    Both->Hull=Both->EnemyHull=0.;
    TestFalse(TEXT("A draw has no winner"),FAquilaDuelWing::Recovered(*Both));
    for (bool Glacier : {false,true})
    for (int32 Mask : {0,1,2,3,513})
    {
        auto Fit=FAquilaDuelLoadout::Carriers();
        const int32 Size=Mask>3 ? 10 : 2;
        Fit.ForShip(Glacier).FighterBerths=Size;
        auto C=Duel(Fit);
        (Glacier ? C->Hull : C->EnemyHull)=0.;
        auto& W=C->DuelStats->Flight->Stores[int32(Glacier)];
        C->Rounds.AddDefaulted();
        TestFalse(TEXT("Late shots can still change the winner"),FAquilaDuelWing::Recovered(*C));
        C->Rounds.Reset();
        W.Fighters[0].Leg=Returning;
        TestFalse(TEXT("Arrival must finish"),FAquilaDuelWing::Recovered(*C));
        for (int32 I=0; I<Size; ++I)
        {
            auto& F=W.Fighters[I];
            F.Leg=Mask&(1<<I) ? Berthed : Destroyed;
            F.Hull=4.5+I; F.Shield=3.; F.ShotsLeft=76+I; F.SeekersLeft=0;
        }
        TestFalse(TEXT("Campaign folders refused"),FAquilaDuelWing::Save(Root/TEXT("Campaign"),*C).IsSet());
        auto Wing=FAquilaDuelWing::Save(Dir,*C);
        C.Reset();
        if (!TestTrue(TEXT("Correct save and actual reload"),Wing && Wing->Mask()==Mask && Wing->bGlacier==Glacier)) return false;
        auto Fresh=FAquilaDuelLoadout::Carriers();
        Wing->Fit(Fresh);
        auto Next=Duel(Fresh);
        auto& Deck=Next->DuelStats->Flight->Stores[int32(Glacier)];
        Wing->Service(*Next,0.);
        for (int32 I=0; I<Size; ++I)
        {
            const auto& F=Deck.Fighters[I];
            TestTrue(TEXT("Exact berth, damage and magazines"),Mask&(1<<I)
                ? F.Leg==Berthed && F.Hull==4.5+I && F.Shield==3. && F.ShotsLeft==76+I && F.SeekersLeft==0
                : F.Leg==Vacant && !F.Flying() && F.Hull==0 && F.ShotsLeft==0);
        }
        Wing->Service(*Next,8.);
        for (int32 I=0; I<Size; ++I)
            if (Mask&(1<<I)) TestTrue(TEXT("Repairs before resupply"),Deck.Fighters[I].Hull==20. &&
                Deck.Fighters[I].ShotsLeft==76+I && Deck.Fighters[I].SeekersLeft==0);
        Wing->Service(*Next,6.);
        TestTrue(TEXT("No early launches"),Deck.Sorties==0 && Next->BattleTime==0.);
        for (int32 I=0; I<Size; ++I)
        {
            const auto& F=Deck.Fighters[I];
            TestTrue(TEXT("Ready before clocks restart"),Mask&(1<<I)
                ? F.Hull==20. && F.Shield==12. && F.ShotsLeft==120 && F.SeekersLeft==4 : F.Leg==Vacant);
        }
        (Glacier ? Next->Hull : Next->EnemyHull)=0.;
        auto Again=FAquilaDuelWing::Save(Dir,*Next);
        TestTrue(TEXT("No free replacements in a third duel"),Again && Again->Mask()==Mask);
    }
    const FString Path=FAquilaDuelWing::File(Dir,false);
    FString Original;
    if (!FFileHelper::LoadFileToString(Original,*Path)) return false;
    for (const FString& Bad : {Original.Replace(TEXT("Delta Tree"),TEXT("Glacier Tongue")),
        Original.Left(55),Original.Replace(TEXT("120"),TEXT("121"))})
    {
        TestTrue(TEXT("Write isolated invalid test case"),FFileHelper::SaveStringToFile(Bad,*Path));
        TestFalse(TEXT("Reject wrong ship, partial JSON or invalid supplies"),FAquilaDuelWing::Load(Dir,false).IsSet());
        Both->Hull=80.;
        TestFalse(TEXT("Do not replace an unreadable previous save"),FAquilaDuelWing::Save(Dir,*Both).IsSet());
        TestTrue(TEXT("Independent carrier file stays usable"),FAquilaDuelWing::Load(Dir,true).IsSet());
    }
    return true;
}
#endif
