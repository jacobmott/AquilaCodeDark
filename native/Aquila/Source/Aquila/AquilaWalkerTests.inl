// WVE4. Compare reconstructed state as well as the compact clock and order log.
// Matching bytes alone would miss a divergent projectile, pose or scout.
{
    using Job=EAquilaWalkerOrder;
    using Mode=EAquilaScoutMode;
    auto SameWalkers=[&SameLanding](const FAquilaLanding& A,const FAquilaLanding& C)
    {
        if (!SameLanding(A,C) || !A.bWalkers || !C.bWalkers || A.Difficulty!=C.Difficulty ||
            A.Orders.Num()!=C.Orders.Num() || A.Shells.Num()!=C.Shells.Num()) return false;
        for (int32 I=0;I<A.Orders.Num();++I)
        {
            const auto& X=A.Orders[I];
            const auto& Y=C.Orders[I];
            if (X.Tick!=Y.Tick || X.Slot!=Y.Slot || X.Job!=Y.Job) return false;
        }
        for (int32 I=0;I<A.Shells.Num();++I)
        {
            const auto& X=A.Shells[I];
            const auto& Y=C.Shells[I];
            if (X.Age!=Y.Age || X.Target!=Y.Target || X.bEnemy!=Y.bEnemy ||
                !X.From.Equals(Y.From) || !X.To.Equals(Y.To)) return false;
        }
        for (int32 I=0;I<2;++I)
        {
            const auto& X=A.Forts[I];
            const auto& Y=C.Forts[I];
            if (X.HP!=Y.HP || X.Hit!=Y.Hit || X.Flash!=Y.Flash || X.Yaw!=Y.Yaw ||
                !X.At.Equals(Y.At) || !X.Impact.Equals(Y.Impact)) return false;
        }
        for (int32 I=0;I<A.Units.Num();++I)
        {
            const auto& X=A.Units[I];
            const auto& Y=C.Units[I];
            if (X.Flight!=Y.Flight || X.bSiege!=Y.bSiege || X.Size!=Y.Size || X.bHeavyFrame!=Y.bHeavyFrame ||
                X.Swing!=Y.Swing || X.Cool!=Y.Cool || X.ModeTicks!=Y.ModeTicks || X.Order!=Y.Order ||
                X.Scout.Mode!=Y.Scout.Mode || X.Scout.Age!=Y.Scout.Age || X.Scout.Flash!=Y.Scout.Flash ||
                X.Scout.Target!=Y.Scout.Target || X.Scout.bLaunched!=Y.Scout.bLaunched ||
                X.Scout.bSpotted!=Y.Scout.bSpotted || !X.Scout.At.Equals(Y.Scout.At) ||
                !X.Scout.Impact.Equals(Y.Scout.Impact)) return false;
        }
        return true;
    };
    auto ReloadWalkers=[&]()
    {
        return Save(B,Bytes) && RaidTag(Bytes)==0x34455657 && Restore(Copy,Bytes) &&
            SameWalkers(B.Landing,Copy.Landing) && Save(Copy,Other) && Bytes==Other;
    };
    StartCoast(1);
    if (!TestTrue(TEXT("WVE4 deploys two intact forts and twelve machines"),
        B.DeployGuards() && B.Landing.bWalkers && B.Landing.Units.Num()==12 &&
        B.Landing.Forts[0].HP==3 && B.Landing.Forts[1].HP==3)) return false;
    const auto& L=B.Landing;
    for (int32 Team=0;Team<2;++Team)
    {
        int32 Infantry=0, Drones=0;
        for (const auto& U : L.Units)
        {
            if (int32(U.bEnemy)!=Team) continue;
            if (U.Role==EAquilaGroundRole::Infantry) ++Infantry;
            if (U.Role==EAquilaGroundRole::Drone) ++Drones;
        }
        const auto& Siege=L.Units[Team ? 7 : 2];
        const auto& Assault=L.Units[Team ? 10 : 3];
        TestTrue(TEXT("Two infantry and two drones escort each siege and assault pair"),
            Infantry==2 && Drones==2 && Siege.Heavy() && Siege.bSiege && Assault.Heavy() &&
            !Assault.bSiege && int32(Siege.bEnemy)==Team && int32(Assault.bEnemy)==Team);
    }
    bool ShellSaved=false, FlightSaved=false, Swing=false, Contact=false, LandedAgain=false;
    bool Surveyed[12]={}, Recalled[12]={}, Diving[12]={}, Airborne[12]={};
    bool Spotted=false, Docked=false, Spent=false;
    int32 Armor=3;
    for (int32 Frame=2;Frame<=FAquilaLanding::End;++Frame)
    {
        B.Tick(1.f/30.f);
        if (Frame==330)
            TestTrue(TEXT("All units have deployed by tick 330"),
                !L.Units.ContainsByPredicate([](const auto& U){return !U.bVisible;}));
        if (L.Forts[1].HP!=Armor)
        {
            TestTrue(TEXT("Each siege impact breaks one layer of hostile armor"),
                L.Forts[1].HP==Armor-1 && L.Forts[1].Hit>0);
            Armor=L.Forts[1].HP;
        }
        if (!ShellSaved && L.Shells.ContainsByPredicate([](const auto& Round)
        {
            return !Round.bEnemy && Round.Target==INDEX_NONE && Round.Age>0 &&
                Round.Position(Round.Age).Z>Round.From.Z;
        }))
        {
            if (!TestTrue(TEXT("WVE4 restores a shell in flight"),ReloadWalkers())) return false;
            ShellSaved=true;
        }
        for (int32 I=0;I<L.Units.Num();++I)
        {
            const auto& U=L.Units[I];
            if (!U.Heavy()) continue;
            if (!U.bEnemy && U.Flight>0. && U.At.Z>0.)
            {
                Airborne[I]=true;
                if (!FlightSaved && U.Flight>.5)
                {
                    if (!TestTrue(TEXT("WVE4 restores a flying walker"),ReloadWalkers())) return false;
                    FlightSaved=true;
                }
            }
            if (Airborne[I] && U.At.Z<.01 && U.Flight<.01) LandedAgain=true;
            if (U.Swing>0) Swing=true;
            if (U.Swing==16)
            {
                for (const auto& Target : L.Units)
                {
                    const FVector Body=Target.At+FVector(0.,0.,Target.CenterHeight());
                    if (Target.bEnemy!=U.bEnemy && Target.Hit==9 && U.Impact.Equals(Body)) Contact=true;
                }
            }
            if (U.Scout.Mode==Mode::Survey) Surveyed[I]=true;
            if (Surveyed[I] && U.Scout.Mode==Mode::Returning) Recalled[I]=true;
            if (Recalled[I] && U.Scout.Mode==Mode::Docked) Docked=true;
            if (U.Scout.bSpotted) Spotted=true;
            if (U.Scout.Mode==Mode::Dive) Diving[I]=true;
            if (Diving[I] && U.Scout.Mode==Mode::Spent && U.Scout.Flash>0) Spent=true;
        }
    }
    TestTrue(TEXT("Siege drops all armor and melee reaches contact frame sixteen"),
        ShellSaved && Armor==0 && Swing && Contact);
    TestTrue(TEXT("An allied walker takes off and lands"),FlightSaved && LandedAgain);
    TestTrue(TEXT("Scouts spot targets, return to their own docks and make expendable attacks"),
        Spotted && Docked && Spent);
    UE_LOG(LogTemp,Display,TEXT("Walker check | guards %d | enemies %d | siege %d | melee %d | flight %d | recon %d | strike %d"),
        L.FriendlyAlive(),L.EnemyAlive(),Armor==0,Contact,FlightSaved,Docked,Spent);
    TestTrue(TEXT("An autonomous danger-one victory returns two crates"),
        L.bWon && L.FriendlyAlive()>0 && !L.EnemyAlive() && B.Landed==2 && B.ShoreCargo==2 && B.Delivered[1]==2);
    StartCoast(5);
    if (!TestTrue(TEXT("Deploy the same team at danger five"),B.DeployGuards())) return false;
    B.Tick(40.1f);
    TestTrue(TEXT("An enemy victory grants no shore cargo"),
        L.Tick==FAquilaLanding::End && !L.bWon && L.EnemyAlive()>0 && !L.FriendlyAlive() &&
        !B.ShoreCargo && !B.Landed && !B.Delivered[5]);

    // Inputs are recorded at the simulation tick at which they were accepted.
    StartCoast(1);
    if (!TestTrue(TEXT("Deploy for direct orders"),B.DeployGuards() && L.Units.Num()==12)) return false;
    auto Until=[&](int32 At)
    {
        for (int32 Frame=L.Tick;Frame<At;++Frame) B.Tick(1.f/30.f);
    };
    TestFalse(TEXT("No walker commands before deployment"),B.Landing.Command(3,Job::Flight));
    // Complete both ground conversions early, before the hardest return volley.
    Until(345);
    if (!TestTrue(TEXT("First flight launch"),B.Landing.Command(3,Job::Flight))) return false;
    Until(390);
    if (!TestTrue(TEXT("Order siege from flight"),B.Landing.Command(3,Job::Siege))) return false;
    Until(456);
    if (!TestTrue(TEXT("New siege cannon operational"),L.Units[3].bSiege && !L.Units[3].ModeTicks && L.Units[3].HP>0 &&
        B.Landing.Command(3,Job::Assault))) return false;
    Until(461);
    if (!TestTrue(TEXT("Resume assault conversion before contact"),L.Units[3].ModeTicks && ReloadWalkers())) return false;
    for (int32 I=0;I<21;++I) { B.Tick(1.f/30.f); Copy.Tick(1.f/30.f); }
    TestTrue(TEXT("The live and restored walker finish switching to assault"),
        !L.Units[3].bSiege && !L.Units[3].ModeTicks && L.Units[3].HP>0 && SameWalkers(L,Copy.Landing));
    StartCoast(1);
    if (!B.DeployGuards()) return false;
    Until(370);
    TestTrue(TEXT("Infantry and enemy walkers reject player orders"),
        !B.Landing.Command(0,Job::Siege) && !B.Landing.Command(7,Job::Flight) && L.Orders.IsEmpty());
    if (!TestTrue(TEXT("Recall the spotter and launch the assault walker"),
        L.Units[2].Scout.Mode==Mode::Survey && B.Landing.Command(2,Job::Recall) &&
        L.Units[2].Scout.Mode==Mode::Returning && B.Landing.Command(3,Job::Flight) &&
        !B.Landing.Command(3,Job::Flight) && L.Orders.Num()==2 && L.Orders[1].Tick==370)) return false;
    Until(430);
    if (!TestTrue(TEXT("A recalled spotter can survey again while the other walker flies"),
        L.Units[3].Flight>.9 && L.Units[3].At.Z>5. && L.Units[2].Scout.Mode==Mode::Docked &&
        B.Landing.Command(2,Job::Scout) && L.Units[2].Scout.Mode==Mode::Survey && ReloadWalkers()))
        return false;
    Until(452);
    if (!TestTrue(TEXT("Siege orders require a landing before conversion"),
        B.Landing.Command(3,Job::Siege) && !L.Units[3].bSiege && L.Units[3].Flight>0.))
        return false;
    Until(515);
    TestTrue(TEXT("Assault frame converted to a grounded siege gun"),
        L.Units[3].bSiege && L.Units[3].At.Z==0. && !L.Units[3].ModeTicks);
    Until(535);
    if (!TestTrue(TEXT("Restore a switch back to assault during conversion"),
        B.Landing.Command(3,Job::Assault) && L.Orders.Num()==5)) return false;
    Until(540);
    if (!TestTrue(TEXT("WVE4 resumes the exact conversion phase and order history"),
        L.Units[3].ModeTicks>0 && ReloadWalkers())) return false;
    for (int32 Frame=541;Frame<=FAquilaLanding::End;++Frame)
    {
        B.Tick(1.f/30.f);
        Copy.Tick(1.f/30.f);
        if (Frame==562)
        {
            UE_LOG(LogTemp,Display,TEXT("Late conversion | live HP %d | restore HP %d | ticks left %d | same %d"),
                L.Units[3].HP,Copy.Landing.Units[3].HP,L.Units[3].ModeTicks,SameWalkers(L,Copy.Landing));
            TestTrue(TEXT("Only destruction can interrupt the late conversion on either timeline"),
                (!L.Units[3].HP || (!L.Units[3].bSiege && !L.Units[3].ModeTicks)) && SameWalkers(L,Copy.Landing));
        }
    }
    TestTrue(TEXT("Commanded and reloaded raids finish with identical poses, battle state and payouts"),
        SameWalkers(L,Copy.Landing) && Save(B,Bytes) && Save(Copy,Other) && Bytes==Other &&
        !B.Landing.Command(3,Job::Auto));
}
