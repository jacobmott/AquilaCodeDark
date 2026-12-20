#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaShipSpeech.h"
#include "Async/Async.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundWaveProcedural.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void AAquilaFlightPawn::CancelShipSpeech()
{
    ++VoiceRevision;
    VoiceWanted.Reset();
    VoiceLeft=0.;
    if (ShipSpeaker) ShipSpeaker->Stop();
}

void AAquilaFlightPawn::PumpShipSpeech(float Seconds)
{
    if (VoiceLeft>0.)
    {
        VoiceLeft-=Seconds;
        if (VoiceLeft<=0. && ShipSpeaker) ShipSpeaker->Stop();
    }
    if (RenderingVoice.IsValid() && RenderingVoice.IsReady())
    {
        auto Clip=RenderingVoice.Consume();
        if (RenderingRevision==VoiceRevision && bVoiceOn && !Clip.PCM.IsEmpty())
        {
            if (!ShipSpeaker)
            {
                ShipSpeaker=NewObject<UAudioComponent>(this);
                ShipSpeaker->bAutoActivate=false;
                ShipSpeaker->bAllowSpatialization=false;
                ShipSpeaker->bIsUISound=true;
                ShipSpeaker->RegisterComponent();
            }
            auto* Wave=NewObject<USoundWaveProcedural>(this);
            Wave->SetSampleRate(Clip.SampleRate);
            Wave->NumChannels=Clip.Channels;
            Wave->SoundGroup=SOUNDGROUP_Voice;
            Wave->Duration=Clip.Duration();
            Wave->bLooping=false;
            Wave->QueueAudio(Clip.PCM.GetData(),Clip.PCM.Num());
            ShipSpeaker->SetSound(Wave);
            ShipSpeaker->Play();
            VoiceLeft=Wave->Duration+.15;
            CaptionLeft=FMath::Max(CaptionLeft,VoiceLeft+1.);
#if WITH_DEV_AUTOMATION_TESTS
            if (IntercomAudioProbe) IntercomAudioProbe(bLastChannel,RenderingLine,Clip);
#endif
        }
    }
    if (!RenderingVoice.IsValid() && !VoiceWanted.IsEmpty())
    {
        RenderingLine=MoveTemp(VoiceWanted);
        RenderingRevision=VoiceRevision;
        RenderingVoice=Async(EAsyncExecution::ThreadPool,[Line=RenderingLine,Glacier=bLastChannel]() {
            return AquilaShipSpeech::Render(Line,Glacier);
        });
    }
}

bool AAquilaFlightPawn::IntercomSpeaker() const
{
    const auto* G=Game();
    if (G && G->Session()==EAquilaSession::Simulator)
    {
        if (G->Campaign.CoreFailing(false) && G->Campaign.CoreFailing(true))
        {
            if (!FinalCallHeard[0] && !FinalCallHeard[1]) return bRadioGlacier;
            if (FinalCallHeard[int32(!bLastChannel)]) return bLastChannel;
            const bool Speaking=VoiceLeft>0. || !VoiceWanted.IsEmpty() ||
                (RenderingVoice.IsValid() && RenderingRevision==VoiceRevision);
            return Speaking || CaptionLeft>5. ? bLastChannel : !bLastChannel;
        }
        if (G->Campaign.CoreFailing(bRadioGlacier)) return bRadioGlacier;
        if (G->Campaign.CoreFailing(!bRadioGlacier)) return !bRadioGlacier;
    }
    return bRadioGlacier;
}

void AAquilaFlightPawn::TuneIntercom()
{
    const auto& C=Game()->Campaign;
    const bool NewEncounter=RadioCampaign!=C.CampaignId || RadioEncounter!=C.EncounterGeneration;
    if (NewEncounter) FinalCallHeard[0]=FinalCallHeard[1]=false;
    const bool Speaker=IntercomSpeaker();
    if (!NewEncounter && bLastChannel==Speaker) return;
    CancelShipSpeech();
    CaptionLeft=0.;
    const auto& Mind=Game()->ShipMinds[int32(Speaker)];
    HeardLine=Mind.LineNumber;
    if (Mind.Feeling==EAquilaShipFeeling::Dying && !FinalCallHeard[int32(Speaker)] && HeardLine>0) --HeardLine;
    RadioCampaign=C.CampaignId; RadioEncounter=C.EncounterGeneration; bLastChannel=Speaker;
}

