#include "AquilaFighterArena.h"

namespace
{
constexpr double ArenaStep=1./120.;
}

FAquilaFighterArena::FAquilaFighterArena(bool Swap,FAquilaArenaLoadout Equipment) : Loadout(Equipment), bSwap(Swap)
{
    Unit=FMath::Max(FAquilaCarrierStores::FighterMetre(false),FAquilaCarrierStores::FighterMetre(true));
    for (int32 Side=0; Side<2; ++Side)
    {
        const double Sign=(Side==int32(bSwap)) ? 1. : -1.;
        auto& F=Wings[Side].Fighters[0];
        const auto& Fit=Loadout.Side[Side];
        F.Shield=Fit.Shield();
        F.Hull=Fit.Hull();
        Armor[Side]=Fit.Armor;
        // The visible crew hull differs from the old collision mesh. Follow the
        // same local coordinates as the cockpit, engine inlays and nose flashes.
        auto& M=Mounts[Side];
        M[0].Base=Side ? FVector(10.5,0.,1.42) : FVector(-5.,-10.,-.55);
        M[1].Base=Side ? FVector(-10.8,0.,3.88) : FVector(-5.,10.,-.55);
        M[2].Base=Side ? FVector(.23,0.,-4.93) : FVector(.23,0.,-6.13);
        if (Side) M[1].Aim=-FVector::ForwardVector;
        F.Leg=EAquilaEscortLeg::OnStation;
        F.bExposed=true;
        F.CoverTarget=0;
        F.Position=F.PreviousPosition=FVector(-425.,-68.,34.)*(Sign*Unit);
        for (auto& Point : Trail[Side]) Point=F.Position;
        F.Forward=FVector(1.,.14,-.08).GetSafeNormal()*Sign;
        F.Attitude=F.PreviousAttitude=F.Forward.Rotation().Quaternion();
        F.Velocity=FVector(1.,.14,-.012).GetSafeNormal()*(Sign*(Sign>0. ? 176. : 158.)*Unit);
        F.NextEcho=5.;
    }
}

bool FAquilaFighterArena::Engaged() const
{
    return Time<Limit && Pilot(0).Flying() && Pilot(1).Flying() &&
        (Pilot(0).ShotsLeft || Pilot(1).ShotsLeft || Pilot(0).SeekersLeft || Pilot(1).SeekersLeft ||
         HasPulses(0) || HasPulses(1));
}

FAquilaFighterArena::FTargets FAquilaFighterArena::SpectatorTargets(int32 Side,int32 Slot) const
{
    FTargets Choices;
    if (Side<0 || Side>=2 || !Engaged()) return Choices;
    auto Add=[&](int32 Index)
    {
        if (Index>=0 && Index<FAquilaCarrierStores::MaxFighters && Wings[1-Side].Fighters[Index].Flying())
            Choices.AddUnique(Index);
    };
    if (Slot==INDEX_NONE) Add(Pilot(Side).CoverTarget);
    for (int32 I=0; I<FAquilaArenaFit::Slots; ++I)
    {
        if (Slot!=INDEX_NONE && Slot!=I) continue;
        const auto& Mount=Mounts[Side][I];
        if (Loadout.Side[Side].Mount[I]!=EAquilaArenaTurret::Empty && Mount.Online()) Add(Mount.TrackedFighter);
    }
    return Choices;
}

int32 FAquilaFighterArena::NextSpectatorTarget(int32 Side,int32 Slot,int32 Current) const
{
    const auto Choices=SpectatorTargets(Side,Slot);
    const int32 Index=Choices.Find(Current);
    return Choices.IsEmpty() ? INDEX_NONE : Choices[(Index+1)%Choices.Num()];
}

bool FAquilaFighterArena::HasPulses(int32 Side) const
{
    for (int32 I=0; I<FAquilaArenaFit::Slots; ++I)
        if (Loadout.Side[Side].Mount[I]==EAquilaArenaTurret::Pulse && Mounts[Side][I].Online() &&
            Mounts[Side][I].Shots<FAquilaArenaMount::Pulses)
            return true;
    return false;
}

int32 FAquilaFighterArena::PulseShots(int32 Side) const
{
    int32 Total=0;
    for (int32 I=0; I<FAquilaArenaFit::Slots; ++I)
        if (Loadout.Side[Side].Mount[I]==EAquilaArenaTurret::Pulse) Total+=Mounts[Side][I].Shots;
    return Total;
}

