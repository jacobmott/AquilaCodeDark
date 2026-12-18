#include "AquilaSimulation.h"
#include "AquilaGunRig.h"
#include "AquilaDuelContact.h"

namespace
{
constexpr double FixedStep = 1.0 / 120.0;
constexpr double WeaponRange = 65000;
constexpr double ShipSpeed = 2800;
const FVector PlanetCenter(180000, 0, 0);
constexpr double PlanetClearance = 80000;

struct FWeaponProfile
{
    double Speed;
    double Damage;
    double Interval;
};

FWeaponProfile WeaponProfile(EAquilaWeapon Weapon, EAquilaAmmo Ammo)
{
    switch (Weapon)
    {
    case EAquilaWeapon::KineticCannon: return {7000, 10, 1.2};
    case EAquilaWeapon::PlasmaCaster:  return {4000, 36, 1.8};
    case EAquilaWeapon::PulseRepeater: return {22000, 8, 0.55};
    default: return {8500, Ammo == EAquilaAmmo::Piercing ? 8. : 6., 0.14};
    }
}

double FirstShotDelay(EAquilaWeapon Weapon, int32 Item)
{
    return Weapon == EAquilaWeapon::TwinTurrets ? 0.4 + (Item % 4) * 0.25 : 1.5;
}

double HullMultiplier(EAquilaArmor Armor, bool bPlasma, EAquilaAmmo Ammo)
{
    if (Armor == EAquilaArmor::Prism && bPlasma) return 0;
    if (Armor == EAquilaArmor::Reinforced && !bPlasma) return Ammo == EAquilaAmmo::Piercing ? 0.75 : 0;
    return 1;
}
}

const TCHAR* FAquilaTurret::RoundsName() const
{
    if (FAquilaTurret::IsPlasma(Weapon)) return TEXT("Plasma bolts");
    if (Ammo == EAquilaAmmo::Phase) return TEXT("Phase rounds");
    return Ammo == EAquilaAmmo::Piercing ? TEXT("Piercing rounds") : TEXT("Standard rounds");
}

double FAquilaRound::FighterDamage() const
{
    return WeaponProfile(Weapon,Ammo).Damage*DamageScale*(bFighterGun ? 6. : 1.);
}

double FAquilaTurret::BaseDamage() const
{
    return WeaponProfile(Weapon, Ammo).Damage;
}

FTransform FAquilaTurret::MountedPose(bool bEnemy) const
{
    const auto& Hull=AquilaHulls::Layout(bEnemy);
    check(Mount>=0 && Mount<Hull.NumGuns);
    const FTransform& Seat=Hull.Guns[Mount];
    if (Hull.bArticulated)
        return FTransform(Seat.GetRotation(),Seat.GetTranslation(),FVector(Hull.GunScale*Hull.UpperScale[Mount]));
    // The common mounting ring is centred nine units aft, eight below the weapon pivot.
    const FVector Base(-9.,0.,-8.);
    const FVector Pivot=Seat.TransformPosition(-Base*Hull.GunScale-FVector(0,0,Hull.SeatInset));
    return FTransform(Seat.GetRotation(),Pivot,FVector(Hull.GunScale));
}

FVector FAquilaTurret::BarrelTip(EAquilaWeapon Type,int32 Barrel)
{
    switch (Type)
    {
    case EAquilaWeapon::TwinTurrets: return FVector(57.4,Barrel%2 ? 15 : -15,19);
    case EAquilaWeapon::KineticCannon: return FVector(69,0,21);
    case EAquilaWeapon::PlasmaCaster: return FVector(39,0,23);
    default: return FVector(40,0,19);
    }
}

FVector FAquilaTurret::Muzzle(bool bEnemy,int32 Barrel) const
{
    return MountedPose(bEnemy).TransformPosition(BarrelTip(Weapon,Barrel));
}

void FAquilaFiringCycle::RecordShot(const FAquilaTurret& Gun,int32 Barrel,double Time)
{
    auto& Times=LastMuzzleTime.FindOrAdd(Gun.Mount,FVector2D(-1.,-1.));
    Times[Gun.Weapon==EAquilaWeapon::TwinTurrets ? Barrel%2 : 0]=Time;
}

int32 FAquilaTurretRack::At(int32 Mount) const
{
    return Stock.IndexOfByPredicate([Mount](const FAquilaTurret& T) { return T.Mount == Mount; });
}

int32 FAquilaTurretRack::Installed() const
{
    int32 N = 0;
    for (const auto& T : Stock) if (T.Mount != INDEX_NONE) ++N;
    return N;
}

bool FAquilaTurretRack::Place(int32 Item, int32 Mount)
{
    if (!Stock.IsValidIndex(Item) || Mount < INDEX_NONE || Mount >= FAquilaTurret::MountCount) return false;
    if (Mount != INDEX_NONE && At(Mount) != INDEX_NONE) return false;
    Stock[Item].Mount = Mount;
    return true;
}

bool FAquilaTurretRack::Fit(int32 Mount, EAquilaWeapon Type)
{
    if (Mount < 0 || Mount >= FAquilaTurret::MountCount) return false;
    int32 Item = At(Mount);
    if (Item == INDEX_NONE)
    {
        Item = At(INDEX_NONE);
        if (!Place(Item, Mount)) return false;
    }
    Stock[Item].Weapon = Type;
    return true;
}

FAquilaTurret FAquilaShipLoadout::Starter(int32 Item) const
{
    const int32 Mount = Weapon == EAquilaWeapon::TwinTurrets ? (Item == 0 ? 6 : 26) : 14;
    return {Mount, Weapon, bPiercing ? EAquilaAmmo::Piercing : EAquilaAmmo::Standard, false};
}

void FAquilaShipLoadout::PrepareRack(int32 Available)
{
    if (Rack)
    {
        auto& Stock = Rack->Stock;
        if (Stock.Num() > Available) Stock.SetNum(Available);
        bool Used[FAquilaTurret::MountCount] = {};
        for (auto& T : Stock)
        {
            if (T.Mount < 0 || T.Mount >= Available || Used[T.Mount]) T.Mount = INDEX_NONE;
            else Used[T.Mount] = true;
        }
        return;
    }
    auto& Inventory = Rack.Emplace();
    for (int32 Item = 0; Item < StarterCount(); ++Item) Inventory.Stock.Add(Starter(Item));
}

