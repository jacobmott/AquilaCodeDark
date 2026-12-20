#include "AquilaFlightPawn.h"
#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "AquilaGameMode.h"
#include "AquilaMachineShop.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"

bool AAquilaFlightPawn::OrderShop(bool Turret)
{
    if (ShopVisitor && ShopLeg!=EShopLeg::Gallery && ShopLeg!=EShopLeg::Counter) return false;
    if (!Workshop || !Workshop->Fits() || !Game()->OrderReplacement(Turret)) return false;
    if (ShopVisitor)
    {
        if (ShopLeg==EShopLeg::Counter) ShopLeg=EShopLeg::Delivery;
        bFollowCart=true;
    }
    bDeckView=false;
    return true;
}

bool AAquilaFlightPawn::EndShop(bool ToMenu)
{
    if (!Game() || !Game()->InShop()) return false;
    if (!(ToMenu ? Game()->ReturnToMenu() : Game()->DepartShop())) return false;
    CloseShopView();
    ResetSessionView();
    return true;
}

void AAquilaFlightPawn::WalkShop(bool FromCrew)
{
    auto* PC=Cast<APlayerController>(GetController());
    if (!PC || !Game()->InShop() || !Workshop || ShopVisitor) return;
    FActorSpawnParameters Spawn;
    Spawn.Owner=this;
    Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    if (FromCrew && (!ShopDeck || !ShopDeck->ShopDeckReady())) return;
    const FAquilaShopRoute Plan{!Game()->Servicing->bGlacier};
    ShopStops=Plan.Stops();
    for (auto& Foot : ShopStops) Foot=ShopDeck ? ShopDeck->GetActorTransform().TransformPosition(Foot*100.) : Foot;
    const FVector Start=FromCrew ? ShopStops[0]+FVector(0,0,100) :
        Workshop->Point(ShopFootX,Workshop->WalkY,Workshop->WalkZ+1.);
    const FRotator Look=FromCrew ? FRotator(0,90,0) :
        (Workshop->FollowPoint()-Start).Rotation();
    ShopVisitor=GetWorld()->SpawnActor<AAquilaBoardingWalker>(Start,FRotator(0.,Look.Yaw,0.),Spawn);
    if (!ShopVisitor) return;
    if (auto* Viewport=GetWorld()->GetGameViewport()) ExteriorCapture=Viewport->GetMouseCaptureMode();
    PC->Possess(ShopVisitor);
    PC->SetControlRotation(Look);
    ShopFocus=Look;
    ShopVisitor->GetCharacterMovement()->MaxWalkSpeed=350.f;
    bFollowCart=!FromCrew && Game()->Servicing->InProgress();
    ShopLeg=FromCrew ? EShopLeg::Outward : EShopLeg::Gallery;
    ShopStop=1;
    bWalkAssigned=FromCrew;
    TourWait=0.;
    ShopFootsteps.Reset();
}

