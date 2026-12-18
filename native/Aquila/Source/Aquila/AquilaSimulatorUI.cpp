#include "AquilaFlightPawn.h"
#include "AquilaMemoryRoom.h"
#include "AquilaGameMode.h"
#include "AquilaGunRig.h"
#include "AquilaDuelContact.h"
#include "SAquilaMouseLook.h"
#include "Rendering/DrawElements.h"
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

TSharedRef<SWidget> AAquilaFlightPawn::BuildShipHistory()
{
    return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
        .Visibility_Lambda([this](){
            return bHistoryOpen && Game() && Game()->Session()==EAquilaSession::Menu ?
                EVisibility::Visible : EVisibility::Collapsed;
        })[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(PanelColor).Padding(28)
        [SNew(SBox).WidthOverride(980)[SAssignNew(HistoryBody,SVerticalBox)]]];
}

void AAquilaFlightPawn::OpenShipHistory()
{
    if (ReplayRoom) { ReturnToMemoryRoom(); return; }
    auto* G=Game();
    if (!G || !HistoryBody) return;
    if (G->InReplay())
    {
        if (!G->ReturnToMenu()) return;
        ResetSessionView();
    }
    else if (G->Session()!=EAquilaSession::Menu) return;
    else { HistoryPage=0; HistoryShip.Invalidate(); }
    G->ListHistory();
    bHistoryOpen=true;
    ShowHistoryPage();
}

void AAquilaFlightPawn::WatchHistory(int32 Index)
{
    auto* G=Game();
    if (Index==INDEX_NONE && G->InReplay())
    {
        Index=G->CurrentReplay();
        if (!G->ReturnToMenu()) return;
    }
    if (!G->PlayHistory(Index)) return;
    ResetSessionView();
    ToggleMovieNight();
}

void AAquilaFlightPawn::ShowHistoryPage()
{
    const auto& Battles=Game()->History;
    const bool Detail=HistoryShip.IsValid();
    struct FRow { int32 Index,Side,Count; };
    TArray<FRow> Rows;
    TMap<FGuid,int32> Seen;
    for (int32 I=0; I<Battles.Num(); ++I)
        for (int32 S=0; S<2; ++S)
        {
            const auto& Id=Battles[I].Ship[S];
            if (Detail && Id!=HistoryShip) continue;
            if (!Detail)
            {
                if (auto* Found=Seen.Find(Id)) { ++Rows[*Found].Count; continue; }
                Seen.Add(Id,Rows.Num());
            }
            Rows.Add(FRow{I,S,1});
        }
    auto Name=[](const FAquilaBattleRecord& R,int32 S){
        const TCHAR* Model=R.bArena ? (S ? TEXT("Glacier fighter") : TEXT("Delta fighter")) :
                                     (S ? TEXT("Glacier Tongue") : TEXT("Delta Tree"));
        return FString::Printf(TEXT("%s  ·  %s"),Model,*R.Ship[S].ToString(EGuidFormats::Digits).Left(8));
    };
    HistoryBody->ClearChildren();
    const FString Title=Detail && Rows.Num() ? Name(Battles[Rows[0].Index],Rows[0].Side) : TEXT("Ship History");
    HistoryBody->AddSlot().AutoHeight()[Label(FText::FromString(Title),30,true)];
    HistoryBody->AddSlot().AutoHeight().Padding(0,5,0,19)[Label(Detail ?
        INVTEXT("Newest battles first   /   UTC   /   Watch in Movie Night or choose your own camera") :
        INVTEXT("SIMULATOR    /    Newest battles first    /    Select a ship to see its battles"),14)];
    if (Rows.IsEmpty())
        HistoryBody->AddSlot().AutoHeight().Padding(0,20)[Label(
            INVTEXT("Finish an unedited moving carrier duel or a fighter battle to start your history."),16)];
    constexpr int32 PageSize=7;
    const int32 Pages=FMath::Max(1,FMath::DivideAndRoundUp(Rows.Num(),PageSize));
    HistoryPage=FMath::Clamp(HistoryPage,0,Pages-1);
    for (int32 I=HistoryPage*PageSize; I<FMath::Min(Rows.Num(),(HistoryPage+1)*PageSize); ++I)
    {
        const auto [Index,Side,Count]=Rows[I];
        const auto& R=Battles[Index];
        const auto ShipId=R.Ship[Side];
        const bool Lost=(R.Lost & (1<<Side))!=0;
        const FString Left=Detail ? R.Date.ToString(TEXT("%Y-%m-%d   %H:%M:%S")) : Name(R,Side);
        const FString Middle=Detail ? FString::Printf(TEXT("vs. %s    /    %.1f s"),*Name(R,1-Side),R.Ticks/120.) :
            FString::Printf(TEXT("%d %s    /    Last fought %s"),Count,Count==1 ? TEXT("battle") : TEXT("battles"),
                *R.Date.ToString(TEXT("%Y-%m-%d")));
        const TCHAR* State=Lost ? (Detail ? TEXT("FINAL BATTLE") : TEXT("DESTROYED")) :
            Detail ? (R.Lost ? TEXT("VICTORY") : TEXT("DRAW")) : TEXT("SURVIVED");
        HistoryBody->AddSlot().AutoHeight().Padding(0,3)[SNew(SButton).ContentPadding(FMargin(14,13))
            .ButtonColorAndOpacity(Lost ? FLinearColor(.29f,.115f,.10f) : FLinearColor(.06f,.17f,.23f))
            .OnClicked_Lambda([this,Detail,Index,ShipId](){
                if (Detail) WatchHistory(Index);
                else { HistoryShip=ShipId; HistoryPage=0; ShowHistoryPage(); }
                return FReply::Handled();
            })[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(.32f)[Label(FText::FromString(Left),14,true)]
                + SHorizontalBox::Slot().FillWidth(.45f)[Label(FText::FromString(Middle),13)]
                + SHorizontalBox::Slot().FillWidth(.19f)[Label(FText::FromString(State),13)]
                + SHorizontalBox::Slot().AutoWidth()[Label(Detail ? INVTEXT("Watch") : INVTEXT("View"),14,true)]]];
    }
    if (Game()->UnreadableBattles)
        HistoryBody->AddSlot().AutoHeight()[Label(FText::FromString(FString::Printf(
            TEXT("%d incompatible or damaged records kept on disk."),Game()->UnreadableBattles)),13)];
    auto Footer=SNew(SHorizontalBox);
    HistoryBody->AddSlot().AutoHeight().Padding(0,18,0,0)[Footer];
    Footer->AddSlot().AutoWidth()[Action(Detail ? INVTEXT("All ships") : INVTEXT("Main menu"),
        FOnClicked::CreateLambda([this,Detail](){
            if (Detail) { HistoryShip.Invalidate(); HistoryPage=0; ShowHistoryPage(); }
            else bHistoryOpen=false;
            return FReply::Handled();
        }))];
    Footer->AddSlot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[Label(
        FText::FromString(FString::Printf(TEXT("%d   /   %d"),HistoryPage+1,Pages)),14)];
    for (int32 Change : {-1,1})
        if (HistoryPage+Change>=0 && HistoryPage+Change<Pages)
            Footer->AddSlot().AutoWidth()[Action(Change<0 ? INVTEXT("Previous") : INVTEXT("Next"),
                FOnClicked::CreateLambda([this,Change](){ HistoryPage+=Change; ShowHistoryPage(); return FReply::Handled(); }))];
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
        .Visibility_Lambda([this]() { return !bHistoryOpen && Game() && Game()->Session() == EAquilaSession::Menu ? EVisibility::Visible : EVisibility::Collapsed; })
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
            + SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)[Action(INVTEXT("Fighter Arena"),
                FOnClicked::CreateLambda([this]() { OpenArena(); return FReply::Handled(); }),
                INVTEXT("Watch one Delta fighter take on one Glacier fighter."))]
            + SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)[Action(INVTEXT("Star Atlas"),
                FOnClicked::CreateLambda([this](){ EnterAtlas(); return FReply::Handled(); }),
                INVTEXT("Find a system, hunt ships and defend your salvage shuttle."))]
            + SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)[Action(INVTEXT("Treasure Room"),
                FOnClicked::CreateLambda([this](){ EnterTreasureRoom(); return FReply::Handled(); }),
                INVTEXT("Send the shuttle to a planet or a wreck. Break the seals and sort your cargo."))]
            + SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)[Action(INVTEXT("Memory Room"),
                FOnClicked::CreateLambda([this](){ EnterMemoryRoom(); return FReply::Handled(); }),
                INVTEXT("Walk beside the AI core and watch battles on the ship's walls."))]
            + SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)[Action(INVTEXT("Ship History"),
                FOnClicked::CreateLambda([this](){ OpenShipHistory(); return FReply::Handled(); }),
                INVTEXT("Find a ship and watch its battles from any camera."))]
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

