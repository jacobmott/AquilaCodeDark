#include "AquilaFlightPawn.h"
#include "AquilaMemoryRoom.h"
#include "AquilaGameMode.h"
#include "AquilaGunRig.h"
#include "AquilaDuelContact.h"
#include "AquilaConsole.h"
#include "AquilaShipMind.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SCanvas.h"

namespace
{
const TCHAR* WeaponName(EAquilaWeapon W)
{
    return AquilaWeapons::Models[int32(W)].Name;
}

const TCHAR* ArmorName(EAquilaArmor Armor)
{
    const auto Plate = AquilaDefenses::Plate(Armor);
    return Plate ? AquilaDefenses::Models[int32(Plate.GetValue())].Name : TEXT("Bare hull");
}

FString SideTitle(EAquilaHullSide Side)
{
    FString Name=AquilaArmorSections::Name(Side);
    Name[0]=FChar::ToUpper(Name[0]);
    return Name;
}

FString BatterySummary(const FAquilaShipLoadout& Fit)
{
    if (!Fit.Rack) return {};
    const FAquilaTurret* First = nullptr;
    int32 Total = 0;
    bool bMixed = false;
    for (const auto& T : Fit.Rack->Stock)
    {
        if (T.Mount == INDEX_NONE) continue;
        ++Total;
        if (!First) First = &T;
        bMixed |= T.Weapon != First->Weapon || FCString::Strcmp(T.RoundsName(), First->RoundsName()) != 0;
    }
    if (!First) return TEXT("Empty mounts");
    if (bMixed) return FString::Printf(TEXT("%d turrets · Mixed loadout"), Total);
    return FString::Printf(TEXT("%d × %s · %s"), Total, WeaponName(First->Weapon), First->RoundsName());
}

}

void AAquilaFlightPawn::OpenArena(bool Swap,bool ApplyDraft)
{
    auto* G=Game();
    if (G->Session()==EAquilaSession::Simulator && !G->ReturnToMenu()) return;
    const auto Fit=ApplyDraft && G->ArenaDraft ? G->ArenaDraft.GetValue() :
        G->Arena ? G->Arena->Loadout : FAquilaArenaLoadout{};
    G->StartFighterArena(Swap,Fit);
    ResetSessionView();
    WatchArena(INDEX_NONE);
}

bool AAquilaFlightPawn::CompactCarrierStatus() const
{
    if (CarrierCamerasAvailable() && (bMovieNight || Game()->InReplay())) return true;
    return !bCarrierDetails && CarrierSide()!=INDEX_NONE && CarrierCamerasAvailable() &&
        Game()->Campaign.Hull>0. && Game()->Campaign.EnemyHull>0.;
}

const FAquilaShipLoadout* AAquilaFlightPawn::EditingShip() const
{
    auto* G = Game();
    if (!G || !G->bFittingOpen) return nullptr;
    return &G->Campaign.Loadout.ForShip(bFitEnemy);
}

void AAquilaFlightPawn::EditFitting(TFunctionRef<void(FAquilaShipLoadout&)> Edit)
{
    auto* G = Game();
    if (G && G->bFittingOpen && !G->InReplay()) { G->ChangedBattle(); G->Campaign.EditDuelShip(bFitEnemy, Edit); }
}

void AAquilaFlightPawn::EditFittedTurret(TFunctionRef<void(FAquilaTurret&)> Edit)
{
    if (SelectedPart < 0) return;
    EditFitting([this,Edit](FAquilaShipLoadout& Ship) {
        const int32 Item = Ship.Rack->At(SelectedPart);
        if (Item != INDEX_NONE) Edit(Ship.Rack->Stock[Item]);
    });
}

FVector2D AAquilaFlightPawn::FittingPin(int32 Part) const
{
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC || !MountCanvas || !EditingShip()) return FVector2D(-1000);
    const auto* Root = bFitEnemy ? EnemyRoot.Get() : ShipRoot.Get();
    const auto& Layout=AquilaHulls::Layout(bFitEnemy);
    if (Part >= Layout.NumGuns) return FVector2D(-1000);
    const FVector Local=(Part>=0 ? Layout.Guns[Part] : Part==ArmorPart ? Layout.Armor : Layout.Shield).GetLocation();
    FVector2D Pixel;
    int32 Width, Height;
    PC->GetViewportSize(Width, Height);
    if (!Width || !Height || !PC->ProjectWorldLocationToScreen(Root->GetComponentTransform().TransformPosition(Local), Pixel))
        return FVector2D(-1000);
    return Pixel / FVector2D(Width, Height) * FVector2D(MountCanvas->GetCachedGeometry().GetLocalSize());
}

