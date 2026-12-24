#include "AquilaTuneController.h"

#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
#include "AquilaTuneBank.h"
#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SLeafWidget.h"

namespace AquilaTune
{
class SGameDials final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SGameDials) {}
        SLATE_EVENT(FSimpleDelegate, OnClose)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Close=Args._OnClose;
        SetCanTick(false);
        ForceVolatile(true);
        for (int32 I=0;I<Count;I=Bank().End(I)) Groups.Add(I);
    }
    virtual FVector2D ComputeDesiredSize(float) const override {return {Width,Height};}
    virtual FReply OnMouseButtonDown(const FGeometry& Geo,const FPointerEvent& E) override
    {
        const auto P=Geo.AbsoluteToLocal(E.GetScreenSpacePosition());
        const float X=P.X,Y=P.Y;
        auto& B=Bank();
        const bool Right=E.GetEffectingButton()==EKeys::RightMouseButton;
        if (E.GetEffectingButton()!=EKeys::LeftMouseButton && !Right) return FReply::Handled();
        const int32 Row=int32((Y-FirstY)/Pitch);
        if (Y>=FirstY && Y<FirstY+Pitch*(B.End(B.Selected)-B.First(B.Selected)))
        {
            B.Select(B.First(B.Selected)+Row);
            if (Right) B.Reset(false);
            else if (X>=356 && Y-FirstY-Row*Pitch<34) B.Toggle();
            else if (Y-FirstY-Row*Pitch>=32)
            {
                Drag=B.Selected;
                Scrub(X);
                return FReply::Handled().CaptureMouse(SharedThis(this));
            }
            return FReply::Handled();
        }
        if (Right) return FReply::Handled();
        if (X>=365 && Y<58) Close.ExecuteIfBound();
        else if (X>=16 && X<436 && Y>=64 && Y<172)
        {
            const int32 I=int32((Y-64)/36)*3+int32((X-16)/140);
            if (Groups.IsValidIndex(I)) B.Select(Groups[I]);
        }
        else if (Y>=625 && Y<665)
        {
            if (X<158) {B.bStock=!B.bStock;B.Note.Reset();}
            else if (X<296) B.Reset(false);
            else B.Reset(true);
        }
        else if (Y>=674 && Y<714 && X>=16 && X<436) B.Slot(int32((X-16)/140),E.IsShiftDown());
        return FReply::Handled();
    }
    virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geo,const FPointerEvent& E) override
    {
        return OnMouseButtonDown(Geo,E);
    }
    virtual FReply OnMouseMove(const FGeometry& Geo,const FPointerEvent& E) override
    {
        if (HasMouseCapture() && Drag==Bank().Selected && E.IsMouseButtonDown(EKeys::LeftMouseButton))
            Scrub(Geo.AbsoluteToLocal(E.GetScreenSpacePosition()).X);
        return FReply::Handled();
    }
    virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& E) override
    {
        if (E.GetEffectingButton()==EKeys::LeftMouseButton && HasMouseCapture())
        {
            Drag=INDEX_NONE;
            return FReply::Handled().ReleaseMouseCapture();
        }
        return FReply::Handled();
    }
    virtual FReply OnMouseWheel(const FGeometry& Geo,const FPointerEvent& E) override
    {
        const float Y=Geo.AbsoluteToLocal(E.GetScreenSpacePosition()).Y;
        auto& B=Bank();
        if (Y>=FirstY && Y<FirstY+Pitch*(B.End(B.Selected)-B.First(B.Selected)))
        {
            B.Select(B.First(B.Selected)+int32((Y-FirstY)/Pitch));
            B.Adjust(B.Current.Stop[B.Selected]+(E.GetWheelDelta()>0.f ? 1 : -1));
        }
        return FReply::Handled();
    }

    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Area,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const FLinearColor Ink(.003f,.012f,.025f,.965f),Well(.012f,.033f,.059f),Track(.057f,.115f,.155f);
        const FLinearColor Sea(.18f,.98f,.73f),Sky(.25f,.72f,1.f),Gold(1.f,.64f,.21f);
        const FLinearColor Paper(.89f,.96f,1.f),Soft(.46f,.66f,.76f),Hot(.016f,.084f,.115f);
        const auto& B=Bank();
        const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
        auto Box=[&](float X,float Y,float W,float H,FLinearColor Color)
        {
            if (W<=0 || H<=0) return;
            FSlateDrawElement::MakeBox(Out,Layer++,Area.ToPaintGeometry(FVector2f(W,H),
                FSlateLayoutTransform(FVector2f(X,Y))),White,ESlateDrawEffect::None,Color);
        };
        const auto& Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        auto Label=[&](FString Line,float X,float Y,float W,int32 Size,FLinearColor Color,bool Center=false,bool Bold=false)
        {
            auto Font=FCoreStyle::GetDefaultFontStyle(Bold ? "Bold" : "Regular",Size);
            float Span=Measure->Measure(Line,Font).X;
            while (Span>W && Size>8)
            {
                Font.Size=--Size;
                Span=Measure->Measure(Line,Font).X;
            }
            if (Center) X+=(W-Span)*.5f;
            FSlateDrawElement::MakeText(Out,Layer++,Area.ToPaintGeometry(FVector2f(W,32),
                FSlateLayoutTransform(FVector2f(X,Y))),Line,Font,ESlateDrawEffect::None,Color);
        };
        auto Pill=[&](const FString& Line,float X,float Y,float W,float H,bool Active)
        {
            Box(X,Y,W,H,Active ? Sea : Well);
            Label(Line,X+3,Y+(H-20)*.5f,W-6,12,Active ? Ink : Paper,true,true);
        };
        Box(0,0,Width,Height,Ink);
        Box(0,0,Width,3,B.bStock ? Gold : Sea);
        Label(TEXT("GAME DIALS"),18,13,192,18,Paper,false,true);
        int32 Edited=0;
        for (int32 I=0;I<Count;++I) if (B.Current.Stop[I]!=Rows[I].Home()) ++Edited;
        Label(B.bStock ? TEXT("ALL DEFAULTS") : FString::Printf(TEXT("LIVE    /    %d EDITED"),Edited),
            197,18,155,11,B.bStock ? Gold : Sea,true,true);
        Pill(TEXT("Close"),366,12,68,32,false);
        for (int32 I=0;I<Groups.Num();++I)
        {
            const int32 K=Groups[I];
            Pill(Rows[K].Group,16+140*(I%3),64+36*(I/3),136,32,K==B.First(B.Selected));
        }
        const int32 Start=B.First(B.Selected);
        for (int32 I=Start;I<B.End(B.Selected);++I)
        {
            const auto& R=Rows[I];
            const float Y=FirstY+Pitch*(I-Start);
            const bool Picked=B.Selected==I,Bypass=B.Current.Bypass[I];
            const bool Off=B.bStock || Bypass;
            const FLinearColor Hue=Off ? Gold : Picked ? Sea : Sky;
            Box(12,Y,428,Pitch-3,Picked ? Hot : Well);
            if (Picked) Box(12,Y,3,Pitch-3,Hue);
            Label(R.Name,25,Y+6,209,13,Picked ? Paper : Soft,false,true);
            Label(R.Format(B.Read(I)),238,Y+6,107,13,Hue,true,true);
            Box(356,Y+5,73,24,Off ? Gold : Track);
            Label(Off ? TEXT("Default") : TEXT("Live"),357,Y+8,71,10,Off ? Ink : Paper,true,true);
            const float Ratio=float(B.Current.Stop[I])/R.Steps();
            const float Home=RailX+RailW*R.Home()/R.Steps();
            Box(RailX,Y+41,RailW,4,Track);
            Box(RailX,Y+41,RailW*Ratio,4,Off ? Soft : Hue);
            Box(Home-1,Y+35,2,16,Gold);
            Box(RailX+RailW*Ratio-4,Y+35,8,16,Hue);
        }
        const auto& R=Rows[B.Selected];
        Label(B.Note.IsEmpty() ? R.Hint : B.Note,19,555,418,12,B.Note.IsEmpty() ? Paper : Gold);
        Label(TEXT("Default  ")+R.Format(R.Stock)+TEXT("     /     Trial  ")+R.Format(R.Value(B.Current.Stop[B.Selected])),
            19,584,291,11,Gold,false,true);
        Label(B.Locked() ? TEXT("Session only") : AquilaInspection::ReducedMotion() ? TEXT("Low motion") : TEXT("Autosave"),
            311,584,121,11,B.Locked() ? Gold : Soft,true);
        Pill(B.bStock ? TEXT("Resume live") : TEXT("Compare all"),16,625,136,38,B.bStock);
        Pill(TEXT("Reset dial"),156,625,136,38,false);
        Pill(TEXT("Reset group"),296,625,136,38,false);
        for (int32 I=0;I<3;++I)
        {
            const bool Saved=B.Slots[I].IsSet();
            Pill(FString::Printf(TEXT("%d    %s"),I+1,Saved ? TEXT("Load") : TEXT("Empty")),
                16+140*I,674,136,38,Saved && !B.bStock && B.Slots[I]->Same(B.Current));
        }
        Label(TEXT("Shift + 1 / 2 / 3   Save setup      Q   Compare dial"),18,722,420,11,Soft);
        Label(TEXT("Page keys   Groups       Arrows   Tune       F10   Hide"),18,747,420,11,Paper);
        return Layer;
    }

