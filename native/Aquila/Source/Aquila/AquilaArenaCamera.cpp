#include "AquilaFlightPawn.h"
#include "AquilaAtlas.h"
#include "AquilaCrewArt.h"
#include "AquilaGameMode.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"

// The arena renders in miniature. Scope the near plane to this pawn's current
// shot so the cockpit stays visible without changing the engine or other views.
void AAquilaFlightPawn::CalcCamera(float DeltaTime,FMinimalViewInfo& View)
{
    Super::CalcCamera(DeltaTime,View);
    if (OnDispatchDeck()) { Lobby->CameraView(View); return; }
    if (bCharting) { Atlas->CameraView(View); return; }
    View.PerspectiveNearClipPlane=CarrierNear>0.f ? CarrierNear : ArenaNear;
}

bool AAquilaFlightPawn::HasArenaMount(int32 Slot) const
{
    return ArenaView!=INDEX_NONE && Slot>=0 && Slot<FAquilaArenaFit::Slots && Game() && Game()->Arena &&
        Game()->Arena->Loadout.Side[ArenaView].Mount[Slot]!=EAquilaArenaTurret::Empty;
}

void AAquilaFlightPawn::WatchArena(int32 Side)
{
    const bool Start=ArenaView==INDEX_NONE;
    if (Side!=ArenaView)
    {
        ArenaTrackBasis.Reset();
        ArenaTarget=INDEX_NONE;
    }
    ArenaView=Side;
    if (Start || Side==INDEX_NONE || (ArenaSlot!=INDEX_NONE && !HasArenaMount(ArenaSlot)))
        SetArenaOrbit(false);
}

void AAquilaFlightPawn::SetArenaOrbit(bool Below)
{
    ClearArenaTracking();
    // Preserve the original two inspection angles as shortcuts into the free orbit.
    ArenaLens=EAquilaArenaLens::Orbit;
    ArenaSlot=INDEX_NONE;
    const FVector ToCenter=Below ? FVector(-35.,39.,51.) : FVector(58.,11.,-66.);
    ArenaLook=ToCenter.Rotation();
    ArenaRadius=ToCenter.Size();
}

void AAquilaFlightPawn::SelectArenaLens(EAquilaArenaLens Lens,int32 Slot)
{
    if (ArenaView==INDEX_NONE || (Lens==EAquilaArenaLens::Turret && !HasArenaMount(Slot))) return;
    if (Lens==EAquilaArenaLens::Pilot) ClearArenaTracking();
    ArenaTrackBasis.Reset();
    ArenaTarget=INDEX_NONE;
    ArenaLens=Lens;
    ArenaSlot=Lens==EAquilaArenaLens::Turret ? Slot : INDEX_NONE;
    ArenaLook=FRotator(Lens==EAquilaArenaLens::Pilot ? -11. : -16.,0.,0.);
    ArenaRadius=78.;
}

void AAquilaFlightPawn::ClearArenaTracking()
{
    bArenaTracking=false;
    ArenaTarget=INDEX_NONE;
    ArenaMarker=FVector::ZeroVector;
    ArenaTrackBasis.Reset();
}

void AAquilaFlightPawn::ToggleArenaTracking()
{
    if (bArenaTracking) { ClearArenaTracking(); return; }
    const auto* G=Game();
    if (!G || !G->Arena || G->ArenaDraft || ArenaView==INDEX_NONE || ArenaLens==EAquilaArenaLens::Pilot ||
        !G->Arena->Engaged()) return;
    if (ArenaLens==EAquilaArenaLens::Turret &&
        (!HasArenaMount(ArenaSlot) || !G->Arena->Mounts[ArenaView][ArenaSlot].Online())) return;
    bArenaTracking=true;
    NextArenaTarget();
}

void AAquilaFlightPawn::NextArenaTarget()
{
    if (!bArenaTracking || ArenaView==INDEX_NONE || !Game() || !Game()->Arena || Game()->ArenaDraft) return;
    ArenaTarget=Game()->Arena->NextSpectatorTarget(ArenaView,ArenaSlot,ArenaTarget);
}

FString AAquilaFlightPawn::ArenaTargetName() const
{
    if (ArenaTarget==INDEX_NONE) return {};
    const TCHAR* Name=ArenaView==0 ? TEXT("Glacier") : TEXT("Delta");
    return ArenaTarget==0 ? FString(Name) : FString::Printf(TEXT("%s %d"),Name,ArenaTarget+1);
}

