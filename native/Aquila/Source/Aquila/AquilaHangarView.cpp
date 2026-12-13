#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
using EStage=EAquilaHangarStage;

FText TrialTitle(const FAquilaHangarTrial& Trial)
{
    using enum EAquilaHangarStage;
    switch (Trial.Stage)
    {
    case First: return INVTEXT("Battle one   /   Two fighters outbound");
    case Return: return INVTEXT("One fighter lost   /   Survivor returning");
    case Saved: return INVTEXT("Docked   /   Checkpoint saved");
    case Reloaded: return INVTEXT("Reloaded   /   Damage retained");
    case Repair: return INVTEXT("Hull repair   /   Aligning the wing");
    case Rearm: return INVTEXT("Rearming   /   Restocking both magazines");
    case Ready: return INVTEXT("Flight check   /   One fighter ready");
    case Second: return INVTEXT("Battle two   /   Survivor only");
    case Complete: return INVTEXT("Battle two   /   Survivor back in action");
    case Failed: return FText::FromString(Trial.Failure);
    }
    return {};
}

const FLinearColor Ice(.13f,.85f,1.f), Amber(1.f,.53f,.16f), Paper(.84f,.92f,1.f);
TSharedRef<STextBlock> HangarText(TAttribute<FText> Text,int32 Size,FLinearColor Color)
{
    return SNew(STextBlock).Text(Text).Font(FCoreStyle::GetDefaultFontStyle("Bold",Size)).ColorAndOpacity(Color);
}
}

void AAquilaFlightPawn::BeginHangarTrial()
{
    FParse::Value(FCommandLine::Get(),TEXT("AquilaHangarFrames="),HangarFrames);
    const auto* G=Game();
    const auto& Trial=G->HangarTrial.GetValue();
    if (!GEngine || !GEngine->GameViewport) return;
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const FLinearColor Panel(.006f,.017f,.032f,.94f);
    auto Berth=[&](int32 I)
    {
        auto IsLost=[this,I]()
        {
            const auto& T=Game()->HangarTrial.GetValue();
            if (T.Stage==EStage::Failed) return false;
            const auto Leg=T.Wing(Game()->Campaign).Fighters[I].Leg;
            return Leg==EAquilaEscortLeg::Vacant || Leg==EAquilaEscortLeg::Destroyed;
        };
        return SNew(SBorder).BorderImage(White).BorderBackgroundColor(Panel).Padding(0)
            [SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(5)[SNew(SBorder).BorderImage(White)
                .BorderBackgroundColor_Lambda([IsLost]() { return FSlateColor(IsLost() ? Amber : Ice); })]]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(20,0)
                [HangarText(FText::AsNumber(I+1),27,Paper)]
            + SHorizontalBox::Slot().FillWidth(1).Padding(0,12,6,12)[SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()[HangarText(TAttribute<FText>::CreateLambda([this,I,IsLost]()
                {
                    const auto& T=Game()->HangarTrial.GetValue();
                    if (T.Stage==EStage::Failed) return INVTEXT("Trial stopped");
                    if (IsLost()) return INVTEXT("Empty berth");
                    const auto& C=Game()->Campaign;
                    const auto& F=T.Wing(C).Fighters[I];
                    if (T.InBay())
                    {
                        if (F.Hull<F.FullHull) return INVTEXT("Damaged wing");
                        return T.Stage==EStage::Ready ? INVTEXT("Cleared for launch") : INVTEXT("Hull restored");
                    }
                    return FText::FromString(F.Activity(T.bGlacier,C.BattleTime,true));
                }),16,Paper)]
                + SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)[HangarText(TAttribute<FText>::CreateLambda([this,I,IsLost]()
                {
                    const auto& T=Game()->HangarTrial.GetValue();
                    if (T.Stage==EStage::Failed) return FText::GetEmpty();
                    if (IsLost()) return INVTEXT("Lost in battle one    /    No replacement");
                    const auto& F=T.Wing(Game()->Campaign).Fighters[I];
                    return FText::FromString(FString::Printf(TEXT("Hull  %.0f%%      Rounds  %d/%d      Guided  %d/%d"),
                        100.*F.Hull/F.FullHull,F.ShotsLeft,F.Magazine,F.SeekersLeft,F.SeekerCapacity));
                }),13,Ice)]]];
    };
    Overlay=SNew(SScaleBox).Stretch(EStretch::ScaleToFit).Visibility(EVisibility::HitTestInvisible)
        [SNew(SBox).WidthOverride(1536).HeightOverride(864)[SNew(SOverlay)
        + SOverlay::Slot().VAlign(VAlign_Top).Padding(36,24,36,0)
            [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Panel).Padding(22,14)
            [SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1)[SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()[HangarText(FText::FromString(
                    FString(Trial.Carrier()).ToUpper()+TEXT("     /     HANGAR TRIAL")),12,Ice)]
                + SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)[HangarText(
                    TAttribute<FText>::CreateLambda([this](){return TrialTitle(Game()->HangarTrial.GetValue());}),21,Paper)]]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[HangarText(
                TAttribute<FText>::CreateLambda([this]()
                {
                    if (Game()->HangarTrial->Stage==EStage::Complete) return INVTEXT("R    Replay from the save");
                    return Game()->bPaused ? INVTEXT("ESC    Resume") : INVTEXT("ESC    Pause");
                }),14,Paper)]]]
        + SOverlay::Slot().VAlign(VAlign_Bottom).Padding(36,0,36,24)
            [SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1).Padding(0,0,9,0)[Berth(0)]
            + SHorizontalBox::Slot().FillWidth(1).Padding(9,0,0,0)[Berth(1)]]]];
    GEngine->GameViewport->AddViewportWidgetContent(Overlay.ToSharedRef(),10);
}

