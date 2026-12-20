#include "AquilaConsole.h"
#include "AquilaFlightPawn.h"
#include "AquilaAtlas.h"
#include "AquilaGameMode.h"
#include "AquilaBoarding.h"
#include "AquilaMemoryRoom.h"
#include "AquilaTreasureRoom.h"
#include "AquilaTurretTrial.h"
#include "Camera/CameraComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

int32 AAquilaFlightPawn::ConsoleMode() const
{
    auto* G=Game();
    if (!G || bTouchLayout || DuelVisitor || bBridge || InWalkingRoom() || bCharting ||
        TrialStation || G->HangarTrial || ShopVisitor) return 0;
    if (G->InShop()) return Workshop ? 5 : 0;
    if (G->Servicing) return 6;
    if (G->Arena) return G->ArenaDraft ? 4 : bHideArenaHud ? 0 : 3;
    if (G->Session()!=EAquilaSession::Simulator) return 0;
    return G->bFittingOpen ? 2 : bHideCarrierHud ? 0 : 1;
}

void AAquilaFlightPawn::StowConsole()
{
    if (BenchHover!=INDEX_NONE) FittingHover(INDEX_NONE);
    BenchHover=INDEX_NONE;
    BenchPage=BenchFirst=ConsoleView=0;
    ConsoleHits.Reset();
    if (!ConsoleDeck) return;
    ConsoleDeck->SetActorHiddenInGame(true);
    if (ConsoleDeck->Tools) ConsoleDeck->Tools->SetActorHiddenInGame(true);
    ConsoleDeck->ResetInspection();
    ConsoleDeck->Focus=INDEX_NONE;
    ConsoleDeck->SurveyRay=FVector::ZeroVector;
}

int32 AAquilaFlightPawn::ConsoleHit(FVector2D UV) const
{
    int32 Key=INDEX_NONE, Priority=-1;
    if (!ConsoleDeck) return Key;
    double Best=MAX_dbl;
    for (const auto& Hit : ConsoleHits)
    {
        if (Priority>Hit.Priority) continue;
        FVector2D Delta=UV-Hit.UV;
        Delta.X*=ConsoleAspect;
        const double D=Delta.SizeSquared();
        if (D<=Hit.Radius*Hit.Radius && (Hit.Priority>Priority || D<Best))
        {
            Priority=Hit.Priority;
            Key=Hit.Key;
            Best=D;
        }
    }
    return Key;
}

void AAquilaFlightPawn::UseConsole(int32 Key)
{
    if (Key==INDEX_NONE || !ConsoleView || ConsoleMode()!=ConsoleView ||
        !ConsoleHits.ContainsByPredicate([Key](const auto& H){return H.Key==Key;})) return;
    ConsoleDeck->ResetInspection();
    FAquilaConsole C{*this,*ConsoleDeck,Key};
    if (ConsoleView==6) ServiceInstruments(C);
    else if (ConsoleView==5) ShopInstruments(C);
    else if (ConsoleView==2) FittingBench(C);
    else if (ConsoleView>=3) FighterConsole(C);
    else CarrierConsole(C);
    if (ConsoleView!=ConsoleMode()) StowConsole();
    // Do not reuse hit targets from the previous page between ticks.
    ConsoleHits.Reset();
}

bool AAquilaFlightPawn::ConsolePick(FVector2D UV)
{
    if (!ConsoleView || ConsoleMode()!=ConsoleView || !ConsoleDeck) return false;
    FAquilaConsole C{*this,*ConsoleDeck,INDEX_NONE,ConsoleAspect,ConsoleWidth};
    if (ConsoleDeck->InspectClick(C.Point(UV,1.).GetSafeNormal())) return true;
    const int32 Key=ConsoleHit(UV);
    if (Key==INDEX_NONE) return false;
    UseConsole(Key);
    return true;
}

void AAquilaFlightPawn::PickFighterControl(FVector2D UV)
{
    ConsolePick(UV);
}

bool AAquilaFlightPawn::CloseReading()
{
    return ConsoleView && ConsoleDeck && ConsoleDeck->DismissInspection();
}

void AAquilaFlightPawn::DrawConsole(float Seconds)
{
    const int32 Page=ConsoleMode();
    if (Page!=ConsoleView) StowConsole();
    auto* PC=Cast<APlayerController>(GetController());
    if (!Page || !PC || !Camera) return;
    if (!ConsoleDeck)
    {
        ConsoleDeck=GetWorld()->SpawnActor<AAquilaAtlas>();
        if (!ConsoleDeck) return;
        ConsoleDeck->AttachToComponent(Camera,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
        ConsoleDeck->Mode=Game();
        ConsoleDeck->Plane=AAquilaAtlas::Raid;
        ConsoleDeck->PrepareTools();
        ConsoleDeck->Tools->AttachToComponent(ConsoleDeck->GetRootComponent(),FAttachmentTransformRules::SnapToTargetIncludingScale);
    }
    auto& D=*ConsoleDeck;
    D.SetActorHiddenInGame(false);
    ConsoleView=Page;
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    if (W<=0 || H<=0) return;
    ConsoleAspect=double(W)/H;
    ConsoleWidth=FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView*.5));
    D.LensPixel=FMath::Min(ConsoleWidth/820.,ConsoleWidth/(470.*ConsoleAspect));
    const double Near=FMath::Max(ArenaNear,CarrierNear);
    D.SetActorRelativeScale3D(FVector(Near>0. ? FMath::Max(.000025,Near/245.) : .083));
    D.Time+=Seconds;
    FAquilaConsole C{*this,D,INDEX_NONE,ConsoleAspect,ConsoleWidth};
    float X=0.f,Y=0.f;
    if (!FApp::IsUnattended())
    {
        const bool Visible=PC->GetMousePosition(X,Y);
        const FVector2D UV(X/W,Y/H);
        D.Focus=Visible ? ConsoleHit(UV) : INDEX_NONE;
        D.SurveyRay=Visible ? C.Point(UV,1.).GetSafeNormal() : FVector::ZeroVector;
    }
    ConsoleHits.Reset();
    D.Nodes.Reset();
    D.PrepareTools();
    D.TextCount=0;
    if (Page<5) C.Frame();
    if (Page==6) ServiceInstruments(C);
    else if (Page==5) ShopInstruments(C);
    else if (Page==2) FittingBench(C);
    else if (Page>=3) FighterConsole(C);
    else CarrierConsole(C);
    if (Page==1 && bIntercomOpen && D.PinIndex==INDEX_NONE && !D.SurveyRay.IsNearlyZero() &&
        D.FindInlay(D.SurveyRay)==INDEX_NONE && !Game()->InReplay() && !Game()->ShipMinds[int32(IntercomSpeaker())].LastLine.IsEmpty())
    {
        // Pressing the radio opens its last transmission on the dish itself.
        if (auto* Dish=D.Inlays.FindByPredicate([](const auto& T){ return T.Key==3070; }))
            D.SurveyRay=Dish->Center.GetSafeNormal();
    }
    D.ShowReading();
    if (Page==2)
    {
        const int32 Hover=D.Inlays.IsValidIndex(D.Reading) ? D.Inlays[D.Reading].Key : D.Focus;
        if (Hover!=BenchHover) { BenchHover=Hover; FittingHover(Hover); }
    }
    D.Tools->FinishFrame();
    for (int32 I=D.TextCount;I<D.Words.Num();++I) D.Words[I]->SetVisibility(false);
}