void FAquilaShipLoadout::ClearFitting()
{
    PrepareRack();
    for (auto& Turret : Rack->Stock) Turret = FAquilaTurret{};
    Armor = EAquilaArmor::BareHull;
    bPiercing = bShield = bReserveCapacitor = bShieldRecharger = bWeave = false;
    ReinforcedSide = EAquilaHullSide::None;
    bReservePlates=bEchoDecoys=bEscort=false;
}

FAquilaDuelLoadout FAquilaDuelLoadout::Carriers()
{
    FAquilaDuelLoadout Fit;
    for (int32 Side=0; Side<2; ++Side)
    {
        const auto& Hull=AquilaHulls::Layout(Side!=0);
        if (Hull.NumGuns != AquilaHulls::GunCount) continue;
        auto& Ship=Fit.ForShip(Side!=0);
        Ship.bShieldRecharger=true;
        Ship.bReservePlates=Ship.bEchoDecoys=Ship.bEscort=true;
        Ship.ReinforcedSide=Side ? EAquilaHullSide::Starboard : EAquilaHullSide::Port;
        auto& Stock=Ship.Rack.Emplace().Stock;
        Stock.Reserve(Hull.NumGuns);
        for (int32 I=0; I<Hull.NumGuns; ++I)
            Stock.Add({I,Hull.DefaultWeapon[I],EAquilaAmmo::Standard,false});
    }
    return Fit;
}

void FAquilaCampaign::BeginDuel(const FAquilaDuelLoadout& Fitting,bool bSpatialTwins)
{
    TrialSupply.Reset();
    Loadout = Fitting;
    for (auto* Ship : {&Loadout.Resolute,&Loadout.Sentinel})
    {
        Ship->FighterBerths=FMath::Clamp(Ship->FighterBerths,1,FAquilaCarrierStores::MaxFighters);
        if (!Ship->bShield) { Ship->bReserveCapacitor=false; Ship->bShieldRecharger=false; }
        if (Ship->Armor==EAquilaArmor::BareHull) Ship->ReinforcedSide=EAquilaHullSide::None;
    }
    Loadout.Resolute.bWeave = Loadout.Sentinel.bWeave = false;
    Loadout.Resolute.PrepareRack(AquilaHulls::Layout(false).NumGuns);
    Loadout.Sentinel.PrepareRack(AquilaHulls::Layout(true).NumGuns);
    auto& Lab = DuelStats.Emplace();
    Lab.bSpatialTwins=bSpatialTwins;
    SelectDuelTwin(false);
    SelectDuelTwin(true);
    Shield = Loadout.Resolute.bShield ? 100 : 0;
    BeginExpeditionBattle();
    Lab.Axis = (EnemyPosition - ShipPosition).GetSafeNormal();
    Lab.Sideways = FVector::CrossProduct(FVector::UpVector, Lab.Axis);
}

FRotator FAquilaCampaign::HullFacing(bool bGlacier) const
{
    const double Yaw=bGlacier ? (DuelStats && DuelStats->Flight ? DuelStats->Flight->GlacierYaw : UE_DOUBLE_PI) : Heading;
    return FRotator(0,FMath::RadiansToDegrees(Yaw),0);
}

void FAquilaCampaign::StepCarrierFlight(double Seconds, bool bManeuver)
{
    auto& Flight=DuelStats->Flight.GetValue();
    // Both helms read the same world pose before either drive advances.
    const FAquilaHelmDemand Demands[]={Flight.Steer(*this,false,bManeuver),Flight.Steer(*this,true,bManeuver)};
    for (int32 Side=0; Side<2; ++Side)
    {
        const bool bGlacier=Side!=0;
        auto& Position=bGlacier ? EnemyPosition : ShipPosition;
        auto& Yaw=bGlacier ? Flight.GlacierYaw : Heading;
        Flight.Drives[Side].Step(bGlacier,Demands[Side],Seconds,Position,Yaw);
    }
}

void FAquilaCampaign::EditDuelShip(bool bEnemy, TFunctionRef<void(FAquilaShipLoadout&)> Edit)
{
    if (!DuelStats) return;
    auto& Ship = Loadout.ForShip(bEnemy);
    const auto Before = Ship;
    Edit(Ship);
    Ship.FighterBerths=FMath::Clamp(Ship.FighterBerths,1,FAquilaCarrierStores::MaxFighters);
    Ship.PrepareRack(AquilaHulls::Layout(bEnemy).NumGuns);

    const int32 Side = bEnemy ? 1 : 0;
    auto& Cycle = Guns[Side];
    bool& Held = bEnemy ? bEnemyArmorBlocked : bArmorBlocked;
    const auto& Stock = Ship.Rack->Stock;
    // Clearance depends on the current deck and fitting. Fresh attempts will repopulate the reports.
    auto& Reports=DuelStats->HelmReports[Side];
    for (auto& Sight : Reports.Guns) Sight={};
    if (Reports.ExposedTurret.Mount!=INDEX_NONE &&
        Before.Rack->At(Reports.ExposedTurret.Mount)!=Ship.Rack->At(Reports.ExposedTurret.Mount))
        Reports.ExposedTurret={};
    for (int32 I = 0; I < Stock.Num(); ++I)
    {
        const auto& Gun = Stock[I];
        const auto Old = Before.Rack->Stock.IsValidIndex(I) ? Before.Rack->Stock[I] : FAquilaTurret{};
        const bool bGunChanged = Gun.Mount != Old.Mount || Gun.Weapon != Old.Weapon;
        if (!Before.Rack->Stock.IsValidIndex(I) || Gun.Weapon!=Old.Weapon)
        {
            Cycle.BrokenBarrels[I]=0;
            Cycle.BarrelBreakTimes.Remove(I);
            Cycle.Receivers.Remove(I);
        }
        if (bGunChanged)
        {
            if (Reports.ExposedTurret.Mount==Old.Mount) Reports.ExposedTurret={};
            Cycle.LastMuzzleTime.Remove(Old.Mount);
            Cycle.LastMuzzleTime.Remove(Gun.Mount);
            Cycle.Clock[I] = FirstShotDelay(Gun.Weapon, I);
            Cycle.Burst[I] = 0;
        }
        if (bGunChanged || Gun.Ammo != Old.Ammo || Gun.bIntercept != Old.bIntercept)
        {
            Cycle.Blocked[I] = false;
            Held = false;
        }
    }
    SelectDuelTwin(bEnemy);
    if (!Ship.Rack->Installed()) Held = true;

    double& Charge = bEnemy ? EnemyShield : Shield;
    auto* Protection=DuelStats->Flight ? &DuelStats->Flight->Protection[Side] : nullptr;
    if (!Ship.bShield) Ship.bShieldRecharger=false;
    if (Ship.Armor==EAquilaArmor::BareHull) Ship.ReinforcedSide=EAquilaHullSide::None;
    if (Protection && Before.bShield && !Ship.bShield) Protection->RemovedEmitterCharge=Charge;
    if (Protection && !Ship.bShieldRecharger) Protection->Charging=0.;
    if (!Ship.bShield) Charge = 0;
    else if (!Before.bShield && (bEnemy ? EnemyHull : Hull) > 0) Charge = Protection ? Protection->RemovedEmitterCharge : 100.;
    if (Before.Armor != Ship.Armor || Before.bShield != Ship.bShield)
    {
        // An opponent held by the old defenses gets to try its fitted guns again.
        FMemory::Memzero(Guns[1-Side].Blocked);
        bool& OpponentHeld = bEnemy ? bArmorBlocked : bEnemyArmorBlocked;
        OpponentHeld = Loadout.ForShip(!bEnemy).Rack->Installed() == 0;
    }
}

