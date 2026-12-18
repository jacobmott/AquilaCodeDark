#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaGunRig.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"

bool AAquilaFlightPawn::CarrierCamerasAvailable() const
{
    const auto* G=Game();
    return G && G->Session()==EAquilaSession::Simulator && G->Campaign.DuelStats && !G->bFittingOpen &&
        !G->Servicing && !DuelVisitor && !TrialStation && !WatchedTwinOnGlacier.IsSet();
}

int32 AAquilaFlightPawn::CarrierSide() const
{
    return CameraTarget==EAquilaCameraTarget::Resolute ? 0 : CameraTarget==EAquilaCameraTarget::Sentinel ? 1 : INDEX_NONE;
}

void AAquilaFlightPawn::ClearCarrierLens()
{
    CarrierContact=CarrierMount=INDEX_NONE;
    CarrierMarker=FVector::ZeroVector;
    CarrierNear=-1.f;
}

void AAquilaFlightPawn::WatchCarrier(int32 Side)
{
    if (!CarrierCamerasAvailable()) return;
    if (Side==INDEX_NONE) { bCarrierDetails=false; FrameCarrierFlight(EAquilaCameraTarget::Free); return; }
    const auto& C=Game()->Campaign;
    if ((Side ? C.EnemyHull : C.Hull)<=0.) return;
    const bool Turret=CarrierMount!=INDEX_NONE, Lock=CarrierContact!=INDEX_NONE;
    const double Radius=OrbitDistance;
    const bool Following=CarrierSide()!=INDEX_NONE;
    FrameCarrierFlight(Side ? EAquilaCameraTarget::Sentinel : EAquilaCameraTarget::Resolute);
    OrbitDistance=Following ? Radius : 2680.;
    if (Turret) CycleCarrierMount(1);
    if (Lock) ToggleCarrierTracking();
    UpdateCamera();
}

void AAquilaFlightPawn::WatchCarrierBridge()
{
    if (CarrierSide()==INDEX_NONE) EnterDuelBridge();
    else VisitDuelShip(CarrierSide()==1);
}

const FAquilaTurret* AAquilaFlightPawn::CarrierGun() const
{
    if (CarrierSide()==INDEX_NONE || CarrierMount==INDEX_NONE || !Game()) return nullptr;
    const auto& Rack=Game()->Campaign.Loadout.ForShip(CarrierSide()==1).Rack;
    if (!Rack) return nullptr;
    const int32 Item=Rack->At(CarrierMount);
    return Rack->Stock.IsValidIndex(Item) ? &Rack->Stock[Item] : nullptr;
}

bool AAquilaFlightPawn::CarrierGunOnline() const
{
    const auto* Gun=CarrierGun();
    if (!Gun) return false;
    const auto& C=Game()->Campaign;
    const int32 Side=CarrierSide();
    const auto& Cycle=C.Guns[Side];
    const int32 Item=C.Loadout.ForShip(Side==1).Rack->At(CarrierMount);
    const auto* Damage=Cycle.Receivers.Find(Item);
    return (Side ? C.EnemyHull : C.Hull)>0. && Cycle.BrokenBarrels[Item]!=3 && (!Damage || Damage->PowerLostAt<0.);
}

