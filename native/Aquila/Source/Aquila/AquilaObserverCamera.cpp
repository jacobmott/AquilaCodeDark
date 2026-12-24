#include "AquilaFlightPawn.h"
#include "AquilaCrewArt.h"
#include "AquilaGameMode.h"
#include "AquilaInspection.h"
#include "AquilaTune.h"
#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

FRotator AAquilaFlightPawn::ObserverRotation() const
{
    return FRotator(-OrbitPitch, OrbitYaw, 0);
}

void AAquilaFlightPawn::FrameFreeView(FVector Point)
{
    ClearCarrierLens();
    CameraTarget = EAquilaCameraTarget::Free;
    ObserverOrigin = Point - ObserverRotation().Vector() * (OrbitDistance / ExteriorScale);
}

void AAquilaFlightPawn::Follow(EAquilaCameraTarget Target)
{
    if (bBridge || !Game()) return;
    const auto& C = Game()->Campaign;
    if (Target == EAquilaCameraTarget::Sentinel && (!C.bBattle || !C.HullPresent(true))) return;
    ClearCarrierLens();
    if (CarrierCamerasAvailable()) OrbitDistance=FMath::Max(OrbitDistance,MinimumOrbitDistance);
    CameraTarget = Target;
    if (Game()->Session() == EAquilaSession::Simulator && !Game()->bFittingOpen)
        bFitEnemy = Target == EAquilaCameraTarget::Sentinel;
    ObserverOrigin = Target == EAquilaCameraTarget::Resolute ? C.ShipPosition : C.EnemyPosition;
}

void AAquilaFlightPawn::ReleaseFollow()
{
    if (CameraTarget == EAquilaCameraTarget::Free) return;
    const bool Escort=CameraTarget==EAquilaCameraTarget::DeltaFighter || CameraTarget==EAquilaCameraTarget::GlacierFighter;
    if (CarrierMount!=INDEX_NONE || CarrierContact!=INDEX_NONE || (Escort && PreviousEscortEye.IsSet()))
    {
        // A hull can shorten the escort orbit. Start free flight at the actual
        // swept eye and bearing, never the point behind the blocking plate.
        ObserverOrigin+=Camera->GetRelativeLocation()/ExteriorScale;
        OrbitYaw=Camera->GetRelativeRotation().Yaw;
        OrbitPitch=-Camera->GetRelativeRotation().Pitch;
        CameraTarget=EAquilaCameraTarget::Free;
        PreviousEscortEye.Reset();
        ClearCarrierLens();
    }
    else FrameFreeView(ObserverOrigin);
    bTouchRotate = false;
}

void AAquilaFlightPawn::MoveObserver(FVector WorldDirection, double RenderDistance)
{
    if (WorldDirection.IsNearlyZero() || RenderDistance == 0) return;
    StopMovieNight();
    ReleaseFollow();
    ObserverOrigin += WorldDirection * (RenderDistance / ExteriorScale);
}

void AAquilaFlightPawn::PanByPixels(FVector2D Delta)
{
    auto* PC = Cast<APlayerController>(GetController());
    int32 Width = 0, Height = 0;
    if (PC) PC->GetViewportSize(Width, Height);
    if (Width <= 0) return;
    const double Span = 2.0 * OrbitDistance * FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView * 0.5));
    const FRotator Heading(0, ObserverRotation().Yaw, 0);
    MoveObserver(Heading.RotateVector(FVector(Delta.Y, -Delta.X, 0)), Span / Width);
}

void AAquilaFlightPawn::ZoomObserver(float Steps)
{
    if (Game() && Game()->Servicing) return;
    StopMovieNight();
    if (bBridge || CarrierMount!=INDEX_NONE) return;
    const double PreviousDistance = OrbitDistance;
    const bool Escort=CameraTarget==EAquilaCameraTarget::DeltaFighter || CameraTarget==EAquilaCameraTarget::GlacierFighter;
    OrbitDistance = FMath::Clamp(OrbitDistance * FMath::Pow(0.8, double(Steps)), Escort ? 28. : MinimumOrbitDistance, 120000.);
    if (CameraTarget == EAquilaCameraTarget::Free)
        ObserverOrigin += ObserverRotation().Vector() * ((PreviousDistance - OrbitDistance) / ExteriorScale);
}

