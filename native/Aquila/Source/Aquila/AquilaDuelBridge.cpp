#include "AquilaFlightPawn.h"
#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "AquilaBridgeLayout.h"
#include "AquilaGameMode.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
// The renderer uses a compact arena. Each occupied ship's room and walker stay at full human scale.
constexpr double DuelToCentimetres=2.*AAquilaBoardingBay::ReferenceLengthMetres*100./AquilaHulls::KeelLength;
FRotator DuelHeading(const FAquilaCampaign& Duel,bool bGlacier)
{
    return Duel.HullFacing(bGlacier);
}
}

void AAquilaFlightPawn::StartDuelAboard()
{
    auto* Mode=Game();
    if (!Mode || Mode->Session()!=EAquilaSession::Simulator) return;
    Mode->StartDuel(Mode->Campaign.Loadout,!WatchedTwinOnGlacier.IsSet());
    Mode->bFastDuel=false;
    ResetSessionView();
    EnterDuelBridge();
}

void AAquilaFlightPawn::EnterDuelBridge()
{
    if (!Game() || DuelVisitor) return;
    const auto& C=Game()->Campaign;
    const bool bLastBridgeAlive=C.HullPresent(bOnGlacier);
    VisitDuelShip(bLastBridgeAlive ? bOnGlacier : !bOnGlacier);
}

void AAquilaFlightPawn::SwitchDuelShip()
{
    if (ShopVisitor) return;
    const bool FromCore=BeforeCore.IsSet(), Other=!bOnGlacier;
    VisitDuelShip(Other);
    if (FromCore && DuelVisitor && bOnGlacier==Other) TravelToCore();
}

