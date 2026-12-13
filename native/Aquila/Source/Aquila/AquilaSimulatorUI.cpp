#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaGunRig.h"
#include "AquilaDuelContact.h"
#include "Camera/CameraComponent.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Brushes/SlateColorBrush.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SCanvas.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
const FLinearColor PanelColor(0.015f, 0.032f, 0.051f, 0.96f);
const FLinearColor Bright(0.87f, 0.94f, 0.98f);
const FLinearColor Cyan(0.38f, 0.84f, 0.90f);

const TCHAR* WeaponName(EAquilaWeapon W)
{
    return AquilaWeapons::Models[int32(W)].Name;
}

const TCHAR* ArmorName(EAquilaArmor Armor)
{
    const auto Plate = AquilaDefenses::Plate(Armor);
    return Plate ? AquilaDefenses::Models[int32(Plate.GetValue())].Name : TEXT("Bare hull");
}

FString SideTitle(EAquilaHullSide Side)
{
    FString Name=AquilaArmorSections::Name(Side);
    Name[0]=FChar::ToUpper(Name[0]);
    return Name;
}

FString BatterySummary(const FAquilaShipLoadout& Fit)
{
    if (!Fit.Rack) return {};
    const FAquilaTurret* First = nullptr;
    int32 Total = 0;
    bool bMixed = false;
    for (const auto& T : Fit.Rack->Stock)
    {
        if (T.Mount == INDEX_NONE) continue;
        ++Total;
        if (!First) First = &T;
        bMixed |= T.Weapon != First->Weapon || FCString::Strcmp(T.RoundsName(), First->RoundsName()) != 0;
    }
    if (!First) return TEXT("Empty mounts");
    if (bMixed) return FString::Printf(TEXT("%d turrets · Mixed loadout"), Total);
    return FString::Printf(TEXT("%d × %s · %s"), Total, WeaponName(First->Weapon), First->RoundsName());
}

TSharedRef<STextBlock> Label(TAttribute<FText> Text, int32 Size, bool bHeading = false)
{
    return SNew(STextBlock).Text(Text)
        .Font(FCoreStyle::GetDefaultFontStyle(bHeading ? "Bold" : "Regular", Size))
        .ColorAndOpacity(bHeading ? Cyan : Bright);
}

TSharedRef<SButton> Action(TAttribute<FText> Text, FOnClicked Click, const FText& Tip = FText::GetEmpty())
{
    return SNew(SButton).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(13, 8))
        .ButtonColorAndOpacity(FLinearColor(0.10f, 0.25f, 0.31f)).ToolTipText(Tip).OnClicked(Click)[Label(Text, 15)];
}
}

TSharedRef<SWidget> AAquilaFlightPawn::BuildModeMenu()
{
    auto Reopen=[this](bool Glacier)
    {
        return SNew(SBox).Visibility_Lambda([this,Glacier]() {
            return Game() && Game()->HasSavedWing[int32(Glacier)] ? EVisibility::Visible : EVisibility::Collapsed;
        })[SNew(SVerticalBox)
          + SVerticalBox::Slot().AutoHeight()[Action(Glacier ? INVTEXT("Resume Glacier Tongue") : INVTEXT("Resume Delta Tree"),
            FOnClicked::CreateLambda([this,Glacier](){ ContinueDuel(Glacier); return FReply::Handled(); }),
            INVTEXT("Reopen the last saved simulator wing or job. Campaign progress stays separate."))]
          + SVerticalBox::Slot().AutoHeight()[Action(Glacier ? INVTEXT("Glacier machine shop") : INVTEXT("Delta machine shop"),
            FOnClicked::CreateLambda([this,Glacier](){ ContinueDuel(Glacier,true); return FReply::Handled(); }))]];
    };
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(PanelColor).Padding(24)
        .Visibility_Lambda([this]() { return Game() && Game()->Session() == EAquilaSession::Menu ? EVisibility::Visible : EVisibility::Collapsed; })
        [SNew(SBox).WidthOverride(350)[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[Label(INVTEXT("Aquila"), 36, true)]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 16, 0, 0)[Action(INVTEXT("Play Match"),
                FOnClicked::CreateLambda([this]() {
                    Game()->PlayMatch();
                    ResetSessionView();
                    return FReply::Handled();
                }))]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)[Action(INVTEXT("Combat Simulator"),
                FOnClicked::CreateLambda([this]() {
                    Game()->StartDuel(FAquilaDuelLoadout::Carriers(),true);
                    ResetSessionView();
                    return FReply::Handled();
                }))]
            + SVerticalBox::Slot().AutoHeight()[Reopen(false)]
            + SVerticalBox::Slot().AutoHeight()[Reopen(true)]
            + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() {
                return Game() ? FText::FromString(Game()->WingError) : FText::GetEmpty();
            })]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)[Action(INVTEXT("Boarding Test"),
                FOnClicked::CreateLambda([this]() {
                    Game()->TravelToBoarding(true);
                    return FReply::Handled();
                }), INVTEXT("Board Glacier Tongue or Delta Tree."))]]];
}