int32 FAquilaFighterArena::PulseHits(int32 Side) const
{
    int32 Total=0;
    for (int32 I=0; I<FAquilaArenaFit::Slots; ++I)
        if (Loadout.Side[Side].Mount[I]==EAquilaArenaTurret::Pulse) Total+=Mounts[Side][I].Hits;
    return Total;
}

void FAquilaFighterArena::Strike(int32 Side,const FAquilaFighterContact& Hit,double Damage)
{
    const double Before=Pilot(Side).Hull, Charge=Pilot(Side).Shield, Plate=Armor[Side];
    Wings[Side].StrikeFighter(Hit,Damage,Time,&Armor[Side]);
    if (Pilot(Side).Shield<Charge) ++ShieldHits[Side];
    if (Armor[Side]<Plate) ++ArmorHits[Side];
    if (Pilot(Side).Hull<Before) ++HullHits[Side];
    if (Pilot(Side).Hull>=Before || !Pilot(Side).Flying()) return;
    auto& Marks=Scars[Side];
    const FVector Site=Hit.bShield ? Hit.Local/AquilaHulls::ShieldScale : Hit.Local;
    if (Marks.Num()<9 && !Marks.ContainsByPredicate([&](const auto& Old) {
        return FVector::DistSquared(Old.Local,Site)<FMath::Square(2.2);
    })) Marks.Add({Site,Time,EAquilaBurst::Hull});

    // The collision hull has no separate pods. A local breach can take out
    // one fitting. A repeat hit on that wreck cannot jump to the next one.
    int32 Nearest=INDEX_NONE;
    double Best=FMath::Square(7.5);
    for (int32 I=0; I<FAquilaArenaFit::Slots; ++I)
    {
        if (Loadout.Side[Side].Mount[I]==EAquilaArenaTurret::Empty) continue;
        const double D=FVector::DistSquared(Hit.Local,Mounts[Side][I].Base);
        if (D<Best) { Best=D; Nearest=I; }
    }
    if (Nearest!=INDEX_NONE && Mounts[Side][Nearest].Online()) Mounts[Side][Nearest].DisabledAt=Time;
}

void FAquilaFighterArena::UpdateMounts(int32 Side,const FVector& Mark,double Distance)
{
    auto& F=Wings[Side].Fighters[0];
    const double Scale=FAquilaCarrierStores::FighterMetre(Side!=0);
    const FVector Local=F.Attitude.UnrotateVector(Mark-F.Position)/Scale;
    for (int32 I=0; I<FAquilaArenaFit::Slots; ++I)
    {
        const auto Type=Loadout.Side[Side].Mount[I];
        if (Type==EAquilaArenaTurret::Empty) continue;
        auto& M=Mounts[Side][I];
        M.TrackedFighter=INDEX_NONE;
        if (!M.Online()) continue;
        const FVector Up=I==2 ? -FVector::UpVector : FVector::UpVector;
        const FVector Center=M.Base+Up*.85;
        const FVector Goal=(Local-Center).GetSafeNormal();
        // The upper pair covers different sides of the ship. The optional
        // underside has its own view and can keep tracking through a bank.
        const bool InSector=I==2 || (Side ? (I==0 ? Goal.X : -Goal.X) : (I==0 ? -Goal.Y : Goal.Y))>-.08;
        const double MinHeight=I==2 ? 0. : -.22;
        const bool Clear=InSector && (Goal | Up)>=MinHeight;
        // Follow the other pilot along the edge of the deck through a crossing
        // instead of returning to rest every time a bank hides the other ship.
        const FVector Along=Goal+Up*FMath::Max(0.,MinHeight-(Goal | Up));
        const FVector Rest=Side && I==1 ? -FVector::ForwardVector : FVector::ForwardVector;
        const FQuat Turn=FQuat::FindBetweenNormals(M.Aim,InSector ? Along.GetSafeNormal(UE_SMALL_NUMBER,Rest) : Rest);
        M.Aim=FQuat::Slerp(FQuat::Identity,Turn,FMath::Min(1.,ArenaStep*4./FMath::Max(1.e-6,Turn.GetAngle())))
            .RotateVector(M.Aim).GetSafeNormal();
        // Report what this mount is watching, even between shots. Never borrow another mount's contact.
        if (Clear && (M.Aim | Goal)>=.997) M.TrackedFighter=F.CoverTarget;
        if (!Clear || Distance>PulseRange || Time<M.Next || (M.Aim | Goal)<.997) continue;

        const bool Echo=Type==EAquilaArenaTurret::Echo;
        if (Echo ? (!F.SeekersLeft || Time<F.NextEcho) : M.Shots>=M.Pulses) continue;
        auto& R=Rounds.AddDefaulted_GetRef();
        if (Echo)
        {
            // One shared pool of four, including the existing nose launch.
            F.FireEcho(R,++NextId,Side!=0,Mark,Time,0);
            ++Wings[Side].SeekersLaunched;
        }
        else
        {
            R.Id=++NextId;
            R.bEnemy=Side!=0;
            R.bFighterGun=true;
            R.Weapon=EAquilaWeapon::PulseRepeater;
            R.DamageScale=.022;
        }
        R.Turret=I;
        R.Position=F.Position+F.Attitude.RotateVector(Center+M.Aim*2.1)*Scale;
        R.Velocity=F.Attitude.RotateVector(M.Aim)*(Echo ? 15000. : 18500.);
        M.Last=Time;
        M.Next=Time+1.05;
        ++M.Shots;
    }
}

