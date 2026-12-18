#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"

namespace AquilaMovie
{
using FShot=FAquilaMovieShot;
using EView=FShot::EView;

const TCHAR* ViewName(EView View)
{
    switch (View)
    {
    case EView::Track: return TEXT("Orbit");
    case EView::Turret: return TEXT("Turret");
    case EView::Pilot: return TEXT("Pilot");
    case EView::Escort: return TEXT("Escort");
    case EView::Impact: return TEXT("Impact");
    case EView::Breakup: return TEXT("Breakup");
    default: return TEXT("Wide");
    }
}

// Anticipate the crossing from relative motion. Stay outside for the pass,
// including when one pilot rolls its nose back toward the other.
FShot ArenaShot(const FAquilaFighterArena& A,FShot Current,double Age,double SinceGun)
{
    for (int32 Side=0; Side<2; ++Side)
        if (!A.Pilot(Side).Flying()) return {EView::Breakup,TEXT("Fighter lost"),Side};
    if (!A.Engaged()) return {EView::Wide,TEXT("Final exchange")};
    const FVector P=A.Pilot(1).Position-A.Pilot(0).Position;
    const FVector V=A.Pilot(1).Velocity-A.Pilot(0).Velocity;
    const double Closest=FMath::Clamp(-(P|V)/FMath::Max(1.,V.SizeSquared()),0.,1.3);
    const bool Merge=(P+V*Closest).SizeSquared()<FMath::Square(152.*A.Unit);
    // A firing solution clears the muzzle. The eye sits farther back and needs
    // space on its own side of the cockpit, especially after a crossing.
    auto ClearView=[&A](int32 Side,int32 Slot){
        const auto& M=A.Mounts[Side][Slot];
        if (!M.Online() || M.TrackedFighter==INDEX_NONE) return false;
        if (Slot==2) return M.Aim.Z<-.25;
        if (M.Aim.Z<-.08 || M.Aim.Z>.68) return false;
        if (Side) return Slot==0 ? M.Aim.X>.80 : M.Aim.X<-.80;
        return M.Aim.X>.76;
    };
    const bool LostGun=Current.View==EView::Turret && !ClearView(Current.Side,Current.Slot);
    const bool LostNose=Current.View==EView::Pilot &&
        (A.Pilot(Current.Side).Forward | (Current.Side ? -P : P).GetSafeNormal())<.82;
    if (Merge && (Age>=1.6 || LostGun || LostNose || Current.View==EView::Wide))
        return {EView::Wide,TEXT("Close pass")};
    if (Age<2.8 && !LostGun && !LostNose) return Current;
    const int32 Other=Current.Side==0 ? 1 : 0;
    // Give the viewer time outside between two fast onboard shots.
    if (SinceGun>6. && Current.View!=EView::Turret && Current.View!=EView::Pilot && !Merge)
    {
        for (int32 Side : {Other,1-Other})
            for (int32 Slot=0; Slot<FAquilaArenaFit::Slots; ++Slot)
            {
                const auto& M=A.Mounts[Side][Slot];
                if (ClearView(Side,Slot) && A.Time-M.Last<.3)
                    return {EView::Turret,TEXT("Turret firing"),Side,Slot};
            }
        for (int32 Side : {Other,1-Other})
            if (A.Time-A.Pilot(Side).LastGunShot<.25 &&
                (A.Pilot(Side).Forward | (Side ? -P : P).GetSafeNormal())>.93)
                return {EView::Pilot,TEXT("Guns firing"),Side};
    }
    for (int32 Side : {Other,1-Other})
    {
        if (Current.View==EView::Track && Side==Current.Side) continue;
        const auto& F=A.Pilot(Side);
        if (A.Time-F.LastHullHit<.45) return {EView::Track,TEXT("Hull hit"),Side};
        if (A.Time-F.LastShieldHit<.45) return {EView::Track,TEXT("Shield hit"),Side};
    }
    if (Current.View==EView::Track && Age<5.5) return Current;
    return {EView::Track,TEXT("Pursuit"),Other};
}

// Favor a clear upper-deck view of a gun that actually fired. The recorded
// muzzle time belongs to a socket, while damage belongs to its fitted item.
int32 FiringTurret(const FAquilaCampaign& C,int32 Side)
{
    const auto& Rack=C.Loadout.ForShip(Side!=0).Rack;
    const auto& Cycle=C.Guns[Side];
    const auto& Layout=AquilaHulls::Layout(Side!=0);
    if (!Rack || (Layout.bRetractable && Cycle.Deployment<1.)) return INDEX_NONE;
    const FVector Opponent=Side ? C.ShipPosition-C.EnemyPosition : C.EnemyPosition-C.ShipPosition;
    const FVector Toward=C.HullFacing(Side!=0).UnrotateVector(Opponent.GetSafeNormal());
    int32 Best=INDEX_NONE;
    double Score=-UE_DOUBLE_BIG_NUMBER;
    for (int32 Item=0; Item<Rack->Stock.Num(); ++Item)
    {
        const int32 Mount=Rack->Stock[Item].Mount;
        const auto* Times=Cycle.LastMuzzleTime.Find(Mount);
        if (!Times || Mount<0 || Mount>=Layout.NumGuns || C.BattleTime-FMath::Max(Times->X,Times->Y)>.65) continue;
        const auto* Receiver=Cycle.Receivers.Find(Item);
        if (Cycle.BrokenBarrels[Item]==3 || (Receiver && Receiver->PowerLostAt>=0.)) continue;
        const auto& Seat=Layout.Guns[Mount];
        const double Aim=(Seat.GetLocation()|Toward)+.65*Seat.GetLocation().Z+500.*Seat.GetUnitAxis(EAxis::Z).Z;
        if (Aim>Score) { Best=Mount; Score=Aim; }
    }
    return Best;
}

bool DeckUnderFire(const FAquilaCampaign& C,int32 Side)
{
    // An armor blast can engulf a shoulder camera for several seconds.
    // Stay outside the defending ship until the local effects clear.
    return C.Impacts.ContainsByPredicate([Side](const FAquilaImpact& Hit){
        return int32(Hit.bTargetEnemy)==Side && !Hit.bShield && Hit.Age<1.25;
    });
}

FShot CarrierShot(const FAquilaCampaign& C,FShot Current,double Age,double SinceGun,double SinceEscort,bool Lost)
{
    for (int32 Side=0; Side<2; ++Side)
        if (C.CoreFailing(Side!=0)) return {EView::Breakup,TEXT("Core failing"),Side};
    if (C.Wrecks[0] || C.Wrecks[1])
        return {EView::Breakup,TEXT("Wreckage"),Current.View==EView::Breakup ? Current.Side : C.Wrecks[0] ? 0 : 1};
    if (Current.View==EView::Turret && DeckUnderFire(C,Current.Side))
        return {EView::Impact,TEXT("Deck under fire"),Current.Side};
    if (Age<3.8 && !Lost) return Current;
    const int32 Other=Current.Side==0 ? 1 : 0;
    const auto& Flight=C.DuelStats->Flight;
    if (Flight && SinceEscort>15.)
    {
        for (int32 Side : {Other,1-Other})
            for (int32 Slot=0; Slot<C.Loadout.ForShip(Side!=0).EmbarkedFighters(); ++Slot)
            {
                const auto& F=Flight->Stores[Side].Fighters[Slot];
                if (!F.Flying() || !F.bExposed) continue;
                if (C.BattleTime-F.LastGunShot<.6) return {EView::Escort,TEXT("Fighter attack"),Side,Slot};
                if (F.Leg==EAquilaEscortLeg::Outbound && C.BattleTime-F.LegStarted>.6)
                    return {EView::Escort,TEXT("Fighters outbound"),Side,Slot};
            }
    }
    if (SinceGun>18. && Current.View!=EView::Turret)
        for (int32 Side : {Other,1-Other})
        {
            if (DeckUnderFire(C,Side)) continue;
            const int32 Mount=FiringTurret(C,Side);
            if (Mount!=INDEX_NONE) return {EView::Turret,TEXT("Battery firing"),Side,Mount};
        }
    if (Current.View!=EView::Impact)
    {
        // A closing round can still miss or be intercepted. Anticipate the
        // approach without rolling the simulation forward or guessing damage.
        double Soonest=1.3;
        int32 Incoming=INDEX_NONE;
        for (const auto& Round : C.Rounds)
        {
            if (Round.bClaimed || Round.bDrawnToDecoy || Round.FighterTarget!=INDEX_NONE) continue;
            const int32 Side=Round.bEnemy ? 0 : 1;
            const FVector P=Round.Position-(Side ? C.EnemyPosition : C.ShipPosition);
            const FVector V=Round.Velocity-(Flight ? Flight->Drives[Side].Velocity : FVector::ZeroVector);
            const double Approach=-(P|V)/FMath::Max(1.,V.SizeSquared());
            if (Approach>.2 && Approach<Soonest &&
                (P+V*Approach).SizeSquared()<FMath::Square(FAquilaCampaign::ShieldRadius))
            {
                Soonest=Approach;
                Incoming=Side;
            }
        }
        if (Incoming!=INDEX_NONE) return {EView::Impact,TEXT("Incoming fire"),Incoming};
        const FAquilaImpact* Best=nullptr;
        for (const auto& Hit : C.Impacts)
        {
            if (Hit.Age>.55 || Hit.bDestroyed) continue;
            if (!Best || (Hit.bHull && !Best->bHull) || (Hit.bHull==Best->bHull && Hit.Age<Best->Age)) Best=&Hit;
        }
        if (Best) return {EView::Impact,Best->bHull ? TEXT("Hull hit") : Best->bShield ? TEXT("Shield hit") :
            TEXT("Armor hit"),int32(Best->bTargetEnemy)};
    }
    if (!Lost && Current.View==EView::Track && Age<7.) return Current;
    if (Current.View==EView::Track) return {EView::Wide,TEXT("Both carriers")};
    return {EView::Track,TEXT("Tracking opponent"),Other};
}
}