int32 FAquilaCampaign::RoundLimit() const
{
    if (!Loadout.Resolute.Rack || !Loadout.Sentinel.Rack) return MaxRounds;
    return FMath::Max(MaxRounds,6*(Loadout.Resolute.Rack->Stock.Num()+Loadout.Sentinel.Rack->Stock.Num()));
}

bool FAquilaCampaign::StartPractice()
{
    if (ExpeditionActive()) return false;
    Shield = Hull = 100;
    StepRemainder = 0;
    BeginEncounter();
    return true;
}

void FAquilaCampaign::BeginEncounter()
{
    ++EncounterGeneration;
    for (auto& Wreck : Wrecks) Wreck.Reset();
    bBattle = true;
    if (!DuelStats) SetPiercing(false);
    EnemyHull = 100;
    EnemyShield = Loadout.Sentinel.bShield ? 100 : 0;
    BattleTime = 0;
    for (int32 Side = 0; Side < 2; ++Side)
    {
        Guns[Side] = FAquilaFiringCycle();
        const auto& Fit = Loadout.ForShip(Side != 0);
        const int32 Count = Fit.Rack ? Fit.Rack->Stock.Num() : Fit.StarterCount();
        for (int32 I = 0; I < Count; ++I)
        {
            const auto Gun = Fit.Rack ? Fit.Rack->Stock[I] : Fit.Starter(I);
            Guns[Side].Clock[I] = FirstShotDelay(Gun.Weapon, I);
        }
    }
    bArmorBlocked = bEnemyArmorBlocked = bHoldFire = Loadout.Resolute.bPiercing = false;
    EnemyPosition = ShipPosition + FVector(35000, 12000, 0);
    if (FVector::Distance(EnemyPosition, PlanetCenter) < PlanetClearance)
        EnemyPosition = ShipPosition + FVector(-35000, 12000, 0);
    Order = EAquilaOrder::Hold;
    Rounds.Reset();
    Impacts.Reset();
}

void FAquilaCampaign::SetPiercing(bool bEnabled)
{
    Loadout.Resolute.bPiercing = bEnabled;
    if (!DuelStats && Loadout.Resolute.Rack)
    {
        for (auto& Gun : Loadout.Resolute.Rack->Stock)
            if (!FAquilaTurret::IsPlasma(Gun.Weapon)) Gun.Ammo=bEnabled ? EAquilaAmmo::Piercing : EAquilaAmmo::Standard;
        FMemory::Memzero(Guns[0].Blocked);
    }
    bArmorBlocked = false;
}

bool FAquilaCampaign::SegmentHitsSphere(const FVector& Start, const FVector& End, const FVector& Center, double Radius, FVector* Entry)
{
    const FVector Delta = End - Start;
    const double LengthSquared = Delta.SizeSquared();
    const double Projection = Delta.IsNearlyZero() ? 0 : FVector::DotProduct(Center - Start, Delta) / LengthSquared;
    if (FVector::DistSquared(Start + FMath::Clamp(Projection, 0., 1.) * Delta, Center) > Radius * Radius) return false;
    if (Entry)
    {
        double Fraction = 0;
        if (FVector::DistSquared(Start, Center) > Radius * Radius && LengthSquared > 0)
        {
            const double MissSquared = FVector::DistSquared(Start + Projection * Delta, Center);
            Fraction = FMath::Clamp(Projection - FMath::Sqrt(FMath::Max(0., Radius * Radius - MissSquared) / LengthSquared), 0., 1.);
        }
        *Entry = Start + Fraction * Delta;
    }
    return true;
}

void FAquilaCampaign::Advance(double Seconds, FAquilaPhasePaths* PhasePaths)
{
    if (!FMath::IsFinite(Seconds) || Seconds <= 0) return;
    // Bounded catch-up avoids a mobile resume or debugger hitch producing a giant simulation jump.
    StepRemainder += FMath::Min(Seconds, 0.25);
    while (StepRemainder + 1e-10 >= FixedStep)
    {
        Step(FixedStep, PhasePaths);
        StepRemainder = FMath::Max(0.0, StepRemainder - FixedStep);
    }
}

FVector FAquilaCampaign::MountedMuzzle(const FAquilaTurret& Gun,bool bEnemy,int32 Barrel) const
{
    if (!bFixedRangeProp && AquilaHulls::Layout(bEnemy).bArticulated)
        return FAquilaRigPose::Tracking(*this,Gun,bEnemy).Muzzle(Gun,bEnemy,Barrel);
    return Gun.Muzzle(bEnemy,Barrel);
}