void AAquilaFlightPawn::SelectPart(int32 Part)
{
    auto* Fit = EditingShip();
    if (!Fit || !Fit->Rack) return;
    if (bMoveHere && Part >= 0)
    {
        EditFitting([this,Part](FAquilaShipLoadout& Ship) {
            if (Ship.Rack->Place(Ship.Rack->At(Part), SelectedPart)) bMoveHere = false;
        });
        return;
    }
    bMoveHere = false;
    SelectedPart = Part;
    if (Part < 0) { ClearFiringSelection(); return; }
    bInspectPort = true;
    if (PlacementWeapon)
    {
        EditFitting([this,Part](FAquilaShipLoadout& Ship) {
            if (Ship.Rack->Fit(Part, PlacementWeapon.GetValue()) && PlacementAmmo)
            {
                Ship.Rack->Stock[Ship.Rack->At(Part)].Ammo = PlacementAmmo.GetValue();
                PlacementAmmo.Reset();
            }
        });
    }
}

bool AAquilaFlightPawn::WatchingReceiver() const
{
    const auto* G=Game();
    return WatchedTwinOnGlacier.IsSet() && G && G->Campaign.DuelStats && G->Campaign.DuelStats->TwinAim!=EAquilaTwinAim::Barrel;
}

void AAquilaFlightPawn::WatchTwinDuel(bool bGlacier, bool bShowPassage, EAquilaTwinAim Aim)
{
    auto* G=Game();
    if (!G || G->Session()!=EAquilaSession::Simulator) return;
    FAquilaDuelLoadout Fit;
    auto& Defender=Fit.ForShip(bGlacier);
    Defender.Rack.Emplace().Stock.Add({6,EAquilaWeapon::TwinTurrets});
    const bool bReceiver=Aim!=EAquilaTwinAim::Barrel;
    if (bReceiver) Defender.Rack->Stock.Add({bGlacier ? 16 : 19,EAquilaWeapon::TwinTurrets});
    Defender.Armor=EAquilaArmor::Light;
    auto& Opponent=Fit.ForShip(!bGlacier);
    Opponent.Rack.Emplace().Stock.Add({bGlacier ? 9 : 14,EAquilaWeapon::KineticCannon,EAquilaAmmo::Phase});
    Opponent.Armor=EAquilaArmor::Light;
    Opponent.bReserveCapacitor=true;
    G->StartDuel(Fit);
    bRadioGlacier=bGlacier;
    G->bFastDuel=false;
    auto& C=G->Campaign;
    C.DuelStats->TwinAim=Aim;
    C.Order=EAquilaOrder::Hold;
    // Keep the same fittings in view. Both ships have an open line across these two approaches.
    const FVector Approach = bShowPassage ? FRotator(bGlacier ? -10. : 5., bGlacier ? -20. : 20., 0.).Vector()*38000. :
        FVector(35000.,bGlacier ? -12000. : 12000.,bGlacier ? -9000. : 3500.);
    C.EnemyPosition=C.ShipPosition+Approach;
    C.DuelStats->Axis=(C.EnemyPosition-C.ShipPosition).GetSafeNormal();
    C.DuelStats->Sideways=FVector::CrossProduct(FVector::UpVector,C.DuelStats->Axis).GetSafeNormal();
    ResetSessionView();
    bFitEnemy=bGlacier;
    WatchedTwinOnGlacier=bGlacier;
    bFrameShieldPassage=bShowPassage;
    if (const auto* Gun=C.DuelTwin(bGlacier))
    {
        const FRotator Facing=C.HullFacing(bGlacier);
        const auto Head=FAquilaRigPose::Tracking(C,*Gun,bGlacier).HeadToShip(*Gun,bGlacier,1.);
        const auto Center=bGlacier ? C.EnemyPosition : C.ShipPosition;
        OrbitYaw=(C.EnemyPosition-C.ShipPosition).Rotation().Yaw+(bGlacier ? 51. : 231.);
        OrbitPitch=42.;
        OrbitDistance=bGlacier ? 40. : 52.;
        MinimumOrbitDistance=20.;
        FVector Focus=Head.TransformPosition(FVector(7,0,0));
        if (bReceiver)
        {
            const auto& Neighbor=Defender.Rack->Stock[1];
            const auto Other=FAquilaRigPose::Tracking(C,Neighbor,bGlacier).HeadToShip(Neighbor,bGlacier,1.).GetLocation();
            // Put the two guns side by side above the player's bottom control panel.
            Focus=FMath::Lerp(Head.TransformPosition(AquilaReceiver::PowerAt),Other,.5);
            OrbitYaw=Facing.RotateVector(Other-Head.GetLocation()).Rotation().Yaw-90.;
            OrbitPitch=55.;
            OrbitDistance=FMath::Max(75.,FVector::Distance(Head.GetLocation(),Other)*1.45);
            Focus-=Facing.UnrotateVector(ObserverRotation().RotateVector(FVector::UpVector))*OrbitDistance*.11;
            UE_LOG(LogTemp,Display,TEXT("Aquila receiver duel: %s, %s, neighbor mount %d."),
                bGlacier ? TEXT("Glacier Tongue") : TEXT("Delta Tree"),Aim==EAquilaTwinAim::Power ? TEXT("power") : TEXT("casing"),Neighbor.Mount);
        }
        else if (bShowPassage)
        {
            // Place the observer once. Both the entry ring and the turret fit without following the shot.
            FAquilaCampaign Raised=C;
            Raised.Guns[0].Deployment=Raised.Guns[1].Deployment=1.;
            AquilaDuelContact::AimAtTwin(Raised,bGlacier,Focus);
            const FRotator ShooterFacing=C.HullFacing(!bGlacier);
            const FVector Shooter=bGlacier ? C.ShipPosition : C.EnemyPosition;
            const FVector Tip=ShooterFacing.RotateVector(Raised.MountedMuzzle(Opponent.Rack->Stock[0],!bGlacier));
            const FVector Start=Facing.UnrotateVector((Shooter-Center)*ExteriorScale+Tip);
            AquilaDuelContact::FSurface Entry;
            if (AquilaDuelContact::ShieldEntry(bGlacier,Start,Focus,Entry))
            {
                const FVector Normal=Facing.RotateVector(Entry.Normal);
                const FVector Tangent=FVector::VectorPlaneProject(-ObserverRotation().Vector(),Normal).GetSafeNormal();
                const FRotator View=(-(.84*Tangent+.54*Normal)).Rotation();
                OrbitYaw=View.Yaw;
                OrbitPitch=-View.Pitch;
                OrbitDistance=FMath::Max(140.,FVector::Distance(Entry.Point,Focus)*1.35);
                Focus=FMath::Lerp(Focus,Entry.Point,.47);
            }
        }
        FrameFreeView(Center+Facing.RotateVector(Focus)/ExteriorScale);
        bObserverPlaced=true;
        UpdateCamera();
        UE_LOG(LogTemp,Display,TEXT("Aquila turret duel framed %s, mount %d, at normal speed."),bGlacier ? TEXT("Glacier Tongue") : TEXT("Delta Tree"),Gun->Mount);
    }
}

