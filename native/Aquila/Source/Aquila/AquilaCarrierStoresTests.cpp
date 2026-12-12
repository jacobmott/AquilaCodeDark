#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaSimulation.h"
#include "AquilaShipMind.h"
#include "AquilaFighterHull.h"
#include "AquilaDuelContact.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaCarrierStoresTest,"Aquila.Combat.CarrierStores",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaCarrierStoresTest::RunTest(const FString&)
{
    auto Run=[this](bool Equipped)
    {
        auto Fit=FAquilaDuelLoadout::Carriers();
        if (!Equipped)
            for (auto* Ship : {&Fit.Resolute,&Fit.Sentinel}) Ship->bReservePlates=Ship->bEchoDecoys=Ship->bEscort=false;
        FAquilaCampaign C;
        C.BeginDuel(Fit,true);
        auto& Flight=C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition);
        double Fatal=-1.,Blast=-1.;
        int32 Blasts=0;
        uint64 Last=0;
        bool Crossed[2]={};
        FAquilaShipMind Minds[2];
        while (C.BattleTime<220. && Blast<0.)
        {
            C.Advance(1./30.);
            for (int32 Side=0;Side<2;++Side)
            {
                auto& Mind=Minds[Side];
                Mind.Observe(C,Side!=0,1./30.);
                const auto& Stores=Flight.Stores[Side];
                const auto& Lead=Stores.Fighters[0];
                if (Lead.Leg==EAquilaEscortLeg::Launching)
                {
                    const FVector Sill=FAquilaCarrierStores::BayPoint(C,Side!=0,{0,0,10});
                    const FVector Ahead=FAquilaCarrierStores::BayPoint(C,Side!=0,{0,1,10})-Sill;
                    const FVector P=Lead.Position-Sill;
                    if (P.Size()<Ahead.Size()*4.)
                        Crossed[Side]=true;
                }
                if (C.CoreFailing(Side!=0) && Fatal<0.)
                {
                    Fatal=C.BattleTime;
                    TestTrue(TEXT("A lethal contact silences the guns while the ship and its final voice remain present"),
                        C.HullPresent(Side!=0) && Mind.Feeling==EAquilaShipFeeling::Dying && !Mind.LastLine.IsEmpty());
                }
            }
            for (const auto& Hit : C.Impacts)
                if (Hit.Serial>Last && Hit.bDestroyed) { ++Blasts; Blast=C.BattleTime; }
            Last=C.LastImpactSerial;
        }
        TestTrue(TEXT("The carrier explodes once, six seconds after irreversible damage"),
            Blasts==1 && Fatal>0. && FMath::IsNearlyEqual(Blast-Fatal,FAquilaCarrierStores::CoreWarningSeconds,.04));
        for (int32 Side=0;Side<2;++Side)
        {
            const auto& Stores=Flight.Stores[Side];
            if (Equipped)
            {
                TestTrue(TEXT("Both wings cross the real door and reach the opponent with their guns"),
                    Crossed[Side] && Stores.Sorties>=2 && Stores.GunCarrierHits>0 && Stores.SeekersLaunched>=2);
                TestTrue(TEXT("Two echoes are exhausted and later fighter fire reaches a carrier"),
                    Stores.DecoysUsed==2 && Stores.DecoyHits>=2 && Stores.SeekerHits>0);
            }
            else TestTrue(TEXT("Unfitted stores never deploy"),!Stores.Sorties && !Stores.DecoysUsed && !Flight.Protection[Side].PlatesUsed);
            AddInfo(FString::Printf(TEXT("Carrier stores | kit %d | %s | sorties %d | dockings %d | seekers %d | hull or shield hits %d | decoys %d | diverted %d | plates %d"),
                Equipped,Side ? TEXT("Glacier") : TEXT("Delta"),Stores.Sorties,Stores.Dockings,Stores.SeekersLaunched,Stores.SeekerHits,
                Stores.DecoysUsed,Stores.DecoyHits,Flight.Protection[Side].PlatesUsed));
        }
        if (Equipped) TestTrue(TEXT("Stock ships deploy finite replacement plating under fire"),
            Flight.Protection[0].PlatesUsed>0 && Flight.Protection[0].PlatesUsed<=2 &&
            Flight.Protection[1].PlatesUsed>0 && Flight.Protection[1].PlatesUsed<=2);
        AddInfo(FString::Printf(TEXT("Carrier timing | kit %d | disabled %.2f | exploded %.2f"),Equipped,Fatal,Blast));
        return Fatal;
    };
    const double Stock=Run(true);
    const double Bare=Run(false);
    TestTrue(TEXT("Identical hulls fight longer with the carrier stores"),Stock>Bare+10.);
    FAquilaCarrierProtection Armor;
    const auto Fit=FAquilaDuelLoadout::Carriers();
    Armor.ResolveHullHit(Fit.Resolute,EAquilaHullSide::Stern,300.,1.,false);
    TestTrue(TEXT("A depleted zone accepts a spare"),Armor.DeployPlate(Fit.Resolute,EAquilaHullSide::Stern,5.));
    const double Before=Armor.ReserveLeft[2];
    const double Damage=Armor.ResolveHullHit(Fit.Resolute,EAquilaHullSide::Stern,10.,1.,false);
    TestTrue(TEXT("New plating absorbs real damage only at the struck section"),Damage<1. && Armor.ReserveLeft[2]<Before && Armor.ReserveLeft[0]==0.);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaFighterWingTest,"Aquila.Combat.FighterWings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaFighterWingTest::RunTest(const FString&)
{
    using enum EAquilaEscortLeg;
    int32 FullWingLosses=0,FullWingGunHits=0;
    for (int32 Size : {1,2,10})
    {
        auto Fit=FAquilaDuelLoadout::Carriers();
        TestEqual(TEXT("A stock carrier starts with two fighters"),Fit.Resolute.EmbarkedFighters(),2);
        Fit.Resolute.FighterBerths=Fit.Sentinel.FighterBerths=Size;
        FAquilaCampaign C;
        C.BeginDuel(Fit,true);
        auto& Flight=C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition);
        for (int32 T=0; T<235*30; ++T) C.Advance(1./30.);
        for (int32 Side=0; Side<2; ++Side)
        {
            const auto& Wing=Flight.Stores[Side];
            int32 Flown=0,Dead=0,Returned=0, SurvivingReturns=0;
            for (const auto& F : Wing.Fighters)
            {
                Flown+=F.Sorties>0; Dead+=F.Leg==Destroyed; Returned+=F.Dockings>0;
                SurvivingReturns+=F.Leg!=Destroyed && F.Dockings>0;
            }
            TestEqual(TEXT("Every fitted fighter can leave its berth"),Flown,Size);
            if (Size==10) {FullWingLosses+=Dead; FullWingGunHits+=Wing.GunFighterHits;}
            if ((Side ? C.EnemyHull : C.Hull)>0.)
                TestEqual(TEXT("Every survivor with a powered hangar comes home after combat"),SurvivingReturns,Size-Dead);
            else
                for (int32 I=0; I<Size; ++I)
                    TestTrue(TEXT("A survivor without a hangar regroups by its wreck or was already inside"),
                        Wing.Fighters[I].Leg==Regrouping || Wing.Fighters[I].Leg==Berthed || Wing.Fighters[I].Leg==Destroyed);
            AddInfo(FString::Printf(TEXT("Fighter wing | side %d | fitted %d | launched %d | lost %d | recovered %d | surviving returns %d"),
                Side,Size,Flown,Dead,Returned,SurvivingReturns));
            if (Size==10) AddInfo(FString::Printf(TEXT("Swarm | full wing %d | fighter gun hits on opposing fighters %d"),Side,Wing.GunFighterHits));
        }
    }
    TestTrue(TEXT("The full wings exchange live cannon hits and suffer real losses"),FullWingLosses>0 && FullWingGunHits>0);
    for (bool Glacier : {false,true})
    {
        FAquilaCampaign C; C.BeginDuel(FAquilaDuelLoadout::Carriers(),true);
        auto& Store=C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition).Stores[int32(Glacier)];
        auto& F=Store.Fighters[1]; F.Leg=OnStation; F.bExposed=true;
        const auto& Shape=FAquilaFighterHull::ForShip(Glacier);
        if (Glacier && !Shape.StudioSurface.IsEmpty())
        {
            TestTrue(TEXT("Glacier has open space between its cockpit and outer blade"),
                Shape.Entry({-10.,6.,15.},{-10.,6.,-15.})>1. &&
                Shape.Entry({-10.,8.,15.},{-10.,8.,-15.})<1. &&
                Shape.Entry({-10.,0.,15.},{-10.,0.,-15.})<1.);
        }
        const double Unit=Store.FighterMetre(Glacier);
        const FVector From(40.*Unit,0.,0.), To(-30.*Unit,0.,0.);
        FAquilaRound Shell;
        const auto Hit=Store.TraceFighters(Glacier,Shell,From,To,2.,4.);
        TestTrue(TEXT("A standard round stops at the fighter field before the hull"),Hit.Index==1 && Hit.bShield);
        if (Hit.Index!=1) return false;
        Store.StrikeFighter(Hit,5.,4.);
        TestTrue(TEXT("Shield loss belongs only to this fighter"),F.Hull==F.FullHull && F.Shield==F.FullShield-5. &&
            Store.Fighters[0].Shield==F.FullShield && C.Shield==100. && C.EnemyShield==100.);
        Shell.Ammo=EAquilaAmmo::Phase;
        const auto Through=Store.TraceFighters(Glacier,Shell,From,To,2.,5.);
        TestTrue(TEXT("Phase crosses the field, then stops on this fighter's metal"),Through.Index==1 &&
            !Through.bShield && Through.Fraction>Hit.Fraction && F.LastPass==5.);
        if (Through.Index!=1) return false;
        Store.StrikeFighter(Through,5.,5.);
        TestTrue(TEXT("Phase leaves the charge intact and damages this hull"),F.Shield==F.FullShield-5. && F.Hull==F.FullHull-5.);
        TestTrue(TEXT("An earlier carrier contact masks a fighter behind it"),
            Store.TraceFighters(Glacier,Shell,From,To,Through.Fraction*.5,6.).Index==INDEX_NONE && F.LastPass==5.);
        const FVector AboveWing(0.,15.*Unit,8.*Unit);
        TestTrue(TEXT("A shot above the slim wing misses the conforming field and the metal"),
            Store.TraceFighters(Glacier,Shell,From+AboveWing,To+AboveWing,2.,6.).Index==INDEX_NONE);
        C.BattleTime=8.; Store.FlyEscort(C,Glacier,1.);
        TestEqual(TEXT("Shield waits out recent pressure"),F.Shield,F.FullShield-5.);
        C.BattleTime=18.; Store.FlyEscort(C,Glacier,2.);
        TestTrue(TEXT("Field recharges independently while hull damage remains"),F.Shield==F.FullShield && F.Hull==F.FullHull-5.);
        Store.StrikeFighter(Through,F.FullHull,19.);
        C.EditDuelShip(Glacier,[](FAquilaShipLoadout& S){ S.FighterBerths=1; });
        C.EditDuelShip(Glacier,[](FAquilaShipLoadout& S){ S.FighterBerths=30; });
        C.AdvanceWrecks(7.);
        TestTrue(TEXT("Refitting cannot replace the lost fighter or fit more than ten"),F.Leg==Destroyed &&
            F.WreckAge==7. && C.Loadout.ForShip(Glacier).EmbarkedFighters()==10);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaFighterRouteTest,"Aquila.Combat.FighterRoutes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaFighterRouteTest::RunTest(const FString&)
{
    using enum EAquilaEscortLeg;
    constexpr double Dt=1./30.;
    for (bool Glacier : {false,true})
    {
        auto Fit=FAquilaDuelLoadout::Carriers();
        Fit.ForShip(Glacier).FighterBerths=1;
        Fit.ForShip(!Glacier).bEscort=false;
        Fit.Resolute.Rack->Stock.Reset(); Fit.Sentinel.Rack->Stock.Reset();
        FAquilaCampaign C;
        auto Start=[&]() {
            C=FAquilaCampaign(); C.BeginDuel(Fit,true);
            C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition);
            C.DuelStats->Shots[int32(Glacier)].Hits=1;
        };
        Start();
        auto& Store=C.DuelStats->Flight->Stores[int32(Glacier)];
        auto& F=Store.Fighters[0];
        const double Unit=Store.FighterMetre(Glacier);
        bool Spent=false,Crossed=false,Reloaded=false;
        double Queue=0.,Stopped=0.,LongestStop=0.,MaxHoldRange=0.;
        FVector PrevLocal=FVector::ZeroVector;
        int32 FirstSortieShots=0,LastRounds=F.Magazine;
        for (int32 T=0; T<235*30 && !Reloaded; ++T)
        {
            C.Advance(Dt);
            const auto& Gate=AquilaHulls::Layout(Glacier).HangarGate;
            const FVector Local=Gate.InverseTransformPosition(C.HullFacing(Glacier).UnrotateVector(
                F.Position-(Glacier ? C.EnemyPosition : C.ShipPosition))*AquilaHulls::DuelScale)/100.;
            if (!Spent && F.Leg==Returning)
            {
                FirstSortieShots=F.GunShots; Spent=F.ShotsLeft==0;
                Store.GateFree=C.BattleTime+F.TransitTime+12.;
            }
            const bool Waiting=F.Leg==Returning && F.LandingAt<0. && C.BattleTime-F.LegStarted>=F.TransitTime+.1;
            if (Waiting)
            {
                Queue+=Dt; MaxHoldRange=FMath::Max(MaxHoldRange,Local.Size());
                Stopped=FVector::Distance(Local,PrevLocal)<Dt ? Stopped+Dt : 0.;
                LongestStop=FMath::Max(Stopped,LongestStop);
            }
            else Stopped=0.;
            if (F.Leg==Returning && F.LandingAt>=0. && FVector::Dist(Local,FVector(0.,0.,10.))<4.) Crossed=true;
            if (F.Sorties==2) Reloaded=F.Dockings==1 && LastRounds==0 && F.ShotsLeft==F.Magazine;
            LastRounds=F.ShotsLeft; PrevLocal=Local;
        }
        TestTrue(TEXT("A sound fighter empties its full magazine before recovery, then rearms at home"),
            Spent && FirstSortieShots==F.Magazine && Reloaded && Crossed);
        TestTrue(TEXT("A delayed fighter flies around its gate until cleared"),Queue>9. && LongestStop<.2 && MaxHoldRange<350.);
        Start();
        auto& Orphans=C.DuelStats->Flight->Stores[int32(Glacier)];
        auto& Survivor=Orphans.Fighters[0];
        for (int32 T=0; T<55*30 && Survivor.Leg!=OnStation; ++T) C.Advance(Dt);
        if (!TestTrue(TEXT("The fighter reaches the hostile carrier first"),Survivor.Leg==OnStation)) return false;
        (Glacier ? C.EnemyHull : C.Hull)=0.;
        Orphans.BreakupAt=C.BattleTime+Orphans.CoreWarningSeconds;
        const int32 FiredAtLoss=Survivor.GunShots+Orphans.SeekersLaunched;
        double WreckRange=0.,Travel=0.;
        FVector LastRelative=FVector::ZeroVector;
        for (int32 T=0; T<100*30; ++T)
        {
            C.Advance(Dt);
            const auto& W=C.Wrecks[int32(Glacier)];
            if (!W || W->Age<40.) continue;
            const FVector Relative=(Survivor.Position-W->Origin-W->Velocity*W->Age)/Unit;
            if (!LastRelative.IsNearlyZero()) Travel+=FVector::Dist(Relative,LastRelative);
            LastRelative=Relative; WreckRange=FMath::Max(WreckRange,Relative.Size());
        }
        TestTrue(TEXT("A fighter returns from enemy space and circles its own dead carrier without shooting"),
            Survivor.Leg==Regrouping && Travel>500. && WreckRange<1000. && Orphans.SeekersLaunched+Survivor.GunShots==FiredAtLoss);
        AddInfo(FString::Printf(TEXT("Fighter route | %s | first magazine %d | landing queue %.2f s | longest stop %.2f s | gate radius %.1f m | wreck radius %.1f m"),
            Glacier ? TEXT("Glacier") : TEXT("Delta"),FirstSortieShots,Queue,LongestStop,MaxHoldRange,WreckRange));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaFighterSwarmTest,"Aquila.Combat.FighterSwarm",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaFighterSwarmTest::RunTest(const FString&)
{
    using enum EAquilaEscortLeg;
    constexpr double Dt=1./30.;
    auto Fit=FAquilaDuelLoadout::Carriers();
    FAquilaCampaign C; C.BeginDuel(Fit,true);
    auto& Flight=C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition);
    struct FTrack
    {
        bool WasFlying=false,InFlightPath=false;
        double First=-1.,Last=-1.,MaxTurn=0.,MaxCourse=0.,CourseAt=0.,CourseSpeed=0.;
        int32 Quarters=0,Clips=0;
        FQuat Attitude=FQuat::Identity;
        FVector Point=FVector::ZeroVector,Travel=FVector::ZeroVector;
    };
    FTrack Tracks[2][2];
    for (int32 Step=0; Step<160*30; ++Step)
    {
        const FVector OldCenters[]={C.ShipPosition,C.EnemyPosition};
        const FRotator OldFacings[]={C.HullFacing(false),C.HullFacing(true)};
        C.Advance(Dt);
        for (int32 Side=0; Side<2; ++Side)
        {
            const int32 Other=1-Side;
            const FVector Centers[]={C.ShipPosition,C.EnemyPosition};
            for (int32 I=0; I<2; ++I)
            {
                const auto& F=Flight.Stores[Side].Fighters[I];
                auto& Trace=Tracks[Side][I];
                const bool Path=F.Leg==Outbound || F.Leg==OnStation;
                if (F.Flying() && Trace.WasFlying)
                    Trace.MaxTurn=FMath::Max(Trace.MaxTurn,FMath::RadiansToDegrees(Trace.Attitude.AngularDistance(F.Attitude)));
                const FVector Delta=F.Position-Trace.Point;
                if (Path && Trace.InFlightPath)
                {
                    if (Trace.Travel.Size()>8. && Delta.Size()>8.)
                    {
                        const double Turn=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(
                            FVector::DotProduct(Delta.GetSafeNormal(),Trace.Travel.GetSafeNormal()),-1.,1.)));
                        if (Turn>Trace.MaxCourse) {Trace.MaxCourse=Turn; Trace.CourseAt=C.BattleTime; Trace.CourseSpeed=Delta.Size()/Dt;}
                    }
                    for (int32 Carrier=0; Carrier<2; ++Carrier)
                    {
                        const FVector A=OldFacings[Carrier].UnrotateVector(Trace.Point-OldCenters[Carrier])*AquilaHulls::DuelScale;
                        const FVector B=C.HullFacing(Carrier!=0).UnrotateVector(F.Position-Centers[Carrier])*AquilaHulls::DuelScale;
                        AquilaDuelContact::FSurface Hit;
                        if (AquilaDuelContact::Sweep(C,Carrier!=0,A,B,Hit)) ++Trace.Clips;
                    }
                }
                if (F.Leg==OnStation)
                {
                    if (Trace.First<0.) Trace.First=C.BattleTime;
                    Trace.Last=C.BattleTime;
                    const FVector Local=C.HullFacing(Other!=0).UnrotateVector(F.Position-Centers[Other]);
                    if (FVector::Dist(F.Position,Centers[Other])<11500. &&
                        FVector::Dist(F.Position,Centers[Other])<FVector::Dist(F.Position,Centers[Side]))
                        Trace.Quarters|=1<<((Local.X>=0. ? 0 : 2)+(Local.Y>=0. ? 0 : 1));
                }
                Trace.WasFlying=F.Flying(); Trace.InFlightPath=Path;
                Trace.Attitude=F.Attitude; Trace.Point=F.Position; Trace.Travel=Delta;
            }
        }
    }
    for (int32 Side=0; Side<2; ++Side)
    {
        const auto& Wing=Flight.Stores[Side];
        int32 LongRuns=0,Armed=0;
        for (int32 I=0; I<2; ++I)
        {
            const auto& T=Tracks[Side][I]; const auto& F=Wing.Fighters[I];
            Armed+=F.GunShots>0;
            LongRuns+=T.Last-T.First>=25. && T.Quarters==15 && F.GunShots>=35;
            TestTrue(TEXT("Neither fighter snaps its nose or its course while crossing or circling"),T.MaxTurn<1.80 && T.MaxCourse<2.35);
            TestEqual(TEXT("Both flight paths stay clear of both carrier meshes"),T.Clips,0);
            AddInfo(FString::Printf(TEXT("Swarm | %s %d | gun shots %d | enemy quarters %d | first pass %.1f | last pass %.1f | nose %.2f deg/frame | course %.2f deg/frame | hull crossings %d"),
                Side ? TEXT("Glacier") : TEXT("Delta"),I+1,F.GunShots,T.Quarters,T.First,T.Last,T.MaxTurn,T.MaxCourse,T.Clips));
            if (T.MaxCourse>2.35)
                AddInfo(FString::Printf(TEXT("Largest course change at %.3f s, speed %.1f"),T.CourseAt,T.CourseSpeed));
        }
        TestTrue(TEXT("Both stock fighters fight and at least one circles all four enemy quarters"),Armed==2 && LongRuns>0);
        TestTrue(TEXT("Real fighter gun rounds reach this wing's opposing carrier"),Wing.GunCarrierHits>=12);
        AddInfo(FString::Printf(TEXT("Swarm | %s | gun hits on carrier %d | on fighters %d"),Side ? TEXT("Glacier") : TEXT("Delta"),
            Wing.GunCarrierHits,Wing.GunFighterHits));
    }
    return true;
}
#endif