private:
    static constexpr float Width=452,Height=782,FirstY=181,Pitch=61,RailX=29,RailW=394;
    int32 Drag=INDEX_NONE;
    TArray<int32> Groups;
    FSimpleDelegate Close;
    void Scrub(float X)
    {
        auto& B=Bank();
        const float Ratio=FMath::Clamp((X-RailX)/RailW,0.f,1.f);
        B.Adjust(FMath::RoundToInt(Ratio*Rows[B.Selected].Steps()));
    }
};
}

void AAquilaTuneController::BeginPlay()
{
    Super::BeginPlay();
    FString Directory;
    const TCHAR* Cmd=FCommandLine::Get();
    if (!IsLocalController() || !FParse::Value(Cmd,TEXT("AquilaTuneDir="),Directory)) return;
    FPaths::NormalizeDirectoryName(Directory);
    if (FPaths::IsRelative(Directory) || !FPaths::CollapseRelativeDirectories(Directory) ||
        FPaths::GetCleanFilename(Directory)!=TEXT("GameDials")) return;
    if (FParse::Param(Cmd,TEXT("AgentMode")))
    {
        FString Saves;
        if (!FParse::Param(Cmd,TEXT("AquilaDialTour")) || !FParse::Value(Cmd,TEXT("AquilaSaveDir="),Saves)) return;
        FPaths::NormalizeDirectoryName(Saves);
        if (FPaths::GetPath(Saves)!=FPaths::GetPath(Directory)) return;
    }
    bEnabled=true;
    AquilaTune::Bank().Open(Directory);
}