int32 AAquilaFlightPawn::FirstServiceBerth() const
{
    const auto& Wing=Game()->Servicing;
    if (!Wing) return 0;
    const int32 Pages=FMath::Max(1,(Wing->Slots.Num()+1)/2);
    return 2*(FMath::FloorToInt(Wing->Age/2.)%Pages);
}

TSharedRef<SWidget> AAquilaFlightPawn::BuildWingService()
{
    const FLinearColor Back(.008f,.023f,.041f,.96f);
    auto Pad=[this,Back](int32 Lane)
    {
        return SNew(SBox).WidthOverride(394)[SNew(SBorder).Padding(FMargin(18,12))
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Back)
            [SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()[HangarText(TAttribute<FText>::CreateLambda([this,Lane]() {
                    if (!Game() || !Game()->Servicing) return FText::GetEmpty();
                    const auto& W=*Game()->Servicing;
                    const int32 I=FirstServiceBerth()+Lane;
                    const bool Occupied=W.Slots.IsValidIndex(I) && W.Slots[I].Leg==EAquilaEscortLeg::Berthed;
                    return FText::FromString(FString::Printf(TEXT("BERTH   %02d      /      %s"),I+1,
                        !W.Slots.IsValidIndex(I) ? TEXT("UNFITTED") : Occupied ? TEXT("ABOARD") : TEXT("EMPTY")));
                }),13,Ice)]
                + SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)[HangarText(TAttribute<FText>::CreateLambda([this,Lane]() {
                    if (!Game() || !Game()->Servicing) return FText::GetEmpty();
                    const auto& W=*Game()->Servicing;
                    const int32 I=FirstServiceBerth()+Lane;
                    if (!W.Slots.IsValidIndex(I)) return INVTEXT("No fighter assigned");
                    const auto& F=Game()->Campaign.DuelStats->Flight->Stores[int32(W.bGlacier)].Fighters[I];
                    if (F.Leg==EAquilaEscortLeg::Vacant) return INVTEXT("Fighter lost   ·   No replacement");
                    return FText::FromString(FString::Printf(TEXT("Hull %.0f%%  ·  %d rounds  ·  %d guided"),
                        F.Hull*100./F.FullHull,F.ShotsLeft,F.SeekersLeft));
                }),14,Paper)]]];
    };
    return SNew(SOverlay).Visibility_Lambda([this]() {
        return Game() && Game()->Servicing && !Game()->InShop() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
    })
    + SOverlay::Slot().VAlign(VAlign_Top).HAlign(HAlign_Center).Padding(0,23)
    [SNew(SBox).WidthOverride(800)[SNew(SBorder).Padding(FMargin(18,12))
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Back)
        [SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[HangarText(TAttribute<FText>::CreateLambda([this]() {
                if (!Game() || !Game()->Servicing) return FText::GetEmpty();
                const auto& W=*Game()->Servicing;
                return FText::FromString(FString::Printf(TEXT("%s  /  NEXT DUEL   ·   FIGHTERS %d/%d   ·   TURRETS %d/%d   ·   PARTS %d   ·   ESC %s"),
                    *FString(W.Carrier()).ToUpper(),W.Count(),W.Slots.Num(),FAquilaTurret::MountCount-W.EmptyMounts.Num(),
                    FAquilaTurret::MountCount,int32(W.HasParts()),Game()->bPaused ? TEXT("RESUME") : TEXT("PAUSE")));
            }),13,Ice)]
            + SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[HangarText(TAttribute<FText>::CreateLambda([this]() {
                if (!Game() || !Game()->Servicing) return FText::GetEmpty();
                const auto& W=*Game()->Servicing;
                using enum FAquilaDuelWing::EPhase;
                if (W.Count()==0) return INVTEXT("No fighters aboard   /   Carrier will fight alone");
                if (W.Phase()==Inspect) return INVTEXT("Checking recovered fighters");
                if (W.Phase()==Repair) return INVTEXT("Repairing hulls and restoring shields");
                if (W.Phase()==Rearm) return INVTEXT("Rearming fighters");
                return W.Count()==1 ? INVTEXT("One fighter ready for launch") : INVTEXT("Recovered fighters ready for launch");
            }),20,Paper)]]]]
    + SOverlay::Slot().VAlign(VAlign_Bottom).HAlign(HAlign_Center).Padding(0,22)
    [SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)[Pad(0)]
        + SHorizontalBox::Slot().AutoWidth()[Pad(1)]];
}

