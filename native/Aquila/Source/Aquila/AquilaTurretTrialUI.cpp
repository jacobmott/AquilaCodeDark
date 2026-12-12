#include "AquilaTurretTrial.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
const TCHAR* CaseName(EAquilaTrialCase Case)
{
    switch (Case)
    {
    case EAquilaTrialCase::Supply: return TEXT("Magazine feed");
    case EAquilaTrialCase::Shield: return TEXT("Shield contact");
    case EAquilaTrialCase::Armor: return TEXT("Armor contact");
    case EAquilaTrialCase::Breach: return TEXT("Empty breach");
    case EAquilaTrialCase::Barrel: return TEXT("One barrel");
    case EAquilaTrialCase::Power: return TEXT("Shared power");
    case EAquilaTrialCase::Spill: return TEXT("Local ammunition spill");
    case EAquilaTrialCase::Ignition: return TEXT("Local ammunition ignition");
    case EAquilaTrialCase::Exchange: return TEXT("Live turret exchange");
    default: return TEXT("");
    }
}
}

FString AAquilaTurretTrial::Status() const
{
    const auto& S=Range.TrialSupply.GetValue();
    if (Case==EAquilaTrialCase::Exchange)
    {
        if (ExchangeStage==0) return TEXT("Both turrets fire. Watch the first hull hit reach the marked barrel.");
        if (ExchangeStage==1) return TEXT("One barrel is down. Its twin can return fire.");
        return TEXT("The next marked hit reached loaded rounds. The turret is silent.");
    }
    if (Case==EAquilaTrialCase::Supply)
    {
        if (!S.bFeed) return S.Loaded[0] || S.Loaded[1] ? TEXT("Feed interrupted. Loaded rounds can still fire.") :
            TEXT("No rounds at the gun. The magazine still holds the reserve.");
        if (!S.Reserve && S.Destination==INDEX_NONE && !S.Loaded[0] && !S.Loaded[1]) return TEXT("Magazine empty. Replay to restock.");
        return Range.BattleTime<4.4 ? TEXT("Watch the amber round travel from the magazine to the gun.") :
            TEXT("Feed restored. Fresh rounds are arriving.");
    }
    switch (Contact)
    {
    case EAquilaTrialContact::Shield: return TEXT("The shield caught the shot. Both barrels can fire.");
    case EAquilaTrialContact::Armor: return TEXT("The armor held. Both barrels can fire.");
    case EAquilaTrialContact::Empty: return TEXT("The shell is open. The shot missed the equipment.");
    case EAquilaTrialContact::BarrelA:
    case EAquilaTrialContact::BarrelB: return TEXT("One barrel is down. Watch its twin return fire.");
    case EAquilaTrialContact::Power: return TEXT("Power lost. Both barrels are quiet.");
    case EAquilaTrialContact::Loader: return Case==EAquilaTrialCase::Ignition ?
        TEXT("The local rounds ignited. The magazine still holds its reserve.") :
        TEXT("Loose rounds spilled from the gun. Reloading has stopped.");
    default: return TEXT("Watch the incoming practice shot.");
    }
}