bool AAquilaTuneController::Blocked() const
{
    for (TActorIterator<AAquilaAtlas> It(GetWorld());It;++It)
        if (It->Call!=AAquilaAtlas::ECall::Closed) return true;
    return false;
}

void AAquilaTuneController::ShowPanel(bool Visible)
{
    if (!bEnabled || Panel.IsValid()==Visible) return;
    auto* Viewport=GetWorld()->GetGameViewport();
    if (!Visible)
    {
        if (Viewport) Viewport->RemoveViewportWidgetContent(Panel.ToSharedRef());
        Panel.Reset();
        AquilaTune::Bank().Flush();
        return;
    }
    if (!Viewport || Blocked()) return;
    Panel=SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
        +SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(12)
        [
            SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [
                SNew(AquilaTune::SGameDials)
                .OnClose(FSimpleDelegate::CreateUObject(this,&AAquilaTuneController::ShowPanel,false))
            ]
        ];
    Viewport->AddViewportWidgetContent(Panel.ToSharedRef(),150);
}

void AAquilaTuneController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    if (!bEnabled) return;
    if (Panel && Blocked()) ShowPanel(false);
    AquilaTune::Bank().Tick();
}

void AAquilaTuneController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (bEnabled)
    {
        ShowPanel(false);
        AquilaTune::Bank().Flush();
        bEnabled=false;
    }
    Super::EndPlay(Reason);
}