FString FAquilaFighterArena::Result() const
{
    if (FinishedAt<0.) return Engaged() ? TEXT("Dogfight") : TEXT("Shots in flight");
    if (Pilot(0).Flying()!=Pilot(1).Flying()) return Pilot(0).Flying() ? TEXT("Delta wins") : TEXT("Glacier wins");
    if (!Pilot(0).Flying()) return TEXT("Draw · Both lost");
    return Time>=Limit ? TEXT("Draw · Time up") : TEXT("Draw · Empty magazines");
}

void FAquilaFighterArena::Advance(double Seconds)
{
    Remainder+=FMath::Clamp(Seconds,0.,.5);
    while (Remainder+1.e-10>=ArenaStep)
    {
        Remainder-=ArenaStep;
        if (FinishedAt<0. || Time<FinishedAt+1.5) Step();
    }
}

FVector FAquilaFighterArena::FlightVelocity(int32 Side)
{
    const auto& F=Pilot(Side);
    const auto& Rival=Pilot(1-Side);
    const bool Lead=Side==int32(bSwap);
    const FVector Offset=(Rival.Position-F.Position)/Unit;
    const double Distance=Offset.Size();
    const FVector V=F.Velocity/Unit;

    // Cut thrust before the crossing. Nose rotation is independent of the coast.
    if (Distance<150. && Time>=CoastUntil[Side] && (Offset | (Rival.Velocity-F.Velocity))<0.)
    {
        ++Passes[Side];
        CoastUntil[Side]=Time+(Lead ? 1.13 : 1.36);
    }
    if (!Passes[Side] || Time<CoastUntil[Side]) return F.Velocity;

    // Change the plane of each return. Side thrusters push across the old
    // heading while braking. Leave clearance on opposite sides at the merge.
    const FVector Axis=Offset.GetSafeNormal();
    const FVector Lateral=(FVector::UpVector ^ Axis).GetSafeNormal(UE_SMALL_NUMBER,FVector::RightVector);
    const FVector Vertical=(Axis ^ Lateral)*(Lead ? 1. : -1.);
    const double Phase=Passes[Side]*2.36+.18;
    auto CrossTrack=[&](double Angle){ return Lateral*FMath::Cos(Angle)+Vertical*FMath::Sin(Angle); };
    const double Closing=FMath::Clamp(((V | Axis)+80.)/150.,0.,1.);
    const FVector Flank=CrossTrack(Phase)*(.95*(1.-Closing));
    const FVector Drift=(Rival.Position+F.Position)*(.001/Unit);
    const FVector Course=((Offset+Rival.Velocity*(.15/Unit)).GetSafeNormal()+Flank-Drift).GetSafeNormal();
    const double Cruise=(Lead ? 178. : 162.)+15.*FMath::Sin(Passes[Side]*2.76+(Lead ? 0. : 1.));
    const FVector Goal=Course*Cruise+CrossTrack(Phase+1.2)*(61.*Closing*FMath::Min(1.,300./FMath::Max(1.,Distance)));
    const FVector Change=Goal-V;
    if (Change.SizeSquared()<9.) return F.Velocity;
    // Thrust is the only way to change velocity. No speed snap or edge teleport.
    return F.Velocity+Change.GetClampedToMaxSize((Lead ? MaxAcceleration : 76.)*ArenaStep)*Unit;
}