bool AAquilaFlightPawn::ContinueDuel(TOptional<bool> ResumeGlacier,bool Visit)
{
    auto* G=Game();
    if (!G || !G->NextDuel(ResumeGlacier,Visit)) return false;
    CancelShipSpeech();
    bIntercomOpen=false;
    CaptionLeft=0.;
    ResetSessionView();
    return true;
}

void AAquilaFlightPawn::ReplayDuel()
{
    if (WatchedTwinOnGlacier.IsSet())
        WatchTwinDuel(WatchedTwinOnGlacier.GetValue(),bFrameShieldPassage,Game()->Campaign.DuelStats->TwinAim);
    else if (auto* G=Game())
    {
        G->StartDuel(G->Campaign.Loadout,G->Campaign.DuelStats && G->Campaign.DuelStats->Flight.IsSet());
        ResetSessionView();
    }
}

void AAquilaFlightPawn::ToggleDeltaDrive()
{
    if (Game()->InReplay()) return;
    Game()->ChangedBattle();
    auto& Lab=Game()->Campaign.DuelStats;
    if (Lab && Lab->Flight)
    {
        auto& Drive=Lab->Flight->Drives[0];
        Drive.bPowered=!Drive.bPowered;
        if (!Drive.bPowered) for (double& Output : Drive.Output) Output=0.;
    }
}