FString AAquilaFlightPawn::MovieNightCaption() const
{
    if (!bMovieNight) return {};
    if (MovieShot.Side==INDEX_NONE) return MovieShot.Reason;
    return FString::Printf(TEXT("%s  ·  %s"),MovieShot.Side ? TEXT("Glacier") : TEXT("Delta"),MovieShot.Reason);
}

void AAquilaFlightPawn::StopMovieNight()
{
    bMovieNight=false;
}

void AAquilaFlightPawn::ToggleMovieNight()
{
    if (bMovieNight) { StopMovieNight(); return; }
    bMovieNight=true;
    MovieNightCuts=0;
    DirectMovieNight();
}

void AAquilaFlightPawn::DirectMovieNight()
{
    using EView=FAquilaMovieShot::EView;
    if (!bMovieNight) return;
    const auto* G=Game();
    if (!G || (!G->Arena && !CarrierCamerasAvailable())) { StopMovieNight(); return; }
    const auto& C=G->Campaign;
    const auto& A=G->Arena;
    const double Now=A ? A->Time : C.BattleTime;
    const bool Start=!MovieNightCuts || Now<MovieCutAt;
    if (!Start && (G->bPaused || G->ArenaDraft)) return;
    if (Start)
    {
        MovieLastGun=MovieLastEscort=-100.;
        MovieCutAt=Now;
        MovieShot={};
    }
    const double Age=Now-MovieCutAt;
    const bool LostGun=MovieShot.View==EView::Turret && !A && !CarrierGunOnline();
    const bool LostEscort=MovieShot.View==EView::Escort && (!C.DuelStats || !C.DuelStats->Flight ||
        !C.DuelStats->Flight->Stores[MovieShot.Side].Fighters[MovieShot.Slot].Flying());
    const auto Next=A ? AquilaMovie::ArenaShot(*A,MovieShot,Age,Now-MovieLastGun) :
        AquilaMovie::CarrierShot(C,MovieShot,Age,Now-MovieLastGun,Now-MovieLastEscort,LostGun || LostEscort);
    const int32 Side=Next.Side;
    const bool Cut=Start || Next.View!=MovieShot.View || Side!=MovieShot.Side || Next.Slot!=MovieShot.Slot;
    MovieShot=Next;
    if (Cut)
    {
        MovieCutAt=Now;
        if (Next.View==EView::Turret || Next.View==EView::Pilot) MovieLastGun=Now;
        if (Next.View==EView::Escort) MovieLastEscort=Now;
        ++MovieNightCuts;
        UE_LOG(LogTemp,Display,TEXT("Movie Night | %.3f | view %s | reason %s | side %d | slot %d | cut %d"),
            Now,AquilaMovie::ViewName(Next.View),Next.Reason,Side,Next.Slot,MovieNightCuts);
    }
    const double Move=FMath::SmoothStep(0.,A ? 3. : 4.,Now-MovieCutAt);
    if (A)
    {
        if (Cut)
        {
            WatchArena(Side);
            ClearArenaTracking();
            if (Next.View==EView::Breakup) SetArenaOrbit(false);
            else if (Side!=INDEX_NONE)
            {
                SelectArenaLens(Next.View==EView::Turret ? EAquilaArenaLens::Turret :
                    Next.View==EView::Pilot ? EAquilaArenaLens::Pilot : EAquilaArenaLens::Orbit,Next.Slot);
                if (Next.View!=EView::Pilot) ToggleArenaTracking();
            }
        }
        if (Next.View==EView::Track) ArenaRadius=108.-36.*Move;
        if (Next.View==EView::Breakup) ArenaRadius=112.+38.*Move;
        return;
    }
    if (Next.View==EView::Wide)
    {
        if (Cut) FrameCarrierFlight(EAquilaCameraTarget::Free);
        return;
    }
    const FVector Focus=Side ? C.EnemyPosition : C.ShipPosition;
    if (Next.View==EView::Breakup || Next.View==EView::Impact)
    {
        // The fatal hit releases normal follow. Keep one exterior shot through
        // the core warning, then carry the eye with the wreck's momentum.
        const auto& Wreck=C.Wrecks[Side];
        if (Cut)
        {
            FVector Across=(Side ? C.ShipPosition : C.EnemyPosition)-Focus;
            if (C.CoreFailing(Side!=0))
                Across=C.HullFacing(Side!=0).RotateVector(C.DuelStats->Flight->Stores[Side].BreachNormal);
            OrbitYaw=FRotator::NormalizeAxis(Across.Rotation().Yaw+143.);
            OrbitPitch=24.f;
        }
        OrbitDistance=Next.View==EView::Breakup ? 1920.+1070.*Move : 1900.-360.*Move;
        FrameFreeView(Wreck ? Wreck->Origin+Wreck->Velocity*Wreck->Age : Focus);
        return;
    }
    if (Next.View==EView::Escort)
    {
        if (Cut)
        {
            WatchEscort(Side!=0,Next.Slot);
            const auto& F=C.DuelStats->Flight->Stores[Side].Fighters[Next.Slot];
            OrbitYaw=FRotator::NormalizeAxis(F.Forward.Rotation().Yaw+22.);
            OrbitPitch=12.f;
            PreviousEscortEye.Reset();
        }
        OrbitDistance=FMath::Max(56.,(109.-32.*Move)*FAquilaCarrierStores::FighterMetre(Side!=0)*ExteriorScale);
        return;
    }
    if (Cut)
    {
        FrameCarrierFlight(Side ? EAquilaCameraTarget::Sentinel : EAquilaCameraTarget::Resolute);
        CarrierMount=Next.Slot;
        CarrierContact=0;
    }
    OrbitDistance=2920.-590.*Move;
}
