#include "AquilaMemoryRoom.h"
#include "AquilaBoarding.h"
#include "AquilaGameMode.h"
#include "AquilaFlightPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AAquilaMemoryRoom::AAquilaMemoryRoom()
{
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Display(
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque"));
    ScreenMaterial=Display.Object;
    bMemoryDeck=true;
}

void AAquilaFlightPawn::EnterMemoryRoom(bool Glacier)
{
    auto* PC=Cast<APlayerController>(GetController());
    if (MemoryRoom || ReplayRoom || !PC || !Game() || Game()->Session()!=EAquilaSession::Menu) return;
    // Keep the walking deck outside the scaled battle. Only the projector sees the battle.
    const FTransform Deck(FVector(0.,0.,750000.));
    auto* Room=GetWorld()->SpawnActorDeferred<AAquilaMemoryRoom>(AAquilaMemoryRoom::StaticClass(),
        Deck,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Room) return;
    MemoryRoom=Room;
    Room->Host=this;
    Room->Mode=Game();
    Room->SelectShip(!Glacier,false);
    Room->FinishSpawning(Deck);
    FActorSpawnParameters Spawn;
    Spawn.Owner=this;
    Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Room->Visitor=GetWorld()->SpawnActor<AAquilaBoardingWalker>(
        Deck.TransformPosition(FVector(-530,0,96)),FRotator::ZeroRotator,Spawn);
    if (!Room->Visitor) { MemoryRoom=nullptr; Room->Destroy(); return; }
    Room->Visitor->GetCharacterMovement()->MaxWalkSpeed=300.f;
    if (auto* Viewport=GetWorld()->GetGameViewport()) ExteriorCapture=Viewport->GetMouseCaptureMode();
    PC->Possess(Room->Visitor);
    PC->SetControlRotation(FRotator(2,0,0));
    Room->Install();
}

void AAquilaFlightPawn::LeaveMemoryRoom()
{
    auto* Room=MemoryRoom.Get();
    auto* PC=Room && Room->Visitor ? Cast<APlayerController>(Room->Visitor->GetController()) : nullptr;
    if (!PC || !Game()->ReturnToMenu()) return;
    MemoryRoom=nullptr;
    RestoreSpectator(PC);
    Room->Destroy();
    ResetSessionView();
    Game()->History.Empty();
}

void AAquilaFlightPawn::RestoreSpectator(APlayerController* PC)
{
    PC->Possess(this);
    FInputModeGameAndUI Input;
    Input.SetHideCursorDuringCapture(false);
    Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Input);
    if (auto* Viewport=GetWorld()->GetGameViewport()) Viewport->SetMouseCaptureMode(ExteriorCapture);
    UpdateCursor();
}

bool AAquilaMemoryRoom::CanEnterReplay() const
{
    return !Live && Mode->InReplay() && Mode->CurrentReplay()==Selected();
}

void AAquilaFlightPawn::EnterMemoryReplay()
{
    auto* Room=MemoryRoom.Get();
    auto* PC=Room && Room->Visitor ? Cast<APlayerController>(Room->Visitor->GetController()) : nullptr;
    if (!PC || !Room->CanEnterReplay()) return;

    // Hand off the projector's camera. Loading history here would rewind the fight.
    Room->VisitorLook=PC->GetControlRotation();
    Room->Visitor->GetCharacterMovement()->StopMovementImmediately();
    Room->Visitor->SetActorHiddenInGame(true);
    Room->SetActorHiddenInGame(true);
    ReplayRoom=Room;
    MemoryRoom=nullptr;
    bObserverPlaced=true;
    RestoreSpectator(PC);
    if (!FApp::IsUnattended() && FSlateApplication::IsInitialized())
        FSlateApplication::Get().SetUserFocusToGameViewport(0);
}

void AAquilaFlightPawn::ReturnToMemoryRoom()
{
    auto* Room=ReplayRoom.Get();
    if (!Room || !IsValid(Room->Visitor)) return;
    if (DuelVisitor) LeaveDuelBridge();
    auto* PC=Cast<APlayerController>(GetController());
    if (!PC) return;
    ReplayRoom=nullptr;
    MemoryRoom=Room;
    Room->ReturnedFrame=GFrameCounter;
    Room->SetActorHiddenInGame(false);
    Room->Visitor->SetActorHiddenInGame(false);
    PC->Possess(Room->Visitor);
    PC->SetControlRotation(Room->VisitorLook);
    bHideArenaHud=bHideCarrierHud=bIntercomOpen=false;
    CancelShipSpeech();
    if (!bMovieNight) ToggleMovieNight();
    Room->WasFinished=Game()->ReplayFinished();
    Room->NewSave=false;
    Room->Refresh();
}

void AAquilaMemoryRoom::EndPlay(const EEndPlayReason::Type Reason)
{
    if (IsValid(Visitor)) Visitor->Destroy();
    Super::EndPlay(Reason);
}

void AAquilaMemoryRoom::Install()
{
    BuildPanels();
    BuildScreen();
    Mode->ListHistory();
    IndexArchive();
    LoadSelection(false);
    UE_LOG(LogTemp,Display,TEXT("Memory Room | %d hulls | %d encounters"),Hulls.Num(),Mode->History.Num());
}