void AAquilaFlightPawn::ReleaseDuelHelms()
{
    auto* G=Game();
    if (!G || G->Session()!=EAquilaSession::Simulator || !G->Campaign.DuelStats) return;
    auto& C=G->Campaign;
    if (!C.bBattle || C.Hull<=0. || C.EnemyHull<=0.) G->StartDuel(C.Loadout,true);
    else if (!C.DuelStats->Flight)
    {
        auto& Flight=C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition);
        // Both ships were held in the comparison. Releasing the helm adds no free velocity.
        for (auto& Drive : Flight.Drives) Drive.Velocity=FVector::ZeroVector;
        C.Order=EAquilaOrder::CombatRange;
    }
    G->bFastDuel=false;
    G->bPaused=false;
    ResetSessionView();
    FrameCarrierFlight(EAquilaCameraTarget::Free);
}

void AAquilaFlightPawn::FrameCarrierFlight(EAquilaCameraTarget Target)
{
    const auto& C=Game()->Campaign;
    if (Target==EAquilaCameraTarget::Free)
    {
        const double HalfSpan=FVector::Dist(C.ShipPosition,C.EnemyPosition)*ExteriorScale*.5+AquilaHulls::KeelLength*.75;
        OrbitDistance=(bHideCarrierHud ? 1.10 : 1.32)*HalfSpan/FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView*.5));
        OrbitPitch=21.f;
        OrbitYaw=116.f;
        FVector Focus=(C.ShipPosition+C.EnemyPosition)*.5;
        const FVector Span=C.EnemyPosition-C.ShipPosition;
        if (FMath::Abs(Span.Z)>1.)
        {
            // Fixed turret comparisons start at different heights. Leave the lower screen clear for both helm readouts.
            const double Slope=FMath::Abs(Span.Z)/FMath::Max(Span.Size2D(),1.);
            OrbitDistance*=1.+FMath::Min(.4,1.5*Slope);
            Focus-=ObserverRotation().RotateVector(FVector::UpVector)*(.13*OrbitDistance/ExteriorScale);
        }
        FrameFreeView(Focus);
    }
    else
    {
        const bool bGlacier=Target==EAquilaCameraTarget::Sentinel;
        if ((bGlacier ? C.EnemyHull : C.Hull)<=0.) { FrameCarrierFlight(EAquilaCameraTarget::Free); return; }
        Follow(Target);
        OrbitDistance=1590.;
        OrbitPitch=18.f;
        OrbitYaw=FRotator::NormalizeAxis(C.HullFacing(bGlacier).Yaw+32.);
    }
    bObserverPlaced=true;
    UpdateCamera();
}