void AAquilaFlightPawn::CycleCarrierMount(int32 Step)
{
    if (!CarrierCamerasAvailable() || CarrierSide()==INDEX_NONE) return;
    const auto& C=Game()->Campaign;
    const bool Glacier=CarrierSide()==1;
    const auto& Fit=C.Loadout.ForShip(Glacier);
    if (!Fit.Rack || (Glacier ? C.EnemyHull : C.Hull)<=0.) return;
    const auto& Layout=AquilaHulls::Layout(Glacier);
    const bool Locked=CarrierContact!=INDEX_NONE;
    const int32 Previous=CarrierMount;
    ClearCarrierLens();
    // Start on the upper deck nearest the opponent. Subsequent steps follow socket numbers.
    if (Previous==INDEX_NONE)
    {
        const FVector Toward=C.HullFacing(Glacier).UnrotateVector((Glacier ? C.ShipPosition-C.EnemyPosition :
            C.EnemyPosition-C.ShipPosition).GetSafeNormal());
        double Best=-UE_DOUBLE_BIG_NUMBER;
        for (const auto& Gun : Fit.Rack->Stock)
        {
            if (Gun.Mount==INDEX_NONE) continue;
            const auto& Seat=Layout.Guns[Gun.Mount];
            const double Score=(Seat.GetLocation() | Toward)+.65*Seat.GetLocation().Z+Seat.GetUnitAxis(EAxis::Z).Z*500.;
            if (Score>Best) { Best=Score; CarrierMount=Gun.Mount; }
        }
    }
    else
    {
        for (int32 N=1; N<=Layout.NumGuns; ++N)
        {
            const int32 Slot=(Previous+Step*N+Layout.NumGuns)%Layout.NumGuns;
            if (Fit.Rack->At(Slot)!=INDEX_NONE) { CarrierMount=Slot; break; }
        }
    }
    if (Locked && CarrierGunOnline() && CarrierContactLive(0)) CarrierContact=0;
}

bool AAquilaFlightPawn::CarrierContactLive(int32 Contact) const
{
    if (CarrierSide()==INDEX_NONE || Contact<0 || Contact>FAquilaCarrierStores::MaxFighters || !Game()) return false;
    const auto& C=Game()->Campaign;
    if (Contact==0) return (CarrierSide() ? C.Hull : C.EnemyHull)>0.;
    if (!C.DuelStats || !C.DuelStats->Flight) return false;
    const auto& F=C.DuelStats->Flight->Stores[1-CarrierSide()].Fighters[Contact-1];
    return F.Flying() && F.Leg!=EAquilaEscortLeg::Launching && F.LandingAt<0.;
}

int32 AAquilaFlightPawn::FindCarrierTarget(int32 After) const
{
    // Berth numbers stay stable when a different fighter lands or breaks up.
    constexpr int32 Count=1+FAquilaCarrierStores::MaxFighters;
    for (int32 N=1; N<=Count; ++N)
    {
        const int32 Next=(After+N)%Count;
        if (CarrierContactLive(Next)) return Next;
    }
    return INDEX_NONE;
}

void AAquilaFlightPawn::NextCarrierTarget()
{
    if (CarrierMount==INDEX_NONE && CarrierContact!=INDEX_NONE) CarrierContact=FindCarrierTarget(CarrierContact);
}

void AAquilaFlightPawn::ToggleCarrierTracking()
{
    CarrierMarker=FVector::ZeroVector;
    if (CarrierContact!=INDEX_NONE) { CarrierContact=INDEX_NONE; return; }
    if (!CarrierCamerasAvailable() || CarrierSide()==INDEX_NONE) return;
    if (CarrierMount==INDEX_NONE) CarrierContact=FindCarrierTarget(INDEX_NONE);
    else if (CarrierGunOnline() && CarrierContactLive(0)) CarrierContact=0;
}

FString AAquilaFlightPawn::CarrierTargetName() const
{
    if (CarrierContact==INDEX_NONE) return {};
    const TCHAR* Other=CarrierSide() ? TEXT("Delta") : TEXT("Glacier");
    return CarrierContact==0 ? FString(Other) : FString::Printf(TEXT("%s fighter %d"),Other,CarrierContact);
}