void AAquilaMemoryRoom::BuildScreen()
{
    auto* Film=NewObject<UTextureRenderTarget2D>(this);
    Film->ClearColor=FLinearColor::Black;
    Film->InitCustomFormat(1280,720,PF_B8G8R8A8,false);
    Film->UpdateResourceImmediate(true);
    Projector=NewObject<USceneCaptureComponent2D>(this);
    Projector->TextureTarget=Film;
    Projector->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
    Projector->bCaptureEveryFrame=false;
    Projector->bCaptureOnMovement=false;
    Projector->bAlwaysPersistRenderingState=true;
    Projector->HideActorComponents(this);
    Projector->HideActorComponents(Visitor);
    Projector->RegisterComponent();
    // The screen is real deck geometry, with one texture shared by both eyes.
    Screen=NewObject<UProceduralMeshComponent>(this);
    Screen->SetupAttachment(RootComponent);
    Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Screen->SetCastShadow(false);
    Screen->SetRelativeLocation(FVector(621.,0.,308.));
    TArray<FVector> Vertices={{0,-400,225},{0,400,225},{0,400,-225},{0,-400,-225}};
    TArray<FVector2D> UV={{0,0},{1,0},{1,1},{0,1}};
    TArray<FVector> Normals;
    Normals.Init(FVector(-1,0,0),4);
    TArray<FColor> Colors;
    Colors.Init(FColor::White,4);
    Screen->CreateMeshSection(0,Vertices,{0,2,1,0,3,2},Normals,UV,Colors,{},false);
    auto* Mat=UMaterialInstanceDynamic::Create(ScreenMaterial,this);
    Mat->SetTextureParameterValue(TEXT("SlateUI"),Film);
    Mat->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor(.38f,.38f,.38f));
    Mat->SetScalarParameterValue(TEXT("OpacityFromTexture"),0.f);
    Screen->SetMaterial(0,Mat);
    Screen->RegisterComponent();
    Projector->HideComponent(Screen);
}

void AAquilaMemoryRoom::Project(float Seconds)
{
    if (!Mode->InReplay() && !Live) return;
    // Keep a paused preview fresh while the new hull streams in.
    if (!Dirty && Warmup<=0. && Mode->bPaused && (!Mode->Arena || Mode->bArenaReady)) return;
    Warmup-=Seconds;
    const int32 Cuts=Host->MovieNightCuts;
    Host->DirectMovieNight();
    if (Mode->Arena) Host->FrameArena();
    else Host->UpdateCamera();
    Host->RenderCampaign(Seconds);
    FMinimalViewInfo Lens;
    Host->CalcCamera(Seconds,Lens);
    Projector->SetWorldLocationAndRotation(Lens.Location,Lens.Rotation);
    Projector->FOVAngle=Lens.FOV;
    Projector->bOverride_CustomNearClippingPlane=Lens.PerspectiveNearClipPlane>0;
    Projector->CustomNearClippingPlane=FMath::Max(.01f,Lens.PerspectiveNearClipPlane);
    Projector->bCameraCutThisFrame=Dirty || Host->MovieNightCuts!=Cuts;
    Projector->CaptureSceneDeferred();
    Dirty=false;
}

void AAquilaMemoryRoom::IndexArchive()
{
    Hulls.Reset();
    TMap<FGuid,int32> Positions;
    for (int32 I=0; I<Mode->History.Num(); ++I)
        for (int32 Side=0; Side<2; ++Side)
        {
            const auto Id=Mode->History[I].Ship[Side];
            int32& Pos=Positions.FindOrAdd(Id,INDEX_NONE);
            if (Pos==INDEX_NONE)
            {
                Pos=Hulls.AddDefaulted();
                Hulls[Pos].Side=Side;
            }
            Hulls[Pos].Battles.Add(I);
        }
    Category=0;
    FilterShips();
}

void AAquilaMemoryRoom::FilterShips()
{
    VisibleShips.Reset();
    for (int32 I=0; I<Hulls.Num(); ++I)
    {
        const auto& H=Hulls[I];
        const auto& R=Mode->History[H.Battles[0]];
        if (Category==0 || (Category==1 && !R.bArena) || (Category==2 && R.bArena) ||
            (Category==3 && (R.Lost & (1<<H.Side)))) VisibleShips.Add(I);
    }
    Ship=Battle=0;
}

int32 AAquilaMemoryRoom::Selected() const
{
    if (!VisibleShips.IsValidIndex(Ship)) return INDEX_NONE;
    const auto& List=Hulls[VisibleShips[Ship]].Battles;
    return List.IsValidIndex(Battle) ? List[Battle] : INDEX_NONE;
}

void AAquilaMemoryRoom::LoadSelection(bool Run)
{
    if (Mode->Session()!=EAquilaSession::Menu && !Mode->ReturnToMenu()) return;
    Live=false;
    WasFinished=false;
    Linger=0.;
    Warmup=.65;
    if (Selected()!=INDEX_NONE && Mode->PlayHistory(Selected()))
    {
        Host->ResetSessionView();
        if (Mode->Arena) Host->WatchArena(INDEX_NONE);
        Host->ToggleMovieNight();
        Mode->bPaused=!Run;
        if (Run) NewSave=false;
    }
    else Host->ResetSessionView();
    Refresh();
}

