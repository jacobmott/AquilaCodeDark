#include "AquilaTreasureRoom.h"
#include "AquilaBoarding.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/GameViewportClient.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

AAquilaTreasureRoom::AAquilaTreasureRoom()
{
    bTreasureDeck=true;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Display(
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent"));
    Projector=Display.Object;
}

void AAquilaFlightPawn::EnterTreasureRoom()
{
    auto* PC=Cast<APlayerController>(GetController());
    if (InWalkingRoom() || ReplayRoom || !PC || !Game() || Game()->Session()!=EAquilaSession::Menu) return;
    const FTransform Deck(FVector(0.,0.,750000.));
    auto* Room=GetWorld()->SpawnActorDeferred<AAquilaTreasureRoom>(AAquilaTreasureRoom::StaticClass(),
        Deck,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Room) return;
    TreasureRoom=Room;
    Room->Mode=Game();
    Room->Host=this;
    Room->SelectShip(true,false);
    Room->FinishSpawning(Deck);
    FActorSpawnParameters Spawn;
    Spawn.Owner=this;
    Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Room->Visitor=GetWorld()->SpawnActor<AAquilaBoardingWalker>(
        Deck.TransformPosition(FVector(-540,0,96)),FRotator::ZeroRotator,Spawn);
    if (!Room->Visitor) { TreasureRoom=nullptr; Room->Destroy(); return; }
    Room->Visitor->GetCharacterMovement()->MaxWalkSpeed=300.f;
    if (auto* Viewport=GetWorld()->GetGameViewport()) ExteriorCapture=Viewport->GetMouseCaptureMode();
    PC->Possess(Room->Visitor);
    PC->SetControlRotation(FRotator(-3,0,0));
    if (!FApp::IsUnattended())
    {
        FInputModeGameAndUI Input;
        Input.SetHideCursorDuringCapture(false);
        Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(Input);
        PC->bShowMouseCursor=true;
    }
    Room->Install();
}

void AAquilaFlightPawn::LeaveTreasureRoom()
{
    auto* Room=TreasureRoom.Get();
    auto* PC=Room && Room->Visitor ? Cast<APlayerController>(Room->Visitor->GetController()) : nullptr;
    if (!PC) return;
    if (!Game()->bCargoFault && Game()->Cargo.Job!=INDEX_NONE && !Game()->Cargo.Save())
        Game()->bCargoFault=true;
    if (Game()->bCargoFault) Game()->WingError=TEXT("Cargo unavailable. Reopen Treasure Room to reload local cargo.");
    TreasureRoom=nullptr;
    RestoreSpectator(PC);
    Room->Destroy();
    ResetSessionView();
    Game()->History.Empty();
}

void AAquilaTreasureRoom::EndPlay(const EEndPlayReason::Type Reason)
{
    if (IsValid(Visitor)) Visitor->Destroy();
    Super::EndPlay(Reason);
}

void AAquilaTreasureRoom::FindWreck()
{
    WreckId.Invalidate();
    Target.Reset();
    // A loss belongs to one live battle ID, shared by both ships. Replaying it never makes a new wreck.
    for (const auto& Fight : Mode->History)
    {
        if (Fight.bArena || (Fight.Lost!=1 && Fight.Lost!=2) || !Fight.Id.IsValid() ||
            Mode->Cargo.Recovered.Contains(Fight.Id)) continue;
        WreckId=Fight.Id;
        Target=Fight.Lost==1 ? TEXT("DELTA TREE") : TEXT("GLACIER TONGUE");
        break;
    }
}

void AAquilaTreasureRoom::SelectBest()
{
    Dismiss();
    Tier=INDEX_NONE;
    Reveal=0.f;
    Shown=0;
    // A sealed forest haul takes precedence over even a higher-grade ordinary box.
    const auto& Hold=Mode->Cargo;
    for (int32 I=FAquilaCargo::Tiers-1;I>=0;--I)
    {
        if (!Hold.Boxes[I]) continue;
        if (Hold.SealedTimber(I)) { Tier=I; break; }
        if (Tier==INDEX_NONE) Tier=I;
    }
}

void AAquilaTreasureRoom::Install()
{
    BuildChamber();
    BuildLight();
    BuildPanels();
    if (Mode->LoadCargo())
    {
        Mode->WingError.Reset();
        Mode->ListHistory();
        FindWreck();
        Job=Mode->Cargo.Job;
        SelectBest();
    }
    Refresh();
}

bool AAquilaTreasureRoom::DeckReady()
{
    if (!Loading) return true;
    // Wait for the control surfaces and their supporting meshes before enabling input.
    bool Ready=Keys[Garden].Plate->GetSceneProxy()!=nullptr;
    TInlineComponentArray<UStaticMeshComponent*> Parts(this);
    for (auto* Mesh : Parts)
        if (Mesh->IsVisible() && Mesh->IsPSOPrecaching())
        {
            Mesh->CheckPSOPrecachingAndBoostPriority(EPSOPrecachePriority::Highest);
            Ready=false;
        }
    if (!Ready) ReadyFrames=0;
    else if (++ReadyFrames>=5)
    {
        Loading=false;
        return true;
    }
    return false;
}

void AAquilaTreasureRoom::Activate(int32 Key)
{
    if (Key<0 || Key>=KeyCount || !Keys[Key].Enabled) return;
    Dismiss();
    if (Key==Exit) { Host->LeaveTreasureRoom(); return; }
    if (Mode->bCargoFault || bOpening) return;
    auto& Hold=Mode->Cargo;
    if (Key<=Wreck)
    {
        if (!Hold.Dispatch(Key,WreckId)) Mode->bCargoFault=true;
        else
        {
            Job=Hold.Job;
            if (Key==Wreck) FindWreck();
        }
    }
    else if (Key==Suit) Mode->bCargoFault=!Hold.FitSuit();
    else if (Key==Stock) bStock=!bStock;
    else if (Key>=Bin0)
    {
        Tier=Key-Bin0;
        Reveal=0.f;
        Shown=0;
    }
    else if (Key==OpenCrate)
    {
        if (Reveal>0.f) SelectBest();
        else if (!Hold.Open(Tier)) Mode->bCargoFault=true;
        else
        {
            // Commit the exact awards before showing the first item.
            PreparePrizes();
            bOpening=true;
            bStock=false;
            Shown=0;
        }
    }
    Refresh();
}

void AAquilaTreasureRoom::UpdateDeck(float Seconds)
{
    auto* PC=Visitor ? Cast<APlayerController>(Visitor->GetController()) : nullptr;
    if (!PC) return;
    if (!FApp::IsUnattended() && PC->WasInputKeyJustPressed(EKeys::Escape))
    {
        if (!Dismiss()) Host->LeaveTreasureRoom();
        return;
    }
    if (!DeckReady()) return;
    const auto& Hold=Mode->Cargo;
    if (Mode->bCargoFault && Keys[Stock].Enabled) { Dismiss(); Refresh(); }
    if (bOpening)
    {
        Reveal=FMath::Min(1.f,Reveal+Seconds/2.6f);
        PoseCrate(Tier,Reveal);
        const int32 Count=FMath::Clamp(FMath::FloorToInt((Reveal-.28f)*8.5f)+1,0,Tier+1);
        if (Count!=Shown || Reveal>=1.f)
        {
            Shown=Count;
            bOpening=Reveal<1.f;
            Refresh();
        }
    }
    // A returning shuttle must not dismiss the haul before the player can read it.
    if (!bOpening && Job!=Hold.Job)
    {
        Job=Hold.Job;
        if (Reveal==0.f || !Hold.LastTimber) SelectBest();
        Refresh();
    }
    if (Hold.Job!=INDEX_NONE && !Mode->bCargoFault) ShowRoute();
    AnimateLight(Seconds);
    if (FApp::IsUnattended()) return;
    FVector Origin,Aim;
    const bool Press=PC->WasInputKeyJustPressed(EKeys::F);
    const bool Pointer=!PC->IsInputKeyDown(EKeys::RightMouseButton) && PC->DeprojectMousePositionToWorld(Origin,Aim);
    const auto Frame=GetActorTransform();
    int32 Mark=INDEX_NONE, Closest=INDEX_NONE;
    int32 Key=Pointer ? PointedAt(Frame.InverseTransformPosition(Origin)*.01,
        Frame.InverseTransformVectorNoScale(Aim),&Mark,&Closest) : INDEX_NONE;
    if (Press && Key==INDEX_NONE && Mark==INDEX_NONE && Pinned==INDEX_NONE)
    {
        FMinimalViewInfo View;
        Visitor->CalcCamera(Seconds,View);
        Key=PointedAt(Frame.InverseTransformPosition(View.Location)*.01,
            Frame.InverseTransformVectorNoScale(View.Rotation.Vector()),&Mark,&Closest);
    }
    const bool Click=Press || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    const bool Consumed=Review(Mark,Click);
    Approach(Closest,Seconds);
    if (Consumed) Key=INDEX_NONE;
    if (Hover!=Key)
    {
        const int32 Old=Hover;
        Hover=Key;
        Highlight(Old);
        Highlight(Key);
    }
    if (Click && !Consumed) Activate(Key);
}