void AAquilaFlightPawn::DragDesktopCamera(FVector2D Delta, FKey Button)
{
    if (Game() && Game()->Servicing) return;
    StopMovieNight();
    if (CarrierMount!=INDEX_NONE && Button!=EKeys::MiddleMouseButton) return;
    if (CarrierContact!=INDEX_NONE && Button!=EKeys::MiddleMouseButton)
    {
        const auto FromEye=(-Camera->GetRelativeLocation()).Rotation();
        OrbitYaw=FromEye.Yaw;
        OrbitPitch=-FromEye.Pitch;
        ClearCarrierLens();
    }
    if (Button == EKeys::MiddleMouseButton)
    {
        if (!bBridge) PanByPixels(Delta);
        return;
    }
    if (bBridge)
    {
        BridgeYaw = FRotator::NormalizeAxis(BridgeYaw + Delta.X * 0.375);
        BridgePitch = FMath::Clamp(BridgePitch - float(Delta.Y) * 0.3f, -60.f, 60.f);
    }
    else
    {
        OrbitYaw = FRotator::NormalizeAxis(OrbitYaw + Delta.X * 0.375);
        OrbitPitch = FMath::Clamp(OrbitPitch + float(Delta.Y) * 0.3f, -60.f, 82.f);
    }
}

void AAquilaFlightPawn::PickShip(FVector2D ViewUV)
{
    if (ConsolePick(ViewUV) || (Game() && (Game()->bFittingOpen || Game()->Servicing))) return;
    StopMovieNight();
    auto* PC = Cast<APlayerController>(GetController());
    if (bBridge || !PC) return;
    int32 Width, Height;
    PC->GetViewportSize(Width, Height);
    FVector Start, Direction;
    if (!PC->DeprojectScreenPositionToWorld(ViewUV.X * Width, ViewUV.Y * Height, Start, Direction)) return;
    // Hulls overlap this query. A planet blocks it. Hidden hulls cannot win a pick.
    TArray<FHitResult> Hits;
    GetWorld()->LineTraceMultiByChannel(Hits, Start, Start + Direction * 2.e7, ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(PickShip),true));
    for (const FHitResult& Hit : Hits)
    {
        const auto* Part = Hit.GetComponent();
        if (!Part || !Part->IsVisible()) continue;
        if (Part->GetAttachParent() == ShipRoot) { Follow(EAquilaCameraTarget::Resolute); return; }
        if (Part->GetAttachParent() == EnemyRoot) { Follow(EAquilaCameraTarget::Sentinel); return; }
    }
    ReleaseFollow();
}

