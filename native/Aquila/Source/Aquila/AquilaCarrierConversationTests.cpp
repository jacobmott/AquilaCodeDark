#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaUITest.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

class FAquilaCarrierConversation : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaFlightPawn& Pawn;
    AAquilaGameMode& Game;
    TSharedRef<SWindow> Window;
    FString Expected, Frame;
    double Deadline=0., FirstQuestion=0., NextQuestion=37., AudioStart=0., Duration=0.;
    uint64 FirstImpact=0;
    int32 Completed=0, Revision=INDEX_NONE;
    float OriginalVolume=1.;

    bool Click(const TCHAR* Text)
    {
        FSlateApplication::Get().ForceRedrawWindow(Window);
        return AquilaUITest::ClickText(Test,Window,Text);
    }
    bool Finish()
    {
        Pawn.IntercomAudioProbe=nullptr;
        FApp::SetVolumeMultiplier(OriginalVolume);
        return true;
    }
public:
    FAquilaCarrierConversation(FAutomationTestBase& T,AAquilaFlightPawn& P,AAquilaGameMode& G,TSharedRef<SWindow> W,FString Out)
        : Test(T),Pawn(P),Game(G),Window(W),Frame(MoveTemp(Out)) {}
    bool Update() override
    {
        auto& C=Game.Campaign;
        if (Deadline==0.)
        {
            OriginalVolume=FApp::GetVolumeMultiplier();
            FApp::SetVolumeMultiplier(0.f);
            Game.StartDuel(FAquilaDuelLoadout::Carriers(),true);
            Pawn.ResetSessionView();
            Deadline=FPlatformTime::Seconds()+145.;
            Pawn.IntercomAudioProbe=[this](bool Glacier,const FString& Line,const AquilaShipSpeech::FClip& Clip) {
                if (Expected.IsEmpty() || Line!=Expected) return;
                Test.TestTrue(TEXT("The addressed carrier started its cast recording in the live audio mixer"),
                    Glacier==(Completed>=3) && Clip.SampleRate==44100 && Clip.Channels==2 && Clip.Duration()>.5 &&
                    Pawn.ShipSpeaker && Pawn.ShipSpeaker->IsPlaying());
                Revision=Pawn.VoiceRevision;
                Duration=Clip.Duration();
                AudioStart=Game.Campaign.BattleTime;
                if (Completed==1 && !Frame.IsEmpty()) FScreenshotRequest::RequestScreenshot(Frame,true,false);
            };
        }
        if (FPlatformTime::Seconds()>Deadline || !(C.Hull>0. && C.EnemyHull>0.) || Game.bPaused || Game.bFastDuel)
        {
            Test.AddError(FString::Printf(TEXT("Conversation interrupted at %.2f s after %d replies. Paused %d, fast %d."),
                C.BattleTime,Completed,Game.bPaused,Game.bFastDuel));
            return Finish();
        }
        if (!Expected.IsEmpty())
        {
            if (Revision==INDEX_NONE) return false;
            if (Pawn.VoiceRevision!=Revision)
            {
                Test.AddError(TEXT("Another transmission interrupted the answer."));
                return Finish();
            }
            if (Pawn.VoiceLeft>0.) return false;
            Test.TestTrue(TEXT("Playback ran for the length of the recording"),C.BattleTime-AudioStart>=Duration-.1);
            Test.AddInfo(FString::Printf(TEXT("Conversation reply %d | %s | %.2f to %.2f | recording %.2f s | %s"),
                Completed+1,Completed<3 ? TEXT("Delta") : TEXT("Glacier"),AudioStart,C.BattleTime,Duration,*Expected));
            Expected.Reset(); Revision=INDEX_NONE; ++Completed;
            if (Completed==6)
            {
                Test.TestTrue(TEXT("The running duel exchanged fire throughout both conversations"),C.LastImpactSerial>FirstImpact+50);
                if (!Frame.IsEmpty()) Test.TestTrue(TEXT("The live conversation frame was saved"),IFileManager::Get().FileSize(*Frame)>0);
                Test.AddInfo(FString::Printf(TEXT("Conversation complete | %.2f to %.2f | %llu more impacts | Delta hull %.2f | Glacier hull %.2f"),
                    FirstQuestion,C.BattleTime,C.LastImpactSerial-FirstImpact,C.Hull,C.EnemyHull));
                return Finish();
            }
            NextQuestion=C.BattleTime+1.5;
        }
        if (C.BattleTime<NextQuestion) return false;
        if (Completed==0)
        {
            FirstImpact=C.LastImpactSerial; FirstQuestion=C.BattleTime;
            if (!Click(TEXT("I   Intercom"))) return Finish();
        }
        if (Completed==3 && !Click(TEXT("J   Other ship"))) return Finish();
        const TCHAR* Questions[]={TEXT("1   How are you?"),TEXT("2   Why turn?"),TEXT("3   I'm here")};
        const auto& Mind=Game.ShipMinds[int32(Completed>=3)];
        const auto Before=Mind.LineNumber;
        if (!Click(Questions[Completed%3])) return Finish();
        if (!Test.TestTrue(TEXT("The selected ship answered the requested question"),Mind.LineNumber>Before && !Mind.LastLine.IsEmpty()))
            return Finish();
        Expected=Mind.LastLine;
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaCarrierConversationTest,"Aquila.Input.CarrierConversation",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaCarrierConversationTest::RunTest(const FString&)
{
    UGameViewportClient* V=GEngine->GameViewport;
    auto* W=V ? V->GetWorld() : nullptr;
    auto* PC=W ? W->GetFirstPlayerController() : nullptr;
    auto* P=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* G=W ? W->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    if (!TestTrue(TEXT("Running isolated carrier simulator with audio"),P && G && V->GetWindow() &&
        G->Session()==EAquilaSession::Simulator && !FParse::Param(FCommandLine::Get(),TEXT("nosound")))) return false;
    FString Dir,Frame;
    if (FParse::Value(FCommandLine::Get(),TEXT("AquilaEnduranceFrames="),Dir))
    {
        IFileManager::Get().MakeDirectory(*Dir,true);
        Frame=Dir/TEXT("intercom.png");
    }
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaCarrierConversation(*this,*P,*G,V->GetWindow().ToSharedRef(),Frame));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaCarrierDefenseFittingTest,"Aquila.Input.CarrierDefenseFitting",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaCarrierDefenseFittingTest::RunTest(const FString&)
{
    using enum EAquilaHullSide;
    UGameViewportClient* V=GEngine->GameViewport;
    auto* W=V ? V->GetWorld() : nullptr;
    auto* G=W ? W->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    if (!TestTrue(TEXT("Rendered carrier simulator"),G && V->GetWindow() && G->Session()==EAquilaSession::Simulator)) return false;
    auto Window=V->GetWindow().ToSharedRef();
    auto Click=[&](const TCHAR* Text) {
        auto* PC=W->GetFirstPlayerController();
        PC->GetPawn()->Tick(0.f);
        PC->PlayerCameraManager->UpdateCamera(0.);
        FSlateApplication::Get().ForceRedrawWindow(Window);
        FSlateApplication::Get().ForceRedrawWindow(Window);
        return AquilaUITest::ClickText(*this,Window,Text);
    };
    auto& C=G->Campaign;
    if (!Click(TEXT("Configure ship")) || !Click(TEXT("Armor")) || !Click(TEXT("Stern"))) return false;
    if (!TestTrue(TEXT("The stern button moved only Delta's belt"),C.Loadout.Resolute.ReinforcedSide==Stern && C.Loadout.Sentinel.ReinforcedSide==Starboard)) return false;
    if (!Click(TEXT("Remove spare plates")) || !Click(TEXT("Remove fighter")) ||
        !TestEqual(TEXT("One Delta fighter remains fitted"),C.Loadout.Resolute.EmbarkedFighters(),1) || !Click(TEXT("Remove fighter")) ||
        !Click(TEXT("Shield")) || !Click(TEXT("Remove echo decoys")) || !Click(TEXT("Remove recharger")) || !Click(TEXT("Glacier Tongue")) ||
        !Click(TEXT("Armor")) || !Click(TEXT("Starboard"))) return false;
    if (!TestTrue(TEXT("Glacier's belt can be removed while each ship keeps its own generator"),
        C.Loadout.Sentinel.ReinforcedSide==None && C.Loadout.Sentinel.bShieldRecharger && !C.Loadout.Resolute.bShieldRecharger)) return false;
    if (!Click(TEXT("Port")) || !Click(TEXT("Shield")) || !Click(TEXT("Remove recharger")) ||
        !Click(TEXT("Fit recharger")) || !Click(TEXT("Start duel"))) return false;
    TestTrue(TEXT("Starting the regular moving duel uses both selected defense fits"),
        !G->bFittingOpen && C.DuelStats && C.DuelStats->Flight && C.Loadout.Resolute.ReinforcedSide==Stern &&
        C.Loadout.Sentinel.ReinforcedSide==Port && C.Loadout.Sentinel.bShieldRecharger && !C.Loadout.Resolute.bShieldRecharger &&
        !C.Loadout.Resolute.bEchoDecoys && !C.Loadout.Resolute.bReservePlates && !C.Loadout.Resolute.bEscort &&
        C.Loadout.Sentinel.bEchoDecoys && C.Loadout.Sentinel.bReservePlates && C.Loadout.Sentinel.bEscort);
    AddInfo(TEXT("Defense fitting | both real fitting panels | belt move and remove | recharger remove and fit | Start duel"));
    return true;
}
#endif