TSharedRef<SWidget> AAquilaTurretTrial::Controls(FSimpleDelegate Leave)
{
    auto Bar=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4,3));
    auto Add=[&](TAttribute<FText> Name, TFunction<void()> Click)
    {
        Bar->AddSlot()[SNew(SButton).Text(Name).ContentPadding(FMargin(10,5))
            .ButtonColorAndOpacity(FLinearColor(.14f,.23f,.29f)).ForegroundColor(FLinearColor::White)
            .OnClicked_Lambda([Click=MoveTemp(Click)]() { Click(); return FReply::Handled(); })];
    };
    Add(INVTEXT("Watch exchange"),[this](){ Restart(EAquilaTrialCase::Exchange); SetCutaway(false); InspectGun(true); bTour=false; bPaused=false; });
    Add(INVTEXT("Previous"),[this](){ SwitchCase(-1); });
    Add(INVTEXT("Replay"),[this](){ Restart(Case); });
    Add(INVTEXT("Next"),[this](){ SwitchCase(1); });
    Add(TAttribute<FText>::CreateLambda([this](){ return bPaused ? INVTEXT("Resume") : INVTEXT("Pause"); }),[this](){ bPaused=!bPaused; });
    Add(TAttribute<FText>::CreateLambda([this](){ return bTour ? INVTEXT("Stay on this case") : INVTEXT("Play all cases"); }),[this](){ bTour=!bTour; });
    Add(TAttribute<FText>::CreateLambda([this](){ return bCutaway ? INVTEXT("Show carrier deck") : INVTEXT("Show cutaway"); }),[this](){ SetCutaway(!bCutaway); });
    Add(TAttribute<FText>::CreateLambda([this](){ return bGunView ? INVTEXT("Wide view") : INVTEXT("Inspect turret"); }),[this](){ InspectGun(!bGunView); });
    auto Feed=SNew(SButton).ContentPadding(FMargin(10,5)).ButtonColorAndOpacity(FLinearColor(.14f,.23f,.29f))
        .ForegroundColor(FLinearColor::White)
        .Visibility_Lambda([this](){ return Case==EAquilaTrialCase::Supply ? EVisibility::Visible : EVisibility::Collapsed; })
        .Text_Lambda([this](){ return Range.TrialSupply->bFeed ? INVTEXT("Interrupt feed") : INVTEXT("Restore feed"); })
        .OnClicked_Lambda([this](){ bAutomaticFeed=false; Range.TrialSupply->bFeed=!Range.TrialSupply->bFeed; return FReply::Handled(); });
    Bar->AddSlot()[Feed];
    Add(INVTEXT("Back to fitting"),[Leave](){ Leave.ExecuteIfBound(); });
    return SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(18)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.018f,.035f,.05f,.91f))
            .Padding(FMargin(13,9))[SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(bGlacier ? INVTEXT("Glacier Tongue  /  Twin turret") : INVTEXT("Delta Tree  /  Twin turret"))
                    .Font(FCoreStyle::GetDefaultFontStyle("Regular",13)).ColorAndOpacity(FLinearColor(.68f,.83f,.85f))]
                + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this](){ return FText::FromString(CaseName(Case)); })
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold",22)).ColorAndOpacity(FLinearColor::White)]
                + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this](){ return FText::FromString(Status()); })
                    .Font(FCoreStyle::GetDefaultFontStyle("Regular",13)).ColorAndOpacity(FLinearColor(.86f,.93f,.93f))]]]
        + SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom).Padding(18,8)
        [SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(INVTEXT("Right-drag or arrow keys to orbit. Scroll to zoom."))
                .Font(FCoreStyle::GetDefaultFontStyle("Regular",12)).ColorAndOpacity(FLinearColor(.82f,.88f,.9f))]
            + SVerticalBox::Slot().AutoHeight().Padding(0,4)[Bar]];
}

void AAquilaFlightPawn::OpenTurretTrial()
{
    auto* PC=Cast<APlayerController>(GetController());
    if (!PC || !Game() || Game()->Session()!=EAquilaSession::Simulator || TrialStation || !GEngine->GameViewport) return;
    Game()->bFittingOpen=true;
    const FTransform StationPose(FVector(0,0,900000));
    TrialStation=GetWorld()->SpawnActorDeferred<AAquilaTurretTrial>(AAquilaTurretTrial::StaticClass(),StationPose);
    if (!TrialStation) return;
    TrialStation->SetReviewShip(bFitEnemy);
    TrialStation->FinishSpawning(StationPose);
    TrialOverlay=TrialStation->Controls(FSimpleDelegate::CreateUObject(this,&AAquilaFlightPawn::CloseTurretTrial));
    if (Overlay) Overlay->SetVisibility(EVisibility::Collapsed);
    GEngine->GameViewport->AddViewportWidgetContent(TrialOverlay.ToSharedRef(),20);
    PC->SetViewTarget(TrialStation);
    PC->bShowMouseCursor=true;
}

void AAquilaFlightPawn::CloseTurretTrial()
{
    if (TrialOverlay && GEngine && GEngine->GameViewport)
        GEngine->GameViewport->RemoveViewportWidgetContent(TrialOverlay.ToSharedRef());
    TrialOverlay.Reset();
    if (Overlay) Overlay->SetVisibility(EVisibility::SelfHitTestInvisible);
    if (auto* PC=Cast<APlayerController>(GetController())) PC->SetViewTarget(this);
    if (IsValid(TrialStation)) TrialStation->Destroy();
    TrialStation=nullptr;
}