void AAquilaFlightPawn::OpenArena(bool Swap,bool ApplyDraft)
{
    auto* G=Game();
    if (G->Session()==EAquilaSession::Simulator && !G->ReturnToMenu()) return;
    const auto Fit=ApplyDraft && G->ArenaDraft ? G->ArenaDraft.GetValue() :
        G->Arena ? G->Arena->Loadout : FAquilaArenaLoadout{};
    G->StartFighterArena(Swap,Fit);
    ResetSessionView();
    WatchArena(INDEX_NONE);
}

TSharedRef<SWidget> AAquilaFlightPawn::BuildArenaEquipment()
{
    // Edit a pending pair. Cancel returns to the same tick, even if playback was already paused.
    auto Card=[this](int32 Side)
    {
        auto List=SNew(SVerticalBox);
        List->AddSlot().AutoHeight().Padding(0,0,0,10)
            [SNew(STextBlock).ColorAndOpacity(Side ? Cyan : FLinearColor(1.f,.65f,.24f))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold",18)).Text(Side ? INVTEXT("GLACIER TONGUE") : INVTEXT("DELTA TREE"))];
        auto Choice=[this,List,Side](const FText& Name,auto Describe,auto Cycle)
        {
            List->AddSlot().AutoHeight().Padding(0,3)[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(Name,15)]
                + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(190)
                    [Action(TAttribute<FText>::CreateLambda([this,Side,Describe]() {
                        if (!Game() || !Game()->ArenaDraft) return FText::GetEmpty();
                        return Describe(Game()->ArenaDraft->Side[Side]);
                    }),FOnClicked::CreateLambda([this,Side,Cycle]() {
                        if (Game()->ArenaDraft) Cycle(Game()->ArenaDraft->Side[Side]);
                        return FReply::Handled();
                    }))]]];
        };
        for (int32 I=0; I<FAquilaArenaFit::Slots; ++I)
        {
            const FText Name=I==2 ? INVTEXT("Belly") : Side ? (I ? INVTEXT("Rear") : INVTEXT("Front")) :
                (I ? INVTEXT("Right wing") : INVTEXT("Left wing"));
            Choice(Name,[I](const FAquilaArenaFit& Fit) {
                const auto Type=Fit.Mount[I];
                return Type==EAquilaArenaTurret::Pulse ? INVTEXT("Pulse") :
                    Type==EAquilaArenaTurret::Echo ? INVTEXT("Echo missile") : INVTEXT("Empty");
            },[I](FAquilaArenaFit& Fit) {
                using enum EAquilaArenaTurret;
                auto& M=Fit.Mount[I];
                M=M==Empty ? Pulse : M==Pulse ? Echo : Empty;
            });
        }
        Choice(INVTEXT("Shield"),[](const FAquilaArenaFit& Fit) {
            return FText::AsNumber(int32(Fit.Shield()));
        },[](FAquilaArenaFit& Fit){ Fit.bShieldPlus=!Fit.bShieldPlus; });
        Choice(INVTEXT("Armor"),[](const FAquilaArenaFit& Fit) {
            return Fit.Armor ? FText::AsNumber(Fit.Armor) : INVTEXT("None");
        },[](FAquilaArenaFit& Fit){ Fit.Armor=(Fit.Armor+8)%24; });
        Choice(INVTEXT("Hull"),[](const FAquilaArenaFit& Fit) {
            return FText::AsNumber(int32(Fit.Hull()));
        },[](FAquilaArenaFit& Fit){ Fit.bHullPlus=!Fit.bHullPlus; });
        return SNew(SBox).WidthOverride(340)[List];
    };
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.003f,.009f,.014f,.76f)).Padding(24)
        .Visibility_Lambda([this](){ return Game() && Game()->ArenaDraft ? EVisibility::Visible : EVisibility::Collapsed; })
        [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(PanelColor).Padding(26)
        [SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()[Label(INVTEXT("FIGHTER EQUIPMENT"),14,true)]
        + SVerticalBox::Slot().AutoHeight().Padding(0,6,0,18)[Label(INVTEXT("Click a choice to cycle. Changes apply to the next duel."),14)]
        + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().Padding(0,0,24,0)[Card(0)]
            + SHorizontalBox::Slot().AutoWidth().Padding(24,0,0,0)[Card(1)]]
        + SVerticalBox::Slot().AutoHeight().Padding(0,18,0,4)[Label(INVTEXT("Both pilots keep their forward gun. Echo turrets share the fighter’s four missiles."),13)]
        + SVerticalBox::Slot().AutoHeight()[Label(FText::Format(INVTEXT("Each Pulse turret adds {0} shots. Shields recharge. Armor and hull last one duel."),
            FText::AsNumber(FAquilaArenaMount::Pulses)),13)]
        + SVerticalBox::Slot().AutoHeight().Padding(0,21,0,0)[SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth()[Action(INVTEXT("Original pair"),FOnClicked::CreateLambda([this](){
                Game()->ArenaDraft=FAquilaArenaLoadout::Original(); return FReply::Handled();
            }),INVTEXT("No turrets or armor. Original shield and hull."))]
            + SHorizontalBox::Slot().AutoWidth().Padding(6,0)[Action(INVTEXT("Standard pair"),FOnClicked::CreateLambda([this](){
                Game()->ArenaDraft=FAquilaArenaLoadout{}; return FReply::Handled();
            }),INVTEXT("Two Pulse turrets and eight armor points per fighter."))]
            + SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Right).Padding(0,0,6,0)[Action(INVTEXT("Cancel"),FOnClicked::CreateLambda([this](){
                Game()->ArenaDraft.Reset(); return FReply::Handled();
            }))]
            + SHorizontalBox::Slot().AutoWidth()[Action(INVTEXT("Start duel"),FOnClicked::CreateLambda([this](){
                OpenArena(Game()->Arena->bSwap,true); return FReply::Handled();
            }))]]]]];
}