void AAquilaFlightPawn::UpdateCamera()
{
    const auto& C = Game()->Campaign;
    CarrierNear=-1.f;
    CarrierMarker=FVector::ZeroVector;
    if (Game()->bFittingOpen)
    {
        ClearCarrierLens();
        const FVector Center = ((bFitEnemy ? C.EnemyPosition : C.ShipPosition) - ObserverOrigin) * ExteriorScale;
        const FRotator View(-86,C.HullFacing(bFitEnemy).Yaw-90.,0.);
        int32 Width = 0, Height = 0;
        if (const auto* PC = Cast<APlayerController>(GetController())) PC->GetViewportSize(Width, Height);
        // Keep space beside the hull for the four choices on narrower Windows displays.
        const double AspectMargin = Width > 0 ? FMath::Max(1., (16./9.) * Height / Width) : 1.;
        const double Distance = 1240. * AspectMargin / FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView * .5));
        Camera->SetRelativeLocationAndRotation(Center - View.Vector() * Distance, View);
        return;
    }
    if (CameraTarget == EAquilaCameraTarget::Resolute) ObserverOrigin = C.ShipPosition;
    if (CameraTarget == EAquilaCameraTarget::Sentinel)
    {
        if (C.bBattle && C.HullPresent(true)) ObserverOrigin = C.EnemyPosition;
        else ReleaseFollow();
    }
    if ((CarrierMount!=INDEX_NONE || CarrierContact!=INDEX_NONE) && FrameCarrierCamera(C)) return;
    if (!bBridge && (CameraTarget==EAquilaCameraTarget::DeltaFighter || CameraTarget==EAquilaCameraTarget::GlacierFighter))
    {
        if (!C.DuelStats || !C.DuelStats->Flight) ReleaseFollow();
        else
        {
            const bool Glacier=CameraTarget==EAquilaCameraTarget::GlacierFighter;
            const auto& Fighter=C.DuelStats->Flight->Stores[int32(Glacier)].Fighters[WatchedFighter];
#if WITH_DEV_AUTOMATION_TESTS
            // Follow an actual sortie in the isolated review. Never steer, pause or fire on its behalf.
            if (CrewFilmSide==int32(Glacier) && (Fighter.Leg==EAquilaEscortLeg::Outbound || Fighter.Leg==EAquilaEscortLeg::OnStation))
            {
                const double Unit=FAquilaCarrierStores::FighterMetre(Glacier)*ExteriorScale;
                if (CrewFilmStart<0.)
                {
                    CrewFilmStart=C.BattleTime;
                    UE_LOG(LogTemp,Display,TEXT("Crew flight | %s | time %.2f | scale %.3f"),
                        Glacier ? TEXT("Glacier") : TEXT("Delta"),CrewFilmStart,Unit);
                }
                const double Age=C.BattleTime-CrewFilmStart;
                const double Near=FMath::SmoothStep(0.,4.,Age)*(1.-FMath::SmoothStep(7.,11.,Age));
                const double Angle=FMath::DegreesToRadians(32.+FMath::Min(Age,15.)*7.);
                const FVector Aim=AquilaCrewArt::Optic(Glacier)*Near;
                const FVector Offset=FVector(FMath::Cos(Angle),-FMath::Sin(Angle),.38+.08*Near).GetSafeNormal();
                const double Width=FMath::Lerp(64.,10.,Near)*Unit;
                const double Radius=FMath::Max(Width*1.55,15.+30.*Unit);
                const FQuat Facing=FRotationMatrix::MakeFromXZ(-Offset,FVector::UpVector).ToQuat();
                ObserverOrigin=Fighter.Position;
                Camera->SetFieldOfView(float(FMath::RadiansToDegrees(2.*FMath::Atan(.5*Width/Radius))));
                Camera->SetRelativeLocationAndRotation(Fighter.Attitude.RotateVector(Aim*Unit+Offset*Radius),Fighter.Attitude*Facing);
                return;
            }
#endif
            const FVector Gate=FAquilaCarrierStores::BayPoint(C,Glacier,{0,30,10});
            const FVector Out=(Gate-FAquilaCarrierStores::BayPoint(C,Glacier,{0,0,10})).GetSafeNormal();
            // Keep the observation point at the open door while the craft is still inside.
            ObserverOrigin=Fighter.Leg==EAquilaEscortLeg::Berthed || Fighter.Leg==EAquilaEscortLeg::Vacant ? Gate : Fighter.Position;
            if (Fighter.Leg==EAquilaEscortLeg::Launching || (Fighter.Leg==EAquilaEscortLeg::Returning && Fighter.LandingAt>=0.))
                ObserverOrigin+=Out*FMath::Max(0.,(Gate-ObserverOrigin).Dot(Out));
            const FRotator Look=ObserverRotation();
            FVector CameraEye=ObserverOrigin-Look.Vector()*(OrbitDistance/ExteriorScale);
            // Sweep the eye's own path. An obstacle between the fighter and a distant eye leaves its zoom alone.
            if (PreviousEscortEye)
            {
                const FVector Start=*PreviousEscortEye;
                double Travel=1.;
                const FCollisionQueryParams Query(SCENE_QUERY_STAT(EscortOrbit),true);
                for (int32 Side=0;Side<2;++Side)
                {
                    if (!C.HullPresent(Side!=0)) continue;
                    const FVector Center=Side ? C.EnemyPosition : C.ShipPosition;
                    const FQuat Facing=C.HullFacing(Side!=0).Quaternion();
                    const FTransform WorldFromShip=(Side ? EnemyRoot : ShipRoot)->GetComponentTransform();
                    auto ToWorld=[&](FVector P) { return WorldFromShip.TransformPosition(Facing.UnrotateVector((P-Center)*ExteriorScale)); };
                    const FVector A=ToWorld(Start), B=ToWorld(CameraEye);
                    FHitResult Hit;
                    if (!A.Equals(B) && HullBodies[Side]->LineTraceComponent(Hit,A,B,Query))
                        Travel=FMath::Min(Travel,FMath::Max(0.,double(Hit.Time)-12./FVector::Distance(A,B)));
                }
                CameraEye=FMath::Lerp(Start,CameraEye,Travel);
            }
            PreviousEscortEye=CameraEye;
            FVector ToFighter=ObserverOrigin-CameraEye;
            const double Lead=AquilaTune::Get(AquilaTune::MoveEscortLead)/100.;
            if (Lead>0. && !bMovieNight && !AquilaInspection::ReducedMotion() && Fighter.bExposed &&
                Fighter.Leg!=EAquilaEscortLeg::Launching && Fighter.LandingAt<0.)
            {
                // Shift only the aim, never the swept eye, orbit pivot or ship.
                // The flight model limits turn rate. Keep its heading continuous
                // through head-on passes by projecting after scaling velocity.
                const FVector Course=Fighter.Velocity.GetClampedToMaxSize(900.)/900.;
                const double Span=ToFighter.Size()*FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView*.5));
                ToFighter+=FVector::VectorPlaneProject(Course,ToFighter.GetSafeNormal())*(Span*Lead);
            }
            Camera->SetRelativeLocationAndRotation((CameraEye-ObserverOrigin)*ExteriorScale,ToFighter.Rotation());
            return;
        }
    }
    if (bBridge)
    {
        Camera->SetRelativeLocationAndRotation(Eye, FRotator(BridgePitch, BridgeYaw, 0));
        return;
    }
    const FRotator Rotation = ObserverRotation();
    const FVector Offset = CameraTarget == EAquilaCameraTarget::Free ? FVector::ZeroVector : -Rotation.Vector() * OrbitDistance;
    Camera->SetRelativeLocationAndRotation(Offset, Rotation);
}