TSharedRef<SWidget> AAquilaFlightPawn::BuildDuelPanel()
{
    static const FProgressBarStyle MeterStyle = FProgressBarStyle()
        .SetBackgroundImage(FSlateColorBrush(FLinearColor(0.012f,0.024f,0.036f)))
        .SetFillImage(FSlateColorBrush(FLinearColor::White));
    static const FNumberFormattingOptions PercentFormat = FNumberFormattingOptions().SetMaximumFractionalDigits(1);
    auto Health = [this](bool bSentinel)
    {
        auto Meter = [this, bSentinel](bool bShield)
        {
            auto Level = [this, bSentinel, bShield]() -> float
            {
                if (!Game()) return 0;
                const auto& C = Game()->Campaign;
                if (bSentinel) return bShield ? C.EnemyShield : C.EnemyHull;
                return bShield ? C.Shield : C.Hull;
            };
            const FLinearColor Color = bShield ? FLinearColor(0.13f,0.77f,1.f) : FLinearColor(1.f,0.47f,0.19f);
            return SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(58)
                    [Label(bShield ? INVTEXT("Shield") : INVTEXT("Hull"), 13)]]
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SBox).HeightOverride(8)
                    [SNew(SProgressBar).Style(&MeterStyle).BarFillStyle(EProgressBarFillStyle::Scale).BorderPadding(FVector2D::ZeroVector)
                        .FillColorAndOpacity(Color).Percent_Lambda([Level]() -> TOptional<float> { return Level() / 100.f; })]]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6,0,0,0)[SNew(SBox).WidthOverride(56).HAlign(HAlign_Right)
                    [Label(TAttribute<FText>::CreateLambda([Level]() { return FText::AsPercent(Level() / 100., &PercentFormat); }), 13)]];
        };
        return SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[Label(bSentinel ? INVTEXT("Glacier Tongue") : INVTEXT("Delta Tree"), 15, true)]
            + SVerticalBox::Slot().AutoHeight()[SNew(SBox)
                .Visibility_Lambda([this](){ const auto* G=Game(); return G && G->Campaign.DuelStats && G->Campaign.DuelStats->Flight ?
                    EVisibility::Visible : EVisibility::Collapsed; })
                [Label(TAttribute<FText>::CreateLambda([this,bSentinel](){
                    const auto* G=Game();
                    if (!G || !G->Campaign.DuelStats || !G->Campaign.DuelStats->Flight) return FText::GetEmpty();
                    const auto& Flight=G->Campaign.DuelStats->Flight.GetValue();
                    const FString Reason=Flight.Drives[int32(bSentinel)].bPowered ? Flight.Helms[int32(bSentinel)].Description() : TEXT("Engines cut");
                    return FText::FromString(TEXT("Helm · ")+Reason);
                }),14,true)]]
            + SVerticalBox::Slot().AutoHeight()[Label(TAttribute<FText>::CreateLambda([this, bSentinel]() {
                if (!Game()) return FText::GetEmpty();
                const auto& Fit = Game()->Campaign.Loadout.ForShip(bSentinel);
                return FText::FromString(BatterySummary(Fit));
            }), 14)]
            + SVerticalBox::Slot().AutoHeight()[Label(TAttribute<FText>::CreateLambda([this, bSentinel]() {
                if (!Game()) return FText::GetEmpty();
                const auto& Fit = Game()->Campaign.Loadout.ForShip(bSentinel);
                const auto& Stats = Game()->Campaign.DuelStats;
                const TCHAR* Shield = Fit.bShield ? TEXT("Standard shield") : TEXT("No shield");
                if (Fit.bShield && Fit.bReserveCapacitor && Stats)
                    Shield = Stats->bReserveSpent[bSentinel] ? TEXT("Shield · Reserve spent") : TEXT("Shield · Reserve ready");
                return FText::FromString(FString::Printf(TEXT("%s  ·  %s"), ArmorName(Fit.Armor), Shield));
            }), 13)]
            + SVerticalBox::Slot().AutoHeight()[SNew(SBox)
                .Visibility_Lambda([this]() {
                    const auto* G=Game();
                    return G && G->Campaign.DuelStats && G->Campaign.DuelStats->Flight ? EVisibility::Visible : EVisibility::Collapsed;
                })
                [Label(TAttribute<FText>::CreateLambda([this,bSentinel]() {
                    const auto* G=Game();
                    if (!G || !G->Campaign.DuelStats || !G->Campaign.DuelStats->Flight) return FText::GetEmpty();
                    const auto& C=G->Campaign;
                    const auto& Fit=C.Loadout.ForShip(bSentinel);
                    const auto& Guard=C.DuelStats->Flight->Protection[int32(bSentinel)];
                    FString Status=TEXT("No reinforced belt");
                    if (Fit.ReinforcedSide!=EAquilaHullSide::None)
                        Status=FString::Printf(TEXT("%s belt %s"),*SideTitle(Fit.ReinforcedSide),
                            Guard.BeltCondition());
                    if (Fit.bShieldRecharger && (bSentinel ? C.EnemyHull : C.Hull)>0.)
                    {
                        if (C.BattleTime-Guard.LastPulse<1.5) Status+=TEXT("  ·  Shield pulse");
                        else if ((bSentinel ? C.EnemyShield : C.Shield)<100. && C.bBattle) Status+=TEXT("  ·  Recharging");
                    }
                    return FText::FromString(Status);
                }),13)]]
            + SVerticalBox::Slot().AutoHeight()[SNew(SBox).Visibility_Lambda([this]() {
                const auto* G=Game();
                return G && G->Campaign.DuelStats && G->Campaign.DuelStats->Flight ? EVisibility::Visible : EVisibility::Collapsed;
            })[Label(TAttribute<FText>::CreateLambda([this,bSentinel]() {
                const auto* G=Game();
                if (!G || !G->Campaign.DuelStats || !G->Campaign.DuelStats->Flight) return FText::GetEmpty();
                const auto& C=G->Campaign;
                const auto& Flight=C.DuelStats->Flight.GetValue();
                const auto& Store=Flight.Stores[int32(bSentinel)];
                const auto& Plate=Flight.Protection[int32(bSentinel)];
                const auto& Fit=C.Loadout.ForShip(bSentinel);
                if (Store.CoreFailing()) return INVTEXT("Core failing · final transmission");
                if (C.BattleTime-Store.LastDecoyHit<3.) return INVTEXT("Echo decoy drew off a seeker");
                if (C.BattleTime-Plate.LastPlateAt<5.)
                    return FText::FromString(FString::Printf(TEXT("Reserve plate deployed · %s"),AquilaArmorSections::Name(Plate.LastPlateSide)));
                return FText::FromString(FString::Printf(TEXT("%s  ·  %d plates  ·  %d decoys"),
                    Fit.bEscort ? *Store.Status(Fit.EmbarkedFighters()) : TEXT("No fighters fitted"),Fit.bReservePlates ? Plate.SpareCount-Plate.PlatesUsed : 0,
                    Fit.bEchoDecoys ? Store.DecoyCapacity-Store.DecoysUsed : 0));
            }),13)]]
            + SVerticalBox::Slot().AutoHeight().Padding(0,2)[Meter(true)]
            + SVerticalBox::Slot().AutoHeight()[Meter(false)]
            + SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)[Label(TAttribute<FText>::CreateLambda([this, bSentinel]() {
                if (!Game() || !Game()->Campaign.DuelStats) return FText::GetEmpty();
                const auto& C = Game()->Campaign;
                const auto& T = C.DuelStats->Shots[bSentinel ? 1 : 0];
                return FText::FromString(FString::Printf(TEXT("Hits %d  ·  Blocked %d  ·  Intercepted %d"), T.Hits, T.Blocked, T.Intercepted));
            }), 13)];
    };
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(PanelColor).Padding(FMargin(16, 10))
        .Visibility_Lambda([this]() { return Game() && Game()->Session() == EAquilaSession::Simulator && !Game()->bFittingOpen && !Game()->Servicing ?
            EVisibility::Visible : EVisibility::Collapsed; })
        [SNew(SBox).MinDesiredWidth(770)[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(INVTEXT("Combat Simulator"), 18, true)]
                + SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Right).VAlign(VAlign_Center)[Label(TAttribute<FText>::CreateLambda([this]() {
                    if (!Game()) return FText::GetEmpty();
                    const auto& C = Game()->Campaign;
                    return FText::FromString(FString::Printf(TEXT("%.0f s"), C.BattleTime));
                }), 14)]]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 6)[SNew(SHorizontalBox)
                .Visibility_Lambda([this](){ return WatchingReceiver() ? EVisibility::Collapsed : EVisibility::Visible; })
                + SHorizontalBox::Slot().FillWidth(1).Padding(0,0,22,0)[Health(false)]
                + SHorizontalBox::Slot().FillWidth(1)[Health(true)]]
            + SVerticalBox::Slot().AutoHeight()[Label(TAttribute<FText>::CreateLambda([this]() {
                if (!Game()) return FText::GetEmpty();
                const auto& C = Game()->Campaign;
                if (!Game()->WingError.IsEmpty()) return FText::FromString(Game()->WingError);
                if (C.CoreFailing(false) && C.CoreFailing(true)) return INVTEXT("Both cores are failing.");
                if (C.CoreFailing(false)) return INVTEXT("Delta Tree is breaking apart.");
                if (C.CoreFailing(true)) return INVTEXT("Glacier Tongue is breaking apart.");
                if (C.Hull <= 0 && C.EnemyHull <= 0) return INVTEXT("Both ships destroyed.");
                if (FAquilaDuelWing::HasWinner(C) && C.Rounds.IsEmpty() && C.DuelStats->ScreenShots.IsEmpty())
                {
                    const bool Glacier=C.EnemyHull>0.;
                    const TCHAR* Winner=Glacier ? TEXT("Glacier Tongue") : TEXT("Delta Tree");
                    if (!FAquilaDuelWing::Recovered(C))
                        return FText::FromString(FString::Printf(TEXT("%s won   ·   Waiting for fighters to land"),Winner));
                    const auto& Store=C.DuelStats->Flight->Stores[int32(Glacier)];
                    const int32 Size=C.Loadout.ForShip(Glacier).EmbarkedFighters();
                    int32 Parked=0;
                    for (int32 I=0; I<Size; ++I) Parked+=Store.Fighters[I].Leg==EAquilaEscortLeg::Berthed;
                    return FText::FromString(FString::Printf(TEXT("%s won   ·   %d of %d fighters aboard   ·   %s"),
                        Winner,Parked,Size,Parked ? TEXT("Ready for service") : TEXT("Next duel without fighters")));
                }
                if (C.Hull <= 0 || C.EnemyHull <= 0)
                {
                    const bool bSentinelLost = C.EnemyHull <= 0;
                    const bool bIncoming = C.Rounds.ContainsByPredicate([bSentinelLost](const FAquilaRound& R) { return R.bEnemy == bSentinelLost; });
                    if (bSentinelLost) return bIncoming ? INVTEXT("Glacier Tongue destroyed. Incoming rounds still in flight.") : INVTEXT("Glacier Tongue destroyed.");
                    return bIncoming ? INVTEXT("Delta Tree destroyed. Incoming rounds still in flight.") : INVTEXT("Delta Tree destroyed.");
                }
                const bool ResoluteArmed = C.Loadout.Resolute.Rack->Installed() > 0;
                const bool SentinelArmed = C.Loadout.Sentinel.Rack->Installed() > 0;
                if (!ResoluteArmed && !SentinelArmed) return INVTEXT("Both ships have empty mounts.");
                if (C.bArmorBlocked && C.bEnemyArmorBlocked) return INVTEXT("Stalemate. Neither side has an effective hull attack.");
                if (!ResoluteArmed) return INVTEXT("Delta Tree has no turrets installed.");
                if (!SentinelArmed) return INVTEXT("Glacier Tongue has no turrets installed.");
                if (C.bArmorBlocked || C.bEnemyArmorBlocked)
                {
                    const bool Enemy = C.bEnemyArmorBlocked;
                    const TCHAR* Shooter = Enemy ? TEXT("Glacier Tongue") : TEXT("Delta Tree");
                    FString Ammo;
                    for (const auto& Gun : C.Loadout.ForShip(Enemy).Rack->Stock)
                    {
                        if (Gun.Mount == INDEX_NONE) continue;
                        const FString Name = FString(Gun.RoundsName()).ToLower();
                        if (Ammo.IsEmpty()) Ammo = Name;
                        else if (Ammo != Name) { Ammo = TEXT("rounds"); break; }
                    }
                    return FText::FromString(FString::Printf(TEXT("%s stops %s’s %s."),
                        ArmorName(C.Loadout.ForShip(!Enemy).Armor), Shooter, *Ammo));
                }
                if (WatchingReceiver())
                    return FText::Format(INVTEXT("{0} · {1}"),bFitEnemy ? INVTEXT("Glacier Tongue") : INVTEXT("Delta Tree"),
                        C.DuelStats->TwinAim==EAquilaTwinAim::Power ? INVTEXT("Power hit") : INVTEXT("Casing hit"));
                return INVTEXT("Both ships engaging.");
            }), 14)]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,5,0)[Action(TAttribute<FText>::CreateLambda([this]() {
                    return Game() && Game()->Campaign.Hull<=0 ? INVTEXT("Replay aboard") : INVTEXT("Watch from bridge");
                }), FOnClicked::CreateLambda([this]() {
                    if (Game()->Campaign.Hull<=0) StartDuelAboard();
                    else EnterDuelBridge();
                    return FReply::Handled();
                }), INVTEXT("N switches ships while aboard. Tab returns to the arena or the last surviving bridge."))]
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,5,0)[Action(INVTEXT("Configure ship"), FOnClicked::CreateLambda([this]() {
                    bMoveHere = false;
                    ClearFiringSelection();
                    SelectedPart = bFitEnemy ? 14 : 6;
                    Game()->bFittingOpen = true;
                    return FReply::Handled();
                }))]
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,5,0)[Action(INVTEXT("Replay duel"), FOnClicked::CreateLambda([this]() {
                    ReplayDuel();
                    return FReply::Handled();
                }))]
                + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Padding(0,0,5,0).Visibility_Lambda([this](){
                    return Game() && FAquilaDuelWing::Recovered(Game()->Campaign) ? EVisibility::Visible : EVisibility::Collapsed;
                })[SNew(SButton).ButtonColorAndOpacity(FLinearColor(.02f,.51f,.54f)).ContentPadding(FMargin(13,8))
                    .ToolTipText(INVTEXT("Save the winning wing, service survivors and face a fresh opponent. Both ships start with standard fittings."))
                    .OnClicked_Lambda([this]() {
                    ContinueDuel();
                    return FReply::Handled();
                })[Label(INVTEXT("Next duel"),15)]]]
                + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Padding(0,0,5,0).Visibility_Lambda([this](){
                    return Game() && FAquilaDuelWing::Recovered(Game()->Campaign) ? EVisibility::Visible : EVisibility::Collapsed;
                })[Action(INVTEXT("Machine shop"),FOnClicked::CreateLambda([this]() {
                    ContinueDuel({},true);
                    return FReply::Handled();
                }),INVTEXT("Visit the winner's shop. Use parts for a lost fighter or save them for later."))]]
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,5,0)[Action(TAttribute<FText>::CreateLambda([this]() {
                    return Game() && Game()->bFastDuel ? INVTEXT("Speed 8×") : INVTEXT("Speed 1×");
                }), FOnClicked::CreateLambda([this]() { Game()->bFastDuel = !Game()->bFastDuel; return FReply::Handled(); }))]
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,5,0)[Action(TAttribute<FText>::CreateLambda([this]() {
                    return Game() && Game()->bPaused ? INVTEXT("Resume") : INVTEXT("Pause");
                }), FOnClicked::CreateLambda([this]() { Game()->Command(8); return FReply::Handled(); }))]
                + SHorizontalBox::Slot().AutoWidth()[Action(INVTEXT("Main menu"), FOnClicked::CreateLambda([this]() {
                    Game()->ReturnToMenu();
                    ResetSessionView();
                    return FReply::Handled();
                }))]]
            + SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)[SNew(SHorizontalBox)
                .Visibility_Lambda([this](){ return Game() && Game()->Campaign.DuelStats && Game()->Campaign.DuelStats->Flight ?
                    EVisibility::Visible : EVisibility::Collapsed; })
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)[Action(TAttribute<FText>::CreateLambda([this](){
                    const auto& Lab=Game()->Campaign.DuelStats;
                    return Lab && Lab->Flight && !Lab->Flight->Drives[0].bPowered ? INVTEXT("Restore Delta engines") : INVTEXT("Cut Delta engines");
                }),FOnClicked::CreateLambda([this](){ ToggleDeltaDrive(); return FReply::Handled(); }),
                    INVTEXT("Cut all thrust on Delta Tree. Its current drift and turn continue."))]
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)[Action(TAttribute<FText>::CreateLambda([this](){
                    return CameraTarget==EAquilaCameraTarget::Free ? INVTEXT("Watch Delta engines") :
                        CameraTarget==EAquilaCameraTarget::Resolute ? INVTEXT("Watch Glacier engines") : INVTEXT("Frame both ships");
                }),FOnClicked::CreateLambda([this](){
                    FrameCarrierFlight(CameraTarget==EAquilaCameraTarget::Free ? EAquilaCameraTarget::Resolute :
                        CameraTarget==EAquilaCameraTarget::Resolute ? EAquilaCameraTarget::Sentinel : EAquilaCameraTarget::Free);
                    return FReply::Handled();
                }))]
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)[Action(TAttribute<FText>::CreateLambda([this](){
                    if (CameraTarget==EAquilaCameraTarget::DeltaFighter) return INVTEXT("Watch Glacier fighter");
                    if (CameraTarget==EAquilaCameraTarget::GlacierFighter) return INVTEXT("Leave fighter view");
                    return INVTEXT("Watch Delta fighter");
                }),FOnClicked::CreateLambda([this](){
                    if (CameraTarget==EAquilaCameraTarget::GlacierFighter) FrameCarrierFlight(EAquilaCameraTarget::Free);
                    else WatchEscort(CameraTarget==EAquilaCameraTarget::DeltaFighter);
                    return FReply::Handled();
                }))]
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)[SNew(SBox).Visibility_Lambda([this](){
                    const bool Watching=CameraTarget==EAquilaCameraTarget::DeltaFighter || CameraTarget==EAquilaCameraTarget::GlacierFighter;
                    return Watching && Game()->Campaign.Loadout.ForShip(CameraTarget==EAquilaCameraTarget::GlacierFighter).EmbarkedFighters()>1 ?
                        EVisibility::Visible : EVisibility::Collapsed;
                })[Action(TAttribute<FText>::CreateLambda([this](){
                    return FText::FromString(FString::Printf(TEXT("Fighter %d · Next"),WatchedFighter+1));
                }),FOnClicked::CreateLambda([this](){
                    const bool Glacier=CameraTarget==EAquilaCameraTarget::GlacierFighter;
                    const int32 Count=Game()->Campaign.Loadout.ForShip(Glacier).EmbarkedFighters();
                    if (Count>0) WatchEscort(Glacier,(WatchedFighter+1)%Count);
                    return FReply::Handled();
                }))]]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(TAttribute<FText>::CreateLambda([this](){
                    const auto& Campaign=Game()->Campaign;
                    const auto& Lab=Campaign.DuelStats;
                    if (!Lab || !Lab->Flight) return FText::GetEmpty();
                    if (CameraTarget==EAquilaCameraTarget::DeltaFighter || CameraTarget==EAquilaCameraTarget::GlacierFighter)
                    {
                        const bool Glacier=CameraTarget==EAquilaCameraTarget::GlacierFighter;
                        const auto& F=Lab->Flight->Stores[int32(Glacier)].Fighters[WatchedFighter];
                        return FText::FromString(FString::Printf(TEXT("%s %d · %s"),Glacier ? TEXT("Glacier") : TEXT("Delta"),
                            WatchedFighter+1,*F.Activity(Glacier,Campaign.BattleTime,(Glacier ? Campaign.EnemyHull : Campaign.Hull)>0.)));
                    }
                    return FText::FromString(FString::Printf(TEXT("Delta %.0f m/s   ·   Glacier %.0f m/s"),
                        Lab->Flight->Drives[0].Velocity.Size(),Lab->Flight->Drives[1].Velocity.Size()));
                }),13)]]
            + SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)[SNew(SHorizontalBox)
                .Visibility_Lambda([this](){ return WatchedTwinOnGlacier.IsSet() ? EVisibility::Visible : EVisibility::Collapsed; })
                + SHorizontalBox::Slot().AutoWidth()[Action(INVTEXT("Watch moving duel"),FOnClicked::CreateLambda([this](){
                    ReleaseDuelHelms(); return FReply::Handled();
                }),INVTEXT("Release both helms into the current fight. Damage and rounds in flight carry over."))]]
            + SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)[SNew(SHorizontalBox)
                .Visibility_Lambda([this](){ return WatchingReceiver() ? EVisibility::Visible : EVisibility::Collapsed; })
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,5,0)[Action(TAttribute<FText>::CreateLambda([this](){
                    return WatchingReceiver() && Game()->Campaign.DuelStats->TwinAim==EAquilaTwinAim::Power ?
                        INVTEXT("Watch casing hit") : INVTEXT("Watch power hit");
                }),FOnClicked::CreateLambda([this](){
                    if (WatchingReceiver()) WatchTwinDuel(WatchedTwinOnGlacier.GetValue(),false,
                        Game()->Campaign.DuelStats->TwinAim==EAquilaTwinAim::Power ? EAquilaTwinAim::Casing : EAquilaTwinAim::Power);
                    return FReply::Handled();
                }))]
                + SHorizontalBox::Slot().AutoWidth()[Action(TAttribute<FText>::CreateLambda([this](){
                    return WatchedTwinOnGlacier.Get(false) ? INVTEXT("Watch Delta Tree") : INVTEXT("Watch Glacier Tongue");
                }),FOnClicked::CreateLambda([this](){
                    if (WatchingReceiver()) WatchTwinDuel(!WatchedTwinOnGlacier.GetValue(),false,Game()->Campaign.DuelStats->TwinAim);
                    return FReply::Handled();
                }))]]]];
}