void AAquilaFlightPawn::VisitDuelShip(bool bGlacier)
{
    using namespace AquilaBridge;
    auto* Mode=Game();
    auto* PC=Cast<APlayerController>(DuelVisitor ? DuelVisitor->GetController() : GetController());
    if (!Mode || !PC || Mode->Session()!=EAquilaSession::Simulator || Mode->bFittingOpen || LastDuelViewFrame==GFrameCounter) return;
    const auto& C=Mode->Campaign;
    if (!C.HullPresent(bGlacier) || (DuelVisitor && bOnGlacier==bGlacier)) return;
    StopMovieNight();
    const auto& Layout=AquilaHulls::Layout(bGlacier);
    const FTransform& Anchor=Layout.BridgeAnchor;
    const FVector Datum=bGlacier ? FVector::ZeroVector : Layout.bReviewed ? Center*100. : FVector(0,-1700,0);
    const FTransform DeckTransform(Anchor.GetRotation(),Anchor.GetLocation()*DuelToCentimetres-Anchor.GetRotation().RotateVector(Datum));
    auto& Deck=DuelDecks[int32(bGlacier)];
    if (!Deck)
    {
        Deck=GetWorld()->SpawnActorDeferred<AAquilaBoardingBay>(AAquilaBoardingBay::StaticClass(),DeckTransform,
            this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (!Deck) return;
        Deck->SelectDuelDeck(bGlacier);
        Deck->FinishSpawning(DeckTransform);
    }
    const FVector Window=DeckTransform.TransformPosition((bGlacier ? GlacierWindow : Station-Fore*2.6+FVector(0,0,.94))*100.);
    const FVector ToOther=bGlacier ? C.ShipPosition-C.EnemyPosition : C.EnemyPosition-C.ShipPosition;
    const FVector Other=DuelHeading(C,bGlacier).UnrotateVector(ToOther)*ExteriorScale*DuelToCentimetres;
    const FTransform Visit=DuelFooting[int32(bGlacier)].Get(FTransform((Other-Window).Rotation(),Window));
    const FRotator Look=Visit.Rotator();
    Deck->SetActorHiddenInGame(false);
    Deck->SetActorEnableCollision(true);
    if (DuelVisitor)
    {
        RememberBridge(PC);
        auto* Previous=DuelDecks[int32(bOnGlacier)].Get();
        DuelVisitor->SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
        DuelVisitor->GetCharacterMovement()->StopMovementImmediately();
        Previous->SetActorEnableCollision(false);
        Previous->SetActorHiddenInGame(true);
        DuelVisitor->SetActorLocationAndRotation(Visit.GetLocation(),FRotator(0,Look.Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
        DuelVisitor->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    }
    else
    {
        FActorSpawnParameters Spawn;
        Spawn.Owner=this;
        Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        DuelVisitor=GetWorld()->SpawnActor<AAquilaBoardingWalker>(Visit.GetLocation(),FRotator(0,Look.Yaw,0),Spawn);
        if (!DuelVisitor)
        {
            Deck->SetActorEnableCollision(false);
            Deck->SetActorHiddenInGame(true);
            return;
        }
        ExteriorTransform=GetActorTransform();
        if (auto* Viewport=GetWorld()->GetGameViewport()) ExteriorCapture=Viewport->GetMouseCaptureMode();
        SetActorTransform(FTransform(FQuat::Identity,FVector::ZeroVector,FVector(DuelToCentimetres)));
        PC->Possess(DuelVisitor);
    }
    bOnGlacier=bGlacier;
    bRadioGlacier=bGlacier;
    LastDuelViewFrame=GFrameCounter;
    PC->SetControlRotation(Look);
    RenderDuelBridge(0);
    UE_LOG(LogTemp,Display,TEXT("Entered %s bridge during simulator duel."),bGlacier ? TEXT("Glacier Tongue") : TEXT("Delta Tree"));
}

void AAquilaFlightPawn::RenderDuelBridge(float Seconds)
{
    const auto& C=Game()->Campaign;
    if (!C.HullPresent(bOnGlacier))
    {
        LeaveDuelBridge();
        return;
    }
    // The character owns the view. The existing arena renderer uses that eye for shield rims and impact billboards.
    FMinimalViewInfo View;
    DuelVisitor->CalcCamera(Seconds,View);
    // Keep the room fixed to its own deck as the simulated helm translates and turns.
    SetActorRotation(DuelHeading(C,bOnGlacier).GetInverse());
    Camera->SetWorldLocationAndRotation(View.Location,View.Rotation);
    RenderCampaign(Seconds);
    DuelDecks[int32(bOnGlacier)]->UpdateDuelInstruments(C);
    if (BeforeCore) DuelDecks[int32(bOnGlacier)]->AnimateCore(GetWorld()->GetTimeSeconds(),VoiceLeft>0.);
}

void AAquilaFlightPawn::LeaveDuelBridge()
{
    if (ShopVisitor) { LeaveShopWalk(); return; }
    auto* PC=DuelVisitor ? Cast<APlayerController>(DuelVisitor->GetController()) : nullptr;
    if (!PC || LastDuelViewFrame==GFrameCounter) return;
    LastDuelViewFrame=GFrameCounter;
    RememberBridge(PC);
    auto* Visitor=DuelVisitor.Get();
    DuelVisitor=nullptr;
    PC->Possess(this);
    Visitor->Destroy();
    auto* Deck=DuelDecks[int32(bOnGlacier)].Get();
    Deck->SetActorEnableCollision(false);
    Deck->SetActorHiddenInGame(true);
    SetActorTransform(ExteriorTransform);
    const auto& C=Game()->Campaign;
    if (!C.HullPresent(bOnGlacier))
    {
        CameraTarget=EAquilaCameraTarget::Free;
        OrbitDistance=3300.;
        FrameFreeView(bOnGlacier ? C.EnemyPosition : C.ShipPosition);
    }
    FInputModeGameAndUI Input;
    Input.SetHideCursorDuringCapture(false);
    Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Input);
    if (auto* Viewport=GetWorld()->GetGameViewport()) Viewport->SetMouseCaptureMode(ExteriorCapture);
    if (FSlateApplication::IsInitialized()) FSlateApplication::Get().SetUserFocusToGameViewport(0);
    UpdateCursor();
    UpdateCamera();
    RenderCampaign(0);
}

void AAquilaFlightPawn::RememberBridge(APlayerController* PC)
{
    DuelFooting[int32(bOnGlacier)]=BeforeCore.Get(FTransform(PC->GetControlRotation(),DuelVisitor->GetActorLocation()));
    BeforeCore.Reset();
}

void AAquilaFlightPawn::TravelToCore()
{
    auto* G=Game();
    if (!G || G->Session()!=EAquilaSession::Simulator || G->bFittingOpen || TrialStation) return;
    if (!DuelVisitor) VisitDuelShip(bRadioGlacier);
    auto* PC=DuelVisitor ? Cast<APlayerController>(DuelVisitor->GetController()) : nullptr;
    if (!PC) return;
    FTransform Arrival;
    if (BeforeCore)
    {
        Arrival=BeforeCore.GetValue();
        BeforeCore.Reset();
    }
    else
    {
        BeforeCore.Emplace(PC->GetControlRotation(),DuelVisitor->GetActorLocation());
        Arrival=DuelDecks[int32(bOnGlacier)]->CoreArrival();
    }
    PlaceCoreVisitor(Arrival);
    RenderDuelBridge(0.f);
}

void AAquilaFlightPawn::PlaceCoreVisitor(const FTransform& Arrival)
{
    DuelVisitor->SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
    DuelVisitor->GetCharacterMovement()->StopMovementImmediately();
    DuelVisitor->SetActorLocationAndRotation(Arrival.GetLocation(),FRotator(0,Arrival.Rotator().Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    DuelVisitor->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    DuelVisitor->GetController()->SetControlRotation(Arrival.Rotator());
}

void AAquilaFlightPawn::OpenCoreFittings()
{
    if (!DuelVisitor || !BeforeCore || Game()->InReplay()) return;
    const bool Side=bOnGlacier;
    const FTransform AtTable(DuelVisitor->GetController()->GetControlRotation(),DuelVisitor->GetActorLocation());
    LeaveDuelBridge();
    if (DuelVisitor) return;
    ReturnToCoreSide=Side;
    ReturnToCorePose=AtTable;
    bFitEnemy=Side; bMoveHere=false; SelectedPart=Side ? 14 : 6;
    ClearFiringSelection();
    Game()->bFittingOpen=true;
}

void AAquilaFlightPawn::CloseDuelFittings()
{
    Game()->bFittingOpen=false;
    ClearFiringSelection();
    bMoveHere=false;
    if (ReturnToCoreSide)
    {
        bRadioGlacier=ReturnToCoreSide.GetValue();
        ReturnToCoreSide.Reset();
        TravelToCore();
        if (BeforeCore && DuelVisitor && ReturnToCorePose) PlaceCoreVisitor(ReturnToCorePose.GetValue());
        ReturnToCorePose.Reset();
    }
}
