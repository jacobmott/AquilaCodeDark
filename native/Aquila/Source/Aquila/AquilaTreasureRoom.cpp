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
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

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
    ClearLoading();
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
    Tier=INDEX_NONE;
    Reveal=0.f;
    Shown=0;
    for (int32 I=FAquilaCargo::Tiers-1;I>=0;--I)
        if (Mode->Cargo.Boxes[I]) { Tier=I; break; }
}

void AAquilaTreasureRoom::Install()
{
    if (auto* Viewport=GetWorld()->GetGameViewport())
    {
        Loading=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(.006f,.018f,.033f,1.f))
            .HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(STextBlock).Text(INVTEXT("Opening Treasure Room")).Font(FCoreStyle::GetDefaultFontStyle("Bold",25))];
        Viewport->AddViewportWidgetContent(Loading.ToSharedRef(),20);
    }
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

void AAquilaTreasureRoom::ClearLoading()
{
    if (Loading && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Loading.ToSharedRef());
    Loading.Reset();
}

bool AAquilaTreasureRoom::DeckReady()
{
    if (!Loading) return true;
    // A cold graphics cache can leave only the text visible for hundreds of offscreen frames.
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
        ClearLoading();
        return true;
    }
    return false;
}

void AAquilaTreasureRoom::Activate(int32 Key)
{
    if (Key<0 || Key>=KeyCount || !Keys[Key].Enabled) return;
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
    if (!FApp::IsUnattended() && PC->WasInputKeyJustPressed(EKeys::Escape)) { Host->LeaveTreasureRoom(); return; }
    if (!DeckReady()) return;
    const auto& Hold=Mode->Cargo;
    if (Mode->bCargoFault && Keys[Stock].Enabled) Refresh();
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
    // Finish a reveal before presenting a newly delivered crate.
    if (!bOpening && Job!=Hold.Job)
    {
        Job=Hold.Job;
        SelectBest();
        Refresh();
    }
    if (Hold.Job!=INDEX_NONE && !Mode->bCargoFault) ShowRoute();
    AnimateLight(Seconds);
    if (FApp::IsUnattended()) return;
    FMinimalViewInfo View;
    Visitor->CalcCamera(Seconds,View);
    const auto Frame=GetActorTransform();
    const int32 Key=PointedAt(Frame.InverseTransformPosition(View.Location)*.01,
        Frame.InverseTransformVectorNoScale(View.Rotation.Vector()));
    if (Hover!=Key)
    {
        const int32 Old=Hover;
        Hover=Key;
        Highlight(Old);
        Highlight(Key);
    }
    if (PC->WasInputKeyJustPressed(EKeys::F) || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
        Activate(Key);
}