void AAquilaFlightPawn::DragArenaCamera(FVector2D Delta,FKey)
{
    StopMovieNight();
    if (ArenaView==INDEX_NONE || Game()->ArenaDraft || ArenaLens==EAquilaArenaLens::Turret) return;
    if (bArenaTracking) ClearArenaTracking();
    const bool Pilot=ArenaLens==EAquilaArenaLens::Pilot;
    const double Yaw=ArenaLook.Yaw+Delta.X*.31;
    ArenaLook.Yaw=Pilot ? FMath::Clamp(Yaw,-125.,125.) : FRotator::NormalizeAxis(Yaw);
    ArenaLook.Pitch=FMath::Clamp(ArenaLook.Pitch-Delta.Y*.26,Pilot ? -65. : -89.,Pilot ? 80. : 89.);
}

void AAquilaFlightPawn::ZoomArenaCamera(float Steps)
{
    StopMovieNight();
    if (ArenaView!=INDEX_NONE && !Game()->ArenaDraft && ArenaLens==EAquilaArenaLens::Orbit)
        ArenaRadius=FMath::Clamp(ArenaRadius*FMath::Pow(.82,double(Steps)),36.,3000.);
}

void AAquilaFlightPawn::ReadArenaCamera(APlayerController& PC)
{
    if (PC.WasInputKeyJustPressed(EKeys::One)) WatchArena(INDEX_NONE);
    if (PC.WasInputKeyJustPressed(EKeys::Two)) WatchArena(0);
    if (PC.WasInputKeyJustPressed(EKeys::Three)) WatchArena(1);
    if (ArenaView==INDEX_NONE) return;
    if (PC.WasInputKeyJustPressed(EKeys::P)) SelectArenaLens(EAquilaArenaLens::Pilot);
    if (PC.WasInputKeyJustPressed(EKeys::O)) SelectArenaLens(EAquilaArenaLens::Orbit);
    if (PC.WasInputKeyJustPressed(EKeys::L)) ToggleArenaTracking();
    if (ArenaLens==EAquilaArenaLens::Orbit && PC.WasInputKeyJustPressed(EKeys::Tab)) NextArenaTarget();
    if (PC.WasInputKeyJustPressed(EKeys::T))
        for (int32 N=1; N<=FAquilaArenaFit::Slots; ++N)
        {
            const int32 Slot=(ArenaSlot+N)%FAquilaArenaFit::Slots;
            if (HasArenaMount(Slot)) { SelectArenaLens(EAquilaArenaLens::Turret,Slot); break; }
        }
}

#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
// A timed spectator reel for offscreen capture. Only camera state changes.
void AAquilaFlightPawn::SampleArenaCameras(double At)
{
    if (bFilmArenaTracking)
    {
        const int32 Side=At<9. || At>=21. ? 0 : 1;
        const int32 Slot=At>=21. ? 1 : (At>=6. && At<9.) || At>=16. ? 0 : INDEX_NONE;
        if (Side!=ArenaView || Slot!=ArenaSlot)
        {
            WatchArena(Side);
            SelectArenaLens(Slot==INDEX_NONE ? EAquilaArenaLens::Orbit : EAquilaArenaLens::Turret,Slot);
            if (!bArenaTracking) ToggleArenaTracking();
            UE_LOG(LogTemp,Display,TEXT("Arena camera | %.3f | side %d | lens %d | slot %d"),At,Side,int32(ArenaLens),Slot);
        }
        return;
    }
    const int32 Side=At<3. || (At>=8. && At<12.) || (At>=21. && At<25.) ? 0 : 1;
    const int32 Slot=At>=8. && At<12. ? 0 : At>=17. && At<21. ? 0 : At>=21. && At<25. ? 1 : INDEX_NONE;
    const auto Lens=Slot!=INDEX_NONE ? EAquilaArenaLens::Turret :
        (At<3. || (At>=12. && At<17.)) ? EAquilaArenaLens::Pilot : EAquilaArenaLens::Orbit;
    if (Side!=ArenaView || ArenaLens!=Lens || ArenaSlot!=Slot)
    {
        WatchArena(Side);
        SelectArenaLens(Lens,Slot);
        UE_LOG(LogTemp,Display,TEXT("Arena camera | %.3f | side %d | lens %d | slot %d"),At,Side,int32(Lens),Slot);
    }
    if (Lens==EAquilaArenaLens::Pilot && Side)
    {
        const double Turn=FMath::SmoothStep(12.5,14.3,At)-FMath::SmoothStep(14.3,16.5,At);
        ArenaLook=FRotator(-11.-16.*Turn,72.*Turn,0.);
    }
    if (Lens==EAquilaArenaLens::Orbit)
    {
        const double Turn=At<8. ? FMath::SmoothStep(3.,8.,At) : FMath::SmoothStep(25.,29.,At);
        ArenaLook=FRotator(-16.-20.*Turn,(At<8. ? 145. : -98.)*Turn,0.);
        ArenaRadius=At<8. ? 78.+115.*Turn : 140.-66.*Turn;
    }
}
#endif