bool FAquilaCampaign::WantsBattery(bool bEnemy, double Range) const
{
    if (!bBattle || (bEnemy ? EnemyHull : Hull)<=0. || (!bEnemy && bHoldFire)) return false;
    const bool InRange=(bEnemy ? Hull : EnemyHull)>0. && Range<WeaponRange;
    const auto& Fit=Loadout.ForShip(bEnemy);
    const auto& Defender=Loadout.ForShip(!bEnemy);
    const int32 Count=Fit.Rack ? Fit.Rack->Stock.Num() : Fit.StarterCount();
    bool CanIntercept=false;
    for (int32 I=0; I<Count; ++I)
    {
        const auto Gun=Fit.Rack ? Fit.Rack->Stock[I] : Fit.Starter(I);
        if (Gun.Mount==INDEX_NONE) continue;
        const bool Held=Fit.Rack ? Guns[int32(bEnemy)].Blocked[I] : (bEnemy ? bEnemyArmorBlocked : bArmorBlocked);
        if (InRange && (!Held || (DuelStats && DuelStats->Flight) ||
            HullMultiplier(Defender.Armor,FAquilaTurret::IsPlasma(Gun.Weapon),Gun.Ammo)>0.)) return true;
        CanIntercept|=Gun.bIntercept;
    }
    // Keep a fitted screen available through the opposing ship's last volley.
    return CanIntercept && DuelStats.IsSet() && Rounds.ContainsByPredicate([bEnemy](const FAquilaRound& R) {
        return R.bEnemy!=bEnemy && !R.bClaimed;
    });
}

void FAquilaCampaign::StowBatteries(double Seconds)
{
    for (auto& Battery : Guns)
        Battery.Deployment=FMath::Max(0.,Battery.Deployment-Seconds/BatteryTravelSeconds);
}

void FAquilaCampaign::FireBattery(bool bEnemy, const FVector& TargetVelocity, double Range, double Seconds, bool bReady)
{
    if ((bEnemy ? EnemyHull : Hull) <= 0) return;
    const bool bCanAttackShip = (bEnemy ? Hull : EnemyHull) > 0 && Range < WeaponRange;
    if (!bCanAttackShip && (!DuelStats || Rounds.IsEmpty())) return;
    const auto& Fit = Loadout.ForShip(bEnemy);
    const auto& Defender = Loadout.ForShip(!bEnemy);
    const int32 Side = bEnemy ? 1 : 0;
    auto& Cycle = Guns[Side];
    const FVector& Shooter = bEnemy ? EnemyPosition : ShipPosition;
    const FVector& Target = bEnemy ? ShipPosition : EnemyPosition;
    const FRotator Facing=HullFacing(bEnemy);
    bool& Held = bEnemy ? bEnemyArmorBlocked : bArmorBlocked;
    const int32 Count = Fit.Rack ? Fit.Rack->Stock.Num() : Fit.StarterCount();
    const int32 Limit=RoundLimit();
    bool bAllBlocked = true;
    for (int32 I = 0; I < Count; ++I)
    {
        const auto Gun = Fit.Rack ? Fit.Rack->Stock[I] : Fit.Starter(I);
        if (Gun.Mount == INDEX_NONE) continue;
        const bool bPlasma = FAquilaTurret::IsPlasma(Gun.Weapon);
        const bool bBlocked = !(DuelStats && DuelStats->Flight) && (Fit.Rack ? Cycle.Blocked[I] : Held) &&
            HullMultiplier(Defender.Armor, bPlasma, Gun.Ammo) == 0;
        const uint8 Broken=Cycle.BrokenBarrels[I];
        const auto* Receiver=Cycle.Receivers.Find(I);
        const bool Inoperable=Broken==3 || (Receiver && Receiver->PowerLostAt>=0.);
        bAllBlocked &= bBlocked || Inoperable;
        if (!bReady) continue;
        Cycle.Clock[I] -= Seconds;
        if (Cycle.Clock[I] > 0 || Inoperable || (!bEnemy && bHoldFire)) continue;
        auto* Supply = !bEnemy && TrialSupply && TrialSupply->Mount == Gun.Mount && Gun.Weapon == EAquilaWeapon::TwinTurrets
            ? &TrialSupply.GetValue() : nullptr;
        const int32 Preferred = Supply ? Supply->AvailableBarrel(Cycle.Burst[I]) : (Cycle.Burst[I]&1);
        if (Preferred == INDEX_NONE) continue;
        const bool Twin=Gun.Weapon==EAquilaWeapon::TwinTurrets;
        const bool Articulated=!bFixedRangeProp && AquilaHulls::Layout(bEnemy).bArticulated;
        const FAquilaRigPose Pose=Articulated ? FAquilaRigPose::Tracking(*this,Gun,bEnemy) : FAquilaRigPose{0,0};
        int32 Barrel=0;
        FVector Muzzle;
        auto FindClearMuzzle=[&](const FVector& Destination)
        {
            const FVector LocalTarget=Facing.UnrotateVector(Destination-Shooter)*AquilaHulls::DuelScale;
            for (int32 Attempt=0; Attempt<(Twin ? 2 : 1); ++Attempt)
            {
                Barrel=Twin ? Preferred^Attempt : 0;
                if ((Broken&(1<<Barrel)) || (Supply && (!Supply->Loaded[Barrel] || !Supply->BarrelWorks[Barrel] || !Supply->ClearBore[Barrel]))) continue;
                const FVector Tip=Articulated ? Pose.Muzzle(Gun,bEnemy,Barrel) : Gun.Muzzle(bEnemy,Barrel);
                // The cutaway has its own fixed mount on the selected carrier, measured when the trial opens.
                if (Articulated && !TrialSupply && !AquilaDuelContact::ClearDeparture(*this,bEnemy,Gun,Barrel,
                    Pose.HeadToShip(Gun,bEnemy,1.),Tip,LocalTarget)) continue;
                Muzzle=Shooter+Facing.RotateVector(Tip)/AquilaHulls::DuelScale;
                return true;
            }
            return false;
        };
        const auto Profile = WeaponProfile(Gun.Weapon, Gun.Ammo);
        if (Gun.bIntercept && DuelStats)
        {
            bool bHeldIntercept=false;
            auto* Incoming = Rounds.FindByPredicate([&](const FAquilaRound& R) {
                if (R.bEnemy==bEnemy || R.bClaimed || FVector::DistSquared(R.Position,Shooter)>=FMath::Square(15000.)) return false;
                if (FindClearMuzzle(R.Position)) return true;
                bHeldIntercept=true;
                return false;
            });
            if (Incoming)
            {
                Incoming->bClaimed = true;
                const double Flight = Gun.Weapon == EAquilaWeapon::PlasmaCaster ? 0.7 : 0.35;
                DuelStats->ScreenShots.Add({Incoming->Id, bEnemy, Muzzle, Muzzle, 0., Flight, Gun.Weapon});
                Cycle.RecordShot(Gun,Barrel,BattleTime);
                if (Supply) Supply->UseRound(Barrel);
                Cycle.Clock[I] = Profile.Interval;
                continue;
            }
            if (bHeldIntercept) Cycle.Clock[I]=.1;
        }
        // A chip may still claim a live round when its original firing ship is gone.
        if (!bCanAttackShip || bBlocked || Rounds.Num() + (DuelStats ? DuelStats->ScreenShots.Num() : 0) >= Limit) continue;
        FVector Aim = Target;
        const FRotator TargetFacing=HullFacing(!bEnemy);
        FVector Part;
        if (!bPlasma && Gun.Ammo==EAquilaAmmo::Phase && AquilaDuelContact::AimAtTwin(*this,!bEnemy,Part))
            Aim+=TargetFacing.RotateVector(Part)/AquilaHulls::DuelScale;
        if (Gun.Weapon == EAquilaWeapon::KineticCannon) Aim += TargetVelocity * (Range / Profile.Speed);
        const bool bClearShot=FindClearMuzzle(Aim);
        if (DuelStats) DuelStats->HelmReports[Side].Guns[Gun.Mount]={BattleTime,bClearShot};
        if (!bClearShot)
        {
            Cycle.Clock[I]=.1; // Retry a held shot on the battle clock without spending its round or burst.
            continue;
        }
        auto& Round = Rounds.AddDefaulted_GetRef();
        Round.Position = Muzzle;
        Cycle.RecordShot(Gun,Barrel,BattleTime);
        if (Supply) Supply->UseRound(Barrel);
        Cycle.Clock[I] = Profile.Interval;
        if (Gun.Weapon == EAquilaWeapon::TwinTurrets)
        {
            Cycle.Burst[I] = (Cycle.Burst[I] + 1) % 4;
            if (Cycle.Burst[I] == 0) Cycle.Clock[I] = 1.65;
        }
        Round.Velocity = (Aim - Muzzle).GetSafeNormal() * Profile.Speed;
        Round.bMeshFlight=AquilaDuelContact::HasCarrierSurfaces(*this,!bEnemy);
        Round.bEnemy = bEnemy;
        Round.Ammo = bPlasma ? EAquilaAmmo::Standard : Gun.Ammo;
        Round.Turret = I;
        Round.Weapon = Gun.Weapon;
        if (DuelStats) Round.Id = ++DuelStats->NextRoundId;
        Round.DamageScale = Expedition == EAquilaExpedition::Battle ? ExpeditionDamageScale : 1;
        if (!bEnemy && Gun.Weapon == EAquilaWeapon::TwinTurrets && Gun.Mount == 6 && PortTurretLevel > 0) Round.DamageScale *= 1.5;
    }
    if (Fit.Rack) Held = bAllBlocked;
}