const FAquilaShipLoadout* AAquilaFlightPawn::EditingShip() const
{
    auto* G = Game();
    if (!G || !G->bFittingOpen) return nullptr;
    return &G->Campaign.Loadout.ForShip(bFitEnemy);
}

void AAquilaFlightPawn::EditFitting(TFunctionRef<void(FAquilaShipLoadout&)> Edit)
{
    auto* G = Game();
    if (G && G->bFittingOpen) G->Campaign.EditDuelShip(bFitEnemy, Edit);
}

void AAquilaFlightPawn::EditFittedTurret(TFunctionRef<void(FAquilaTurret&)> Edit)
{
    if (SelectedPart < 0) return;
    EditFitting([this,Edit](FAquilaShipLoadout& Ship) {
        const int32 Item = Ship.Rack->At(SelectedPart);
        if (Item != INDEX_NONE) Edit(Ship.Rack->Stock[Item]);
    });
}

FVector2D AAquilaFlightPawn::FittingPin(int32 Part) const
{
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC || !MountCanvas || !EditingShip()) return FVector2D(-1000);
    const auto* Root = bFitEnemy ? EnemyRoot.Get() : ShipRoot.Get();
    const auto& Layout=AquilaHulls::Layout(bFitEnemy);
    if (Part >= Layout.NumGuns) return FVector2D(-1000);
    const FVector Local=(Part>=0 ? Layout.Guns[Part] : Part==ArmorPart ? Layout.Armor : Layout.Shield).GetLocation();
    FVector2D Pixel;
    int32 Width, Height;
    PC->GetViewportSize(Width, Height);
    if (!Width || !Height || !PC->ProjectWorldLocationToScreen(Root->GetComponentTransform().TransformPosition(Local), Pixel))
        return FVector2D(-1000);
    return Pixel / FVector2D(Width, Height) * FVector2D(MountCanvas->GetCachedGeometry().GetLocalSize());
}