void AAquilaFlightPawn::ReadCarrierCamera(APlayerController& PC)
{
    if (PC.WasInputKeyJustPressed(EKeys::H))
    {
        bHideCarrierHud=!bHideCarrierHud;
        if (bHideCarrierHud) bIntercomOpen=false;
    }
    if (!bIntercomOpen)
    {
        if (PC.WasInputKeyJustPressed(EKeys::One)) WatchCarrier(INDEX_NONE);
        if (PC.WasInputKeyJustPressed(EKeys::Two)) WatchCarrier(0);
        if (PC.WasInputKeyJustPressed(EKeys::Three)) WatchCarrier(1);
    }
    if (CarrierSide()==INDEX_NONE) return;
    if (PC.WasInputKeyJustPressed(EKeys::P)) { WatchCarrierBridge(); return; }
    if (PC.WasInputKeyJustPressed(EKeys::O)) ClearCarrierLens();
    if (PC.WasInputKeyJustPressed(EKeys::T)) CycleCarrierMount(PC.IsInputKeyDown(EKeys::LeftShift) ? -1 : 1);
    if (PC.WasInputKeyJustPressed(EKeys::L)) ToggleCarrierTracking();
    if (PC.WasInputKeyJustPressed(EKeys::Y)) NextCarrierTarget();
}

