#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaFighterArena.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaFighterArenaTest,"Aquila.Combat.FighterArena",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaFighterArenaTest::RunTest(const FString&)
{
    {
        // Selection data only. A second contact isn't spawned into a real duel.
        FAquilaFighterArena List;
        List.Mounts[0][0].TrackedFighter=0;
        List.Mounts[0][1].TrackedFighter=1;
        TestTrue(TEXT("Pilot and turret share one listing. Inactive contacts are excluded"),
            List.SpectatorTargets(0).Num()==1 && List.SpectatorTargets(0,1).IsEmpty());
        List.Wings[1].Fighters[1].Leg=EAquilaEscortLeg::OnStation;
        TestTrue(TEXT("Cycle independent contacts once each and wrap to the pilot"),
            List.SpectatorTargets(0).Num()==2 && List.NextSpectatorTarget(0,INDEX_NONE,INDEX_NONE)==0 &&
            List.NextSpectatorTarget(0,INDEX_NONE,0)==1 && List.NextSpectatorTarget(0,INDEX_NONE,1)==0 &&
            List.NextSpectatorTarget(0,1,0)==1 && List.NextSpectatorTarget(0,0,1)==0);
        List.Mounts[0][1].DisabledAt=0.;
        TestTrue(TEXT("Disabled views lose their lock. No stale listing"),
            List.SpectatorTargets(0,1).IsEmpty() && List.NextSpectatorTarget(0,INDEX_NONE,1)==0);
        List.Wings[1].Fighters[0].Leg=EAquilaEscortLeg::Destroyed;
        TestTrue(TEXT("End of flight clears remaining targets"),List.SpectatorTargets(0).IsEmpty());
    }
    for (const bool Swap : {false,true})
    {
        const auto Original=FAquilaArenaLoadout::Original();
        FAquilaFighterArena A(Swap,Original), Replay(Swap,Original);
        double Closest=1.e9, Radius=0.;
        int32 Passes=0;
        double Widest=0., Rise=0., Fall=0., Coast=0., Fastest=0., PeakPush=0.;
        bool Backward=false;
        bool Near=false,Valid=true;
        for (int32 Frame=0; Frame<120*93 && A.FinishedAt<0.; ++Frame)
        {
            const FVector Previous[]={A.Pilot(0).Velocity,A.Pilot(1).Velocity};
            A.Advance(1./120.);
            const double Gap=(A.Pilot(0).Position.Z-A.Pilot(1).Position.Z)/A.Unit;
            Rise=FMath::Max(Rise,Gap);
            Fall=FMath::Min(Fall,Gap);
            const double Range=FVector::Dist(A.Pilot(0).Position,A.Pilot(1).Position)/A.Unit;
            Closest=FMath::Min(Closest,Range);
            if (Range<100. && !Near) ++Passes;
            Near=Range<100.;
            if (Passes>0 && A.Engaged()) Widest=FMath::Max(Widest,Range);
            for (int32 Side=0; Side<2; ++Side)
            {
                const auto& F=A.Pilot(Side);
                if (A.Engaged())
                {
                    const double Push=(F.Velocity-Previous[Side]).Size()*120./A.Unit;
                    PeakPush=FMath::Max(PeakPush,Push);
                    Fastest=FMath::Max(Fastest,F.Velocity.Size()/A.Unit);
                    Backward |= (F.Forward | F.Velocity.GetSafeNormal())<-.4;
                    if (Push<.001 && F.Attitude.AngularDistance(F.PreviousAttitude)>.003) Coast+=1./120.;
                }
                Radius=FMath::Max(Radius,F.Position.Size()/A.Unit);
                Valid &= !F.Position.ContainsNaN() && F.Attitude.IsNormalized() &&
                    F.PreviousAttitude.AngularDistance(F.Attitude)<=FMath::DegreesToRadians(85.81)/120. &&
                    F.ShotsLeft>=0 && F.SeekersLeft>=0 && F.Shield>=0. && F.Hull>=0.;
            }
            for (const auto& R : A.Rounds)
                Valid &= R.bFighterGun || (R.bEchoSeeker && R.FighterTarget==0);
        }
        for (int32 Frame=0; Frame<24*93 && Replay.FinishedAt<0.; ++Frame) Replay.Advance(1./24.);
        AddInfo(FString::Printf(TEXT("Arena | swap %d | scale %.3f | %s | %.3f s | passes %d | nearest %.1f | radius %.1f"),
            Swap,A.Unit,*A.Result(),A.FinishedAt,Passes,Closest,Radius));
        TestTrue(TEXT("Multiple passes stay inside the arena with separate hulls"),Valid && Passes>=2 && Closest>32. && Radius<720.);
        TestTrue(TEXT("All live shots resolve and at least one pilot loses the hull before timeout"),
            A.FinishedAt>0. && A.FinishedAt<A.Limit && A.Rounds.IsEmpty() && (!A.Pilot(0).Flying() || !A.Pilot(1).Flying()));
        AddInfo(FString::Printf(TEXT("Motion | peak %.2f | push %.2f | span %.1f | heights %.1f %.1f | coast and turn %.2f"),
            Fastest,PeakPush,Widest,Fall,Rise,Coast));
        TestTrue(TEXT("Faster passes with bounded acceleration and rotating while coasting"),
            Fastest>=170. && PeakPush<=A.MaxAcceleration+.001 && Backward && Coast>1.);
        TestTrue(TEXT("Wide separation and both vertical orders"),Widest>600. && Rise>100. && Fall< -100.);
        for (int32 Side=0; Side<2; ++Side)
        {
            const auto& F=A.Pilot(Side);
            const auto& W=A.Wings[Side];
            const auto& Other=Replay.Pilot(Side);
            AddInfo(FString::Printf(TEXT("Pilot | %s | guns %d/%d | echoes %d/%d | shield %.2f | hull %.2f"),
                Side ? TEXT("Glacier") : TEXT("Delta"),W.GunFighterHits,F.GunShots,W.SeekerHits,W.SeekersLaunched,F.Shield,F.Hull));
            TestTrue(TEXT("Each pilot connects with a live fighter and uses only its own ammunition"),
                W.GunFighterHits>0 && W.GunFighterHits<=F.GunShots && !W.GunCarrierHits &&
                F.GunShots+F.ShotsLeft==F.Magazine && W.SeekersLaunched+F.SeekersLeft==F.SeekerCapacity);
            TestTrue(TEXT("Replay gives identical combat at 24 and 120 frames per second"),
                A.FinishedAt==Replay.FinishedAt && F.Hull==Other.Hull && F.Shield==Other.Shield &&
                F.GunShots==Other.GunShots && W.GunFighterHits==Replay.Wings[Side].GunFighterHits);
        }
    }

    FAquilaArenaLoadout Plus;
    for (auto& Fit : Plus.Side)
    {
        Fit.bShieldPlus=Fit.bHullPlus=true;
        Fit.Armor=16;
        Fit.Mount[2]=EAquilaArenaTurret::Echo;
    }
    FAquilaFighterArena Check(false,Plus);
    auto& Body=Check.Wings[0].Fighters[0];
    auto Strike=[&](double Amount,double Now)
    {
        Check.Wings[0].StrikeFighter({0,0.,FVector::ZeroVector,Body.Shield>0.},Amount,Now,&Check.Armor[0]);
    };
    Strike(19.,1.);
    TestTrue(TEXT("Shield spill reaches armor only"),Body.Shield==0. && Check.Armor[0]==15. && Body.Hull==30.);
    Body.Recharge(10.,10.,Plus.Side[0].Shield());
    TestTrue(TEXT("Only the shield regenerates to its fitted maximum"),Body.Shield==18. && Check.Armor[0]==15.);
    Strike(35.,11.);
    TestTrue(TEXT("One hit can cross both layers"),Body.Shield==0. && Check.Armor[0]==0. && Body.Hull==28.);
    TestTrue(TEXT("The opponent retains its own fitted values"),Check.Armor[1]==16. && Check.Pilot(1).Hull==30.);
    TestTrue(TEXT("Spill shows each layer once"),Body.Impacts.Num()==5 &&
        Body.Impacts[0].Kind==EAquilaBurst::Shield && Body.Impacts[1].Kind==EAquilaBurst::Armor &&
        Body.Impacts[4].Kind==EAquilaBurst::Hull);

    for (int32 Side=0; Side<2; ++Side)
    for (int32 Slot=0; Slot<FAquilaArenaFit::Slots; ++Slot)
    {
        FAquilaFighterArena Damage(false,Plus);
        auto& Mount=Damage.Mounts[Side][Slot];
        Damage.Strike(Side,{0,0.,Mount.Base,true},18.);
        Damage.Strike(Side,{0,0.,Mount.Base,false},16.);
        Damage.Strike(Side,{0,0.,FVector(-20.,0.,0.),false},1.);
        TestTrue(TEXT("Protection and distant hull hits leave the fitting intact"),Mount.Online());
        Damage.Strike(Side,{0,0.,Mount.Base,false},1.);
        const FVector Stopped=Mount.Aim;
        TestTrue(TEXT("Only the breached fitting goes offline"),!Mount.Online() &&
            Damage.Mounts[Side][(Slot+1)%3].Online() && Damage.Mounts[Side][(Slot+2)%3].Online() &&
            Damage.Mounts[1-Side][Slot].Online());
        for (int32 K=0; K<40; ++K) Damage.Advance(.5);
        TestTrue(TEXT("Disabled Pulse and Echo mounts cannot track or launch"),!Mount.Shots && Mount.Aim==Stopped &&
            Damage.Pilot(Side).GunShots>0 && Damage.PulseShots(Side)>0);
    }
    {
        FAquilaFighterArena Drained;
        for (int32 Side=0; Side<2; ++Side)
        {
            auto& F=Drained.Wings[Side].Fighters[0];
            F.ShotsLeft=F.SeekersLeft=0;
            Drained.Strike(Side,{0,0.,Drained.Mounts[Side][2].Base,true},21.);
            TestTrue(TEXT("An empty belly fitting cannot be damaged"),Drained.Mounts[Side][2].Online());
            for (int32 Slot=0; Slot<2; ++Slot)
                Drained.Strike(Side,{0,0.,Drained.Mounts[Side][Slot].Base,false},1.);
        }
        Drained.Advance(.1);
        TestTrue(TEXT("Unusable magazines do not keep an empty duel alive"),Drained.FinishedAt>0. && !Drained.Engaged());
    }
    {
        FAquilaFighterArena Volley;
        for (int32 K=0; K<240 && Volley.PulseShots(0)==0; ++K) Volley.Advance(1./120.);
        const int32 Slot=Volley.Mounts[0][0].Shots ? 0 : 1;
        auto& M=Volley.Mounts[0][Slot];
        const auto InFlight=[Slot](const FAquilaRound& R){ return !R.bEnemy && R.Turret==Slot; };
        TestTrue(TEXT("A live Pulse leaves the fitting"),Volley.Rounds.ContainsByPredicate(InFlight));
        Volley.Strike(0,{0,0.,M.Base,true},21.);
        TestTrue(TEXT("Existing shots survive mount loss"),Volley.Rounds.ContainsByPredicate(InFlight) && !M.Online());
        Volley.Advance(.5);
        Volley.Advance(.15);
        TestTrue(TEXT("Completed trails fade"),Volley.PulseTrails.IsEmpty());
    }

    // Include both orientations. A lower mount sees a different fight on the swapped start.
    int32 BellyLaunches=0;
    for (const bool Swap : {false,true})
    for (int32 Variant=0; Variant<3; ++Variant)
    {
        auto Loadout=Variant==0 ? FAquilaArenaLoadout{} : Plus;
        if (Variant==2)
        {
            Loadout.Side[0].Mount[0]=EAquilaArenaTurret::Empty;
            Loadout.Side[0].Mount[2]=EAquilaArenaTurret::Pulse;
            Loadout.Side[1].Mount[1]=EAquilaArenaTurret::Echo;
            Loadout.Side[1].bHullPlus=false;
        }
        FAquilaFighterArena A(Swap,Loadout), B(Swap,Loadout);
        bool Independent=false;
        for (int32 Frame=0; Frame<120*93 && A.FinishedAt<0.; ++Frame)
        {
            A.Advance(1./120.);
            for (int32 Side=0; Side<2; ++Side)
                for (const auto& M : A.Mounts[Side])
                    Independent |= M.Shots && M.Last==A.Time && A.Time-A.Pilot(Side).LastGunShot>.5;
        }
        for (int32 Frame=0; Frame<24*93 && B.FinishedAt<0.; ++Frame) B.Advance(1./24.);
        AddInfo(FString::Printf(TEXT("Equipment %d | swap %d | %s | %.3f s"),Variant,Swap,*A.Result(),A.FinishedAt));
        TestTrue(TEXT("Independent fire and stable finish"),Independent && A.FinishedAt>0. &&
            A.FinishedAt==B.FinishedAt && A.Rounds.IsEmpty() && A.Result()==B.Result());
        for (int32 Side=0; Side<2; ++Side)
        {
            const auto& F=A.Pilot(Side);
            const auto& W=A.Wings[Side];
            if (Variant==0)
            {
                AddInfo(FString::Printf(TEXT("Contacts | side %d | shield %d | armor %d | hull %d | scars %d"),
                    Side,A.ShieldHits[Side],A.ArmorHits[Side],A.HullHits[Side],A.Scars[Side].Num()));
                TestTrue(TEXT("Sustained exchanges with both pilots contributing"),A.PulseShots(Side)>5 &&
                    (A.PulseShots(0)+A.PulseShots(1))*68.225>A.FinishedAt*26.);
                TestTrue(TEXT("Persistent local damage and reproducible layer counts"),
                    A.ShieldHits[Side]>0 && A.ArmorHits[Side]>0 && A.HullHits[Side]>0 &&
                    A.ShieldHits[Side]==B.ShieldHits[Side] && A.ArmorHits[Side]==B.ArmorHits[Side] &&
                    A.HullHits[Side]==B.HullHits[Side] && !A.Scars[Side].IsEmpty() &&
                    A.Scars[Side].Num()<=9 && A.Scars[Side].Num()==B.Scars[Side].Num());
            }
            AddInfo(FString::Printf(TEXT("Equipment side %d | nose %d/%d | pulse %d/%d | missiles %d/%d | mounts %d %d %d | %.1f %.1f %.1f"),
                Side,W.GunFighterHits,F.GunShots,A.PulseHits(Side),A.PulseShots(Side),W.SeekerHits,W.SeekersLaunched,
                A.Mounts[Side][0].Shots,A.Mounts[Side][1].Shots,A.Mounts[Side][2].Shots,F.Shield,A.Armor[Side],F.Hull));
            TestTrue(TEXT("Ammunition, defenses and hit counts remain separate"),
                F.ShotsLeft+F.GunShots==F.Magazine && F.SeekersLeft+W.SeekersLaunched==F.SeekerCapacity &&
                F.SeekersLeft>=0 && A.Armor[Side]>=0. && A.Armor[Side]<=Loadout.Side[Side].Armor &&
                F.Hull==B.Pilot(Side).Hull && A.Armor[Side]==B.Armor[Side] && F.Shield==B.Pilot(Side).Shield);
            for (int32 I=0; I<FAquilaArenaFit::Slots; ++I)
            {
                const auto& M=A.Mounts[Side][I];
                const auto Type=Loadout.Side[Side].Mount[I];
                if (!M.Online()) AddInfo(FString::Printf(TEXT("Disabled | side %d | slot %d | %.3f s | last %.3f s"),
                    Side,I,M.DisabledAt,M.Last));
                TestTrue(TEXT("Deterministic damage stops new shots"),M.DisabledAt==B.Mounts[Side][I].DisabledAt &&
                    (M.Online() || (M.Last<=M.DisabledAt && Type!=EAquilaArenaTurret::Empty)));
                if (I==2 && Type==EAquilaArenaTurret::Echo) BellyLaunches+=M.Shots;
                TestTrue(TEXT("Mount placement and independent accounting"),M.Hits<=M.Shots && M.Shots<=M.Pulses &&
                    M.Shots==B.Mounts[Side][I].Shots && M.Hits==B.Mounts[Side][I].Hits &&
                    (Type!=EAquilaArenaTurret::Empty || !M.Shots) && (Variant!=0 || I==2 || M.Shots>0));
            }
        }
    }
    TestTrue(TEXT("An underside Echo uses a shared missile"),BellyLaunches>0);
    return true;
}
#endif