void AAquilaFlightPawn::SelectPart(int32 Part)
{
    auto* Fit = EditingShip();
    if (!Fit || !Fit->Rack) return;
    if (bMoveHere && Part >= 0)
    {
        EditFitting([this,Part](FAquilaShipLoadout& Ship) {
            if (Ship.Rack->Place(Ship.Rack->At(Part), SelectedPart)) bMoveHere = false;
        });
        return;
    }
    bMoveHere = false;
    SelectedPart = Part;
    if (Part < 0) { ClearFiringSelection(); return; }
    bInspectPort = true;
    if (PlacementWeapon)
    {
        EditFitting([this,Part](FAquilaShipLoadout& Ship) {
            if (Ship.Rack->Fit(Part, PlacementWeapon.GetValue()) && PlacementAmmo)
            {
                Ship.Rack->Stock[Ship.Rack->At(Part)].Ammo = PlacementAmmo.GetValue();
                PlacementAmmo.Reset();
            }
        });
    }
}

bool AAquilaFlightPawn::WatchingReceiver() const
{
    const auto* G=Game();
    return WatchedTwinOnGlacier.IsSet() && G && G->Campaign.DuelStats && G->Campaign.DuelStats->TwinAim!=EAquilaTwinAim::Barrel;
}

void AAquilaFlightPawn::WatchTwinDuel(bool bGlacier, bool bShowPassage, EAquilaTwinAim Aim)
{
    auto* G=Game();
    if (!G || G->Session()!=EAquilaSession::Simulator) return;
    FAquilaDuelLoadout Fit;
    auto& Defender=Fit.ForShip(bGlacier);
    Defender.Rack.Emplace().Stock.Add({6,EAquilaWeapon::TwinTurrets});
    const bool bReceiver=Aim!=EAquilaTwinAim::Barrel;
    if (bReceiver) Defender.Rack->Stock.Add({bGlacier ? 16 : 19,EAquilaWeapon::TwinTurrets});
    Defender.Armor=EAquilaArmor::Light;
    auto& Opponent=Fit.ForShip(!bGlacier);
    Opponent.Rack.Emplace().Stock.Add({bGlacier ? 9 : 14,EAquilaWeapon::KineticCannon,EAquilaAmmo::Phase});
    Opponent.Armor=EAquilaArmor::Light;
    Opponent.bReserveCapacitor=true;
    G->StartDuel(Fit);
    bRadioGlacier=bGlacier;
    G->bFastDuel=false;
    auto& C=G->Campaign;
    C.DuelStats->TwinAim=Aim;
    C.Order=EAquilaOrder::Hold;
    // Keep the same fittings in view. Both ships have an open line across these two approaches.
    const FVector Approach = bShowPassage ? FRotator(bGlacier ? -10. : 5., bGlacier ? -20. : 20., 0.).Vector()*38000. :
        FVector(35000.,bGlacier ? -12000. : 12000.,bGlacier ? -9000. : 3500.);
    C.EnemyPosition=C.ShipPosition+Approach;
    C.DuelStats->Axis=(C.EnemyPosition-C.ShipPosition).GetSafeNormal();
    C.DuelStats->Sideways=FVector::CrossProduct(FVector::UpVector,C.DuelStats->Axis).GetSafeNormal();
    ResetSessionView();
    bFitEnemy=bGlacier;
    WatchedTwinOnGlacier=bGlacier;
    bFrameShieldPassage=bShowPassage;
    if (const auto* Gun=C.DuelTwin(bGlacier))
    {
        const FRotator Facing=C.HullFacing(bGlacier);
        const auto Head=FAquilaRigPose::Tracking(C,*Gun,bGlacier).HeadToShip(*Gun,bGlacier,1.);
        const auto Center=bGlacier ? C.EnemyPosition : C.ShipPosition;
        OrbitYaw=(C.EnemyPosition-C.ShipPosition).Rotation().Yaw+(bGlacier ? 51. : 231.);
        OrbitPitch=42.;
        OrbitDistance=bGlacier ? 40. : 52.;
        MinimumOrbitDistance=20.;
        FVector Focus=Head.TransformPosition(FVector(7,0,0));
        if (bReceiver)
        {
            const auto& Neighbor=Defender.Rack->Stock[1];
            const auto Other=FAquilaRigPose::Tracking(C,Neighbor,bGlacier).HeadToShip(Neighbor,bGlacier,1.).GetLocation();
            // Put the two guns side by side above the player's bottom control panel.
            Focus=FMath::Lerp(Head.TransformPosition(AquilaReceiver::PowerAt),Other,.5);
            OrbitYaw=Facing.RotateVector(Other-Head.GetLocation()).Rotation().Yaw-90.;
            OrbitPitch=55.;
            OrbitDistance=FMath::Max(75.,FVector::Distance(Head.GetLocation(),Other)*1.45);
            Focus-=Facing.UnrotateVector(ObserverRotation().RotateVector(FVector::UpVector))*OrbitDistance*.11;
            UE_LOG(LogTemp,Display,TEXT("Aquila receiver duel: %s, %s, neighbor mount %d."),
                bGlacier ? TEXT("Glacier Tongue") : TEXT("Delta Tree"),Aim==EAquilaTwinAim::Power ? TEXT("power") : TEXT("casing"),Neighbor.Mount);
        }
        else if (bShowPassage)
        {
            // Place the observer once. Both the entry ring and the turret fit without following the shot.
            FAquilaCampaign Raised=C;
            Raised.Guns[0].Deployment=Raised.Guns[1].Deployment=1.;
            AquilaDuelContact::AimAtTwin(Raised,bGlacier,Focus);
            const FRotator ShooterFacing=C.HullFacing(!bGlacier);
            const FVector Shooter=bGlacier ? C.ShipPosition : C.EnemyPosition;
            const FVector Tip=ShooterFacing.RotateVector(Raised.MountedMuzzle(Opponent.Rack->Stock[0],!bGlacier));
            const FVector Start=Facing.UnrotateVector((Shooter-Center)*ExteriorScale+Tip);
            AquilaDuelContact::FSurface Entry;
            if (AquilaDuelContact::ShieldEntry(bGlacier,Start,Focus,Entry))
            {
                const FVector Normal=Facing.RotateVector(Entry.Normal);
                const FVector Tangent=FVector::VectorPlaneProject(-ObserverRotation().Vector(),Normal).GetSafeNormal();
                const FRotator View=(-(.84*Tangent+.54*Normal)).Rotation();
                OrbitYaw=View.Yaw;
                OrbitPitch=-View.Pitch;
                OrbitDistance=FMath::Max(140.,FVector::Distance(Entry.Point,Focus)*1.35);
                Focus=FMath::Lerp(Focus,Entry.Point,.47);
            }
        }
        FrameFreeView(Center+Facing.RotateVector(Focus)/ExteriorScale);
        bObserverPlaced=true;
        UpdateCamera();
        UE_LOG(LogTemp,Display,TEXT("Aquila turret duel framed %s, mount %d, at normal speed."),bGlacier ? TEXT("Glacier Tongue") : TEXT("Delta Tree"),Gun->Mount);
    }
}