void AAquilaMemoryRoom::Activate(int32 Key,int32 Step)
{
    if (Key<0 || Key>=KeyCount || !Keys[Key].Enabled) return;
    if (Key==Exit) { Host->LeaveMemoryRoom(); return; }
    if (Key==EnterReplay) { Host->EnterMemoryReplay(); return; }
    if (Key==ScreenKey) Key=Play;
    if (Key==Filter)
    {
        Category=(Category+1)%4;
        FilterShips();
        LoadSelection(false);
        return;
    }
    if (!Live && Hulls.IsEmpty() && (Key==Play || Key==Restart))
    {
        // First visit: an actual new autonomous duel. Nothing enters history until it finishes.
        if (Key==Play) Mode->StartFighterArena();
        else Mode->StartDuel(FAquilaDuelLoadout::Carriers(),true);
        Host->ResetSessionView();
        if (Mode->Arena) Host->WatchArena(INDEX_NONE);
        Host->ToggleMovieNight();
        Live=true;
        Refresh();
        return;
    }
    if (Key==Play)
    {
        if (Mode->ReplayFinished()) { LoadSelection(true); return; }
        Mode->bPaused=!Mode->bPaused;
        if (!Mode->bPaused) NewSave=false;
    }
    else if (Key==Speed)
    {
        if (Mode->Arena) Mode->bSlowArena=!Mode->bSlowArena;
        else Mode->bFastDuel=!Mode->bFastDuel;
    }
    else
    {
        if (Key==PreviousShip || Key==NextShip || (Key>=ShipRows && Key<BattleRows))
        {
            Ship=Key>=ShipRows ? ShipFirst+Key-ShipRows :
                FMath::Clamp(Ship+(Key==PreviousShip ? -Step : Step),0,VisibleShips.Num()-1);
            Battle=0;
        }
        if (Key==NextBattle || Key==PreviousBattle || Key>=BattleRows)
            Battle=Key>=BattleRows ? BattleFirst+Key-BattleRows :
                FMath::Clamp(Battle+(Key==PreviousBattle ? -Step : Step),0,Hulls[VisibleShips[Ship]].Battles.Num()-1);
        LoadSelection(Key==Restart);
        return;
    }
    Refresh();
}

void AAquilaMemoryRoom::UpdateDeck(float Seconds)
{
    auto* PC=Visitor ? Cast<APlayerController>(Visitor->GetController()) : nullptr;
    if (!PC) return;
    AnimateCore(GetWorld()->GetTimeSeconds(),false);
    if (!FApp::IsUnattended() && ReturnedFrame!=GFrameCounter)
    {
        FMinimalViewInfo View;
        Visitor->CalcCamera(Seconds,View);
        const auto Local=GetActorTransform();
        const int32 Key=PointedAt(Local.InverseTransformPosition(View.Location)*.01,Local.InverseTransformVectorNoScale(View.Rotation.Vector()));
        if (Hover!=Key)
        {
            const int32 Old=Hover;
            Hover=Key;
            Paint(Old); Paint(Key);
        }
        if (PC->WasInputKeyJustPressed(EKeys::Escape)) { Host->LeaveMemoryRoom(); return; }
        if (PC->WasInputKeyJustPressed(EKeys::E)) { Activate(EnterReplay); return; }
        if (PC->WasInputKeyJustPressed(EKeys::N) && !Live)
        {
            const bool Glacier=IsDeltaTree();
            auto* Pawn=Host.Get();
            Pawn->LeaveMemoryRoom();
            Pawn->EnterMemoryRoom(Glacier);
            return;
        }
        if (PC->WasInputKeyJustPressed(EKeys::F) || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
        {
            Activate(Key);
            return;
        }
        const bool Up=PC->WasInputKeyJustPressed(EKeys::MouseScrollUp);
        if (Up || PC->WasInputKeyJustPressed(EKeys::MouseScrollDown))
        {
            const bool List=Key>=BattleRows || Key==PreviousBattle || Key==NextBattle;
            const int32 Step=PC->IsInputKeyDown(EKeys::LeftShift) ? 100 : 1;
            Activate(List ? (Up ? PreviousBattle : NextBattle) : (Up ? PreviousShip : NextShip),Step);
        }
    }
    Project(Seconds);
    if (Live && !Mode->HistoryStatus.IsEmpty())
    {
        if ((Linger+=Seconds)>=2.)
        {
            const int32 Before=Mode->History.Num();
            Mode->ReturnToMenu();
            Mode->ListHistory();
            NewSave=Mode->History.Num()>Before;
            IndexArchive();
            LoadSelection(false);
            if (!NewSave) Hint->SetText(INVTEXT("SAVE FAILED    /    CHECK LOCAL STORAGE"));
        }
    }
    if (!WasFinished && Mode->ReplayFinished()) { WasFinished=true; Refresh(); }
    ShowClock();
}