void FAquilaFighterArena::Fly(int32 Side)
{
    auto& F=Wings[Side].Fighters[0];
    const auto& Rival=Pilot(1-Side);
    const FVector Offset=Rival.Position-F.Position;
    const double Distance=Offset.Size()/Unit;
    F.TransitVelocity=FlightVelocity(Side);
    const FVector Mark=Rival.Position+Rival.Velocity*FMath::Min(.45,Offset.Size()/18500.);
    const FVector Aim=(Mark-F.Position).GetSafeNormal();
    const FVector Push=(F.TransitVelocity-F.Velocity)/(Unit*MaxAcceleration*ArenaStep);
    const bool Crossing=Time<CoastUntil[Side]-.25;
    // Keep the pilot's nose through the pass. Roll onto the new sight line,
    // even when the ship is still sliding backward relative to its nose.
    const double Roll=-32.*(Push | F.Attitude.GetRightVector());
    F.Turn(Crossing ? F.Velocity : Aim,Roll,ArenaStep*1.65);
    Thrust[Side]=FMath::Lerp(Thrust[Side],FMath::Clamp((Push | F.Forward),0.,1.),ArenaStep*12.);
    F.Recharge(Time,ArenaStep,Loadout.Side[Side].Shield());
    UpdateMounts(Side,Mark,Distance);
    if (Crossing || Distance>715. || (F.Forward | Aim)<=.989) return;
    if (F.ShotsLeft>0 && Time>=F.NextShot)
    {
        // Partial tracking while turning. A burst released before the nose
        // settles can pass the wing, even with the opponent in the firing arc.
        const FVector Ahead=F.Position+F.Forward*FVector::Dist(F.Position,Mark);
        F.FireGun(Rounds.AddDefaulted_GetRef(),++NextId,Side!=0,FMath::Lerp(Ahead,Mark,.55),Time);
    }
    if (F.SeekersLeft>0 && Time>=F.NextEcho)
    {
        F.FireEcho(Rounds.AddDefaulted_GetRef(),++NextId,Side!=0,Mark,Time,0);
        ++Wings[Side].SeekersLaunched;
    }
}

void FAquilaFighterArena::Step()
{
    const bool Fighting=Engaged();
    Time+=ArenaStep;
    // Both decisions see the same positions and velocities. Commit movement together.
    for (auto& Wing : Wings)
    {
        auto& F=Wing.Fighters[0];
        F.PreviousPosition=F.Position;
        F.PreviousAttitude=F.Attitude;
    }
    if (Fighting) { Fly(0); Fly(1); }
    if (++TrailStep==9)
    {
        TrailStep=0;
        for (int32 Side=0; Side<2; ++Side)
        {
            for (int32 I=TrailCount-1; I>0; --I) Trail[Side][I]=Trail[Side][I-1];
            Trail[Side][0]=Pilot(Side).Position;
        }
    }
    for (auto& Wing : Wings)
    {
        auto& F=Wing.Fighters[0];
        if (Fighting) F.Velocity=F.TransitVelocity;
        if (!F.Flying()) F.WreckAge+=ArenaStep;
        F.Position+=F.Velocity*ArenaStep;
    }
    PulseTrails.RemoveAll([this](const auto& T){ return Time-T.At>=T.Life; });
    for (int32 I=Rounds.Num()-1; I>=0; --I)
    {
        auto& R=Rounds[I];
        const int32 Side=int32(R.bEnemy);
        auto& Target=Wings[1-Side];
        if (R.bEchoSeeker) Target.Fighters[0].GuideEcho(R);
        const FVector From=R.Position;
        R.Position+=R.Velocity*ArenaStep;
        R.Age+=ArenaStep;
        const auto Hit=Target.TraceFighters(!R.bEnemy,R,From,R.Position,2.,Time);
        // Keep the travelled segment even when it crossed between rendered frames.
        if (R.Turret!=INDEX_NONE && !R.bEchoSeeker)
            PulseTrails.Add({From,FMath::Lerp(From,R.Position,FMath::Min(1.,Hit.Fraction)),Time,Side});
        if (Hit.Index!=INDEX_NONE)
        {
            // Keep the longer exchanges local to the arena. Carrier damage stays unchanged.
            const double Scale=R.bEchoSeeker ? .42 : R.Turret==INDEX_NONE ? .26 : .33;
            Strike(1-Side,Hit,R.FighterDamage()*Scale);
            if (R.Turret!=INDEX_NONE) ++Mounts[Side][R.Turret].Hits;
            if (R.bEchoSeeker) ++Wings[Side].SeekerHits;
            else if (R.Turret==INDEX_NONE) ++Wings[Side].GunFighterHits;
        }
        else if (R.Age<1. && Target.Fighters[0].Flying()) continue;
        Rounds.RemoveAtSwap(I);
    }
    if (FinishedAt<0. && !Engaged() && Rounds.IsEmpty()) FinishedAt=Time;
}