bool AAquilaFlightPawn::ContinueDuel(TOptional<bool> ResumeGlacier,bool Visit)
{
    auto* G=Game();
    if (!G || !G->NextDuel(ResumeGlacier,Visit)) return false;
    CancelShipSpeech();
    bIntercomOpen=false;
    CaptionLeft=0.;
    ResetSessionView();
    return true;
}

void AAquilaFlightPawn::ReplayDuel()
{
    if (WatchedTwinOnGlacier.IsSet())
        WatchTwinDuel(WatchedTwinOnGlacier.GetValue(),bFrameShieldPassage,Game()->Campaign.DuelStats->TwinAim);
    else if (auto* G=Game())
    {
        G->StartDuel(G->Campaign.Loadout,G->Campaign.DuelStats && G->Campaign.DuelStats->Flight.IsSet());
        ResetSessionView();
    }
}

void AAquilaFlightPawn::ToggleDeltaDrive()
{
    auto& Lab=Game()->Campaign.DuelStats;
    if (Lab && Lab->Flight)
    {
        auto& Drive=Lab->Flight->Drives[0];
        Drive.bPowered=!Drive.bPowered;
        if (!Drive.bPowered) for (double& Output : Drive.Output) Output=0.;
    }
}

void AAquilaFlightPawn::ReleaseDuelHelms()
{
    auto* G=Game();
    if (!G || G->Session()!=EAquilaSession::Simulator || !G->Campaign.DuelStats) return;
    auto& C=G->Campaign;
    if (!C.bBattle || C.Hull<=0. || C.EnemyHull<=0.) G->StartDuel(C.Loadout,true);
    else if (!C.DuelStats->Flight)
    {
        auto& Flight=C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition);
        // Both ships were held in the comparison. Releasing the helm adds no free velocity.
        for (auto& Drive : Flight.Drives) Drive.Velocity=FVector::ZeroVector;
        C.Order=EAquilaOrder::CombatRange;
    }
    G->bFastDuel=false;
    G->bPaused=false;
    ResetSessionView();
    FrameCarrierFlight(EAquilaCameraTarget::Free);
}

void AAquilaFlightPawn::FrameCarrierFlight(EAquilaCameraTarget Target)
{
    const auto& C=Game()->Campaign;
    if (Target==EAquilaCameraTarget::Free)
    {
        const double HalfSpan=FVector::Dist(C.ShipPosition,C.EnemyPosition)*ExteriorScale*.5+AquilaHulls::KeelLength*.75;
        OrbitDistance=1.10*HalfSpan/FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView*.5));
        OrbitPitch=21.f;
        OrbitYaw=116.f;
        FVector Focus=(C.ShipPosition+C.EnemyPosition)*.5;
        const FVector Span=C.EnemyPosition-C.ShipPosition;
        if (FMath::Abs(Span.Z)>1.)
        {
            // Fixed turret comparisons start at different heights. Leave the lower screen clear for both helm readouts.
            const double Slope=FMath::Abs(Span.Z)/FMath::Max(Span.Size2D(),1.);
            OrbitDistance*=1.+FMath::Min(.4,1.5*Slope);
            Focus-=ObserverRotation().RotateVector(FVector::UpVector)*(.13*OrbitDistance/ExteriorScale);
        }
        FrameFreeView(Focus);
    }
    else
    {
        const bool bGlacier=Target==EAquilaCameraTarget::Sentinel;
        if ((bGlacier ? C.EnemyHull : C.Hull)<=0.) { FrameCarrierFlight(EAquilaCameraTarget::Free); return; }
        Follow(Target);
        OrbitDistance=1590.;
        OrbitPitch=18.f;
        OrbitYaw=FRotator::NormalizeAxis(C.HullFacing(bGlacier).Yaw+32.);
    }
    bObserverPlaced=true;
    UpdateCamera();
}

