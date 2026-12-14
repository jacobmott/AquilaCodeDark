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
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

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
        if (!ShopDeck || !ShopDeck->ShopDeckReady()) G->WingError=TEXT("Crew route unavailable");
        if (!Workshop->Fits()) G->WingError=TEXT("Check fighter clearance before ordering");
    }
    Workshop->Display(Wing,*Camera,bDeckView);
    auto* PC=Cast<APlayerController>(ShopVisitor ? ShopVisitor->GetController() : GetController());
    if (!PC) return;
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

namespace
{
const FLinearColor PaperShop(.89f,.956f,1.f), AquaShop(.21f,.88f,1.f), GoldShop(1.f,.69f,.23f);
TSharedRef<SWidget> ShopLabel(TAttribute<FText> Text,int32 Size,FLinearColor Color=PaperShop)
{
    return SNew(STextBlock).Text(Text).Font(FCoreStyle::GetDefaultFontStyle("Bold",Size)).ColorAndOpacity(Color);
}
}

TSharedRef<SWidget> AAquilaFlightPawn::BuildShopPanel()
{
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const FLinearColor Back(.005f,.014f,.026f,.96f);
    auto Button=[](TAttribute<FText> Title,FOnClicked Action,bool Primary=false)
    {
        return SNew(SButton).OnClicked(Action).ContentPadding(FMargin(18,11))
            .ButtonColorAndOpacity(Primary ? FLinearColor(.035f,.65f,.64f) : FLinearColor(.12f,.27f,.38f))
            .HAlign(HAlign_Center)[ShopLabel(Title,15)];
    };
    auto Order=Button(INVTEXT("Build fighter"),FOnClicked::CreateLambda([this](){
        OrderShop(); return FReply::Handled();
    }),true);
    Order->SetVisibility(TAttribute<EVisibility>::CreateLambda([this](){
        if (!Game() || !Game()->InShop()) return EVisibility::Collapsed;
        const auto& Wing=Game()->Servicing.GetValue();
        return Wing.CanOrder(false) ? EVisibility::Visible : EVisibility::Collapsed;
    }));
    auto Turret=Button(INVTEXT("Build turret"),FOnClicked::CreateLambda([this](){
        OrderShop(true); return FReply::Handled();
    }),true);
    Turret->SetVisibility(TAttribute<EVisibility>::CreateLambda([this](){
        return Game() && Game()->InShop() && Game()->Servicing->CanOrder(true) ?
            EVisibility::Visible : EVisibility::Collapsed;
    }));
    auto Next=Button(TAttribute<FText>::CreateLambda([this](){
        return Game() && Game()->InShop() && (Game()->Servicing->CanOrder(false) || Game()->Servicing->CanOrder(true)) ?
            INVTEXT("Save parts and fly") : INVTEXT("Next duel");
    }),FOnClicked::CreateLambda([this](){ EndShop(false); return FReply::Handled(); }));
    Next->SetEnabled(TAttribute<bool>::CreateLambda([this](){
        return Game() && Game()->InShop() && !Game()->Servicing->InProgress();
    }));
    return SNew(SOverlay).Visibility_Lambda([this](){
        return Game() && Game()->InShop() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
    })
    + SOverlay::Slot().VAlign(VAlign_Top).HAlign(HAlign_Center).Padding(0,16)
    [SNew(SBox).WidthOverride(1024)[SNew(SBorder).BorderImage(White).BorderBackgroundColor(Back).Padding(FMargin(19,12))
        [SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()
        [ShopLabel(TAttribute<FText>::CreateLambda([this](){
            if (!Game() || !Game()->InShop()) return FText::GetEmpty();
            const auto& W=Game()->Servicing.GetValue();
            return FText::FromString(FString::Printf(TEXT("%s  /  MACHINE SHOP   ·   DUEL %02d   ·   PARTS %d/1   ·   FIGHTERS %d/%d   ·   TURRETS %d/%d"),
                *FString(W.Carrier()).ToUpper(),W.Supply.Duel,int32(W.HasParts()),W.Count(),W.Slots.Num(),
                FAquilaTurret::MountCount-W.EmptyMounts.Num(),FAquilaTurret::MountCount));
        }),14,AquaShop)]
        + SVerticalBox::Slot().AutoHeight().Padding(0,5,0,7)
        [ShopLabel(TAttribute<FText>::CreateLambda([this](){
            const auto* G=Game();
            if (!G || !G->InShop()) return FText::GetEmpty();
            if (!G->WingError.IsEmpty()) return FText::FromString(G->WingError);
            if (G->bPaused) return INVTEXT("Paused   /   P to resume");
            const auto& W=G->Servicing.GetValue();
            const FText Destination=ShopDestination();
            if (!Destination.IsEmpty() && !W.InProgress()) return Destination;
            if (W.MountJob!=INDEX_NONE)
            {
                const TCHAR* Stage=W.Work<10. ? TEXT("Packing order") : W.Work<18. ? TEXT("Moving to dispatch") :
                    W.InProgress() ? TEXT("Deck handoff") : TEXT("Turret delivered");
                return FText::FromString(FString::Printf(TEXT("%s    /    Turret slot %02d    ·    %d%%"),
                    Stage,W.MountJob+1,int32(100.*W.Work/W.DeliverySeconds)));
            }
            if (!W.HasOrder())
            {
                if (!W.EmptyMounts.IsEmpty())
                {
                    const FString Slots=W.Vacancy()!=INDEX_NONE ?
                        FString::Printf(TEXT("Berth %02d or turret slot %02d"),W.Vacancy()+1,W.EmptyMounts[0]+1) :
                        FString::Printf(TEXT("Turret slot %02d"),W.EmptyMounts[0]+1);
                    return FText::FromString(W.HasParts() ? Slots+TEXT("    /    One set buys one job") :
                        TEXT("No parts left    /    Turret slot ")+FString::Printf(TEXT("%02d empty"),W.EmptyMounts[0]+1));
                }
                if (W.Vacancy()==INDEX_NONE) return INVTEXT("No empty berths");
                if (!W.HasParts()) return INVTEXT("No parts left   /   Continue with the surviving wing");
                return FText::FromString(FString::Printf(TEXT("Berth %02d empty    ·    One set of parts builds one fighter"),W.Vacancy()+1));
            }
            const TCHAR* Phase=W.Work<4. ? TEXT("Positioning fuselage") : W.Work<9. ? TEXT("Joining wings") :
                W.Work<12. ? TEXT("Checking assembly") : W.Work<13. ? TEXT("Opening hangar") :
                W.Work<25. ? TEXT("Transferring to hangar") : W.InProgress() ? TEXT("Securing cart") : TEXT("Fighter delivered");
            return FText::FromString(FString::Printf(TEXT("%s    /    Berth %02d    ·    %d%%"),Phase,W.Job+1,
                int32(100.*W.Work/W.DeliverySeconds)));
        }),20)]
        + SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(5)[SNew(SProgressBar)
            .FillColorAndOpacity(GoldShop).Percent_Lambda([this]()->TOptional<float>{
                return Game() && Game()->InShop() ? float(Game()->Servicing->Work/FAquilaDuelWing::DeliverySeconds) : 0.f;
            })]]]]]
    + SOverlay::Slot().VAlign(VAlign_Bottom).HAlign(HAlign_Center).Padding(0,20)
    [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Back).Padding(10)
        [SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SHorizontalBox)
            .Visibility_Lambda([this](){return ShopVisitor ? EVisibility::Collapsed : EVisibility::Visible;})
            + SHorizontalBox::Slot().AutoWidth().Padding(3,0)[Button(INVTEXT("Crew route"),
                FOnClicked::CreateLambda([this](){WalkShop(true);return FReply::Handled();}))]
            + SHorizontalBox::Slot().AutoWidth().Padding(3,0)[Button(INVTEXT("Walk gallery"),
                FOnClicked::CreateLambda([this](){WalkShop();return FReply::Handled();}))]
            + SHorizontalBox::Slot().AutoWidth().Padding(3,0)[Button(TAttribute<FText>::CreateLambda([this](){
                return bDeckView ? INVTEXT("Follow cart") : INVTEXT("Hangar view");
            }),FOnClicked::CreateLambda([this](){bDeckView=!bDeckView;return FReply::Handled();}))]
            + SHorizontalBox::Slot().AutoWidth().Padding(3,0)[Button(INVTEXT("Save and exit"),
                FOnClicked::CreateLambda([this](){EndShop(true);return FReply::Handled();}))]]
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,6,0,0)[SNew(SHorizontalBox)
            .Visibility_Lambda([this](){return ShopVisitor ? EVisibility::Collapsed : EVisibility::Visible;})
            + SHorizontalBox::Slot().AutoWidth().Padding(3,0)[Order]
            + SHorizontalBox::Slot().AutoWidth().Padding(3,0)[Turret]
            + SHorizontalBox::Slot().AutoWidth().Padding(3,0)[Next]]
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(6,6,6,0)
        [ShopLabel(TAttribute<FText>::CreateLambda([this](){
            if (!Game() || !Game()->InShop()) return FText::GetEmpty();
            const auto& W=*Game()->Servicing;
            FString Options;
            if (W.CanOrder(false)) Options+=TEXT("B   Fighter     ·     ");
            if (W.CanOrder(true)) Options+=TEXT("T   Turret     ·     ");
            if (!ShopVisitor) return FText::FromString(Options+TEXT("J   Crew route     ·     V   Gallery     ·     P   Pause     ·     Autosave"));
            if (ShopVisitor->LookingAtPilot()) return INVTEXT("Pilot     ·     Release Z to return");
            if (Workshop && Workshop->PilotInReach(ShopVisitor->GetActorLocation()))
            {
                if (ShopLeg==EShopLeg::Gallery) return INVTEXT("Hold Z   Pilot     ·     WASD   Walk     ·     Tab   Leave gallery");
                if (ShopLeg==EShopLeg::Delivery) return INVTEXT("Hold Z   Pilot     ·     R   Walk back     ·     Tab   Shop controls");
            }
            if (ShopLeg!=EShopLeg::Gallery) return FText::FromString(ShopWalkHint());
            return bFollowCart ? INVTEXT("Following delivery     ·     Mouse   Look     ·     WASD   Take over     ·     Tab   Leave gallery") :
                FText::FromString(Options+TEXT("WASD   Walk     ·     Mouse   Look     ·     F   Follow     ·     Tab   Leave gallery"));
        }),13,AquaShop)]]];
}