void AAquilaFlightPawn::FrameArena()
{
    const auto& Arena=Game()->Arena.GetValue();
    const auto& Delta=Arena.Pilot(0);
    const auto& Glacier=Arena.Pilot(1);
    int32 Width=0, Height=0;
    if (auto* PC=Cast<APlayerController>(GetController())) PC->GetViewportSize(Width,Height);
    const double Aspect=Height>0 ? double(Width)/Height : 16./9.;
#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
    if (bFilmArenaCameras && Game()->bArenaReady) SampleArenaCameras(Arena.Time);
#endif
    ArenaNear=-1.f;
    ArenaMarker=FVector::ZeroVector;
    if (Game()->ArenaDraft)
    {
        // An empty sector behind the two physical fitting cradles. The fight
        // waits at its actual location, including the previous spectator lens.
        ObserverOrigin=(Delta.Position+Glacier.Position)*.5;
        Camera->SetFieldOfView(65.f);
        // Face the same key light used by the observer. Looking straight
        // up silhouettes the pilot and makes every engraving unreadable.
        const FRotator Bench(-32.,-52.,0.);
        Camera->SetRelativeLocationAndRotation(Bench.Vector()*42000.,Bench);
        return;
    }
    if (ArenaView!=INDEX_NONE && Game()->bArenaReady)
    {
        const auto& F=Arena.Pilot(ArenaView);
        ObserverOrigin=F.Position;
        const double Unit=FAquilaCarrierStores::FighterMetre(ArenaView!=0)*ExteriorScale;
        // The seat and fittings disappear at breakup. Stay with the wreck from outside.
        if (!F.Flying() && ArenaLens!=EAquilaArenaLens::Orbit) SetArenaOrbit(false);
        if (bArenaTracking && (!Arena.Engaged() || (ArenaLens==EAquilaArenaLens::Turret &&
            (!HasArenaMount(ArenaSlot) || !Arena.Mounts[ArenaView][ArenaSlot].Online()))))
            ClearArenaTracking();
        if (bArenaTracking)
        {
            const auto Choices=Arena.SpectatorTargets(ArenaView,ArenaSlot);
            if (!Choices.Contains(ArenaTarget)) ArenaTarget=Choices.IsEmpty() ? INDEX_NONE : Choices[0];
        }
        const bool Tracking=ArenaTarget!=INDEX_NONE && bArenaTracking;
        const FVector ToTarget=Tracking ?
            (Arena.Wings[1-ArenaView].Fighters[ArenaTarget].Position-F.Position)*(ExteriorScale/Unit) : FVector::ZeroVector;
        const FVector LocalTarget=F.Attitude.UnrotateVector(ToTarget);
        FVector LocalEye;
        FQuat Facing;
        float Fov=65.f;
        if (ArenaLens==EAquilaArenaLens::Pilot)
        {
            LocalEye=AquilaCrewArt::Optic(ArenaView!=0);
            Facing=ArenaLook.Quaternion();
            // Clear the optic housing while keeping the arms, console and canopy in view.
            ArenaNear=float(.208*Unit);
            Fov=106.f;
        }
        else if (ArenaLens==EAquilaArenaLens::Turret && HasArenaMount(ArenaSlot))
        {
            const auto& Mount=Arena.Mounts[ArenaView][ArenaSlot];
            const FVector Up=ArenaSlot==2 ? -FVector::UpVector : FVector::UpVector;
            const FVector Center=Mount.Base+Up*.85;
            const FQuat Aim=FRotationMatrix::MakeFromXZ(Mount.Aim,Up).ToQuat();
            // Ride above the carriage. Shorten the arm at high elevations to stay clear of the deck.
            const double Elevation=FMath::Max(0.,Mount.Aim | Up);
            const double Shoulder=ArenaSlot==1 ? 2.1 : -2.1;
            LocalEye=Center+Aim.GetAxisZ()*2.5+Aim.GetAxisY()*Shoulder-Mount.Aim*(4.6-4.6*Elevation);
            Facing=FRotationMatrix::MakeFromXZ(Center+Mount.Aim*12.-LocalEye,Aim.GetAxisZ()).ToQuat();
            ArenaNear=float(.12*Unit);
            Fov=88.f;
            if (bArenaTracking)
            {
                // Follow the moving mount even in a gap between contacts. The camera
                // has its own sight line from beside the housing, independent of firing.
                // Keep the flash to one side of the sight line while the mount is in frame.
                LocalEye=Center+Aim.GetAxisZ()*1.65+Aim.GetAxisY()*Shoulder*1.5-Mount.Aim*(5.45-5.45*Elevation);
                const FVector Look=Tracking ? LocalTarget-LocalEye : Mount.Aim;
                Facing=FRotationMatrix::MakeFromXZ(Look,Aim.GetAxisZ()).ToQuat();
                Fov=68.f;
            }
        }
        else
        {
            const double Radius=FMath::Clamp(ArenaRadius*FMath::Max(1.,Aspect*9./16.),36.,3000.);
            Facing=ArenaLook.Quaternion();
            LocalEye=FVector(-3.,0.,0.)-Facing.GetAxisX()*Radius;
            if (Tracking && !ToTarget.IsNearlyZero())
            {
                // Carry the previous horizon through vertical passes. Fighter roll
                // must not spin the observer when the nose turns away from travel.
                const FVector Line=ToTarget.GetSafeNormal();
                if (ArenaTrackBasis)
                {
                    const FQuat Last=ArenaTrackBasis.GetValue();
                    ArenaTrackBasis=(FQuat::FindBetweenNormals(Last.GetAxisX(),Line)*Last).GetNormalized();
                }
                else ArenaTrackBasis=FRotationMatrix::MakeFromXZ(Line,FVector::UpVector).ToQuat();
                const FQuat Basis=F.Attitude.Inverse()*ArenaTrackBasis.GetValue();
                // Offset the spectator so the foreground hull doesn't cover the opponent.
                LocalEye=Basis.RotateVector(FVector(-.85,.48,.15).GetSafeNormal())*Radius;
                const FVector Look=FMath::Lerp((LocalTarget-LocalEye).GetSafeNormal(),(-LocalEye).GetSafeNormal(),.42);
                Facing=FRotationMatrix::MakeFromXZ(Look,Basis.GetAxisZ()).ToQuat();
            }
        }
        if (Tracking)
        {
            const FVector P=Facing.UnrotateVector(LocalTarget-LocalEye);
            if (P.X>0.)
            {
                const double Pixels=.5/(P.X*FMath::Tan(FMath::DegreesToRadians(.5*Fov)));
                const double TargetRadius=21.*FAquilaCarrierStores::FighterMetre(ArenaView==0)*ExteriorScale/Unit;
                ArenaMarker=FVector(.5+P.Y*Pixels,.5-P.Z*Pixels*Aspect,TargetRadius*Pixels);
            }
        }
        Camera->SetFieldOfView(Fov);
        Camera->SetRelativeLocationAndRotation(F.Attitude.RotateVector(LocalEye)*Unit,F.Attitude*Facing);
        return;
    }
    Camera->SetFieldOfView(65.f);
    const double Scale=Arena.Unit*ExteriorScale;
    // A fixed viewing axis keeps the screen upright when the fighters trade sides.
    // Fit both silhouettes in the space between the score and the controls.
    ObserverOrigin=(Delta.Position+Glacier.Position)*.5;
    const FRotator View(-32.,-64.,0.);
    const FVector Span=View.UnrotateVector((Delta.Position-ObserverOrigin)*ExteriorScale).GetAbs();
    const double HalfWidth=FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView*.5));
    const double Radius=Scale*25.;
    const double Fit=FMath::Max((Span.Y+Radius)/(bHideArenaHud ? .84 : .734),(Span.Z+Radius)*Aspect/.68)/HalfWidth;
    const double Distance=Span.X+FMath::Sqrt(FMath::Square(Fit)+FMath::Square(Scale*165.));
    Camera->SetRelativeLocationAndRotation(-View.Vector()*Distance,View);
}