namespace
{
class SAquilaArenaMarker : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SAquilaArenaMarker) {}
        SLATE_ATTRIBUTE(FVector, Screen)
        SLATE_ATTRIBUTE(FString, Caption)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Screen=Args._Screen;
        Caption=Args._Caption;
        ForceVolatile(true);
    }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle&,bool) const override
    {
        const FVector UV=Screen.Get();
        if (UV.Z<=0. || UV.X<=0. || UV.X>=1. || UV.Y<=0. || UV.Y>=1.) return Layer;
        const FVector2f Size=G.GetLocalSize();
        const FVector2f Point(Size.X*UV.X,Size.Y*UV.Y);
        const float R=FMath::Clamp(float(Size.X*UV.Z+5.),21.f,Size.Y*.26f);
        const FLinearColor Tint(.48f,1.f,.77f);
        for (float X : {-1.f,1.f})
            for (float Y : {-1.f,1.f})
            {
                const FVector2f Edge=Point+FVector2f(X,Y)*R;
                const float Length=FMath::Clamp(R*.38f,8.f,19.f);
                const TArray<FVector2f> Lines={Edge-FVector2f(X*Length,0.f),Edge,Edge-FVector2f(0.f,Y*Length)};
                FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),Lines,ESlateDrawEffect::None,FLinearColor::Black,true,3.5f);
                FSlateDrawElement::MakeLines(Out,Layer+1,G.ToPaintGeometry(),Lines,ESlateDrawEffect::None,Tint,true,1.8f);
            }
        const auto Font=FCoreStyle::GetDefaultFontStyle("Bold",13);
        const FVector2f LabelAt(Point.X-R,Point.Y-R-21.f);
        const FString Name=Caption.Get();
        for (int32 Pass=0; Pass<2; ++Pass)
            FSlateDrawElement::MakeText(Out,Layer+2+Pass,
                G.ToPaintGeometry(Size,FSlateLayoutTransform(LabelAt+FVector2f(1-Pass,1-Pass))),Name,Font,
                ESlateDrawEffect::None,Pass ? Tint : FLinearColor::Black);
        return Layer+3;
    }
private:
    TAttribute<FVector> Screen;
    TAttribute<FString> Caption;
};
}

TSharedRef<SWidget> AAquilaFlightPawn::BuildArenaMarker()
{
    return SNew(SAquilaArenaMarker)
        .Visibility_Lambda([this]() {
            return !bHideArenaHud && bArenaTracking && ArenaTarget!=INDEX_NONE && Game() && !Game()->ArenaDraft ?
                EVisibility::HitTestInvisible : EVisibility::Collapsed;
        })
        .Screen_Lambda([this]() { return ArenaMarker; })
        .Caption_Lambda([this]() { return ArenaTargetName().ToUpper(); });
}