TSharedRef<SWidget> AAquilaFlightPawn::BuildFittingView()
{
    const FLinearColor Idle(.055f,.10f,.14f), Equipped(.03f,.38f,.42f), Selected(.78f,.36f,.07f);
    auto Item = [this]() { return FittedTurret(); };
    SAssignNew(MountCanvas, SCanvas).Visibility(EVisibility::SelfHitTestInvisible);
    auto Choice = [this, Selected, Idle](FVector2D UV, FText Name, TAttribute<EVisibility> Visibility,
        TAttribute<bool> IsFitted, TAttribute<FText> Status, FOnClicked Pick, FText Tip,
        FSimpleDelegate Enter = {}, FSimpleDelegate Leave = {},
        FVector2D HitSize = FVector2D(.22,.25), double CaptionOffset = .022) {
        MountCanvas->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
            .Position_Lambda([this, UV, CaptionOffset]() { return (UV + FVector2D(0,CaptionOffset)) * FVector2D(MountCanvas->GetCachedGeometry().GetLocalSize()); })
            .Size_Lambda([this, HitSize]() { return HitSize * FVector2D(MountCanvas->GetCachedGeometry().GetLocalSize()); })
            [SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0).Visibility(Visibility)
                .HAlign(HAlign_Center).VAlign(VAlign_Bottom).Cursor(EMouseCursor::Hand).OnClicked(Pick).OnHovered(Enter).OnUnhovered(Leave).ToolTipText(Tip)
                [SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(Name, 18, true)]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(Status, 13)]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,3)[SNew(SBox).WidthOverride(80).HeightOverride(3)
                        [SNew(SBorder).Padding(0).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                            .BorderBackgroundColor_Lambda([IsFitted, Selected, Idle]() -> FSlateColor { return IsFitted.Get() ? Selected : Idle; })]]]];
    };
    for (const auto& Model : AquilaWeapons::Models)
    {
        const auto Weapon = Model.Weapon;
        Choice(TurretPreviewUV(Weapon), FText::FromString(Model.Name),
            TAttribute<EVisibility>::CreateLambda([this]() { return SelectedPart >= 0 ? EVisibility::Visible : EVisibility::Collapsed; }),
            TAttribute<bool>::CreateLambda([this,Weapon]() { return PlacementWeapon && PlacementWeapon.GetValue() == Weapon; }),
            FText::GetEmpty(), FOnClicked::CreateLambda([this,Weapon]() {
                PlacementAmmo.Reset();
                bInspectPort = false;
                if (PlacementWeapon && PlacementWeapon.GetValue() == Weapon) PlacementWeapon.Reset();
                else PlacementWeapon = Weapon;
                bMoveHere = false;
                return FReply::Handled();
            }), FText::GetEmpty(),
            FSimpleDelegate::CreateLambda([this,Weapon]() { HoveredWeapon = Weapon; }),
            FSimpleDelegate::CreateLambda([this,Weapon]() { if (HoveredWeapon == Weapon) HoveredWeapon.Reset(); }));
    }
    for (const auto& Model : AquilaDefenses::Models)
    {
        const auto Type = Model.Type;
        auto Fitted = TAttribute<bool>::CreateLambda([this,Type]() {
            const auto* F = EditingShip();
            if (!F) return false;
            if (AquilaDefenses::IsPlating(Type)) return AquilaDefenses::Plate(F->Armor) == Type;
            if (Type == EAquilaDefense::ShieldEmitter) return F->bShield;
            return Type == EAquilaDefense::ReserveCapacitor ? F->bReserveCapacitor : !F->bShield;
        });
        Choice(DefensePreviewUV(Type), FText::FromString(Model.Name),
            TAttribute<EVisibility>::CreateLambda([this,Type]() { return DefenseGalleryVisible(Type) ? EVisibility::Visible : EVisibility::Collapsed; }),
            Fitted, TAttribute<FText>::CreateLambda([this,Type,Fitted]() {
                const auto* F = EditingShip();
                if (!F) return FText::GetEmpty();
                if (Type == EAquilaDefense::ReserveCapacitor)
                {
                    if (!F->bShield) return INVTEXT("Fit a standard shield first");
                    return Fitted.Get() ? INVTEXT("Fitted · Click to remove") : INVTEXT("One full recharge per duel");
                }
                if (Fitted.Get()) return INVTEXT("Fitted");
                return Type == EAquilaDefense::EmptySocket ? INVTEXT("Remove shield") : INVTEXT("Click to fit");
            }), FOnClicked::CreateLambda([this,Type]() {
                EditFitting([Type](FAquilaShipLoadout& Ship) {
                    if (AquilaDefenses::IsPlating(Type)) Ship.Armor = static_cast<EAquilaArmor>(Type);
                    else if (Type == EAquilaDefense::ReserveCapacitor) { if (Ship.bShield) Ship.bReserveCapacitor = !Ship.bReserveCapacitor; }
                    else
                    {
                        Ship.bShield = Type == EAquilaDefense::ShieldEmitter;
                        if (!Ship.bShield) Ship.bReserveCapacitor = false;
                    }
                });
                return FReply::Handled();
            }), Type == EAquilaDefense::ReserveCapacitor ? INVTEXT("Restores 100 shield once when depleted. Excess damage uses the new charge.") : FText::GetEmpty());
    }
    for (int32 Part = ShieldPart; Part < FAquilaTurret::MountCount; ++Part)
    {
        if (Part == INDEX_NONE) continue;
        const auto Name = FText::FromString(Part == ArmorPart ? FString(TEXT("Armor")) : Part == ShieldPart ? FString(TEXT("Shield")) :
            FString::Printf(TEXT("%02d"), Part + 1));
        auto Pin = SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0).HAlign(HAlign_Center)
            .VAlign(Part >= 0 ? VAlign_Bottom : VAlign_Center).Cursor(EMouseCursor::Hand)
            .OnClicked_Lambda([this, Part]() { SelectPart(Part); return FReply::Handled(); });
        const TWeakPtr<SButton> Hover = Pin;
        Pin->SetContent(SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).Padding(FMargin(6,1))
            .Visibility_Lambda([this, Part, Hover]() {
                const auto Button = Hover.Pin();
                return Part < 0 || SelectedPart >= 0 || (Button && Button->IsHovered()) ? EVisibility::HitTestInvisible : EVisibility::Hidden;
            })
            .BorderBackgroundColor_Lambda([this, Part, Idle, Equipped, Selected]() -> FSlateColor {
                if (SelectedPart == Part) return Selected;
                auto* F = EditingShip();
                return F && F->Rack && Part >= 0 && F->Rack->At(Part) != INDEX_NONE ? Equipped : Idle;
            })[Label(Name, 14)]);
        MountCanvas->AddSlot().Position_Lambda([this, Part]() { return FittingPin(Part); })
            .Size(Part >= 0 ? FVector2D(30,30) : FVector2D(72,38)).HAlign(HAlign_Center).VAlign(VAlign_Center)[Pin];
    }
    auto MountMenu = Action(INVTEXT("Choose mount"),FOnClicked::CreateLambda([this]() {
        bMountListOpen=!bMountListOpen;
        return FReply::Handled();
    }));
    auto MountList=SNew(SUniformGridPanel).Visibility_Lambda([this]() {
        return bMountListOpen && SelectedPart>=0 ? EVisibility::Visible : EVisibility::Collapsed;
    });
    for (int32 I=0; I<AquilaHulls::GunCount; ++I)
    {
        auto Button=Action(FText::FromString(FString::Printf(TEXT("Mount %02d"),I+1)),
            FOnClicked::CreateLambda([this,I]() {
                bMountListOpen=false;
                SelectPart(I);
                return FReply::Handled();
            }));
        Button->SetVisibility(TAttribute<EVisibility>::CreateLambda([this,I]() {
            return I<AquilaHulls::Layout(bFitEnemy).NumGuns ? EVisibility::Visible : EVisibility::Collapsed;
        }));
        MountList->AddSlot(I%6,I/6)[Button];
    }
    auto ShipTab = [this, Equipped, Idle](bool bEnemy) {
        return SNew(SButton).ContentPadding(FMargin(14,6))
            .ButtonColorAndOpacity_Lambda([this,bEnemy,Equipped,Idle]() -> FSlateColor { return bFitEnemy == bEnemy ? Equipped : Idle; })
            .OnClicked_Lambda([this,bEnemy]() {
                bFitEnemy = bEnemy;
                bMountListOpen = false;
                SelectedPart = bEnemy ? 14 : 6;
                ClearFiringSelection();
                bMoveHere = false;
                return FReply::Handled();
            })[Label(bEnemy ? INVTEXT("Glacier Tongue") : INVTEXT("Delta Tree"), 16)];
    };
    auto Clear = Action(INVTEXT("Clear fitting"), FOnClicked::CreateLambda([this]() {
        EditFitting([](FAquilaShipLoadout& Ship) { Ship.ClearFitting(); });
        ClearFiringSelection();
        bMoveHere = false;
        return FReply::Handled();
    }), INVTEXT("Immediately strip this ship to its bare hull and return its turret bodies to stock."));
    auto Borrow = Action(INVTEXT("Borrow full lab stock"), FOnClicked::CreateLambda([this]() {
        const int32 Count=AquilaHulls::Layout(bFitEnemy).NumGuns;
        EditFitting([Count](FAquilaShipLoadout& Ship) { Ship.Rack->Stock.SetNum(Count); });
        return FReply::Handled();
    }), INVTEXT("Supply enough turret bodies for every mount on this ship."));
    Borrow->SetEnabled(TAttribute<bool>::CreateLambda([this]() { auto* F = EditingShip(); return F && F->Rack && F->Rack->Stock.Num() < AquilaHulls::Layout(bFitEnemy).NumGuns; }));

    auto Details = SNew(SVerticalBox);
    Details->AddSlot().AutoHeight()[Label(TAttribute<FText>::CreateLambda([this]() {
        return FText::FromString(FString::Printf(TEXT("Port %02d"),SelectedPart+1));
    }), 19, true)];
    Details->AddSlot().AutoHeight()[Label(TAttribute<FText>::CreateLambda([this, Item]() {
        const auto* F = EditingShip();
        if (!F || !F->Rack) return FText::GetEmpty();
        if (bMoveHere) return INVTEXT("Click the turret to move.");
        if (const auto* T = Item()) return FText::FromString(FString::Printf(TEXT("%s · %s"), WeaponName(T->Weapon), T->RoundsName()));
        return F->Rack->At(INDEX_NONE) == INDEX_NONE ? INVTEXT("Empty mount · No spare turrets") : INVTEXT("Empty port");
    }), 15)];

    auto Chip = Action(TAttribute<FText>::CreateLambda([Item]() {
        const auto* T = Item(); return T && T->bIntercept ? INVTEXT("Remove interception chip") : INVTEXT("Fit interception chip");
    }), FOnClicked::CreateLambda([this,Item]() {
        if (Item())
        {
            EditFittedTurret([](FAquilaTurret& Gun) { Gun.bIntercept = !Gun.bIntercept; });
            bInspectPort = true;
        }
        return FReply::Handled();
    }),
        INVTEXT("Prioritizes incoming rounds and bolts."));
    Chip->SetVisibility(TAttribute<EVisibility>::CreateLambda([Item]() { return Item() ? EVisibility::Visible : EVisibility::Collapsed; }));
    auto Tools = SNew(SHorizontalBox);
    Tools->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(4,0)[Chip];
    auto Transfer = Action(TAttribute<FText>::CreateLambda([this, Item]() {
        if (Item()) return INVTEXT("Return turret to stock");
        return bMoveHere ? INVTEXT("Cancel move") : INVTEXT("Move a turret here");
    }), FOnClicked::CreateLambda([this, Item]() {
        ClearFiringSelection();
        if (Item()) EditFittedTurret([](FAquilaTurret& Gun) { Gun.Mount = INDEX_NONE; });
        else bMoveHere = !bMoveHere;
        return FReply::Handled();
    }));
    Transfer->SetVisibility(TAttribute<EVisibility>::CreateLambda([this]() { return SelectedPart >= 0 ? EVisibility::Visible : EVisibility::Collapsed; }));
    Transfer->SetEnabled(TAttribute<bool>::CreateLambda([this]() { auto* F = EditingShip(); return F && F->Rack && F->Rack->Installed() > 0; }));
    Tools->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(3,0)[Transfer];
    MountCanvas->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top)
        .Position_Lambda([this]() {
            const auto HullCenter = (FittingPin(ArmorPart) + FittingPin(ShieldPart)) * .5;
            return HullCenter + FVector2D(0, MountCanvas->GetCachedGeometry().GetLocalSize().Y * .205);
        })
        .Size_Lambda([this]() { return FVector2D(.49,.145) * FVector2D(MountCanvas->GetCachedGeometry().GetLocalSize()); })
        [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).VAlign(VAlign_Top)
            .Visibility_Lambda([this]() { return SelectedPart >= 0 ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
            [SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Details]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,3)[Tools]]];

    const auto AmmoVisible = TAttribute<EVisibility>::CreateLambda([this]() {
        return AmmoFittingWeapon() ? EVisibility::Visible : EVisibility::Collapsed;
    });
    for (const auto& Style : AquilaAmmunition::Models)
    {
        const auto Kind = Style.Type;
        const auto Chosen = TAttribute<bool>::CreateLambda([this, Kind]() {
            const auto Weapon = AmmoFittingWeapon();
            return Weapon && SampleGun(Weapon.GetValue()).Ammo == Kind;
        });
        Choice(AmmoPreviewUV(Kind), FText::FromString(Style.Name), AmmoVisible, Chosen,
            TAttribute<FText>::CreateLambda([Chosen]() { return Chosen.Get() ? INVTEXT("Selected") : FText::GetEmpty(); }),
            FOnClicked::CreateLambda([this,Kind]() {
                auto* Gun = FittedTurret();
                if (PlacementWeapon && (!Gun || Gun->Weapon != PlacementWeapon.GetValue())) PlacementAmmo = Kind;
                else if (Gun)
                {
                    EditFittedTurret([Kind](FAquilaTurret& Item) { Item.Ammo = Kind; });
                    PlacementAmmo.Reset();
                    bInspectPort = true;
                }
                return FReply::Handled();
            }), FText::FromString(Style.Description), {}, {}, FVector2D(.115,.18), .025);
    }
    AddFiringReadout();
    auto Turrets = Action(INVTEXT("Turrets"), FOnClicked::CreateLambda([this]() { SelectPart(bFitEnemy ? 14 : 6); return FReply::Handled(); }));
    Turrets->SetVisibility(TAttribute<EVisibility>::CreateLambda([this]() { return SelectedPart < 0 ? EVisibility::Visible : EVisibility::Collapsed; }));
    auto Done = Action(INVTEXT("Done placing"), FOnClicked::CreateLambda([this]() { ClearFiringSelection(); return FReply::Handled(); }));
    Done->SetVisibility(TAttribute<EVisibility>::CreateLambda([this]() { return PlacementWeapon ? EVisibility::Visible : EVisibility::Collapsed; }));
    auto BeltGrid=SNew(SUniformGridPanel).SlotPadding(FMargin(2));
    int32 Cell=0;
    for (const auto Side : AquilaArmorSections::Sides)
    {
        auto Button=Action(FText::FromString(SideTitle(Side)),FOnClicked::CreateLambda([this,Side]() {
            EditFitting([Side](FAquilaShipLoadout& Ship) {
                Ship.ReinforcedSide=Ship.ReinforcedSide==Side ? EAquilaHullSide::None : Side;
            });
            return FReply::Handled();
        }),INVTEXT("Move the belt to this side. Select the fitted side again to remove it."));
        Button->SetBorderBackgroundColor(TAttribute<FSlateColor>::CreateLambda([this,Side,Equipped,Idle]() -> FSlateColor {
            const auto* Fit=EditingShip();
            return Fit && Fit->ReinforcedSide==Side ? Equipped : Idle;
        }));
        BeltGrid->AddSlot(Cell%2,Cell/2)[Button];
        ++Cell;
    }
    auto Recharger=Action(TAttribute<FText>::CreateLambda([this]() {
        const auto* Fit=EditingShip();
        return Fit && Fit->bShieldRecharger ? INVTEXT("Remove recharger") : INVTEXT("Fit recharger");
    }), FOnClicked::CreateLambda([this]() {
        EditFitting([](FAquilaShipLoadout& Ship) { Ship.bShieldRecharger=Ship.bShield && !Ship.bShieldRecharger; });
        return FReply::Handled();
    }),INVTEXT("Restores shield charge in pulses. Charges faster between hits."));
    Recharger->SetEnabled(TAttribute<bool>::CreateLambda([this]() { const auto* Fit=EditingShip(); return Fit && Fit->bShield; }));
    auto StoreButton=[this](bool FAquilaShipLoadout::* Flag,FText Equip,FText Remove) {
        return Action(TAttribute<FText>::CreateLambda([this,Flag,Equip,Remove]() {
            const auto* Ship=EditingShip();
            return Ship && Ship->*Flag ? Remove : Equip;
        }),FOnClicked::CreateLambda([this,Flag]() {
            EditFitting([Flag](FAquilaShipLoadout& Ship) { Ship.*Flag=!(Ship.*Flag); });
            return FReply::Handled();
        }));
    };
    auto FighterButton=[this](int32 Change) {
        auto Button=Action(Change>0 ? INVTEXT("Embark fighter") : INVTEXT("Remove fighter"),FOnClicked::CreateLambda([this,Change]() {
            EditFitting([Change](FAquilaShipLoadout& Ship) {
                const int32 Count=FMath::Clamp(Ship.EmbarkedFighters()+Change,0,FAquilaCarrierStores::MaxFighters);
                Ship.bEscort=Count>0;
                Ship.FighterBerths=FMath::Max(1,Count);
            });
            return FReply::Handled();
        }));
        Button->SetEnabled(TAttribute<bool>::CreateLambda([this,Change]() {
            const auto* Ship=EditingShip();
            return Ship && !FAquilaDuelWing::HasWinner(Game()->Campaign) &&
                (Change>0 ? Ship->EmbarkedFighters()<FAquilaCarrierStores::MaxFighters : Ship->EmbarkedFighters()>0);
        }));
        return Button;
    };
    return SNew(SOverlay).Visibility_Lambda([this]() { return EditingShip() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
        + SOverlay::Slot()[MountCanvas.ToSharedRef()]
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24,14)[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[Label(INVTEXT("Ship fitting"),29,true)]
            + SVerticalBox::Slot().AutoHeight().Padding(0,5)[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)[ShipTab(false)]
                + SHorizontalBox::Slot().AutoWidth()[ShipTab(true)]
                + SHorizontalBox::Slot().AutoWidth().Padding(10,0,0,0)[Clear]]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0,3)[Action(INVTEXT("Turret damage trial"),
                FOnClicked::CreateLambda([this]() { OpenTurretTrial(); return FReply::Handled(); }),
                INVTEXT("Inspect the selected ship’s twin turret in a working cutaway."))]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0,3)[Action(INVTEXT("Watch turret duel"),
                FOnClicked::CreateLambda([this]() { WatchTwinDuel(bFitEnemy); return FReply::Handled(); }),
                INVTEXT("Watch the selected twin trade fire in the arena."))]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0,3)[Action(INVTEXT("Watch power test"),
                FOnClicked::CreateLambda([this]() { WatchTwinDuel(bFitEnemy,false,EAquilaTwinAim::Power); return FReply::Handled(); }),
                INVTEXT("Compare a casing hit and a power hit while the nearby gun keeps firing."))]]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0,14)[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)[Label(TAttribute<FText>::CreateLambda([this]() {
                if (SelectedPart == ArmorPart)
                {
                    const auto* Fit = EditingShip();
                    return Fit && Fit->Armor == EAquilaArmor::BareHull ? INVTEXT("Bare hull · Choose hull plating") : INVTEXT("Choose hull plating");
                }
                if (SelectedPart == ShieldPart) return INVTEXT("Fit a shield or its enhancement");
                if (bMoveHere) return INVTEXT("Click the fitted turret you want to move.");
                if (PlacementWeapon) return FText::FromString(FString::Printf(TEXT("%s selected · Click a port"), WeaponName(PlacementWeapon.GetValue())));
                return INVTEXT("Choose a turret, then click a port.");
            }), 17)]
            + SHorizontalBox::Slot().AutoWidth()[Done]]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,4)[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)[Turrets]
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)[Action(INVTEXT("Start duel"), FOnClicked::CreateLambda([this]() {
                    Game()->StartDuel(Game()->Campaign.Loadout,true); ResetSessionView(); return FReply::Handled();
                }))]
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)[Action(INVTEXT("Start duel aboard"), FOnClicked::CreateLambda([this]() {
                    StartDuelAboard(); return FReply::Handled();
                }), INVTEXT("Start at Delta Tree’s windows. N switches to Glacier Tongue. Tab shows the arena."))]
                + SHorizontalBox::Slot().AutoWidth()[Action(TAttribute<FText>::CreateLambda([this]() {
                    return ReturnToCoreSide ? INVTEXT("Return to AI core") : INVTEXT("Cancel");
                }), FOnClicked::CreateLambda([this]() {
                    CloseDuelFittings(); return FReply::Handled();
                }), INVTEXT("Leave fitting and keep this duel and its equipment."))]]]
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(24,14)[SNew(SVerticalBox)
            .Visibility_Lambda([this]() {
                const auto* G=Game();
                return SelectedPart<0 && G && G->Campaign.DuelStats && G->Campaign.DuelStats->Flight ?
                    EVisibility::Visible : EVisibility::Collapsed;
            })
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Label(TAttribute<FText>::CreateLambda([this]() {
                if (SelectedPart==ShieldPart) return INVTEXT("Shield recharger");
                const auto* Fit=EditingShip();
                if (!Fit || Fit->Armor==EAquilaArmor::BareHull) return INVTEXT("Fit hull plating first");
                return Fit->ReinforcedSide==EAquilaHullSide::None ? INVTEXT("Choose a side to reinforce") :
                    FText::FromString(FString::Printf(TEXT("Reinforced belt · %s"),AquilaArmorSections::Name(Fit->ReinforcedSide)));
            }),16,true)]
            + SVerticalBox::Slot().AutoHeight().Padding(0,4)[SNew(SBox)
                .Visibility_Lambda([this]() { return SelectedPart==ArmorPart ? EVisibility::Visible : EVisibility::Collapsed; })
                .IsEnabled_Lambda([this]() { const auto* Fit=EditingShip(); return Fit && Fit->Armor!=EAquilaArmor::BareHull; })[BeltGrid]]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[SNew(SBox)
                .Visibility_Lambda([this]() { return SelectedPart==ShieldPart ? EVisibility::Visible : EVisibility::Collapsed; })[Recharger]]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0,3)[SNew(SBox)
                .Visibility_Lambda([this]() { return SelectedPart==ArmorPart ? EVisibility::Visible : EVisibility::Collapsed; })
                [StoreButton(&FAquilaShipLoadout::bReservePlates,INVTEXT("Fit spare plates"),INVTEXT("Remove spare plates"))]]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0,3)[SNew(SBox)
                .Visibility_Lambda([this]() { return SelectedPart==ShieldPart ? EVisibility::Visible : EVisibility::Collapsed; })
                [StoreButton(&FAquilaShipLoadout::bEchoDecoys,INVTEXT("Fit echo decoys"),INVTEXT("Remove echo decoys"))]]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0,3)[Label(TAttribute<FText>::CreateLambda([this]() {
                const auto* Ship=EditingShip();
                return FText::FromString(FString::Printf(TEXT("Fighter berths  %d / %d"),Ship ? Ship->EmbarkedFighters() : 0,FAquilaCarrierStores::MaxFighters));
            }),14)]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)[FighterButton(-1)]
                + SHorizontalBox::Slot().AutoWidth()[FighterButton(1)]]]
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(24,14)[SNew(SVerticalBox)
            .Visibility_Lambda([this]() { return SelectedPart >= 0 ? EVisibility::Visible : EVisibility::Collapsed; })
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Label(TAttribute<FText>::CreateLambda([this]() {
                const auto* F = EditingShip();
                if (!F || !F->Rack) return FText::GetEmpty();
                const int32 N = F->Rack->Installed();
                return FText::FromString(FString::Printf(TEXT("%d installed  ·  %d in stock"),N,F->Rack->Stock.Num()-N));
            }), 16)]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0,4)[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)[MountMenu]
                + SHorizontalBox::Slot().AutoWidth()[Borrow]]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[MountList]];
}