bool AAquilaFlightPawn::FrameCarrierCamera(const FAquilaCampaign& C)
{
    const int32 Side=CarrierSide();
    if (!CarrierCamerasAvailable() || Side==INDEX_NONE || (Side ? C.EnemyHull : C.Hull)<=0.)
    {
        ClearCarrierLens();
        return false;
    }
    const bool Glacier=Side==1;
    const auto* Gun=CarrierGun();
    if (CarrierMount!=INDEX_NONE && !Gun) { ClearCarrierLens(); return false; }
    if (CarrierContact!=INDEX_NONE && !CarrierContactLive(CarrierContact))
        CarrierContact=Gun ? INDEX_NONE : FindCarrierTarget(INDEX_NONE);
    if (Gun && !CarrierGunOnline()) CarrierContact=INDEX_NONE;
    FVector Target=FVector::ZeroVector;
    if (CarrierContact!=INDEX_NONE)
    {
        const FVector Position=CarrierContact==0 ? (Glacier ? C.ShipPosition : C.EnemyPosition) :
            C.DuelStats->Flight->Stores[1-Side].Fighters[CarrierContact-1].Position;
        Target=(Position-ObserverOrigin)*ExteriorScale;
    }
    FVector ViewEye;
    FQuat Facing;
    if (Gun)
    {
        // Use the same head transform as the animated model. Keep the eye above a closed hatch.
        const auto& Layout=AquilaHulls::Layout(Glacier);
        const double Travel=Layout.bRetractable ? C.Guns[Side].Deployment : 1.;
        const auto Head=FAquilaRigPose::Tracking(C,*Gun,Glacier).HeadToShip(*Gun,Glacier,Travel);
        const auto Seat=Gun->MountedPose(Glacier);
        const FQuat Hull=C.HullFacing(Glacier).Quaternion();
        const FQuat Aim=Hull*Head.GetRotation();
        const double Unit=Seat.GetScale3D().X;
        const FVector Up=Hull.RotateVector(Seat.GetUnitAxis(EAxis::Z));
        const FVector Pivot=Hull.RotateVector(Head.GetLocation());
        const FVector Deck=Hull.RotateVector(Seat.GetLocation());
        const bool Locked=CarrierContact!=INDEX_NONE && Travel>=1.;
        // Keep the shoulder in head space as the deck banks beneath it. Only the
        // retracting view needs the hatch as a floor.
        ViewEye=Pivot+Unit*Aim.RotateVector(Locked ? FVector(-151.,44.,24.) : FVector(-164.,68.,46.));
        if (Travel<1.) ViewEye+=Up*FMath::Max(0.,32.*Unit-((ViewEye-Deck)|Up));
        // Preserve the head's direction for a specific point on the opposing ship.
        const FVector AimPoint=Locked ? Pivot+Aim.GetAxisX()*FVector::Distance(Target,Pivot) :
            Pivot+Aim.GetAxisX()*Unit*142.;
        Facing=FRotationMatrix::MakeFromXZ(AimPoint-ViewEye,Aim.GetAxisZ()).ToQuat();
        // A raised mount can put this camera behind the deck or inside the row behind it.
        // Clip the intervening geometry, keeping the selected head and everything ahead.
        double Behind=((Pivot-ViewEye)|Facing.GetAxisX())-Unit*75.;
        // The four housings have different depths. Use the nearest corner of this
        // housing's box along the actual view axis, even when looking across it.
        for (const auto& Weak : MountedRigs[Side])
        {
            const auto* Rig=Weak.Get();
            if (!Rig || Rig->Gun.Mount!=CarrierMount || !Rig->Head || !Rig->Head->GetStaticMesh()) continue;
            const FBox Box=Rig->Head->GetStaticMesh()->GetBoundingBox();
            const FVector LocalRay=Aim.UnrotateVector(Facing.GetAxisX());
            const double Edge=(Box.GetCenter()|LocalRay)-(Box.GetExtent()|LocalRay.GetAbs());
            Behind=((Pivot-ViewEye)|Facing.GetAxisX())+Unit*(Edge-5.);
            break;
        }
        CarrierNear=float(Travel>=1. ? FMath::Max(1.4*Unit,Behind) : 1.4*Unit);
    }
    else if (CarrierContact!=INDEX_NONE && !Target.IsNearlyZero())
    {
        // Keep a level horizon through a turn. Offset the observer to see past the near ship.
        const FQuat Line=FRotationMatrix::MakeFromXZ(Target,FVector::UpVector).ToQuat();
        ViewEye=Line.RotateVector(FVector(-.67,.69,.27).GetSafeNormal())*OrbitDistance;
        const FVector Look=FMath::Lerp((Target-ViewEye).GetSafeNormal(),(-ViewEye).GetSafeNormal(),.55);
        Facing=FRotationMatrix::MakeFromXZ(Look,FVector::UpVector).ToQuat();
    }
    else return false;
    Camera->SetRelativeLocationAndRotation(ViewEye,Facing);
    if (CarrierContact!=INDEX_NONE && (!Gun || !AquilaHulls::Layout(Glacier).bRetractable || C.Guns[Side].Deployment>=1.))
    {
        int32 W=0,H=0;
        if (const auto* PC=Cast<APlayerController>(GetController())) PC->GetViewportSize(W,H);
        const FVector At=Facing.UnrotateVector(Target-ViewEye);
        if (At.X>0. && H>0)
        {
            const double K=.5/(At.X*FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView*.5)));
            const double Radius=CarrierContact==0 ? AquilaHulls::KeelLength*.46 :
                21.*FAquilaCarrierStores::FighterMetre(!Glacier)*ExteriorScale;
            CarrierMarker=FVector(.5+At.Y*K,.5-At.Z*K*W/H,Radius*K);
        }
    }
    return true;
}

#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
void AAquilaFlightPawn::SampleCarrierCameras(double At)
{
    const int32 Shot=At<5. ? 0 : At<10. ? 1 : At<14. ? 2 : At<19. ? 3 : At<24. ? 4 : At<28. ? 5 : 6;
    if (Shot==CarrierShot) return;
    CarrierShot=Shot;
    bHideCarrierHud=true;
    if (DuelVisitor) LeaveDuelBridge();
    ClearCarrierLens();
    WatchCarrier(Shot<3 ? 0 : 1);
    if (Shot==2 || Shot==5) WatchCarrierBridge();
    else
    {
        if (Shot==1 || Shot==4) CycleCarrierMount(1);
        ToggleCarrierTracking();
        if (Shot==6) NextCarrierTarget();
    }
    UE_LOG(LogTemp,Display,TEXT("Carrier view | %.3f | shot %d | side %d | mount %d | contact %d | aboard %d"),
        At,Shot,CarrierSide(),CarrierMount,CarrierContact,int32(DuelVisitor!=nullptr));
}
#endif