void FAquilaCampaign::AdvanceScreenShots(double Seconds)
{
    auto& Lab = DuelStats.GetValue();
    for (auto& Flash : Lab.Flashes) Flash.Age += Seconds;
    Lab.Flashes.RemoveAll([](const FAquilaInterceptFlash& Flash) { return Flash.Age >= .8; });
    for (int32 I = Lab.ScreenShots.Num() - 1; I >= 0; --I)
    {
        auto& Bolt = Lab.ScreenShots[I];
        const int32 Target = Rounds.IndexOfByPredicate([&](const FAquilaRound& R) { return R.Id == Bolt.TargetId; });
        if (Target != INDEX_NONE)
        {
            Bolt.Time += Seconds;
            Bolt.Position = FMath::Lerp(Bolt.Origin, Rounds[Target].Position, FMath::Min(1., Bolt.Time / Bolt.Duration));
            if (Bolt.Time < Bolt.Duration) continue;
            if (Lab.Flashes.Num() == 32) Lab.Flashes.RemoveAt(0, 1, EAllowShrinking::No);
            Lab.Flashes.Add({Bolt.Position});
            Rounds.RemoveAtSwap(Target);
            ++Lab.Shots[Bolt.bEnemy ? 1 : 0].Intercepted;
        }
        Lab.ScreenShots.RemoveAtSwap(I);
    }
}

bool FAquilaCampaign::CoreFailing(bool bGlacier) const
{
    return DuelStats && DuelStats->Flight && DuelStats->Flight->Stores[int32(bGlacier)].CoreFailing();
}

bool FAquilaCampaign::HullPresent(bool bGlacier) const
{
    return (bGlacier ? EnemyHull : Hull)>0. || CoreFailing(bGlacier);
}

FAquilaImpact& FAquilaCampaign::NewImpact(bool bGlacier)
{
    if (Impacts.Num()>=64)
    {
        const int32 Oldest=Impacts.IndexOfByPredicate([](const FAquilaImpact& I) {return !I.bDestroyed;});
        Impacts.RemoveAt(Oldest,1,EAllowShrinking::No);
    }
    auto& Hit=Impacts.AddDefaulted_GetRef();
    Hit.Serial=++LastImpactSerial;
    Hit.bTargetEnemy=bGlacier;
    return Hit;
}

void FAquilaCampaign::AdvanceWrecks(double Seconds)
{
    for (auto& Wreck : Wrecks) if (Wreck) Wreck->Age+=Seconds;
    if (DuelStats && DuelStats->Flight)
        for (auto& Stores : DuelStats->Flight->Stores)
            for (auto& F : Stores.Fighters)
                if (F.Leg==EAquilaEscortLeg::Destroyed)
                { F.WreckAge+=Seconds; F.Position+=F.Velocity*Seconds; }
}