void AAquilaFlightPawn::SwitchIntercom()
{
    if (DuelVisitor || !Game() || Game()->Session()!=EAquilaSession::Simulator) return;
    bRadioGlacier=!bRadioGlacier;
    TuneIntercom();
}

void AAquilaFlightPawn::AskShip(EAquilaShipQuestion Q)
{
    auto* G=Game();
    if (!G || (G->Session()!=EAquilaSession::Match && G->Session()!=EAquilaSession::Simulator)) return;
    if (G->Campaign.CoreFailing(IntercomSpeaker())) return;
    auto& Mind=G->ShipMinds[int32(bRadioGlacier)];
    TuneIntercom();
    Mind.Observe(G->Campaign,bRadioGlacier,0.);
    Mind.Answer(G->Campaign,bRadioGlacier,Q);
}

void AAquilaFlightPawn::ToggleShipSpeech()
{
    bVoiceOn=!bVoiceOn;
    if (!bVoiceOn) CancelShipSpeech();
}

void AAquilaFlightPawn::UpdateIntercom(float Seconds)
{
    auto* G=Game();
    if (!G || (G->Session()!=EAquilaSession::Simulator && G->Session()!=EAquilaSession::Match) || G->bFittingOpen || TrialStation)
    {
        if (VoiceLeft>0. || !VoiceWanted.IsEmpty() || (RenderingVoice.IsValid() && RenderingRevision==VoiceRevision)) CancelShipSpeech();
        return;
    }
    if (G->Session()==EAquilaSession::Match) bRadioGlacier=false;
    TuneIntercom();
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (PC)
    {
        if (PC->WasInputKeyJustPressed(EKeys::I))
        {
            bHideCarrierHud=false;
            bIntercomOpen=!bIntercomOpen;
        }
        if (PC->WasInputKeyJustPressed(EKeys::K)) TravelToCore();
        if (BeforeCore && PC->WasInputKeyJustPressed(EKeys::F)) OpenCoreFittings();
        if (bIntercomOpen)
        {
            if (PC->WasInputKeyJustPressed(EKeys::One)) AskShip(EAquilaShipQuestion::Feeling);
            if (PC->WasInputKeyJustPressed(EKeys::Two)) AskShip(EAquilaShipQuestion::Maneuver);
            if (PC->WasInputKeyJustPressed(EKeys::Three)) AskShip(EAquilaShipQuestion::Reassure);
            if (PC->WasInputKeyJustPressed(EKeys::J)) SwitchIntercom();
            if (PC->WasInputKeyJustPressed(EKeys::M)) ToggleShipSpeech();
        }
    }
    const auto& Mind=G->ShipMinds[int32(bLastChannel)];
    CaptionLeft=FMath::Max(0.,CaptionLeft-Seconds);
    if (Mind.Feeling==EAquilaShipFeeling::Silent)
    {
        if (VoiceLeft>0. || !VoiceWanted.IsEmpty() || (RenderingVoice.IsValid() && RenderingRevision==VoiceRevision)) CancelShipSpeech();
        CaptionLeft=0.;
    }
    else if (Mind.LineNumber!=HeardLine)
    {
        HeardLine=Mind.LineNumber;
        if (Mind.Feeling==EAquilaShipFeeling::Dying) FinalCallHeard[int32(bLastChannel)]=true;
        CaptionLeft=7.;
        CancelShipSpeech();
        if (bVoiceOn && PLATFORM_WINDOWS && !FParse::Param(FCommandLine::Get(),TEXT("nosound"))) VoiceWanted=Mind.LastLine;
    }
    PumpShipSpeech(Seconds);
}