void AAquilaFlightPawn::CarrierConsole(FAquilaConsole& C)
{
    namespace D=AquilaDockArt;
    namespace K=AquilaConsoleArt;
    auto* G=Game();
    auto& Duel=G->Campaign;
    const auto& Stats=Duel.DuelStats;
    const bool Archive=G->InReplay();
    const bool Cameras=CarrierCamerasAvailable();
    const bool Compact=CompactCarrierStatus();
    const int32 Watch=CarrierSide();
    const bool Mounted=CarrierMount!=INDEX_NONE;
    // Flight controls and replay controls occupy the same sockets on each rig.
    if (C.Key(3000,-4,-3,D::Return,ReplayRoom ? TEXT("Memory Room  [E]") : Archive ? TEXT("Ship History") : TEXT("Dispatch deck")))
    {
        if (Archive) OpenShipHistory();
        else if (G->ReturnToMenu()) ResetSessionView();
        return;
    }
    if (Cameras && C.Key(3001,-3,-3,K::Film,bMovieNight ? FString(TEXT("Manual cameras  [M]\n"))+MovieNightCaption() :
        FString(TEXT("Movie Night  [M]\nAutomatic cameras")),bMovieNight)) { ToggleMovieNight(); return; }
    if (Cameras && C.Key(3002,-2,-3,D::Orrery,TEXT("Both ships  [1]\nDrag to orbit. H hides instruments."),Watch==INDEX_NONE))
    { StopMovieNight(); WatchCarrier(INDEX_NONE); return; }
    FString Result=G->ReplayFinished() ? TEXT("Watch again") : G->bPaused ? TEXT("Resume") : TEXT("Pause");
    Result+=FString::Printf(TEXT("\n%.1f s"),Duel.BattleTime);
    if (Duel.CoreFailing(false) || Duel.CoreFailing(true))
        Result+=TEXT("\nCore failure in progress");
    else if (Duel.Hull<=0. || Duel.EnemyHull<=0.)
        Result+=Duel.Hull>0. ? TEXT("\nDelta Tree wins") : Duel.EnemyHull>0. ? TEXT("\nGlacier Tongue wins") : TEXT("\nBoth ships lost");
    else if (Duel.bArmorBlocked && Duel.bEnemyArmorBlocked) Result+=TEXT("\nArmor stalemate");
    if (!G->HistoryStatus.IsEmpty()) Result+=TEXT("\n")+G->HistoryStatus;
    if (!G->WingError.IsEmpty()) Result+=TEXT("\n")+G->WingError;
    if (C.Key(3003,0,-3,G->ReplayFinished() ? K::Repeat : G->bPaused ? K::Play : K::Pause,Result,G->bPaused || G->ReplayFinished()))
    {
        if (G->ReplayFinished()) WatchHistory(INDEX_NONE);
        else G->Command(8);
        return;
    }
    if (C.Key(3005,1,-3,K::Fast,G->bFastDuel ? TEXT("8x speed\nReturn to normal") : TEXT("Normal speed\nAccelerate to 8x"),G->bFastDuel))
        G->bFastDuel=!G->bFastDuel;
    if (C.Key(3006,2,-3,K::Repeat,Archive ? TEXT("Restart replay") : TEXT("Replay duel\nKeep both fittings")))
    {
        if (Archive) WatchHistory(INDEX_NONE);
        else ReplayDuel();
        return;
    }

    for (int32 Side=0; Side<2; ++Side)
    {
        const int32 Base=3010+Side*10, X=Side ? 5 : -5;
        const double Hull=Side ? Duel.EnemyHull : Duel.Hull, Shield=Side ? Duel.EnemyShield : Duel.Shield;
        const auto& Fit=Duel.Loadout.ForShip(Side!=0);
        const FString Name=Side ? TEXT("Glacier Tongue") : TEXT("Delta Tree");
        FString Course=FString::Printf(TEXT("%s  [%d]\n%s"),*Name,Side+2,Hull<=0. ? TEXT("Destroyed") : TEXT("Follow ship"));
        FString Belt=FString::Printf(TEXT("%s hull %.1f\n%s"),*Name,Hull,ArmorName(Fit.Armor));
        FString Field=FString::Printf(TEXT("%s shield %.1f"),*Name,Shield);
        if (!Fit.bShield) Field+=TEXT("\nNo emitter");
        else if (Fit.bReserveCapacitor && Stats) Field+=Stats->bReserveSpent[Side] ? TEXT("\nReserve spent") : TEXT("\nReserve ready");
        if (Stats && Stats->Flight)
        {
            const auto& F=*Stats->Flight;
            const auto& Guard=F.Protection[Side];
            const auto& Store=F.Stores[Side];
            Course+=FString::Printf(TEXT("\n%.0f m/s\n%s"),F.Drives[Side].Velocity.Size(),
                F.Drives[Side].bPowered ? *F.Helms[Side].Description() : TEXT("Engines cut"));
            if (Store.CoreFailing())
            {
                const double Remaining=FMath::Max(0.,Store.BreakupAt-Duel.BattleTime);
                const FString Warning=FString::Printf(TEXT("Core failure · %.1f s"),FMath::CeilToInt(Remaining*10.)*.1);
                Course=Name+TEXT("\n")+Warning;
                Belt+=TEXT("\n")+Warning;
            }
            else if (Stats->HelmReports[Side].HullHit.Recent(Duel.BattleTime,3.))
                Belt+=FString::Printf(TEXT("\n%s hull hit"),*SideTitle(Stats->HelmReports[Side].HullHit.Side));
            if (Fit.ReinforcedSide!=EAquilaHullSide::None)
                Belt+=FString::Printf(TEXT("\n%s belt %s"),*SideTitle(Fit.ReinforcedSide),Guard.BeltCondition());
            if (Fit.bReservePlates) Belt+=FString::Printf(TEXT("\n%d spare plates"),Guard.SpareCount-Guard.PlatesUsed);
            if (Duel.BattleTime-Guard.LastPlateAt<5.)
                Belt+=FString::Printf(TEXT("\n%s plate deployed"),AquilaArmorSections::Name(Guard.LastPlateSide));
            if (Fit.bShield && Fit.bShieldRecharger && Hull>0.)
            {
                if (Duel.BattleTime-Guard.LastPulse<1.5) Field+=TEXT("\nShield pulse");
                else if (Shield>=100.) Field+=TEXT("\nRecharger ready");
                // The rate changes under fire. Show stored charge, never an assumed time to full.
                else Field+=FString::Printf(TEXT("\nNext pulse · %d%% charged"),
                    FMath::Clamp(FMath::FloorToInt32(100.*Guard.Charging/Guard.PulseSize),0,99));
            }
            if (Fit.bEchoDecoys) Field+=FString::Printf(TEXT("\n%d decoys"),Store.DecoyCapacity-Store.DecoysUsed);
            if (Duel.BattleTime-Store.LastDecoyHit<3.) Field+=TEXT("\nDecoy drew a seeker");
            if (Fit.bEscort) Course+=TEXT("\n")+Store.Status(Fit.EmbarkedFighters());
        }
        if (C.Key(Base,X,3,D::Hull0+Side+2,Course,Watch==Side) && Cameras && Hull>0.)
        { StopMovieNight(); WatchCarrier(Side); return; }
        C.Key(Base+1,X,2,D::Shield,Field,false,Shield*.01);
        C.Key(Base+2,X,1,Duel.CoreFailing(Side!=0) ? K::Stop : K::Plates,Belt,false,Hull*.01);
        if (Stats && !Compact)
        {
            const auto& Shots=Stats->Shots[Side];
            C.Key(Base+3,X,0,K::Gun,FString::Printf(TEXT("%s\n%s\n%d hits\n%d blocked\n%d intercepted"),
                *Name,*BatterySummary(Fit),Shots.Hits,Shots.Blocked,Shots.Intercepted));
        }
    }
    if (Cameras && Watch!=INDEX_NONE)
    {
        if (C.Key(3030,-5,-1,D::Tower,TEXT("Bridge  [P]\nN switches ships. Tab returns.")))
        { StopMovieNight(); WatchCarrierBridge(); return; }
        if (C.Key(3031,-5,-2,K::Camera,TEXT("Orbit  [O]\nDrag to orbit. Scroll to zoom."),!Mounted))
        { StopMovieNight(); ClearCarrierLens(); return; }
        if (Mounted && C.Key(3032,-5,-3,K::Left,TEXT("Previous turret")))
        { StopMovieNight(); CycleCarrierMount(-1); return; }
        const auto& Rack=Duel.Loadout.ForShip(Watch==1).Rack;
        FString Gun=Mounted ? TEXT("Next turret  [T]") : TEXT("Turret view  [T]");
        if (const auto* F=CarrierGun())
        {
            Gun+=FString::Printf(TEXT("\nMount %02d\n%s"),CarrierMount+1,WeaponName(F->Weapon));
            if (!CarrierGunOnline()) Gun+=TEXT("\nDisabled");
            else if (AquilaHulls::Layout(Watch==1).bRetractable && Duel.Guns[Watch].Deployment<1.)
                Gun+=TEXT("\nRetracted");
            else
            {
                const int32 Item=Rack->At(CarrierMount);
                const double Left=Duel.Guns[Watch].Clock[Item];
                const auto* Sight=Stats ? &Stats->HelmReports[Watch].Guns[CarrierMount] : nullptr;
                if (Sight && Sight->At>=0. && !Sight->bClear && Duel.BattleTime-Sight->At<.15)
                    Gun+=TEXT("\nLine of fire blocked");
                else if (Left>0.) Gun+=FString::Printf(TEXT("\nReload %.1f s"),FMath::CeilToInt(Left*10.)*.1);
                else Gun+=TEXT("\nReload complete");
            }
        }
        if (Rack && Rack->Installed() && C.Key(3033,5,-1,K::Gun,Gun,Mounted))
        { StopMovieNight(); CycleCarrierMount(1); return; }
        const bool Lock=CarrierContact!=INDEX_NONE;
        const bool CanLock=Mounted ? CarrierGunOnline() && CarrierContactLive(0) : FindCarrierTarget(INDEX_NONE)!=INDEX_NONE;
        if ((Lock || CanLock) && C.Key(3034,5,-2,K::Anchor,Lock ? FString(TEXT("Unlock  [L]\n"))+CarrierTargetName() :
            FString(Mounted ? TEXT("Track aim  [L]") : TEXT("Track target  [L]")),Lock))
        { StopMovieNight(); ToggleCarrierTracking(); return; }
        if (!Mounted && Lock && FindCarrierTarget(CarrierContact)!=CarrierContact &&
            C.Key(3035,5,-3,K::Right,TEXT("Next target  [Y]")))
        { StopMovieNight(); NextCarrierTarget(); return; }
        if (!Archive && !bMovieNight && C.Key(3036,-1,-3,K::Chip,bCarrierDetails ? TEXT("Fold controls") : TEXT("More controls"),bCarrierDetails))
        { bCarrierDetails=!bCarrierDetails; return; }
    }
    if (!Archive)
    {
        const bool Speaker=IntercomSpeaker();
        const auto& Mind=G->ShipMinds[int32(Speaker)];
        FString Tip=bIntercomOpen ? TEXT("Fold intercom  [I]") : TEXT("Intercom  [I]");
        Tip+=Speaker ? TEXT("\nGlacier Tongue · ") : TEXT("\nDelta Tree · ");
        Tip+=Mind.MoodName(Speaker);
        if (!Mind.LastLine.IsEmpty()) Tip+=TEXT("\n")+Mind.LastLine;
        if (C.Key(3070,4,3,D::Dish,Tip,bIntercomOpen || CaptionLeft>0.))
        { bIntercomOpen=!bIntercomOpen; return; }
        if (bIntercomOpen)
        {
            if (C.Key(3071,-3,3,K::Eye,TEXT("How are you?  [1]"))) AskShip(EAquilaShipQuestion::Feeling);
            if (C.Key(3072,-2,3,K::Arrow,TEXT("Why turn?  [2]"))) AskShip(EAquilaShipQuestion::Maneuver);
            if (C.Key(3073,-1,3,D::Shield,TEXT("I am here  [3]"))) AskShip(EAquilaShipQuestion::Reassure);
            if (C.Key(3074,1,3,K::Swap,TEXT("Other ship  [J]"))) SwitchIntercom();
            if (C.Key(3075,2,3,D::Tower,TEXT("AI core  [K]"))) { TravelToCore(); return; }
#if PLATFORM_WINDOWS
            if (C.Key(3076,3,3,K::Power,bVoiceOn ? TEXT("Mute voice  [M]") : TEXT("Enable voice  [M]"),bVoiceOn))
                ToggleShipSpeech();
#endif
        }
    }
    if (Archive || Compact) return;
    if (C.Key(3004,3,-3,D::Wrench,TEXT("Configure ship\nFit guns, armor and shields")))
    {
        bMoveHere=false;
        ClearFiringSelection();
        SelectedPart=bFitEnemy ? 14 : 6;
        G->bFittingOpen=true;
        return;
    }
    if (C.Key(3007,4,-3,D::Tower,Duel.Hull<=0 ? TEXT("Replay aboard") : TEXT("Watch from bridge\nN switches ships. Tab returns.")))
    {
        if (Duel.Hull<=0) StartDuelAboard();
        else WatchCarrierBridge();
        return;
    }
    if (C.Key(3008,Watch==INDEX_NONE ? -1 : -4,Watch==INDEX_NONE ? -3 : -2,D::Fighter,TEXT("Fighter Arena\nLeave this duel and start a fighter battle.")))
    { OpenArena(); return; }
    if (FAquilaDuelWing::Recovered(Duel))
    {
        if (C.Key(3040,4,-1,D::Gate,TEXT("Next duel\nSave and service the winning wing."),true)) { ContinueDuel(); return; }
        if (C.Key(3041,4,0,D::Mill,TEXT("Machine shop\nBuild replacement parts."),true)) { ContinueDuel({},true); return; }
    }
    if (Stats && Stats->Flight)
    {
        const bool Powered=Stats->Flight->Drives[0].bPowered;
        if (C.Key(3050,Watch==INDEX_NONE ? -5 : -4,-1,K::Power,Powered ? TEXT("Cut Delta engines\nDrift continues") : TEXT("Restore Delta engines"),Powered))
            ToggleDeltaDrive();
        if (C.Key(3051,Watch==INDEX_NONE ? -5 : -4,Watch==INDEX_NONE ? -2 : 0,D::Tug,TEXT("Engine view\nCycle Delta, Glacier, both")))
        {
            FrameCarrierFlight(CameraTarget==EAquilaCameraTarget::Free ? EAquilaCameraTarget::Resolute :
                CameraTarget==EAquilaCameraTarget::Resolute ? EAquilaCameraTarget::Sentinel : EAquilaCameraTarget::Free);
            return;
        }
        const bool Glacier=CameraTarget==EAquilaCameraTarget::GlacierFighter;
        const bool Delta=CameraTarget==EAquilaCameraTarget::DeltaFighter;
        FString Escort=Glacier ? TEXT("Leave fighter view") : Delta ? TEXT("Watch Glacier fighter") : TEXT("Watch Delta fighter");
        if ((Delta || Glacier) && WatchedFighter>=0 && WatchedFighter<FAquilaCarrierStores::MaxFighters)
        {
            const auto& F=Stats->Flight->Stores[int32(Glacier)].Fighters[WatchedFighter];
            Escort+=FString::Printf(TEXT("\n%s · Fighter %d"),Glacier ? TEXT("Glacier") : TEXT("Delta"),WatchedFighter+1);
            if (F.Flying())
            {
                Escort+=FString::Printf(TEXT("\n%.0f shield · %.0f hull\n%d rounds · %d missiles"),
                    F.Shield,F.Hull,F.ShotsLeft,F.SeekersLeft);
                if (F.CoverTarget!=INDEX_NONE) Escort+=FString::Printf(TEXT("\nEngaging fighter %d"),F.CoverTarget+1);
            }
            else if (F.Leg==EAquilaEscortLeg::Destroyed) Escort+=TEXT("\nFighter lost");
        }
        if (C.Key(3052,Watch==INDEX_NONE ? 5 : 4,-2,D::Fighter,Escort,Glacier || Delta))
        {
            if (Glacier) FrameCarrierFlight(EAquilaCameraTarget::Free);
            else WatchEscort(Delta);
            return;
        }
        const int32 Count=Duel.Loadout.ForShip(Glacier).EmbarkedFighters();
        if ((Delta || Glacier) && Count>1 && C.Key(3053,-4,1,K::Right,FString::Printf(TEXT("Next fighter\nWatching %d"),WatchedFighter+1)))
            WatchEscort(Glacier,(WatchedFighter+1)%Count);
    }
    if (WatchedTwinOnGlacier)
    {
        if (C.Key(3060,-5,-1,K::Play,TEXT("Release both helms\nContinue the fight in motion"))) { ReleaseDuelHelms(); return; }
        if (WatchingReceiver())
        {
            const bool Power=Stats->TwinAim==EAquilaTwinAim::Power;
            if (C.Key(3061,5,-1,K::Power,Power ? TEXT("Watch casing hit") : TEXT("Watch power hit"),Power))
            { WatchTwinDuel(*WatchedTwinOnGlacier,false,Power ? EAquilaTwinAim::Casing : EAquilaTwinAim::Power); return; }
            if (C.Key(3062,5,-2,K::Swap,*WatchedTwinOnGlacier ? TEXT("Watch Delta Tree") : TEXT("Watch Glacier Tongue")))
                WatchTwinDuel(!*WatchedTwinOnGlacier,false,Stats->TwinAim);
        }
    }
}