void FAquilaCampaign::Step(double Seconds, FAquilaPhasePaths* PhasePaths)
{
    AdvanceWrecks(Seconds);
    const FVector OldPosition = ShipPosition;
    const FVector OldEnemyPosition = EnemyPosition;
    const FRotator PreviousFacings[]={HullFacing(false),HullFacing(true)};
    auto LeaveWreck = [&](bool Glacier)
    {
        if (bFixedRangeProp || Wrecks[int32(Glacier)]) return;
        auto& Wreck=Wrecks[int32(Glacier)].Emplace();
        Wreck.Origin=Glacier ? EnemyPosition : ShipPosition;
        Wreck.Velocity=(Wreck.Origin-(Glacier ? OldEnemyPosition : OldPosition))/Seconds;
        Wreck.Yaw=HullFacing(Glacier).Yaw;
        Wreck.YawRate=FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(PreviousFacings[int32(Glacier)].Yaw,Wreck.Yaw))/Seconds;
    };
    if (Order == EAquilaOrder::Withdraw && FVector::Distance(ShipPosition, EnemyPosition) >= 85000)
        Order = EAquilaOrder::Hold;
    if (DuelStats && DuelStats->Flight)
        StepCarrierFlight(Seconds,bBattle && Hull>0 && EnemyHull>0);
    else if (Order != EAquilaOrder::Hold && Hull > 0)
    {
        FVector Destination = PlanetCenter - FVector(PlanetClearance + 10000, 0, 0);
        if (Order == EAquilaOrder::Signal) Destination = SignalPosition;
        if (Order == EAquilaOrder::Recover) Destination = EnemyPosition;
        if (Order == EAquilaOrder::CombatRange || Order == EAquilaOrder::Withdraw)
        {
            FVector Away = (ShipPosition - EnemyPosition).GetSafeNormal();
            if (Away.IsNearlyZero()) Away = FVector(-1, 0, 0);
            Destination = EnemyPosition + Away * (Order == EAquilaOrder::CombatRange ? 35000 : 85000);
        }
        const FVector ToGoal = Destination - ShipPosition;
        const double ArrivalRadius = Order == EAquilaOrder::Recover ? 5000 : 500;
        if (ToGoal.Size() < ArrivalRadius) Order = EAquilaOrder::Hold;
        else
        {
            const double DesiredHeading = FMath::Atan2(ToGoal.Y, ToGoal.X);
            Heading += FMath::Clamp(FMath::FindDeltaAngleRadians(Heading, DesiredHeading), -0.45 * Seconds, 0.45 * Seconds);
            const double Alignment = FMath::Max(0.0, FMath::Cos(DesiredHeading - Heading));
            ShipPosition += FVector(FMath::Cos(Heading), FMath::Sin(Heading), 0) * FMath::Min(ShipSpeed * Seconds * Alignment, ToGoal.Size());
            if (FVector::Distance(ShipPosition, PlanetCenter) < PlanetClearance)
            {
                ShipPosition = PlanetCenter + (ShipPosition - PlanetCenter).GetSafeNormal() * PlanetClearance;
                Order = EAquilaOrder::Hold;
            }
        }
    }
    for (auto& Impact : Impacts) Impact.Age += Seconds;
    // One render frame can contain eight capped quarter-second advances in the fast duel.
    Impacts.RemoveAll([](const FAquilaImpact& Impact) { return Impact.Age > 2.1; });
    auto* Flight=DuelStats && DuelStats->Flight ? &DuelStats->Flight.GetValue() : nullptr;
    if (bBattle || Flight) BattleTime+=Seconds;
    if (Flight)
    {
        if (bBattle && Hull>0.) Flight->Protection[0].Recharge(Loadout.Resolute,BattleTime,Seconds,Shield);
        if (bBattle && EnemyHull>0.) Flight->Protection[1].Recharge(Loadout.Sentinel,BattleTime,Seconds,EnemyShield);
        for (int32 Side=0;Side<2;++Side)
        {
            auto& Stores=Flight->Stores[Side];
            Stores.FlyEscort(*this,Side!=0,Seconds);
            if (Stores.CoreFailing() && BattleTime>=Stores.BreakupAt)
            {
                Stores.bDetonated=true;
                LeaveWreck(Side!=0);
                NewImpact(Side!=0).bDestroyed=true;
                if (Side) ++Victories;
            }
        }
    }
    if (!bBattle) { StowBatteries(Seconds); AdvanceExpedition(Seconds); return; }
    if (TrialSupply) TrialSupply->Advance(Seconds);
    const double Range = FVector::Distance(ShipPosition, EnemyPosition);
    for (int32 Side=0; Side<2; ++Side)
    {
        const bool bEnemy=Side!=0;
        bool bReady=true;
        if (!bFixedRangeProp && AquilaHulls::Layout(bEnemy).bRetractable)
        {
            auto& Travel=Guns[Side].Deployment;
            const bool Wanted=WantsBattery(bEnemy,Range);
            Travel=FMath::Clamp(Travel+(Wanted ? Seconds : -Seconds)/BatteryTravelSeconds,0.,1.);
            bReady=Wanted && Travel>=1.;
        }
        const FVector TargetVelocity=bEnemy ? (ShipPosition-OldPosition)/Seconds : (EnemyPosition-OldEnemyPosition)/Seconds;
        FireBattery(bEnemy,TargetVelocity,Range,Seconds,bReady);
    }
    for (int32 Index = Rounds.Num() - 1; Index >= 0; --Index)
    {
        auto& Round = Rounds[Index];
        const FVector Previous = Round.Position;
        if (Round.bEchoSeeker && Flight && Flight->Stores[int32(!Round.bEnemy)].GuideSeeker(*this,Round,Seconds))
        {
            Rounds.RemoveAtSwap(Index);
            continue;
        }
        Round.Position += Round.Velocity * Seconds;
        Round.Age += Seconds;
        const FVector Target = Round.bEnemy ? ShipPosition : EnemyPosition;
        double& TargetShield = Round.bEnemy ? Shield : EnemyShield;
        double& TargetHull = Round.bEnemy ? Hull : EnemyHull;
        // Relative swept contact also catches a moving target crossing a projectile between frames.
        const FVector RelativeStart = Previous - (Round.bEnemy ? OldPosition : OldEnemyPosition);
        const bool bPlanetHit = SegmentHitsSphere(Previous, Round.Position, FVector(180000,0,-30000), 60000);
        const FVector RelativeEnd = Round.Position - Target;
        bool bShieldContact = Round.HitsShield(TargetShield);
        const bool TargetSide=!Round.bEnemy;
        const FRotator Facing=HullFacing(TargetSide);
        const FRotator PreviousFacing=PreviousFacings[int32(TargetSide)];
        const FVector LocalStart=PreviousFacing.UnrotateVector(RelativeStart)*AquilaHulls::DuelScale;
        const FVector LocalEnd=Facing.UnrotateVector(RelativeEnd)*AquilaHulls::DuelScale;
        const FVector Direction=(LocalEnd-LocalStart).GetSafeNormal();
        Round.bMeshFlight |= AquilaDuelContact::HasCarrierSurfaces(*this,TargetSide);
        AquilaDuelContact::FSurface Surface;
        FVector Entry;
        bool bHit=false;
        const bool Failing=CoreFailing(TargetSide);
        if (!bPlanetHit && (TargetHull>0. || Failing))
        {
            if (Round.bMeshFlight)
            {
                bHit=AquilaDuelContact::Sweep(*this,TargetSide,LocalStart,LocalEnd,Surface);
                AquilaDuelContact::FSurface Field;
                bShieldContact=bShieldContact && AquilaDuelContact::ShieldEntry(TargetSide,LocalStart,LocalEnd,Field) &&
                    Field.Fraction<=Surface.Fraction;
                if (bShieldContact)
                {
                    Surface=Field;
                    bHit=true;
                }
                if (bHit) Entry=Facing.RotateVector(Surface.Point)/AquilaHulls::DuelScale;
            }
            else bHit=SegmentHitsSphere(RelativeStart,RelativeEnd,FVector::ZeroVector,bShieldContact ? ShieldRadius : HullRadius,&Entry);
        }
        // Stop at the first surface along the frame's travel, whichever vessel owns it.
        if (Flight && !bPlanetHit)
        {
            double Before=2.;
            if (bHit)
            {
                const FVector Travel=RelativeEnd-RelativeStart;
                Before=Round.bMeshFlight ? Surface.Fraction :
                    FVector::DotProduct(Entry-RelativeStart,Travel)/FMath::Max(Travel.SizeSquared(),UE_SMALL_NUMBER);
            }
            auto& Wing=Flight->Stores[int32(TargetSide)];
            const auto FighterHit=Wing.TraceFighters(TargetSide,Round,Previous,Round.Position,Before,BattleTime);
            if (FighterHit.Index!=INDEX_NONE)
            {
                Wing.StrikeFighter(FighterHit,Round.FighterDamage(),BattleTime);
                if (Round.bFighterGun) ++Flight->Stores[int32(Round.bEnemy)].GunFighterHits;
                // A phase round can enter the carrier field before striking a fighter alongside the hull.
                if (PhasePaths && Round.Ammo==EAquilaAmmo::Phase && TargetShield>0. && Round.bMeshFlight)
                {
                    FAquilaPhasePath Path{LocalStart,FMath::Lerp(LocalStart,LocalEnd,FighterHit.Fraction),TargetSide,true,true};
                    if (auto* Earlier=PhasePaths->Find(Round.Id)) { Earlier->End=Path.End; Earlier->bStopped=true; }
                    else PhasePaths->Add(Round.Id,Path);
                }
                Rounds.RemoveAtSwap(Index);
                continue;
            }
        }
        if (!bPlanetHit && (TargetHull>0. || Failing))
        {
            if (PhasePaths && Round.Ammo == EAquilaAmmo::Phase && TargetShield > 0 && Loadout.ForShip(TargetSide).bShield &&
                FMath::PointDistToSegmentSquared(FVector::ZeroVector, LocalStart, LocalEnd) < FMath::Square(2. * AquilaHulls::KeelLength))
            {
                // Older match journals have no projectile IDs. Duel IDs already identify their live rounds.
                if (!Round.Id) Round.Id = (uint64(1) << 63) | ++NextPhaseVisualId;
                auto& Path = PhasePaths->FindOrAdd(Round.Id, FAquilaPhasePath{LocalStart, LocalEnd, TargetSide, Round.bMeshFlight, false});
                Path.End = bHit ? Facing.UnrotateVector(Entry) * AquilaHulls::DuelScale : LocalEnd;
                Path.bMeshFlight = Round.bMeshFlight;
                Path.bStopped = bHit;
            }
        }
        if (bHit)
        {
            const double HullBefore = TargetHull;
            const auto& Attacker = Loadout.ForShip(Round.bEnemy);
            const auto& Defender = Loadout.ForShip(!Round.bEnemy);
            // Old match journals have no per-item identity. Their battery has one fixed weapon type.
            const auto Weapon = Round.Turret == INDEX_NONE && !Round.bEchoSeeker && !Round.bFighterGun ? Attacker.Weapon : Round.Weapon;
            const bool bPlasma = FAquilaTurret::IsPlasma(Weapon);
            const double Damage = WeaponProfile(Weapon, Round.Ammo).Damage * Round.DamageScale;
            const double Absorbed = bShieldContact ? FMath::Min(TargetShield, Damage) : 0.;
            TargetShield -= Absorbed;
            double Remainder = Damage - Absorbed;
            const int32 DefenderIndex = Round.bEnemy ? 0 : 1;
            if (Flight && !Failing && Defender.bShield && Round.Ammo!=EAquilaAmmo::Phase)
                Flight->Protection[DefenderIndex].LastShieldPressure=BattleTime;
            if (bShieldContact && TargetShield == 0 && DuelStats && Defender.bReserveCapacitor && !DuelStats->bReserveSpent[DefenderIndex])
            {
                DuelStats->bReserveSpent[DefenderIndex] = true;
                const double ReserveAbsorbed = FMath::Min(100., Remainder);
                TargetShield = 100. - ReserveAbsorbed;
                Remainder -= ReserveAbsorbed;
            }
            const double Multiplier = HullMultiplier(Defender.Armor, bPlasma, Round.Ammo);
            const FVector LocalContact=Facing.UnrotateVector(Entry);
            const auto Section=AquilaArmorSections::FromContact(LocalContact);
            const bool bFittingContact=Surface.Fraction<=1. && (Surface.Barrel!=INDEX_NONE || Surface.Receiver!=EAquilaReceiverContact::None);
            const double HullDamage = Failing ? 0. : Flight ? Flight->Protection[DefenderIndex].ResolveHullHit(
                Defender,Section,Remainder,Multiplier,bFittingContact) : Remainder*Multiplier;
            const bool bBlocked = !Failing && Remainder > 0. && HullDamage <= 0.;
            if (bBlocked && !Flight)
            {
                // A previously launched standard round cannot disable newly fitted piercing ammunition.
                if (Attacker.Rack && Attacker.Rack->Stock.IsValidIndex(Round.Turret))
                {
                    bool bAllStopped = true;
                    for (int32 I = 0; I < Attacker.Rack->Stock.Num(); ++I)
                    {
                        const auto& Gun = Attacker.Rack->Stock[I];
                        if (Gun.Mount == INDEX_NONE) continue;
                        auto& Stopped = Guns[Round.bEnemy ? 1 : 0].Blocked[I];
                        if (FAquilaTurret::IsPlasma(Gun.Weapon) == bPlasma && (bPlasma || Gun.Ammo == Round.Ammo)) Stopped = true;
                        bAllStopped &= Stopped;
                    }
                    (Round.bEnemy ? bEnemyArmorBlocked : bArmorBlocked) = bAllStopped;
                }
                else if (HullMultiplier(Defender.Armor, bPlasma, Attacker.Starter(0).Ammo) == 0)
                    (Round.bEnemy ? bEnemyArmorBlocked : bArmorBlocked) = true;
            }
            else TargetHull = FMath::Max(0.0, TargetHull - HullDamage);
            if (DuelStats)
            {
                auto& Tally = DuelStats->Shots[Round.bEnemy ? 1 : 0];
                if (bBlocked) ++Tally.Blocked;
                else ++Tally.Hits;
            }
            auto& Hit=NewImpact(!Round.bEnemy);
            Hit.LocalContact = LocalContact;
            Hit.LocalDirection = Direction.GetSafeNormal(UE_SMALL_NUMBER,Facing.UnrotateVector(Round.Velocity.GetSafeNormal()));
            Hit.RoundId = Round.Id;
            Hit.bShield = Absorbed > 0;
            Hit.bBlocked = bBlocked;
            Hit.bHull = Failing || TargetHull < HullBefore;
            Hit.bDestroyed = TargetHull == 0 && !Flight;
            if (Hit.bDestroyed) LeaveWreck(TargetSide);
            if (Flight && !Failing)
            {
                auto& Stores=Flight->Stores[DefenderIndex];
                if (Round.bEchoSeeker) ++Flight->Stores[int32(Round.bEnemy)].SeekerHits;
                if (Round.bFighterGun) ++Flight->Stores[int32(Round.bEnemy)].GunCarrierHits;
                if (TargetHull<=0.)
                {
                    Stores.BreakupAt=BattleTime+FAquilaCarrierStores::CoreWarningSeconds;
                    Stores.BreachPoint=LocalContact*AquilaHulls::DuelScale;
                    Stores.BreachNormal=Surface.Normal.GetSafeNormal(UE_SMALL_NUMBER,-Hit.LocalDirection);
                    TargetShield=0.;
                }
                else if (Remainder>0. && !bFittingContact)
                {
                    auto& Armor=Flight->Protection[DefenderIndex];
                    if (Armor.DeployPlate(Defender,Section,BattleTime))
                    {
                        const int32 PlateIndex=int32(Section)-1;
                        Armor.ReserveContact[PlateIndex]=Hit.LocalContact;
                        Armor.ReserveDirection[PlateIndex]=Hit.LocalDirection;
                        Armor.DeployedAt[PlateIndex]=BattleTime;
                    }
                }
            }
            if (Surface.Fraction<=1.)
            {
                Hit.SurfaceNormal=Surface.Normal;
                if (!Failing && Hit.bHull && Surface.Receiver!=EAquilaReceiverContact::None)
                {
                    const int32 Item=DuelStats->TwinItem[DefenderIndex];
                    auto& Receiver=Guns[DefenderIndex].Receivers.FindOrAdd(Item);
                    if (Surface.Receiver==EAquilaReceiverContact::Power && Receiver.PowerLostAt<0.)
                        Receiver.PowerLostAt=BattleTime;
                    Hit.ReceiverContact=Surface.Receiver;
                    Hit.StruckMount=DuelTwin(TargetSide)->Mount;
                }
                if (!Failing && Hit.bHull && Surface.Barrel!=INDEX_NONE)
                {
                    const int32 Item=DuelStats->TwinItem[DefenderIndex];
                    auto& Battery=Guns[DefenderIndex];
                    const uint8 Bit=uint8(1<<Surface.Barrel);
                    if (!(Battery.BrokenBarrels[Item]&Bit))
                        Battery.BarrelBreakTimes.FindOrAdd(Item,FVector2D(-1.,-1.))[Surface.Barrel]=BattleTime;
                    Battery.BrokenBarrels[Item]|=Bit;
                    Hit.StruckMount=DuelTwin(TargetSide)->Mount;
                    Hit.StruckBarrel=Surface.Barrel;
                }
            }
            if (DuelStats && !Failing && (Hit.bHull || (Flight && Hit.bBlocked)) && !Hit.bDestroyed)
                DuelStats->HelmReports[DefenderIndex].ObserveHit(*this,Hit);
            if (!Round.bEnemy && Hit.bDestroyed) ++Victories;
        }
        // The duel's weaving lanes stay transverse to this plane. A shot beyond it has cleared the target.
        const bool bPassed = !Round.bEchoSeeker && DuelStats && TargetHull > 0 && (Round.bEnemy ? -1. : 1.) *
            FVector::DotProduct(RelativeEnd, DuelStats->Axis) > (Round.bMeshFlight ? AquilaHulls::KeelLength/AquilaHulls::DuelScale : ShieldRadius) &&
            FVector::DotProduct(Round.Velocity, RelativeEnd) > 0;
        if (bHit || bPlanetHit || bPassed || Round.Age > (Round.bEchoSeeker ? 30. : 20.))
        {
            if (DuelStats && !bHit && TargetHull > 0) ++DuelStats->Shots[Round.bEnemy ? 1 : 0].Misses;
            Rounds.RemoveAtSwap(Index);
        }
    }
    if (DuelStats) AdvanceScreenShots(Seconds);
    if (Hull <= 0 || (EnemyHull <= 0 && Expedition != EAquilaExpedition::Salvage)) Order = EAquilaOrder::Hold;
    if (!CoreFailing(false) && !CoreFailing(true)) AdvanceExpedition(Seconds);
}

FString FAquilaCampaign::CombatStatus() const
{
    if (!bBattle) return TEXT("EXPLORATION  /  SYSTEMS READY");
    if (Hull <= 0) return TEXT("DELTA TREE DISABLED  /  RETRY AVAILABLE");
    if (EnemyHull <= 0) return TEXT("TARGET DISABLED  /  SECTOR SECURED");
    if (bArmorBlocked && !Loadout.Resolute.bPiercing) return TEXT("ARMOR BLOCKS STANDARD ROUNDS  /  FIT PIERCING");
    if (bHoldFire) return TEXT("HOLD FIRE  /  ROUNDS IN FLIGHT REMAIN LIVE");
    if (FVector::Distance(ShipPosition, EnemyPosition) >= WeaponRange) return TEXT("TARGET OUT OF RANGE");
    return TEXT("AUTOMATIC ENGAGEMENT  /  TWO KINETIC TURRETS");
}