void AAquilaFlightPawn::FrameDelivery(const AAquilaBoardingWalker& Walker,FMinimalViewInfo& View) const
{
    if (ShopVisitor!=&Walker || !Workshop || !Game() || !Game()->InShop()) return;
    const bool Gallery=ShopLeg==EShopLeg::Gallery;
    const bool Tracking=Gallery ? bFollowCart :
        ShopLeg==EShopLeg::Delivery && bWalkAssigned && ShopFootsteps.IsEmpty();
    const auto& Job=Game()->Servicing.GetValue();
    if (!Tracking || Job.Job==INDEX_NONE || (!Gallery && !Job.InProgress())) return;

    // Ride along the open side of the freight doors. Only the lens leaves the gallery.
    // The stacked doors end at Y=-22.1 m and the overhead beam starts at Z=19.3 m.
    const double X=Workshop->Travel;
    const FVector Standing=Workshop->Local(View.Location);
    // A late gallery visit starts at the counter. Keep the lens with the fighter even
    // after parking. At the 64 m berth a 30 m gap puts the walker past the 33.55 m jamb.
    const double Hold=Gallery ? FMath::SmoothStep(19.,30.,X-Standing.X) : 0.;
    const double In=FMath::SmoothStep(0.,13.,X);
    const double Out=FMath::SmoothStep(25.,59.,X)*(1.-Hold);
    const double Lift=In*(1.-Out);
    const double Track=In*(1.-FMath::SmoothStep(21.5,25.,double(Job.Work))*(1.-Hold));
    if (Track<=0.) return;
    // Ease off the nose as the cart overtakes the walker, then rejoin the same standing eye.
    const double U=FMath::Clamp((X-20.)/23.,0.,1.);
    const double Rail=10.5+FMath::Min(X,20.)+11.5*U*(2.-U);
    const FVector Lens(FMath::Lerp(Standing.X,Rail,Track),
        FMath::Lerp(Standing.Y,-21.2,Lift),FMath::Lerp(Standing.Z,16.3,Lift));
    View.Location=Workshop->Point(Lens.X,Lens.Y,Lens.Z);
    const FVector Aim=Workshop->Point(X,0.,Workshop->SightHeight()-3.*Lift);
    const auto Correction=((Aim-View.Location).Rotation()-ShopFocus).GetNormalized();
    View.Rotation=(View.Rotation+Correction*Track).GetNormalized();
    View.FOV+=float(19.*In*(1.-FMath::SmoothStep(38.,Workshop->Dock,X)*(1.-Hold)));
}

void AAquilaFlightPawn::LeaveShopWalk()
{
    if (!ShopVisitor) return;
    auto* PC=Cast<APlayerController>(ShopVisitor->GetController());
    if (!PC) return;
    if (Workshop && ShopLeg==EShopLeg::Gallery) ShopFootX=FMath::Clamp(Workshop->Local(ShopVisitor->GetActorLocation()).X,-30.,94.);
    auto* Guest=ShopVisitor.Get();
    ShopVisitor=nullptr;
    PC->Possess(this);
    Guest->Destroy();
    bFollowCart=false;
    bWalkAssigned=bShopTour=false;
    ShopLeg=EShopLeg::Gallery;
    ShopFootsteps.Reset();
    FInputModeGameAndUI Input;
    Input.SetHideCursorDuringCapture(false);
    Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Input);
    if (auto* Viewport=GetWorld()->GetGameViewport()) Viewport->SetMouseCaptureMode(ExteriorCapture);
    if (FSlateApplication::IsInitialized()) FSlateApplication::Get().SetUserFocusToGameViewport(0);
    UpdateCursor();
}

void AAquilaFlightPawn::CloseShopView()
{
    LeaveShopWalk();
    if (Workshop) Workshop->Destroy();
    Workshop=nullptr;
    if (ShopDeck) ShopDeck->Destroy();
    ShopDeck=nullptr;
    Camera->SetFieldOfView(ShopFOV);
    bDeckView=false;
    ShopFootX=-17.;
}