void AAquilaFlightPawn::AddShipIntercom()
{
    if (!GEngine || !GEngine->GameViewport) return;
    auto Label=[](TAttribute<FText> Text,int32 Size,bool Bold=false) {
        return SNew(STextBlock).Text(Text).AutoWrapText(true)
            .Font(FCoreStyle::GetDefaultFontStyle(Bold ? "Bold" : "Regular",Size))
            .ColorAndOpacity(FLinearColor(.87f,.94f,.96f));
    };
    auto Button=[](TAttribute<FText> Caption,TFunction<void()> Action) {
        return SNew(SButton).Text(Caption).ContentPadding(FMargin(5,3)).IsFocusable(false)
            .OnClicked_Lambda([Action=MoveTemp(Action)](){Action();return FReply::Handled();});
    };
    auto Text=[](const TCHAR* S){return FText::FromString(S);};
    auto Normal=[this](){return !InMemoryRoom() && Game() && (Game()->Session()==EAquilaSession::Match || (Game()->Session()==EAquilaSession::Simulator && (DuelVisitor || bTouchLayout))) &&
        !Game()->bFittingOpen && !Game()->Servicing && !TrialStation && !bHideCarrierHud;};
    auto Expanded=[this](){return bIntercomOpen ? EVisibility::Visible : EVisibility::Collapsed;};
    IntercomOverlay=SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
        +SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(12,10)
        [SNew(SBox).WidthOverride(400).Visibility_Lambda([Normal](){return Normal() ? EVisibility::Visible : EVisibility::Collapsed;})
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.014f,.032f,.041f,.96f)).Padding(8)
        [SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(TAttribute<FText>::CreateLambda([this](){
                    const bool Speaker=IntercomSpeaker();
                    return FText::FromString(FString(Speaker ? TEXT("Glacier Tongue") : TEXT("Delta Tree"))+TEXT("  ·  ")+
                        (Game() ? Game()->ShipMinds[int32(Speaker)].MoodName(Speaker) : TEXT("")));
                }),15,true)]
                +SHorizontalBox::Slot().AutoWidth()[Button(Text(TEXT("I   Intercom")),[this](){bIntercomOpen=!bIntercomOpen;})]]
            +SVerticalBox::Slot().AutoHeight()[SNew(SBox).Padding(FMargin(0,5))
                .Visibility_Lambda([this](){return Game() && (CaptionLeft>0. || bIntercomOpen) &&
                    !Game()->ShipMinds[int32(IntercomSpeaker())].LastLine.IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed;})
                [Label(TAttribute<FText>::CreateLambda([this](){return Game() ? FText::FromString(Game()->ShipMinds[int32(IntercomSpeaker())].LastLine) : FText::GetEmpty();}),16)]]
            +SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox).Visibility_Lambda(Expanded)
                +SHorizontalBox::Slot().AutoWidth()[Button(Text(TEXT("1   How are you?")),[this](){AskShip(EAquilaShipQuestion::Feeling);})]
                +SHorizontalBox::Slot().AutoWidth()[Button(Text(TEXT("2   Why turn?")),[this](){AskShip(EAquilaShipQuestion::Maneuver);})]
                +SHorizontalBox::Slot().AutoWidth()[Button(Text(TEXT("3   I'm here")),[this](){AskShip(EAquilaShipQuestion::Reassure);})]]
            +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)[SNew(SHorizontalBox).Visibility_Lambda(Expanded)
                +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility_Lambda([this](){return Game() && Game()->Session()==EAquilaSession::Simulator && !DuelVisitor ? EVisibility::Visible : EVisibility::Collapsed;})
                    [Button(Text(TEXT("J   Other ship")),[this](){SwitchIntercom();})]]
                +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility_Lambda([this](){return Game() && Game()->Session()==EAquilaSession::Simulator ? EVisibility::Visible : EVisibility::Collapsed;})
                    [Button(TAttribute<FText>::CreateLambda([this](){return FText::FromString(BeforeCore ? TEXT("K   Bridge") : TEXT("K   AI core"));}),[this](){TravelToCore();})]]
                +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility(PLATFORM_WINDOWS ? EVisibility::Visible : EVisibility::Collapsed)
                    [Button(TAttribute<FText>::CreateLambda([this](){return FText::FromString(bVoiceOn ? TEXT("M   Mute voice") : TEXT("M   Enable voice"));}),[this](){ToggleShipSpeech();})]]]
            +SVerticalBox::Slot().AutoHeight()[SNew(SBox).Visibility_Lambda([this](){return BeforeCore ? EVisibility::Visible : EVisibility::Collapsed;})
                [Label(Text(TEXT("AI core   ·   F  Weapons table   ·   K  Return to bridge")),13)]]
        ]]];
    GEngine->GameViewport->AddViewportWidgetContent(IntercomOverlay.ToSharedRef(),12);
}
