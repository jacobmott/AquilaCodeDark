#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaSimulation.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaCarrierEnduranceTest, "Aquila.Combat.CarrierEndurance",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaCarrierEnduranceTest::RunTest(const FString&)
{
    FAquilaCampaign Duel;
    Duel.BeginDuel(FAquilaDuelLoadout::Carriers(), true);
    Duel.DuelStats->Flight.Emplace(Duel.ShipPosition, Duel.EnemyPosition);
    double FirstImpact = -1., FirstHullHit = -1.;
    double LastPulse[2]={-100.,-100.}, BestAlignment[2]={-1.,-1.};
    int32 Pulses[2]={}, ArmorTurns[2]={};
    int32 HitsOnPresentedPlate[2]={};
    EAquilaHullSide LastCover[2]={};
    while (Duel.Hull > 0. && Duel.EnemyHull > 0. && Duel.BattleTime < 420.)
    {
        const uint64 Before=Duel.LastImpactSerial;
        Duel.Advance(1. / 30.);
        if (FirstImpact < 0. && Duel.LastImpactSerial) FirstImpact = Duel.BattleTime;
        if (FirstHullHit < 0. && FMath::Min(Duel.Hull, Duel.EnemyHull) < 100.) FirstHullHit = Duel.BattleTime;
        for (int32 Side=0; Side<2; ++Side)
        {
            const auto& Flight=Duel.DuelStats->Flight.GetValue();
            const auto& Defenses=Flight.Protection[Side];
            if (LastPulse[Side]!=Defenses.LastPulse) { ++Pulses[Side]; LastPulse[Side]=Defenses.LastPulse; }
            const auto Cover=Flight.Helms[Side].PresentedSide;
            if (Cover!=EAquilaHullSide::None)
            {
                if (Cover!=LastCover[Side]) ++ArmorTurns[Side];
                const FVector Other=Side ? Duel.ShipPosition-Duel.EnemyPosition : Duel.EnemyPosition-Duel.ShipPosition;
                const double Dot=Duel.HullFacing(Side!=0).RotateVector(AquilaArmorSections::Axis(Cover))|Other.GetSafeNormal2D();
                BestAlignment[Side]=FMath::Max(BestAlignment[Side],Dot);
                for (const auto& Hit : Duel.Impacts)
                    if (Hit.Serial>Before && Hit.bTargetEnemy==(Side!=0) && (Hit.bHull || Hit.bBlocked) &&
                        Hit.StruckMount==INDEX_NONE && AquilaArmorSections::FromContact(Hit.LocalContact)==Cover)
                        ++HitsOnPresentedPlate[Side];
            }
            LastCover[Side]=Cover;
        }
    }
    AddInfo(FString::Printf(TEXT("Carrier endurance | first impact %.2f | first hull %.2f | defeat %.2f | Delta hull %.2f | Glacier hull %.2f | impacts %llu"),
        FirstImpact, FirstHullHit, Duel.BattleTime, Duel.Hull, Duel.EnemyHull, Duel.LastImpactSerial));
    AddInfo(FString::Printf(TEXT("Carrier defense | Delta pulses %d turns %d alignment %.3f | Glacier pulses %d turns %d alignment %.3f"),
        Pulses[0],ArmorTurns[0],BestAlignment[0],Pulses[1],ArmorTurns[1],BestAlignment[1]));
    AddInfo(FString::Printf(TEXT("Armor hits on the presented section | Delta %d | Glacier %d"),HitsOnPresentedPlate[0],HitsOnPresentedPlate[1]));
    TestTrue(TEXT("Both ships renew their shields and turn their selected armor fully toward the other carrier"),
        Pulses[0]>1 && Pulses[1]>1 && BestAlignment[0]>.95 && BestAlignment[1]>.95);
    TestTrue(TEXT("The incoming fire lands on the presented plates of both ships"),HitsOnPresentedPlate[0]>0 && HitsOnPresentedPlate[1]>0);
    TestTrue(TEXT("Combat starts promptly and leaves room for conversation while staying decisive"),
        FirstImpact>0. && FirstImpact<8. && Duel.BattleTime>=110. && Duel.BattleTime<=200.);
    auto Lighter=FAquilaDuelLoadout::Carriers();
    Lighter.Resolute.ReinforcedSide=EAquilaHullSide::None;
    Lighter.Resolute.bShieldRecharger=false;
    FAquilaCampaign Comparison;
    Comparison.BeginDuel(Lighter,true);
    Comparison.DuelStats->Flight.Emplace(Comparison.ShipPosition,Comparison.EnemyPosition);
    while (Comparison.Hull>0. && Comparison.EnemyHull>0. && Comparison.BattleTime<240.) Comparison.Advance(1./30.);
    TestTrue(TEXT("Removing Delta's two upgrades shortens the same full-speed matchup"),
        Comparison.Hull<=0. && Comparison.BattleTime+5.<Duel.BattleTime);
    AddInfo(FString::Printf(TEXT("Carrier comparison | only Delta's belt and recharger removed | defeat %.2f"),Comparison.BattleTime));
    return TestTrue(TEXT("The regular duel reaches a decision under its own helm"), Duel.Hull <= 0. || Duel.EnemyHull <= 0.);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaCarrierDefenseTest, "Aquila.Combat.SectionDefenses",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaCarrierDefenseTest::RunTest(const FString&)
{
    using enum EAquilaHullSide;
    auto Fit=FAquilaDuelLoadout::Carriers();
    FAquilaCarrierProtection Guard;
    auto& Ship=Fit.Resolute;
    const double PortLoss=Guard.ResolveHullHit(Ship,Port,30.,1.,false);
    const double StarboardLoss=Guard.ResolveHullHit(Ship,Starboard,30.,1.,false);
    TestTrue(TEXT("Identical contacts do less structural damage on the reinforced side"), PortLoss<StarboardLoss*.25);
    const double BowBefore=Guard.PlateLeft(Ship,Bow);
    Guard.ResolveHullHit(Ship,Port,500.,1.,false);
    TestEqual(TEXT("Exhausting one side leaves the bow intact"),Guard.PlateLeft(Ship,Bow),BowBefore);
    TestEqual(TEXT("A spent section takes a full unarmored hit"),Guard.ResolveHullHit(Ship,Port,30.,1.,false),10.);
    TestEqual(TEXT("A stronger remaining section replaces the spent belt as cover"),Guard.CoverFor(Ship,Port,FVector::RightVector),Bow);
    TestEqual(TEXT("An exposed fitting is vulnerable regardless of undamaged hull plating"),Guard.ResolveHullHit(Ship,Bow,30.,1.,true),10.);
    TestEqual(TEXT("A direct fitting hit does not consume the hull plate"),Guard.PlateLeft(Ship,Bow),BowBefore);
    AddInfo(FString::Printf(TEXT("Armor equal impacts | belt %.3f | opposite plate %.3f | exhausted 10.000"),PortLoss,StarboardLoss));

    for (bool Glacier : {false,true})
    {
        FAquilaCampaign C;
        C.BeginDuel(Fit,true);
        auto& Flight=C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition);
        auto& Defense=Flight.Protection[int32(Glacier)];
        double& Shield=Glacier ? C.EnemyShield : C.Shield;
        for (auto& D : Flight.Drives) { D.bPowered=false; D.Velocity=FVector::ZeroVector; }
        for (auto& Gun : C.Guns) for (auto& Clock : Gun.Clock) Clock=500.;
        const FVector Center=Glacier ? C.EnemyPosition : C.ShipPosition;
        const auto Belt=Fit.ForShip(Glacier).ReinforcedSide;
        // Hold a fixed world ray, then rotate the receiving ship while the next round is in flight.
        const FVector Normal=C.HullFacing(Glacier).RotateVector(AquilaArmorSections::Axis(Belt));
        auto Fire=[&](EAquilaAmmo Ammo) {
            auto& R=C.Rounds.AddDefaulted_GetRef();
            R.bEnemy=!Glacier; R.Ammo=Ammo;
            R.Position=Center+Normal*4000.;
            R.Velocity=-Normal*480000.;
        };
        Fire(EAquilaAmmo::Phase); C.Step(1./120.);
        TestTrue(TEXT("A phase round wears the actual local section through an intact shield"),
            Shield==100. && Defense.LastShieldPressure<0. && Defense.BeltWear>0.);
        const double Wear=Defense.BeltWear;
        Fire(EAquilaAmmo::Phase);
        (Glacier ? Flight.GlacierYaw : C.Heading)+=UE_DOUBLE_PI;
        C.Step(1./120.);
        const auto Other=Belt==Port ? Starboard : Port;
        TestTrue(TEXT("Rotation moves a live world-space shot to the opposite hull section"),
            Defense.BeltWear==Wear && Defense.PlateWear[int32(Other)-1]>0.);
        Fire(EAquilaAmmo::Standard); C.Step(1./120.);
        TestTrue(TEXT("Ordinary fire pressures the shield before the local armor"),Shield<100. && Defense.LastShieldPressure==C.BattleTime);
        Shield=3.;
        C.EditDuelShip(Glacier,[](FAquilaShipLoadout& S) { S.bShield=false; });
        C.EditDuelShip(Glacier,[Other](FAquilaShipLoadout& S) { S.bShield=true; S.ReinforcedSide=Other; });
        TestTrue(TEXT("Changing equipment cannot repair the used belt or refill the emitter"),
            Shield==3. && Defense.BeltWear==Wear && !C.Loadout.ForShip(Glacier).bShieldRecharger);
        for (int32 I=0;I<17*120;++I) C.Step(1./120.);
        TestEqual(TEXT("Without the generator neither ship recharges"),Shield,3.);
    }
    FAquilaCarrierProtection Quiet,UnderFire;
    double Lull=0.,Pressed=0.;
    for (int32 I=1;I<=16*120+1;++I)
    {
        const double Now=I/120.;
        UnderFire.LastShieldPressure=Now;
        Quiet.Recharge(Ship,Now,1./120.,Lull);
        UnderFire.Recharge(Ship,Now,1./120.,Pressed);
    }
    TestTrue(TEXT("The same fitted generator can restart a dead field even under fire, and banks faster in a lull"),
        Lull==40. && Pressed==20.);
    Lull=98.;
    for (int32 I=0;I<8*120;++I) Quiet.Recharge(Ship,17.+I/120.,1./120.,Lull);
    TestTrue(TEXT("A nearly full field caps and discards spare banked energy"),Lull==100. && Quiet.Charging==0.);
    FAquilaCampaign After;
    After.BeginDuel(Fit,true);
    After.DuelStats->Flight.Emplace(After.ShipPosition,After.EnemyPosition);
    After.Hull=After.Shield=After.EnemyShield=0.;
    for (int32 I=0;I<7*120;++I) After.Step(1./120.);
    TestTrue(TEXT("Only a surviving carrier can rebuild its field after the engagement"),After.Shield==0. && After.EnemyShield==20.);
    return true;
}
#endif