void AAquilaFlightPawn::ShowShop(float Seconds)
{
    auto* G=Game();
    const auto& Wing=G->Servicing.GetValue();
    if (!Workshop)
    {
        ObserverOrigin=FVector(0,0,2500000);
        RenderCampaign(0.f);
        ShopFOV=Camera->FieldOfView;
        Camera->SetFieldOfView(76.f);
        const FAquilaShopRoute Plan{!Wing.bGlacier};
        double Headroom=0.;
        const bool Fits=Plan.FitsHall(Headroom);
        UE_LOG(LogTemp,Display,TEXT("Shop site | %s | fits=%d roof margin=%.2f"),Wing.Carrier(),Fits,Headroom);
        const FTransform Deck(FVector(0,0,180000));
        // Start preparing the visible shop before the rest of the crew route.
        const auto Place=Plan.ShopPose()*Deck;
        Workshop=GetWorld()->SpawnActor<AAquilaMachineShop>(Place.GetLocation(),Place.Rotator());
        if (!Workshop) return;
        Workshop->Build(Wing);
        if (Fits && !ShopDeck)
        {
            ShopDeck=GetWorld()->SpawnActorDeferred<AAquilaBoardingBay>(AAquilaBoardingBay::StaticClass(),Deck,
                this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
            if (ShopDeck)
            {
                ShopDeck->SelectShopDeck(Wing.bGlacier);
                ShopDeck->FinishSpawning(Deck);
            }
        }
        if (!ShopDeck || !ShopDeck->ShopDeckReady()) G->WingError=TEXT("Robot route unavailable");
        if (!Workshop->Fits()) G->WingError=TEXT("Check fighter clearance before ordering");
    }
    Workshop->Display(Wing,*Camera,bDeckView);
    auto* PC=Cast<APlayerController>(ShopVisitor ? ShopVisitor->GetController() : GetController());
    if (!PC) return;
    if (!ShopVisitor && PC->WasInputKeyJustPressed(EKeys::Escape) && CloseReading()) return;
    // A shortcut that would spend parts dismisses the pinned inspection first.
    if (!ShopVisitor && (PC->WasInputKeyJustPressed(EKeys::B) || PC->WasInputKeyJustPressed(EKeys::T))
        && CloseReading()) return;
    if (PC->WasInputKeyJustPressed(EKeys::B)) OrderShop();
    else if (PC->WasInputKeyJustPressed(EKeys::T)) OrderShop(true);
    if (PC->WasInputKeyJustPressed(EKeys::P)) G->Command(8);
    if (!ShopVisitor)
    {
        if (!bTourStarted && FParse::Param(FCommandLine::Get(),TEXT("AquilaCrewWalk")))
        {
            bTourStarted=true;
            WalkShop(true);
#if WITH_DEV_AUTOMATION_TESTS
            // A recording is opt-in and confined to the offscreen review process.
            bShopTour=ShopVisitor && FParse::Param(FCommandLine::Get(),TEXT("AgentMode")) &&
                FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
                FParse::Param(FCommandLine::Get(),TEXT("AquilaShopTour"));
#endif
        }
        else if (PC->WasInputKeyJustPressed(EKeys::J)) WalkShop(true);
        else if (PC->WasInputKeyJustPressed(EKeys::V)) WalkShop();
        return;
    }
    const bool NearPilot=Workshop->PilotInReach(ShopVisitor->GetActorLocation()) &&
        (ShopLeg==EShopLeg::Delivery || ShopLeg==EShopLeg::Gallery);
    bool Inspect=NearPilot && PC->IsInputKeyDown(EKeys::Z);
#if WITH_DEV_AUTOMATION_TESTS
    // The opt-in offscreen tour shows both lenses without driving any player input.
    if (NearPilot && (bInspectPreview || (bShopTour && TourWait>=1. && TourWait<5.))) Inspect=true;
#endif
    ShopVisitor->SetPilotLook(Inspect ? TOptional<FVector>(Workshop->PilotPosition()) : TOptional<FVector>());
    if (ShopLeg!=EShopLeg::Gallery)
    {
        TickShopRoute(Seconds,PC);
        return;
    }
    if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::A) ||
        PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::D)) bFollowCart=false;
    if (PC->WasInputKeyJustPressed(EKeys::F))
    {
        bFollowCart=!bFollowCart;
        ShopFocus=PC->GetControlRotation();
    }
    if (!bFollowCart || G->bPaused || Seconds<=0.f) return;
    // Walk the actual capsule down the protected gallery. Free look stays with the player.
    const FVector Here=ShopVisitor->GetActorLocation();
    // Follow the fighter, retaining any free-look offset the visitor adds with the mouse.
    const auto Aim=Workshop->FollowPoint();
    AimShopWalk(PC,(Aim-Here-FVector(0,0,62)).Rotation(),Seconds);
    const double Goal=FMath::Min(Workshop->Dock,Workshop->Travel+9.);
    FVector Delta=Workshop->Point(Goal,Workshop->WalkY,0.)-Here;
    Delta.Z=0.;
    if (Delta.Size()>20.) ShopVisitor->GetCharacterMovement()->RequestDirectMove(Delta.GetSafeNormal()*350.,false);
}