bool AAquilaTuneController::InputKey(const FInputKeyEventArgs& Event)
{
    const FKey Key=Event.Key;
    const bool Press=Event.Event==IE_Pressed,Repeat=Event.Event==IE_Repeat;
    if (bEnabled && (Key==EKeys::F10 || Key==EKeys::Insert))
    {
        if (Press) ShowPanel(!Panel);
        return true;
    }
    if (!Panel || (!Press && !Repeat)) return Super::InputKey(Event);
    auto& B=AquilaTune::Bank();
    const bool Shift=IsInputKeyDown(EKeys::LeftShift)||IsInputKeyDown(EKeys::RightShift);
    const int32 First=B.First(B.Selected),N=B.End(B.Selected)-First;
    if (Key==EKeys::Up || Key==EKeys::Down)
        B.Select(First+(B.Selected-First+N+(Key==EKeys::Up ? -1 : 1))%N);
    else if (Key==EKeys::Right || Key==EKeys::Left)
        B.Adjust(B.Current.Stop[B.Selected]+(Key==EKeys::Left ? -1 : 1)*(Shift ? 5 : 1));
    else if (Key==EKeys::PageUp || Key==EKeys::PageDown) B.Page(Key==EKeys::PageUp ? -1 : 1);
    else if (Key==EKeys::Escape) ShowPanel(false);
    else if (Key==EKeys::BackSpace) { if (Press) B.Reset(Shift); }
    else if (Key==EKeys::Q) { if (Press) B.Toggle(); }
    else if (Key==EKeys::End) { if (Press) { B.bStock=!B.bStock; B.Note.Reset(); } }
    else if (Key==EKeys::One || Key==EKeys::Two || Key==EKeys::Three)
    {
        if (Press) B.Slot(Key==EKeys::One ? 0 : Key==EKeys::Two ? 1 : 2,Shift);
    }
    else return Super::InputKey(Event);
    return true;
}
#if WITH_DEV_AUTOMATION_TESTS
void AAquilaTuneController::ReviewDials(int32 Frame)
{
    // Called by the isolated fleet film. Drive the same controller state as
    // the player. No keyboard, mouse, journal or personal preset access.
    using namespace AquilaTune;
    auto& B=Bank();
    if (!bEnabled || !FParse::Param(FCommandLine::Get(),TEXT("AquilaDialTour")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("AgentMode"))) return;
    if (Frame==60 || Frame==1000) ShowPanel(true);
    if (Frame==60) B.Select(GroundAlarm);
    if (Frame>=120 && Frame<=210 && Frame%5==0)
        B.Adjust(Rows[GroundAlarm].Home()+(Frame-120)/5);
    if (Frame==260 || Frame==345) B.Toggle();
    if (Frame==430) B.Slot(0,true);
    if (Frame==530) B.Reset(true);
    if (Frame==610) B.Slot(0,false);
    if (Frame==685 || Frame==755) B.bStock=!B.bStock;
    if (Frame==815 || Frame==1860) ShowPanel(false);
    static constexpr EDial Picks[]={MoveBoardingBuffer,MoveFerryLead,OrbitReady,FightImpactSize,
        FightPassLead,CallCueVolume,CallGestureLead,PortSweep};
    for (int32 I=0;I<UE_ARRAY_COUNT(Picks);++I)
        if (Frame==1000+105*I) B.Select(Picks[I]);
    if (Frame==1859) {B.Select(GroundAlarm);B.Reset(true);}
    if (Frame==60 || Frame==210 || Frame==260 || Frame==345 || Frame==430 || Frame==530 ||
        Frame==610 || Frame==685 || Frame==755 || Frame==815 || Frame==1860 ||
        (Frame>=1000 && Frame<1840 && (Frame-1000)%105==0))
        UE_LOG(LogTemp,Display,TEXT("Live dials | frame %d | panel %d | %s | %s | %.2f | gate %d | slot %d | stock %d"),
            Frame,int32(Panel.IsValid()),Rows[B.Selected].Group,Rows[B.Selected].Key,
            B.Read(B.Selected),AlarmTicks(),int32(B.Slots[0].IsSet()),int32(B.bStock));
}
#endif
#endif