TSharedRef<SWidget> AAquilaFlightPawn::BuildCarrierMarker()
{
    return SNew(SAquilaArenaMarker)
        .Visibility_Lambda([this]() {
            return !bHideCarrierHud && CarrierContact!=INDEX_NONE && CarrierCamerasAvailable() ?
                EVisibility::HitTestInvisible : EVisibility::Collapsed;
        })
        .Screen_Lambda([this]() { return CarrierMarker; })
        .Caption_Lambda([this]() { return CarrierTargetName().ToUpper(); });
}

bool AAquilaFlightPawn::CompactCarrierStatus() const
{
    if (CarrierCamerasAvailable() && (bMovieNight || Game()->InReplay())) return true;
    return !bCarrierDetails && CarrierSide()!=INDEX_NONE && CarrierCamerasAvailable() &&
        Game()->Campaign.Hull>0. && Game()->Campaign.EnemyHull>0.;
}

TSharedRef<SWidget> AAquilaFlightPawn::BuildCarrierStatus()
{
    auto Health=[this](bool Glacier){
        return Label(TAttribute<FText>::CreateLambda([this,Glacier](){
            if (!Game()) return FText::GetEmpty();
            const auto& C=Game()->Campaign;
            return FText::FromString(FString::Printf(TEXT("%s    Shield %.0f%%   Hull %.0f%%"),
                Glacier ? TEXT("Glacier") : TEXT("Delta"),FMath::Max(0.,Glacier ? C.EnemyShield : C.Shield),
                FMath::Max(0.,Glacier ? C.EnemyHull : C.Hull)));
        }),14,true);
    };
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(PanelColor).Padding(6)
        .Visibility_Lambda([this](){ return !bHideCarrierHud && CompactCarrierStatus() ? EVisibility::Visible : EVisibility::Collapsed; })
        [SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10,0)[Health(false)]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4,0)[Label(TAttribute<FText>::CreateLambda([this](){
                return FText::FromString(Game() ? Game()->HistoryStatus : FString());
            }),13)]
            + SHorizontalBox::Slot().AutoWidth()[Action(TAttribute<FText>::CreateLambda([this](){
                if (Game() && Game()->ReplayFinished()) return INVTEXT("Watch again");
                return Game() && Game()->bPaused ? INVTEXT("Resume") : INVTEXT("Pause");
            }),FOnClicked::CreateLambda([this](){
                if (Game()->ReplayFinished()) WatchHistory(INDEX_NONE);
                else Game()->Command(8);
                return FReply::Handled();
            }))]
            + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility_Lambda([this](){
                return Game() && Game()->InReplay() ? EVisibility::Visible : EVisibility::Collapsed;
            })[Action(TAttribute<FText>::CreateLambda([this](){
                return ReplayRoom ? INVTEXT("Room  [E]") : INVTEXT("History");
            }),FOnClicked::CreateLambda([this](){ OpenShipHistory(); return FReply::Handled(); }))]]
            + SHorizontalBox::Slot().AutoWidth().Padding(5,0)[Action(TAttribute<FText>::CreateLambda([this](){
                return Game() && Game()->bFastDuel ? INVTEXT("Speed 8×") : INVTEXT("Speed 1×");
            }),FOnClicked::CreateLambda([this](){ Game()->bFastDuel=!Game()->bFastDuel; return FReply::Handled(); }))]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10,0)[Health(true)]];
}