void AAquilaFlightPawn::ShowServiceDeck()
{
    const auto& Trial=Game()->HangarTrial;
    const auto& Wing=Game()->Servicing;
    const bool Glacier=Trial ? Trial->bGlacier : Wing->bGlacier;
    const auto& Store=Game()->Campaign.DuelStats->Flight->Stores[int32(Glacier)];
    const int32 Start=FirstServiceBerth();
    const int32 End=Trial ? 2 : FMath::Min(Start+2,Wing->Slots.Num());
    auto Occupied=[&](int32 I){ return I<End && Store.Fighters[I].Leg==EAquilaEscortLeg::Berthed; };
    const double Age=Trial ? Trial->Age : Wing->Age;
    const int32 Active=Occupied(Start) && Occupied(Start+1) ? Start+(FMath::FloorToInt(Age/2.)%2)
        : Occupied(Start) ? Start : Start+1;
    constexpr double Units=100.; // Human-scale service bay, independent of the exterior's scale.
    const double Center=Active%2 ? 26. : -26.;
    if (!ServiceDeck)
    {
        auto Fixture=[&](USceneComponent* Parent)
        {
            auto* Node=NewObject<USceneComponent>(this);
            Node->SetupAttachment(Parent);
            Node->RegisterComponent();
            return Node;
        };
        ServiceDeck=Fixture(RootComponent);
        ServiceDeck->SetRelativeScale3D(FVector(Units));
        auto Panel=[&](FVector P,FVector Size,int32 Mat,double Yaw=0.)
        {
            auto* Part=Shape(ServiceDeck,TEXT("/Engine/BasicShapes/Cube.Cube"),P,Size,Mat);
            Part->SetRelativeRotation(FRotator(0,Yaw,0));
            return Part;
        };
        Panel({0,0,-1.},{110.,170.,1.},1);
        for (int32 X=-4; X<=4; ++X)
            for (int32 Y=-5; Y<=5; ++Y)
                Panel({X*11.,Y*12.,-.36},{10.85,11.84,.26},(X+Y)%3 ? 1 : 6);
        for (double Y : {-26.,26.})
        {
            Panel({0,Y,-.09},{45.,44.,.3},1);
            for (int32 Lane=-4; Lane<=4; ++Lane)
                Panel({0,Y+Lane*4.4,.07},{42.,4.28,.14},Lane%2 ? 6 : 1);
            for (double Sign : {-1.,1.})
            {
                Panel({0,Y+Sign*20.6,.25},{45.,.5,.18},0);
                Panel({Sign*21.,Y,.24},{.18,36.,.14},7);
                Panel({0,Y+Sign*22.,.45},{50.,.85,.65},1);
                for (int32 K=-4; K<=4; ++K)
                {
                    Panel({K*4.4,Y+Sign*20.6,.4},{2.5,.18,.12},!Trial || Y==Center ? 2 : 0);
                    Panel({K*1.55+16.,Y+Sign*23.,.1},{.74,2.,.2},3,-32.);
                }
                for (double X : {-17.,17.})
                {
                    Panel({X,Y+Sign*17.,.21},{5.,.26,.12},7);
                    Panel({X,Y+Sign*17.,.21},{.26,5.,.12},7);
                }
                // Clamps sit under the fuselage. The outer strips guide the travelling service head.
                for (double X : {-7.,5.})
                {
                    Panel({X,Y+Sign*3.,.7},{4.,2.1,1.},0);
                    Panel({X,Y+Sign*3.,1.5},{2.6,1.3,1.65},1);
                    Panel({X,Y+Sign*3.,2.38},{2.8,1.45,.12},3);
                }
            }
            for (int32 K=-4; K<=4; ++K)
                Panel({K*4.3,Y,.2},{2.,.12,.08},0);
        }
        for (double Y : {-52.,0.,52.})
        {
            Panel({0,Y,0},{78.,3.5,.6},1);
            for (int32 K=-10; K<=10; ++K)
                Panel({K*3.,Y,.4},{1.3,2.9,.4},6);
        }
        for (double Y : {-1.,1.})
        {
            Panel({26.,Y*30.,2.5},{4.,58.,6.},6);
            Panel({23.8,Y*30.,4.7},{.25,57.,.32},2);
            for (int32 K=1; K<=10; ++K)
                Panel({24.,Y*(5.*K),3.},{1.3,1.65,6.},1);
        }
        ServiceArm=Fixture(ServiceDeck);
        constexpr auto Box=TEXT("/Engine/BasicShapes/Cube.Cube");
        Shape(ServiceArm,Box,{0,21.7,5.4},{2.8,2.,10.},0);
        Shape(ServiceArm,Box,{0,14.,10.},{1.6,17.2,1.25},1);
        Shape(ServiceArm,Box,{0,14.,10.7},{.4,16.,.15},3);
        Shape(ServiceArm,Box,{0,6.,9.},{2.1,2.2,3.},0);
        Shape(ServiceArm,Box,{0,6.,10.55},{1.25,1.5,.2},2);
        ServiceArc=Fixture(ServiceArm);
        Shape(ServiceArc,Box,{0,6.,6.3},{.18,.18,3.1},2);
        Shape(ServiceArc,TEXT("/Engine/BasicShapes/Sphere.Sphere"),{0,6.,5.3},{1.5,1.5,.88},7);
    }
    if (!ServiceDeck->IsVisible()) ServiceDeck->SetVisibility(true,true);
    for (int32 I=Start; I<End; ++I)
    {
        if (!Occupied(I)) continue;
        const auto& F=Store.Fighters[I];
        const int32 Index=int32(Glacier)*FAquilaCarrierStores::MaxFighters+I;
        if (!EscortModels[Index]) BuildFighterModel(Index,Glacier,ArmorFinish(Glacier,Game()->Campaign.Loadout.ForShip(Glacier).Armor));
        auto* Frame=EscortModels[Index].Get();
        Frame->SetVisibility(true,false);
        Frame->SetRelativeTransform(FTransform(FQuat::Identity,FVector(0,I%2 ? 26. : -26.,4.8)*Units,FVector(Units)));
        const double Bend=FMath::Clamp((F.FullHull-F.Hull)/15.,0.,1.);
        const bool Split=Bend>0. || !EscortIntact[Index];
        EscortShields[Index]->SetVisibility(false);
        if (EscortIntact[Index]) EscortIntact[Index]->SetVisibility(!Split);
        for (int32 K=0; K<3; ++K)
        {
            auto* Part=EscortPieces[3*Index+K].Get();
            Part->SetVisibility(Split,true);
            const double Tilt=K==1 ? Bend : 0.;
            Part->SetRelativeLocationAndRotation(FVector(-2.3,2.1,1.5)*Tilt,FRotator(0.,13.*Tilt,16.*Tilt));
        }
    }
    const bool Repairing=Trial ? Trial->Stage==EStage::Repair : Wing->Phase()==FAquilaDuelWing::EPhase::Repair;
    const bool Loading=Trial ? Trial->Stage==EStage::Rearm : Wing->Phase()==FAquilaDuelWing::EPhase::Rearm;
    const double PhaseAge=Trial ? Age : Age-2.-(Loading ? Wing->RepairTime() : 0.);
    const double Track=Repairing ? -9.+PhaseAge*2.5 : 6.-PhaseAge*3.;
    ServiceArm->SetVisibility((Repairing || Loading) && Occupied(Active),true);
    ServiceArm->SetRelativeLocation(FVector(Track,Center,0));
    ServiceArc->SetVisibility(Repairing && Occupied(Active),true);
    ServiceArc->SetRelativeScale3D(FVector(.86+.13*FMath::Sin(36.*PhaseAge),1.,1.));
    const FVector DeckEye(-3550,0,8330);
    Camera->SetRelativeLocationAndRotation(DeckEye,(FVector(0,0,310)-DeckEye).Rotation());
}