void AAquilaFlightPawn::WatchEscort(bool Glacier,int32 Berth)
{
    const auto& C=Game()->Campaign;
    if (!C.DuelStats || !C.DuelStats->Flight) return;
    ClearCarrierLens();
    const int32 Size=C.Loadout.ForShip(Glacier).EmbarkedFighters();
    const auto& Store=C.DuelStats->Flight->Stores[int32(Glacier)];
    WatchedFighter=FMath::Clamp(Berth,0,FAquilaCarrierStores::MaxFighters-1);
    for (int32 K=0; K<Size; ++K)
    {
        const int32 I=(WatchedFighter+K)%Size;
        if (Store.Fighters[I].Leg!=EAquilaEscortLeg::Vacant) { WatchedFighter=I; break; }
    }
    const FVector Gate=FAquilaCarrierStores::BayPoint(C,Glacier,{0,0,10});
    const FVector Outside=FAquilaCarrierStores::BayPoint(C,Glacier,{38,100,40});
    const FRotator Look=(Gate-Outside).Rotation();
    OrbitYaw=Look.Yaw;
    OrbitPitch=-Look.Pitch;
    OrbitDistance=FMath::Max(75.,FVector::Dist(Gate,Outside)*ExteriorScale);
    PreviousEscortEye.Reset();
    CameraTarget=Glacier ? EAquilaCameraTarget::GlacierFighter : EAquilaCameraTarget::DeltaFighter;
    bObserverPlaced=true;
    UpdateCamera();
}

void AAquilaFlightPawn::BeginCameraTouch(ETouchIndex::Type Finger, FVector Position)
{
    if (!bTouchLayout) return;
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC) return;
    if (Finger == ETouchIndex::Touch2)
    {
        bTouching = false;
        float X, Y;
        bool bFirstDown;
        PC->GetInputTouchState(ETouchIndex::Touch1, X, Y, bFirstDown);
        if (bFirstDown && !bCommandsVisible) ToggleCommands();
        return;
    }
    if (Finger != ETouchIndex::Touch1) return;
    TouchStart = LastTouch = FVector2D(Position.X, Position.Y);
    bTouching = false;
    bTouchDragged = false;
    if (bCommandsVisible && Overlay)
    {
        int32 Width, Height;
        PC->GetViewportSize(Width, Height);
        if (Width <= 0 || Height <= 0) return;
        const FGeometry& Geometry = Overlay->GetCachedGeometry();
        const FVector2D Point = Geometry.LocalToAbsolute(TouchStart / FVector2D(Width, Height) * Geometry.GetLocalSize());
        for (const auto& Region : TouchUIRegions)
            if (Region->GetVisibility().IsVisible() && Region->GetCachedGeometry().IsUnderLocation(Point)) return;
    }
    bTouching = true;
}

void AAquilaFlightPawn::EndCameraTouch(ETouchIndex::Type Finger, FVector Position)
{
    if (Finger != ETouchIndex::Touch1 || !bTouching) return;
    bTouching = false;
    const FVector2D Point(Position.X, Position.Y);
    if (bTouchDragged || FVector2D::Distance(TouchStart, Point) >= 8 || bBridge) return;
    int32 Width, Height;
    CastChecked<APlayerController>(GetController())->GetViewportSize(Width, Height);
    if (Width > 0 && Height > 0) PickShip(Point / FVector2D(Width, Height));
}

void AAquilaFlightPawn::UpdateTouchCamera(APlayerController* PC)
{
    if (!bTouching) return;
    float X, Y;
    bool bPressed;
    PC->GetInputTouchState(ETouchIndex::Touch1, X, Y, bPressed);
    if (!bPressed) { bTouching = false; return; }
    const FVector2D Point(X, Y);
    if (!bTouchDragged && FVector2D::Distance(Point, TouchStart) < 8) return;
    bTouchDragged = true;
    const FVector2D Delta = Point - LastTouch;
    LastTouch = Point;
    if (!bBridge && CameraTarget == EAquilaCameraTarget::Free && !bTouchRotate) PanByPixels(Delta);
    else DragDesktopCamera(Delta * 0.55, EKeys::RightMouseButton);
}