TSharedRef<SWidget> AAquilaFlightPawn::BuildCarrierCameras()
{
    auto Row=SNew(SHorizontalBox);
    auto Button=[this,Row](TAttribute<FText> Caption,TFunction<void()> ActionFn,TAttribute<bool> Selected,
        TAttribute<bool> Enabled,TAttribute<bool> Shown) {
        Row->AddSlot().AutoWidth().Padding(2,0)[SNew(SButton)
            .Visibility_Lambda([Shown]() { return Shown.Get() ? EVisibility::Visible : EVisibility::Collapsed; })
            .IsEnabled(Enabled).IsFocusable(false).ContentPadding(FMargin(9,5))
            .ButtonColorAndOpacity_Lambda([Selected]() {
                return Selected.Get() ? FLinearColor(.04f,.47f,.40f) : FLinearColor(.10f,.25f,.31f);
            })
            .OnClicked_Lambda([this,ActionFn=MoveTemp(ActionFn)](){ StopMovieNight(); ActionFn(); return FReply::Handled(); })[Label(Caption,14)]];
    };
    auto Active=TAttribute<bool>::CreateLambda([this](){ return CarrierSide()!=INDEX_NONE; });
    auto Turret=TAttribute<bool>::CreateLambda([this](){ return CarrierMount!=INDEX_NONE; });
    auto Lock=TAttribute<bool>::CreateLambda([this](){ return CarrierContact!=INDEX_NONE; });
    Row->AddSlot().AutoWidth().Padding(0,0,5,0)[SNew(SButton).ContentPadding(FMargin(11,5)).IsFocusable(false)
        .ButtonColorAndOpacity_Lambda([this](){ return bMovieNight ? FLinearColor(.04f,.47f,.40f) : FLinearColor(.14f,.27f,.43f); })
        .OnClicked_Lambda([this](){ToggleMovieNight(); return FReply::Handled();})
        [Label(TAttribute<FText>::CreateLambda([this](){ return bMovieNight ? INVTEXT("Manual  M") : INVTEXT("Movie Night  M"); }),14)]];
    for (int32 Side=INDEX_NONE; Side<=1; ++Side)
    {
        Button(Side<0 ? INVTEXT("Both  1") : Side ? INVTEXT("Glacier  3") : INVTEXT("Delta  2"),
            [this,Side](){ WatchCarrier(Side); },
            TAttribute<bool>::CreateLambda([this,Side](){ return CarrierSide()==Side && (Side>=0 || CameraTarget==EAquilaCameraTarget::Free); }),
            TAttribute<bool>::CreateLambda([this,Side](){
                return Side<0 || (Game() && (Side ? Game()->Campaign.EnemyHull : Game()->Campaign.Hull)>0.);
            }),true);
    }
    Button(INVTEXT("Bridge  P"),[this](){WatchCarrierBridge();},false,true,Active);
    Button(INVTEXT("Orbit  O"),[this](){ClearCarrierLens();},
        TAttribute<bool>::CreateLambda([this](){return CarrierMount==INDEX_NONE;}),true,Active);
    Button(INVTEXT("Prev"),[this](){CycleCarrierMount(-1);},false,true,Turret);
    Button(TAttribute<FText>::CreateLambda([this](){
        return CarrierMount==INDEX_NONE ? INVTEXT("Turret  T") : INVTEXT("Next turret  T");
    }),[this](){CycleCarrierMount(1);},Turret,TAttribute<bool>::CreateLambda([this](){
        if (!Game() || CarrierSide()==INDEX_NONE) return false;
        const auto& Rack=Game()->Campaign.Loadout.ForShip(CarrierSide()==1).Rack;
        return Rack && Rack->Installed()>0;
    }),Active);
    Button(TAttribute<FText>::CreateLambda([this](){
        if (CarrierContact!=INDEX_NONE) return INVTEXT("Unlock  L");
        return CarrierMount==INDEX_NONE ? INVTEXT("Track target  L") : INVTEXT("Track aim  L");
    }),[this](){ToggleCarrierTracking();},Lock,TAttribute<bool>::CreateLambda([this](){
        return CarrierSide()!=INDEX_NONE && (CarrierMount==INDEX_NONE ? FindCarrierTarget(INDEX_NONE)!=INDEX_NONE :
            CarrierGunOnline() && CarrierContactLive(0));
    }),Active);
    Button(INVTEXT("Next target  Y"),[this](){NextCarrierTarget();},false,true,
        TAttribute<bool>::CreateLambda([this](){
            return CarrierMount==INDEX_NONE && CarrierContact!=INDEX_NONE && FindCarrierTarget(CarrierContact)!=CarrierContact;
        }));
    Button(TAttribute<FText>::CreateLambda([this](){
        return bCarrierDetails ? INVTEXT("Collapse") : INVTEXT("Duel panel");
    }),[this](){bCarrierDetails=!bCarrierDetails;},TAttribute<bool>::CreateLambda([this](){return bCarrierDetails;}),true,
        TAttribute<bool>::CreateLambda([this](){
            return CarrierSide()!=INDEX_NONE && Game() && !Game()->InReplay() && Game()->Campaign.Hull>0. && Game()->Campaign.EnemyHull>0.;
        }));
    return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
        .HAlign(HAlign_Left).VAlign(VAlign_Top)
        .Visibility_Lambda([this]() { return !bHideCarrierHud && CarrierCamerasAvailable() ?
            EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(PanelColor).Padding(7)
        [SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[Row]
            + SVerticalBox::Slot().AutoHeight().Padding(4,5,4,0)[Label(TAttribute<FText>::CreateLambda([this](){
                FString Text;
                if (bMovieNight) Text=TEXT("Movie Night  ·  ")+MovieNightCaption();
                else if (CarrierSide()==INDEX_NONE) Text=TEXT("Follow a ship for more views");
                else if (const auto* Gun=CarrierGun())
                {
                    Text=FString::Printf(TEXT("Turret %02d  ·  %s"),CarrierMount+1,WeaponName(Gun->Weapon));
                    if (!CarrierGunOnline()) Text+=TEXT("  ·  Disabled");
                    else if (Game()->Campaign.Guns[CarrierSide()].Deployment<1.) Text+=TEXT("  ·  Retracted");
                }
                else Text=CarrierContact==INDEX_NONE ? TEXT("Drag to orbit  ·  Scroll to zoom") :
                    TEXT("Drag to release  ·  Scroll to zoom");
                if (!bMovieNight && CarrierContact!=INDEX_NONE) Text+=TEXT("  ·  ")+CarrierTargetName();
                if (Game() && !CompactCarrierStatus() && !Game()->HistoryStatus.IsEmpty()) Text+=TEXT("  ·  ")+Game()->HistoryStatus;
                Text+=TEXT("  ·  H hides controls");
                return FText::FromString(Text);
            }),13,true)]]];
}

TSharedRef<SWidget> AAquilaFlightPawn::BuildArenaCameras()
{
    auto Lenses=SNew(SHorizontalBox);
    auto LensButton=[this,Lenses](EAquilaArenaLens Lens,int32 Slot=INDEX_NONE)
    {
        Lenses->AddSlot().AutoWidth().Padding(2,0)
        [SNew(SButton).ContentPadding(FMargin(12,6))
            .Visibility_Lambda([this,Slot]() {
                return Slot==INDEX_NONE || HasArenaMount(Slot) ? EVisibility::Visible : EVisibility::Collapsed;
            })
            .IsEnabled_Lambda([this,Lens]() {
                return Lens==EAquilaArenaLens::Orbit || (Game() && Game()->Arena && ArenaView!=INDEX_NONE &&
                    Game()->Arena->Pilot(ArenaView).Flying());
            })
            .ButtonColorAndOpacity_Lambda([this,Lens,Slot]() {
                return ArenaLens==Lens && ArenaSlot==Slot ? FLinearColor(.11f,.48f,.52f) : FLinearColor(.07f,.15f,.20f);
            })
            .OnClicked_Lambda([this,Lens,Slot]() {
                StopMovieNight();
                SelectArenaLens(Lens,Slot);
                return FReply::Handled();
            })
            [Label(TAttribute<FText>::CreateLambda([this,Lens,Slot]() {
                if (Lens==EAquilaArenaLens::Pilot) return INVTEXT("Pilot");
                if (Lens==EAquilaArenaLens::Orbit) return INVTEXT("Orbit");
                if (Slot==2) return INVTEXT("Belly turret");
                if (ArenaView==1) return Slot==0 ? INVTEXT("Front turret") : INVTEXT("Rear turret");
                return Slot==0 ? INVTEXT("Left turret") : INVTEXT("Right turret");
            }),14)]];
    };
    LensButton(EAquilaArenaLens::Pilot);
    LensButton(EAquilaArenaLens::Orbit);
    for (int32 I=0; I<FAquilaArenaFit::Slots; ++I) LensButton(EAquilaArenaLens::Turret,I);
    Lenses->AddSlot().AutoWidth().Padding(8,0,2,0)
        [SNew(SButton).ContentPadding(FMargin(12,6))
        .Visibility_Lambda([this]() { return ArenaLens==EAquilaArenaLens::Pilot ? EVisibility::Collapsed : EVisibility::Visible; })
        .IsEnabled_Lambda([this]() {
            return Game() && Game()->Arena && Game()->Arena->Engaged() &&
                (ArenaLens==EAquilaArenaLens::Orbit || (HasArenaMount(ArenaSlot) && Game()->Arena->Mounts[ArenaView][ArenaSlot].Online()));
        })
        .ButtonColorAndOpacity_Lambda([this]() { return bArenaTracking ? FLinearColor(.07f,.4f,.27f) : FLinearColor(.10f,.25f,.31f); })
        .OnClicked_Lambda([this]() { StopMovieNight(); ToggleArenaTracking(); return FReply::Handled(); })
        [Label(TAttribute<FText>::CreateLambda([this]() {
            if (bArenaTracking) return INVTEXT("Unlock   L");
            return ArenaLens==EAquilaArenaLens::Orbit ? INVTEXT("Track target   L") : INVTEXT("Track aim   L");
        }),14)]];
    Lenses->AddSlot().AutoWidth().Padding(2,0)
        [SNew(SButton).ContentPadding(FMargin(10,6))
        .Visibility_Lambda([this]() {
            return bArenaTracking && ArenaLens==EAquilaArenaLens::Orbit && Game() && Game()->Arena &&
                Game()->Arena->SpectatorTargets(ArenaView).Num()>1 ? EVisibility::Visible : EVisibility::Collapsed;
        })
        .OnClicked_Lambda([this]() { StopMovieNight(); NextArenaTarget(); return FReply::Handled(); })
        [Label(INVTEXT("Next target   Tab"),14)]];
    Lenses->AddSlot().AutoWidth().Padding(14,0,6,0).VAlign(VAlign_Center)
        [Label(TAttribute<FText>::CreateLambda([this]() {
            if (ArenaLens==EAquilaArenaLens::Pilot) return INVTEXT("Drag to look around    ·    P to face forward");
            if (bArenaTracking)
            {
                if (ArenaTarget==INDEX_NONE) return ArenaLens==EAquilaArenaLens::Turret ?
                    INVTEXT("Following aim    ·    No lock") : INVTEXT("No current target");
                return FText::FromString(ArenaTargetName()+(ArenaLens==EAquilaArenaLens::Turret ?
                    TEXT("    ·    Turret lock") : TEXT("    ·    Wheel to zoom    ·    Drag to release")));
            }
            if (ArenaLens==EAquilaArenaLens::Orbit)
                return FText::Format(INVTEXT("Drag to orbit    ·    Wheel to zoom    ·    {0} m"),FText::AsNumber(FMath::RoundToInt(ArenaRadius)));
            if (!HasArenaMount(ArenaSlot)) return FText::GetEmpty();
            const auto& A=Game()->Arena.GetValue();
            const auto& M=A.Mounts[ArenaView][ArenaSlot];
            if (!M.Online()) return INVTEXT("OFFLINE    ·    T to switch turrets");
            if (A.Time-M.Last<.4) return INVTEXT("FIRING    ·    T to switch turrets");
            const bool Pulse=A.Loadout.Side[ArenaView].Mount[ArenaSlot]==EAquilaArenaTurret::Pulse;
            const int32 Count=Pulse ? M.Pulses-M.Shots : A.Pilot(ArenaView).SeekersLeft;
            return FText::Format(Pulse ? INVTEXT("Pulse    ·    {0} left    ·    T to switch") :
                INVTEXT("Echo    ·    {0} shared    ·    T to switch"),FText::AsNumber(Count));
        }),13,true)];
    return SNew(SBox).Visibility_Lambda([this]() {
        return ArenaView==INDEX_NONE ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible;
    }).HAlign(HAlign_Center).Padding(0,0,0,7)[Lenses];
}

TSharedRef<SWidget> AAquilaFlightPawn::BuildArenaPanel()
{
    static const FProgressBarStyle Bar=FProgressBarStyle()
        .SetBackgroundImage(FSlateColorBrush(FLinearColor(.042f,.074f,.09f)))
        .SetFillImage(FSlateColorBrush(FLinearColor::White));
    auto Score=[this](int32 Side)
    {
        const FLinearColor Team=Side ? Cyan : FLinearColor(1.f,.65f,.24f);
        auto Meter=[this,Side](int32 Row,const FText& Name,FLinearColor Color)
        {
            auto Level=[this,Side,Row]() -> float {
                if (!Game() || !Game()->Arena) return 0;
                const auto& A=Game()->Arena.GetValue();
                const auto& F=A.Pilot(Side);
                const auto& Fit=A.Loadout.Side[Side];
                if (Row==1) return Fit.Armor ? A.Armor[Side]/Fit.Armor : 0.;
                return Row==0 ? F.Shield/Fit.Shield() : F.Hull/Fit.Hull();
            };
            return SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(57)[Label(Name,12)]]
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SBox).HeightOverride(7)[SNew(SProgressBar)
                    .Style(&Bar).BarFillStyle(EProgressBarFillStyle::Scale).BorderPadding(FVector2D::ZeroVector)
                    .FillColorAndOpacity(Color)
                    .Percent_Lambda([Level]() -> TOptional<float>{ return Level(); })]]
                + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(51).HAlign(HAlign_Right)
                    [Label(TAttribute<FText>::CreateLambda([this,Side,Row,Level](){
                        if (Row==1 && Game() && Game()->Arena && !Game()->Arena->Loadout.Side[Side].Armor) return INVTEXT("—");
                        return FText::AsPercent(Level());
                    }),12)]];
        };
        auto Status=[this,Side,Team](int32 I)
        {
            return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",11))
                .ColorAndOpacity_Lambda([this,Side,I,Team]() -> FSlateColor {
                    if (!Game() || !Game()->Arena) return Team;
                    const auto& M=Game()->Arena->Mounts[Side][I];
                    if (!M.Online()) return FLinearColor(1.f,.24f,.09f);
                    if (Game()->Arena->Time-M.Last<.4) return FLinearColor::White;
                    return Team;
                })
                .Text_Lambda([this,Side,I]() {
                    if (!Game() || !Game()->Arena) return FText::GetEmpty();
                    const auto& A=Game()->Arena.GetValue();
                    const auto Type=A.Loadout.Side[Side].Mount[I];
                    if (Type==EAquilaArenaTurret::Empty) return FText::GetEmpty();
                    const auto& M=A.Mounts[Side][I];
                    const TCHAR* Place=I==2 ? TEXT("Belly") : Side ? (I ? TEXT("Rear") : TEXT("Front")) :
                        (I ? TEXT("Right") : TEXT("Left"));
                    const bool Echo=Type==EAquilaArenaTurret::Echo;
                    const TCHAR* State=!M.Online() ? TEXT("OFFLINE") : !A.Pilot(Side).Flying() ? TEXT("Lost") :
                        A.Time-M.Last<.4 ? TEXT("Firing") : (Echo ? !A.Pilot(Side).SeekersLeft : M.Shots>=M.Pulses) ?
                        TEXT("Empty") : Echo ? TEXT("Echo") : TEXT("Pulse");
                    return FText::FromString(FString::Printf(TEXT("%s  %s"),Place,State));
                });
        };
        return SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).ColorAndOpacity(Team)
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold",16)).Text(Side ? INVTEXT("GLACIER") : INVTEXT("DELTA"))]
                + SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Right).VAlign(VAlign_Center)[Label(TAttribute<FText>::CreateLambda([this,Side]() {
                    if (!Game() || !Game()->Arena) return FText::GetEmpty();
                    const auto& A=Game()->Arena.GetValue();
                    const auto& W=A.Wings[Side];
                    return FText::FromString(FString::Printf(TEXT("%d / %d hits   ·   %d missiles left"),
                        W.GunFighterHits+W.SeekerHits+A.PulseHits(Side),W.Fighters[0].GunShots+W.SeekersLaunched+A.PulseShots(Side),
                        W.Fighters[0].SeekersLeft));
                }),12)]]
            + SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[Meter(0,INVTEXT("Shield"),Cyan)]
            + SVerticalBox::Slot().AutoHeight()[Meter(1,INVTEXT("Armor"),FLinearColor(.69f,.75f,1.f))]
            + SVerticalBox::Slot().AutoHeight()[Meter(2,INVTEXT("Hull"),FLinearColor(1.f,.51f,.23f))]
            + SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1)[Status(0)]
                + SHorizontalBox::Slot().FillWidth(1)[Status(1)]
                + SHorizontalBox::Slot().FillWidth(1)[Status(2)]];
    };
    auto Frame=[this](TSharedRef<SWidget> Body)
    {
        return SNew(SScaleBox).Visibility_Lambda([this]() {
            return bHideArenaHud ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible;
        }).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(PanelColor)
                .Padding(FMargin(18,10))[Body]];
    };
    auto Watch=[this](int32 Side,const FText& Text)
    {
        return SNew(SButton).ContentPadding(FMargin(12,8))
            .ButtonColorAndOpacity_Lambda([this,Side]() { return Side==ArenaView ? FLinearColor(.11f,.48f,.52f) : FLinearColor(.07f,.15f,.20f); })
            .OnClicked_Lambda([this,Side]() { StopMovieNight(); WatchArena(Side); return FReply::Handled(); })[Label(Text,15)];
    };
    return SNew(SOverlay).Visibility_Lambda([this]() {
        return Game() && Game()->Arena ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
    })
        + SOverlay::Slot()[SNew(SAquilaMouseLook)
            .Visibility_Lambda([this]() { return ArenaView!=INDEX_NONE && Game() && !Game()->ArenaDraft &&
                ArenaLens!=EAquilaArenaLens::Turret ? EVisibility::Visible : EVisibility::Collapsed; })
            .OnDrag_UObject(this,&AAquilaFlightPawn::DragArenaCamera)
            .OnZoom_UObject(this,&AAquilaFlightPawn::ZoomArenaCamera)]
        + SOverlay::Slot()[BuildArenaMarker()]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(12)
        [Frame(SNew(SBox).WidthOverride(1040)[SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1)[Score(0)]
            + SHorizontalBox::Slot().AutoWidth().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(266)
                [SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(TAttribute<FText>::CreateLambda([this]() {
                    if (!Game() || !Game()->Arena) return FText::GetEmpty();
                    const auto& A=Game()->Arena.GetValue();
                    return FText::FromString(FString::Printf(TEXT("ARENA    %.1f s    ·    H hides HUD"),A.FinishedAt<0. ? A.Time : A.FinishedAt));
                }),13,true)]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(TAttribute<FText>::CreateLambda([this]() {
                    if (!Game() || !Game()->Arena) return FText::GetEmpty();
                    if (!Game()->bArenaReady) return INVTEXT("Preparing fighters");
                    return Game()->bPaused && Game()->Arena->FinishedAt<0. ? INVTEXT("Paused") : FText::FromString(Game()->Arena->Result());
                }),17)]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(TAttribute<FText>::CreateLambda([this](){
                    if (Game() && !Game()->HistoryStatus.IsEmpty()) return FText::FromString(Game()->HistoryStatus);
                    return FText::FromString(MovieNightCaption());
                }),12,true)]]]
            + SHorizontalBox::Slot().FillWidth(1)[Score(1)]])]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(12)
        [Frame(SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[BuildArenaCameras()]
            + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().Padding(0,0,5,0)[Action(TAttribute<FText>::CreateLambda([this](){
                return bMovieNight ? INVTEXT("Manual  M") : INVTEXT("Movie Night  M");
            }),FOnClicked::CreateLambda([this](){ToggleMovieNight(); return FReply::Handled();}))]
            + SHorizontalBox::Slot().AutoWidth()[Watch(INDEX_NONE,INVTEXT("Both"))]
            + SHorizontalBox::Slot().AutoWidth().Padding(4,0)[Watch(0,INVTEXT("Follow Delta"))]
            + SHorizontalBox::Slot().AutoWidth()[Watch(1,INVTEXT("Follow Glacier"))]
            + SHorizontalBox::Slot().AutoWidth().Padding(4,0)[Action(TAttribute<FText>::CreateLambda([this]() {
                if (ArenaView==INDEX_NONE) return bArenaPaths ? INVTEXT("Hide paths") : INVTEXT("Show paths");
                return ArenaLens==EAquilaArenaLens::Orbit && ArenaLook.Pitch>0. ? INVTEXT("Above") : INVTEXT("Below");
            }),FOnClicked::CreateLambda([this]() {
                StopMovieNight();
                if (ArenaView==INDEX_NONE) bArenaPaths=!bArenaPaths;
                else SetArenaOrbit(ArenaLens!=EAquilaArenaLens::Orbit || ArenaLook.Pitch<=0.);
                return FReply::Handled();
            }))]
            + SHorizontalBox::Slot().AutoWidth().Padding(18,0,4,0)[Action(TAttribute<FText>::CreateLambda([this]() {
                if (Game() && Game()->ReplayFinished()) return INVTEXT("Watch again");
                return Game() && Game()->bPaused ? INVTEXT("Resume") : INVTEXT("Pause");
            }),FOnClicked::CreateLambda([this]() {
                if (Game()->ReplayFinished()) WatchHistory(INDEX_NONE);
                else Game()->Command(8);
                return FReply::Handled();
            }))]
            + SHorizontalBox::Slot().AutoWidth()[Action(TAttribute<FText>::CreateLambda([this]() {
                return Game() && Game()->bSlowArena ? INVTEXT("Speed ¼×") : INVTEXT("Speed 1×");
            }),FOnClicked::CreateLambda([this]() { Game()->bSlowArena=!Game()->bSlowArena; return FReply::Handled(); }))]
            + SHorizontalBox::Slot().AutoWidth().Padding(18,0,4,0)[Action(INVTEXT("Replay"),
                FOnClicked::CreateLambda([this]() {
                    if (Game()->InReplay()) WatchHistory(INDEX_NONE);
                    else OpenArena(Game()->Arena->bSwap);
                    return FReply::Handled();
                }))]
            + SHorizontalBox::Slot().AutoWidth()[SNew(SHorizontalBox).Visibility_Lambda([this](){
                return Game() && Game()->InReplay() ? EVisibility::Collapsed : EVisibility::Visible;
            })
            + SHorizontalBox::Slot().AutoWidth()[Action(INVTEXT("Swap starts"),
                FOnClicked::CreateLambda([this]() { OpenArena(!Game()->Arena->bSwap); return FReply::Handled(); }),
                INVTEXT("Restart with the two pilots trading starting positions and flight patterns."))]
            + SHorizontalBox::Slot().AutoWidth().Padding(12,0,0,0)[Action(INVTEXT("Equipment"),
                FOnClicked::CreateLambda([this]() { Game()->ArenaDraft=Game()->Arena->Loadout; return FReply::Handled(); }))]]
            + SHorizontalBox::Slot().AutoWidth().Padding(16,0,0,0)[Action(TAttribute<FText>::CreateLambda([this](){
                if (ReplayRoom) return INVTEXT("Room  [E]");
                return Game() && Game()->InReplay() ? INVTEXT("History") : INVTEXT("Main menu");
            }),FOnClicked::CreateLambda([this]() {
                if (Game()->InReplay()) OpenShipHistory();
                else { Game()->ReturnToMenu(); ResetSessionView(); }
                return FReply::Handled();
            }))]])]
        + SOverlay::Slot()[BuildArenaEquipment()];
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
        .Visibility_Lambda([this]() { return Game() && Game()->Session() == EAquilaSession::Simulator && !Game()->bFittingOpen &&
            !Game()->Servicing && !Game()->InReplay() && !bHideCarrierHud && !CompactCarrierStatus() ?
            EVisibility::Visible : EVisibility::Collapsed; })
        [SNew(SBox).MinDesiredWidth(770)[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(INVTEXT("Combat Simulator"), 18, true)]
                + SHorizontalBox::Slot().AutoWidth()[Action(INVTEXT("Fighter Arena"),
                    FOnClicked::CreateLambda([this]() { OpenArena(); return FReply::Handled(); }),
                    INVTEXT("Leave this duel and start a separate fighter fight. No progress carries over."))]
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
                    else WatchCarrierBridge();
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
    if (G && G->bFittingOpen && !G->InReplay()) { G->ChangedBattle(); G->Campaign.EditDuelShip(bFitEnemy, Edit); }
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
    if (Game()->InReplay()) return;
    Game()->ChangedBattle();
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