void AAquilaFlightPawn::ShowHangarTrial(float Seconds)
{
    auto* G=Game();
    auto& T=G->HangarTrial.GetValue();
    auto& C=G->Campaign;
    auto* PC=Cast<APlayerController>(GetController());
    if (!PC) return;
    const bool Capture=!HangarFrames.IsEmpty();
    if (!Capture && PC->WasInputKeyJustPressed(EKeys::Escape)) G->Command(8);
    if (!Capture && T.Stage==EStage::Complete && PC->WasInputKeyJustPressed(EKeys::R))
    {
        G->bPaused=false;
        T.Start(C,T.bGlacier,FPaths::GetPath(T.Checkpoint),true);
    }
    if (T.Stage==EStage::Failed)
    {
        if (Capture) FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    const auto& F=T.Wing(C).Fighters[T.Survivor];
    if (T.InBay())
    {
        // Keep the miniature battlefield out of the human-scale inspection shot.
        ObserverOrigin=FVector(0,0,2500000);
        CameraTarget=EAquilaCameraTarget::Free;
        RenderCampaign(0.f);
        ShowServiceDeck();
    }
    else
    {
        if (ServiceDeck && ServiceDeck->IsVisible()) ServiceDeck->SetVisibility(false,true);
        const int32 Focus=T.Stage==EStage::Return && T.Age<5. ? 1-T.Survivor : T.Survivor;
        if (!bObserverPlaced || CameraTarget==EAquilaCameraTarget::Free || WatchedFighter!=Focus)
            WatchEscort(T.bGlacier,Focus);
        const auto& Craft=T.Wing(C).Fighters[Focus];
        if (Craft.bExposed && Craft.Leg!=EAquilaEscortLeg::Launching && Craft.LandingAt<0.)
        {
            const auto Look=Craft.Attitude.RotateVector(FVector(1.,-.65,-.53)).Rotation();
            OrbitYaw=Look.Yaw;
            OrbitPitch=-Look.Pitch;
            OrbitDistance=FAquilaCarrierStores::FighterMetre(T.bGlacier)*ExteriorScale*76.;
        }
        UpdateCamera();
        RenderCampaign(G->bPaused ? 0.f : Seconds);
    }
    if (!Capture) return;

    const TCHAR* Label=nullptr;
    switch (T.Stage)
    {
    case EStage::First: if (F.GunShots>=4) Label=TEXT("first"); break;
    case EStage::Return: if (T.Age>2.) Label=TEXT("loss"); break;
    case EStage::Saved: if (T.Age>.8) Label=TEXT("docked"); break;
    case EStage::Reloaded: if (T.Age>1.5) Label=TEXT("reloaded"); break;
    case EStage::Repair: if (T.Age>3.) Label=TEXT("repair"); break;
    case EStage::Rearm: if (T.Age>2.) Label=TEXT("rearm"); break;
    case EStage::Ready: if (T.Age>.5) Label=TEXT("ready"); break;
    case EStage::Second: if (F.Leg==EAquilaEscortLeg::Launching && C.BattleTime-F.LegStarted>4.) Label=TEXT("launch"); break;
    case EStage::Complete:
        HangarEndTime+=Seconds;
        if (HangarEndTime>.4) Label=TEXT("complete");
        if (HangarEndTime>1.8 && !FScreenshotRequest::IsScreenshotRequested()) FPlatformMisc::RequestExit(false);
        break;
    default: break;
    }
    if (Label && LastHangarFrame!=int32(T.Stage) && !FScreenshotRequest::IsScreenshotRequested())
    {
        FScreenshotRequest::RequestScreenshot(HangarFrames/(FString(Label)+TEXT(".png")),true,false);
        LastHangarFrame=int32(T.Stage);
    }
}
