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
                X.bRampLaunch!=Y.bRampLaunch ||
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
    // A preflight role belongs to the initial state. It costs no live command.
    for (int32 Pair=0;Pair<16;++Pair)
    {
        StartCoast(1);
        const Job Left=Job(Pair/4), Right=Job(Pair%4);
        B.Opening.Roles[0]=Left;
        B.Opening.Roles[1]=Right;
        if (!TestTrue(TEXT("Preserve both orders before descent without spending a pack"),
            Save(B,Bytes) && RaidTag(Bytes)==(Pair ? 0x35455657u : 0x31455657u) &&
            Restore(Copy,Bytes) && Copy.Opening.Roles[0]==Left && Copy.Opening.Roles[1]==Right &&
            !Copy.Landing.Tick && Copy.Fit.Gear[0]==1 && B.DeployGuards() && Copy.DeployGuards() &&
            !B.DeployGuards() && !B.Fit.Gear[0] && SameWalkers(B.Landing,Copy.Landing))) return false;
        const auto& Team=B.Landing;
        const auto& Big=Team.Units[2];
        const auto& Small=Team.Units[3];
        if (!TestTrue(TEXT("Only allied loadouts change. Keep both frames, HP and scout docks"),
            Team.Orders.IsEmpty() && Big.Order==Left && Small.Order==Right &&
            Big.bSiege==(Left!=Job::Assault) && Small.bSiege==(Right==Job::Siege) &&
            Big.HP==184 && Small.HP==228 && Team.Units[7].Order==Job::Auto && Team.Units[10].Order==Job::Auto &&
            FMath::IsNearlyEqual(Big.Size*(Big.bSiege ? 8. : 6.2),8.) &&
            FMath::IsNearlyEqual(Small.Size*(Small.bSiege ? 8. : 6.2),6.2) &&
            Big.Scout.Mode==Mode::Docked && Small.Scout.Mode==Mode::Docked)) return false;
        B.Tick(10.f);
        TestTrue(TEXT("No conversion on ramp"),!Big.Flight && !Small.Flight && !Big.ModeTicks && !Small.ModeTicks);
        B.Tick(2.5f);
        if (!TestTrue(TEXT("Only assigned fliers take off. Initial roles survive combat reload"),
            (Big.Flight>.99)==(Left==Job::Flight) && (Small.Flight>.99)==(Right==Job::Flight) &&
            Save(B,Bytes) && RaidTag(Bytes)==(Pair ? 0x35455657u : 0x34455657u) &&
            Restore(Copy,Bytes) && SameWalkers(Team,Copy.Landing))) return false;
        const Job Switch=Left==Job::Auto ? Job::Assault : Job::Auto;
        if (!TestTrue(TEXT("Override an opening role and restore the new order"),
            B.Landing.Command(2,Switch) && Team.Orders.Num()==1 && Save(B,Bytes) &&
            Restore(Copy,Bytes) && Copy.Opening.Roles[0]==Left && SameWalkers(Team,Copy.Landing))) return false;
        B.Tick(28.f);
        Copy.Tick(28.f);
        if (!TestTrue(TEXT("Planned squad settles the same manifest after reload"),
            Team.Tick==Team.End && SameWalkers(Team,Copy.Landing) && Save(B,Bytes) && Save(Copy,Other) &&
            Bytes==Other && Restore(Copy,Bytes) && SameWalkers(Team,Copy.Landing))) return false;
    }
    StartCoast(1);
    B.Opening.Roles[0]=Job::Strike;
    TestTrue(TEXT("Reject scout commands as starting roles"),!B.DeployGuards() && B.Fit.Gear[0]==1 && !Save(B,Bytes));
    B.Opening.Roles[0]=Job::Siege;
    if (!Save(B,Bytes)) return false;
    // Immediately after the six grade counts, before the flagship vector.
    Other=Bytes;
    B.Opening.Roles[0]=Job::Flight;
    if (!Save(B,Bytes)) return false;
    int32 RoleByte=0;
    while (RoleByte<Bytes.Num() && Bytes[RoleByte]==Other[RoleByte]) ++RoleByte;
    if (!TestTrue(TEXT("One encoded role changed"),RoleByte<Bytes.Num() && Bytes[RoleByte]==uint8(Job::Flight))) return false;
    Bytes[RoleByte]=255;
    TestFalse(TEXT("Unknown saved orders cannot be loaded"),Restore(Copy,Bytes));
    UE_LOG(LogTemp,Display,TEXT("Landing plans | 16 pairs | preflight, override, reload, settlement verified"));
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
