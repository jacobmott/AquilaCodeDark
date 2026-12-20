#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaSimulation.h"
#include "AquilaShipMind.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaShipMindTest,"Aquila.Combat.ShipMind",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaShipMindTest::RunTest(const FString&)
{
    using enum EAquilaShipFeeling;
    FAquilaCampaign C;
    C.BeginDuel(FAquilaDuelLoadout::Carriers(),true);
    // The player's signal can reach either carrier without assuming a human on the bridge.
    for (bool Glacier : {false,true})
    {
        FAquilaShipMind Peer;
        for (auto Mood : {Steady,Hurt,Critical,Ahead,Safe})
        {
            Peer.Feeling=Mood;
            Peer.Answer(C,Glacier,EAquilaShipQuestion::Feeling);
            TestTrue(TEXT("Each carrier answers the linked core"),!Peer.LastLine.IsEmpty() &&
                !Peer.LastLine.Contains(TEXT("Captain")) && !Peer.LastLine.Contains(TEXT("human")));
        }
    }
    FAquilaShipMind Minds[2];
    auto Observe=[&](double Dt){for (int32 I=0;I<2;++I) Minds[I].Observe(C,I!=0,Dt);};
    Observe(.1);
    TestTrue(TEXT("Both fresh ships are quiet"),Minds[0].LastLine.IsEmpty() && Minds[1].LastLine.IsEmpty());
    C.Hull=55; Observe(.1);
    TestEqual(TEXT("Hull damage shakes the owner"),Minds[0].Feeling,Hurt);
    TestEqual(TEXT("The other ship sees its advantage"),Minds[1].Feeling,Ahead);
    C.Hull=24; Observe(.1);
    TestEqual(TEXT("Critical danger interrupts a less urgent reaction"),Minds[0].Feeling,Critical);
    C.EnemyHull=24; Observe(.1);
    TestEqual(TEXT("The same damage is serious to Glacier"),Minds[1].Feeling,Critical);
    TestTrue(TEXT("Equal damage draws different words and temperaments"),Minds[0].LastLine!=Minds[1].LastLine &&
        FString(Minds[0].MoodName(false))!=Minds[1].MoodName(true));
    const auto Count=Minds[0].LineNumber;
    C.Hull=27; Observe(12); C.Hull=24; Observe(12);
    TestEqual(TEXT("Repeated hits near a threshold produce one alarm"),Minds[0].LineNumber,Count);
    Minds[0].Answer(C,false,EAquilaShipQuestion::Reassure);
    const FString Thanks=Minds[0].LastLine;
    Minds[0].Answer(C,false,EAquilaShipQuestion::Reassure);
    TestTrue(TEXT("Only the addressed ship remembers reassurance"),Minds[0].bReassured && !Minds[1].bReassured && Thanks!=Minds[0].LastLine);
    TestEqual(TEXT("Conversation leaves hull damage in place"),C.Hull,24.);
    C.EnemyHull=0.; auto& Last=C.Rounds.AddDefaulted_GetRef(); Last.bEnemy=true;
    Observe(1.);
    TestTrue(TEXT("Hostile fire still on its way delays relief"),Minds[0].Feeling!=Safe);
    TestTrue(TEXT("A destroyed ship stops talking"),Minds[1].Feeling==Silent && Minds[1].LastLine.IsEmpty());
    Minds[1].Answer(C,true,EAquilaShipQuestion::Feeling);
    TestTrue(TEXT("A lost ship cannot answer a hail"),Minds[1].LastLine.IsEmpty());
    C.Rounds.Reset(); Observe(.1);
    TestEqual(TEXT("The survivor reacts after hostile rounds have cleared"),Minds[0].Feeling,Safe);
    ++C.EncounterGeneration; C.Hull=C.EnemyHull=100.; Observe(.1);
    TestTrue(TEXT("Old alarms and reassurance clear on a new encounter"),Minds[0].Feeling==Steady &&
        !Minds[0].bReassured && Minds[0].LastLine.IsEmpty());
    FAquilaCampaign Stock;
    Stock.BeginDuel(FAquilaDuelLoadout::Carriers(),true);
    Stock.DuelStats->Flight.Emplace(Stock.ShipPosition,Stock.EnemyPosition);
    FAquilaShipMind Ordinary[2];
    double FirstCall[2]={};
    constexpr double Dt=1./30.;
    for (int32 I=0; I<200*30 && Stock.Hull>0. && Stock.EnemyHull>0. && (!FirstCall[0] || !FirstCall[1]); ++I)
    {
        Stock.Advance(Dt);
        for (int32 Side=0; Side<2; ++Side)
        {
            Ordinary[Side].Observe(Stock,Side!=0,Dt);
            if (!FirstCall[Side] && Ordinary[Side].LineNumber && Stock.Hull>0. && Stock.EnemyHull>0.)
                FirstCall[Side]=Stock.BattleTime;
        }
    }
    TestTrue(TEXT("Both fully fitted ships speak unprompted during an ordinary duel"),
        FirstCall[0]>0. && FirstCall[1]>0. && Stock.LastImpactSerial>0);
    AddInfo(FString::Printf(TEXT("Stock ship voices | Delta %.2f s | Glacier %.2f s | %llu impacts"),
        FirstCall[0],FirstCall[1],Stock.LastImpactSerial));
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaShipSpeech.h"
#include "Audio.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "UnrealClient.h"

// The optional reference is made from the casting masters independently of the packaged files.
static bool CheckCastLibrary(FAutomationTestBase& Test, const FString& Reference)
{
    TArray<FString> Rows;
    if (!Test.TestTrue(TEXT("The casting reference contains both ships"), FFileHelper::LoadFileToStringArray(Rows, *Reference) && !Rows.IsEmpty()))
        return false;
    int32 Checked[2] = {};
    for (const FString& Row : Rows)
    {
        TArray<FString> Fields;
        Row.ParseIntoArray(Fields, TEXT("\t"), false);
        if (!Test.TestEqual(TEXT("Speaker, PCM hash and caption present"), Fields.Num(), 3)) return false;
        const bool bGlacier = Fields[0] == TEXT("glacier");
        const auto Clip = AquilaShipSpeech::Render(Fields[2], bGlacier);
        const bool bMatches = Clip.Channels == 2 && Clip.SampleRate == 44100 && !Clip.PCM.IsEmpty() &&
            FSHA1::HashBuffer(Clip.PCM.GetData(), Clip.PCM.Num()).ToString().Equals(Fields[1], ESearchCase::IgnoreCase);
        if (!Test.TestTrue(Fields[0] + TEXT(" played its own master for: ") + Fields[2], bMatches)) return false;
        ++Checked[int32(bGlacier)];
    }
    Test.AddInfo(FString::Printf(TEXT("Cast library | Delta %d | Glacier %d"), Checked[0], Checked[1]));
    const auto Fallback = AquilaShipSpeech::Render(TEXT("Local intercom check."), false);
    if (!Test.TestTrue(TEXT("An unrecorded line uses local speech when available"),
        Fallback.PCM.IsEmpty() || (Fallback.Channels == 1 && Fallback.SampleRate == 22050))) return false;
    Test.AddInfo(FString::Printf(TEXT("Unrecorded intercom | %.2f s | %d channels"), Fallback.Duration(), Fallback.Channels));
    return Test.TestTrue(TEXT("Both ships have recorded dialogue"), Checked[0] > 0 && Checked[1] > 0);
}

class FAquilaIntercomVisit : public IAutomationLatentCommand
{
    enum class EStep { Start, Danger, Bridge, Reply, Core, Walk, Explanation, Fit, Back, Exterior, Ahead, Next, Muted };
    FAutomationTestBase& Test;
    AAquilaFlightPawn& P;
    AAquilaGameMode& G;
    APlayerController& PC;
    FString Dir, Sample, Pending;
    EStep Stage=EStep::Start;
    int32 Side=0;
    bool AudioReady=false;
    double Deadline=0., WaitUntil=0., HeldAt=0.;
    float OriginalVolume=1.;
    FVector Arrived,OriginalBridge,AtTable;
    double HullAtStart=0.;
    FString Take(const TCHAR* Place,bool bOther=false) const
    {
        return FString((Side!=0)!=bOther ? TEXT("glacier-") : TEXT("delta-"))+Place;
    }
    void Listen(FString Name)
    {
        Sample=MoveTemp(Name); AudioReady=false;
        Deadline=FPlatformTime::Seconds()+20.;
    }
    void Capture()
    {
        Pending=Dir/(Sample+TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(Pending,true,false);
        Deadline=FPlatformTime::Seconds()+20.;
    }
    void Camera()
    {
        if (P.DuelVisitor) P.RenderDuelBridge(.02f);
        else {P.UpdateCamera(); P.RenderCampaign(.02f);}
        PC.PlayerCameraManager->UpdateCamera(0.f);
    }
    bool Finish()
    {
        P.IntercomAudioProbe=nullptr;
        P.CancelShipSpeech();
        G.SetActorTickEnabled(true); P.SetActorTickEnabled(true);
        FApp::SetVolumeMultiplier(OriginalVolume);
        return true;
    }
public:
    FAquilaIntercomVisit(FAutomationTestBase& T,AAquilaFlightPawn& Pawn,AAquilaGameMode& Game,APlayerController& Player,FString Out)
        : Test(T),P(Pawn),G(Game),PC(Player),Dir(MoveTemp(Out)) {}
    bool Update() override
    {
        const double Now=FPlatformTime::Seconds();
        if (!Pending.IsEmpty())
        {
            if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0)
            {
                if (Now<Deadline) return false;
                Test.AddError(TEXT("The game did not capture the intercom viewport.")); return Finish();
            }
            Pending.Reset();
        }
        P.UpdateIntercom(.02f);
        auto& C=G.Campaign;
        auto& Mind=G.ShipMinds[Side];
        switch (Stage)
        {
        case EStep::Start:
        {
            if (!Side)
            {
                OriginalVolume=FApp::GetVolumeMultiplier();
                FApp::SetVolumeMultiplier(0.f); // The isolated mixer plays the actual voice, without room speakers.
                P.SetActorTickEnabled(false); G.SetActorTickEnabled(false);
                P.IntercomAudioProbe=[this](bool Glacier,const FString& Line,const AquilaShipSpeech::FClip& Clip) {
                    if (Sample.IsEmpty()) return;
                    const auto& PCM=Clip.PCM;
                    const int16* S=reinterpret_cast<const int16*>(PCM.GetData());
                    int32 Peak=0;
                    for (int32 I=0;I<PCM.Num()/2;++I) Peak=FMath::Max(Peak,FMath::Abs(int32(S[I])));
                    Test.TestTrue(TEXT("Speech has audible PCM and the game started its audio component"),
                        Peak>100 && Clip.Duration()>.5 && P.ShipSpeaker && P.ShipSpeaker->IsPlaying());
                    Test.TestEqual(TEXT("The speaker belongs to the tuned carrier"),Sample.StartsWith(TEXT("glacier-")),Glacier);
                    TArray<uint8> Wave;
                    SerializeWaveFile(Wave,PCM.GetData(),PCM.Num(),Clip.Channels,Clip.SampleRate);
                    Test.TestTrue(TEXT("The dialogue sample was saved"),FFileHelper::SaveArrayToFile(Wave,*(Dir/(Sample+TEXT(".wav")))));
                    Test.AddInfo(FString::Printf(TEXT("Ship voice %s | %.2f s | peak %d | %s"),*Sample,
                        Clip.Duration(),Peak,*Line));
                    AudioReady=true;
                };
            }
            auto Fit=FAquilaDuelLoadout::Carriers();
            // This voice fixture needs each carrier to reach danger under live fire. The stock duel has a separate pacing test.
            auto& Defender=Fit.ForShip(Side!=0);
            Defender.Armor=EAquilaArmor::BareHull;
            Defender.bShieldRecharger=false;
            Defender.Rack.Emplace().Stock.Add({6,EAquilaWeapon::TwinTurrets});
            for (auto& Gun : Fit.ForShip(Side==0).Rack->Stock)
                if (!FAquilaTurret::IsPlasma(Gun.Weapon)) Gun.Ammo=EAquilaAmmo::Phase;
            G.StartDuel(Fit,true); P.ResetSessionView(); P.bRadioGlacier=Side!=0; P.bIntercomOpen=false;
            P.FrameCarrierFlight(EAquilaCameraTarget::Free); P.UpdateIntercom(0.f);
            for (int32 I=0;I<300*20 && Mind.Feeling!=EAquilaShipFeeling::Critical && C.Hull>0 && C.EnemyHull>0;++I) G.Tick(.05f);
            if (!Test.TestTrue(TEXT("Live incoming fire made the defended ship call out before destruction"),
                Mind.Feeling==EAquilaShipFeeling::Critical && Mind.LineNumber>0 && C.LastImpactSerial>0 && C.Hull>0 && C.EnemyHull>0))
            { Test.AddError(FString::Printf(TEXT("Encounter ended at %.2f with hulls %.2f and %.2f."),C.BattleTime,C.Hull,C.EnemyHull)); return Finish(); }
            Test.TestEqual(TEXT("The opposite ship sees its advantage in the same battle"),G.ShipMinds[1-Side].Feeling,EAquilaShipFeeling::Ahead);
            HeldAt=C.BattleTime; HullAtStart=Side ? C.EnemyHull : C.Hull;
            Test.AddInfo(FString::Printf(TEXT("Ship danger %s | clock %.2f | hull %.2f | impacts %llu"),*Take(TEXT("outside")),HeldAt,HullAtStart,C.LastImpactSerial));
            Listen(Take(TEXT("outside"))); Camera(); Stage=EStep::Danger;
            break;
        }
        case EStep::Danger: case EStep::Reply: case EStep::Explanation: case EStep::Ahead:
            if (!AudioReady)
            {
                if (Now<Deadline) return false;
                Test.AddError(TEXT("No mixer audio for ")+Sample); return Finish();
            }
            Camera(); Capture();
            Stage=Stage==EStep::Danger ? EStep::Bridge : Stage==EStep::Reply ? EStep::Core :
                Stage==EStep::Explanation ? EStep::Fit : EStep::Next;
            break;
        case EStep::Bridge:
            P.VisitDuelShip(Side!=0);
            if (!Test.TestTrue(TEXT("This carrier's bridge is live before speaking"),P.DuelVisitor && !P.BeforeCore)) return Finish();
            OriginalBridge=P.DuelVisitor->GetActorLocation();
            P.bIntercomOpen=true; Listen(Take(TEXT("bridge"))); P.AskShip(EAquilaShipQuestion::Reassure);
            Test.TestTrue(TEXT("The core's reply reaches only the selected ship"),Mind.bReassured && !G.ShipMinds[1-Side].bReassured);
            Stage=EStep::Reply; break;
        case EStep::Core:
            P.TravelToCore();
            if (!Test.TestTrue(TEXT("The core has a separate physical floor under the command deck"),P.BeforeCore.IsSet() && P.DuelVisitor &&
                OriginalBridge.Z-P.DuelVisitor->GetActorLocation().Z>800.)) return Finish();
            Arrived=P.DuelVisitor->GetActorLocation(); WaitUntil=Now+4.; Stage=EStep::Walk;
            break;
        case EStep::Walk:
            if (Now<WaitUntil && (FVector::Dist2D(Arrived,P.DuelVisitor->GetActorLocation())<70. ||
                !P.DuelVisitor->GetCharacterMovement()->IsMovingOnGround()))
            {
                P.DuelVisitor->AddMovementInput(P.DuelDecks[Side]->GetActorRightVector(),1.);
                P.DuelDecks[Side]->AnimateCore(Now,true);
                return false;
            }
            Test.TestTrue(TEXT("The walker crosses the solid AI core deck"),
                FVector::Dist2D(Arrived,P.DuelVisitor->GetActorLocation())>=70. && P.DuelVisitor->GetCharacterMovement()->IsMovingOnGround());
            Test.AddInfo(FString::Printf(TEXT("Core walk %s | %.2f cm | grounded %d"),*Take(TEXT("core")),
                FVector::Dist2D(Arrived,P.DuelVisitor->GetActorLocation()),int32(P.DuelVisitor->GetCharacterMovement()->IsMovingOnGround())));
            Test.TestTrue(TEXT("Both stations share the actual battle and its last tactical maneuver"),C.BattleTime==HeldAt && Mind.LastManeuver.IsSet());
            Listen(Take(TEXT("core"))); P.AskShip(EAquilaShipQuestion::Maneuver); Stage=EStep::Explanation;
            break;
        case EStep::Fit:
            AtTable=P.DuelVisitor->GetActorLocation();
            P.OpenCoreFittings();
            if (!Test.TestTrue(TEXT("The weapons table opens this ship's original live fitting UI"),G.bFittingOpen && !P.DuelVisitor && P.bFitEnemy==(Side!=0))) return Finish();
            G.Tick(.1f); Test.TestEqual(TEXT("Fitting holds the existing duel"),C.BattleTime,HeldAt);
            Stage=EStep::Back; break;
        case EStep::Back:
            P.CloseDuelFittings();
            if (!Test.TestTrue(TEXT("Closing the fitting returns to the same living ship"),
                P.BeforeCore.IsSet() && P.bOnGlacier==(Side!=0) && Mind.bReassured && (Side ? C.EnemyHull : C.Hull)==HullAtStart)) return Finish();
            Test.TestTrue(TEXT("The visitor returns to the same spot at the fitting table"),P.DuelVisitor->GetActorLocation().Equals(AtTable,5.));
            P.TravelToCore();
            Test.TestTrue(TEXT("The lift returns to the saved bridge footing"),!P.BeforeCore && FVector::Dist2D(OriginalBridge,P.DuelVisitor->GetActorLocation())<5.);
            Stage=EStep::Exterior; break;
        case EStep::Exterior:
            P.LeaveDuelBridge(); P.SwitchIntercom(); P.bIntercomOpen=true;
            Listen(Take(TEXT("ahead"),true)); P.AskShip(EAquilaShipQuestion::Feeling);
            Stage=EStep::Ahead; break;
        case EStep::Next:
            Sample.Reset();
            P.AskShip(EAquilaShipQuestion::Maneuver);
            P.UpdateIntercom(0.f);
            Test.TestTrue(TEXT("A lookup is pending on the old channel"),P.RenderingVoice.IsValid());
            P.SwitchIntercom();
            P.ToggleShipSpeech();
            P.AskShip(EAquilaShipQuestion::Feeling);
            Deadline=Now+5.;
            Stage=EStep::Muted; break;
        case EStep::Muted:
            if (P.RenderingVoice.IsValid() && Now<Deadline) return false;
            Test.TestTrue(TEXT("Muted answers keep captions and stop playback"),P.CaptionLeft>0. && P.VoiceWanted.IsEmpty() &&
                P.ShipSpeaker && !P.ShipSpeaker->IsPlaying() && !P.RenderingVoice.IsValid());
            P.ToggleShipSpeech();
            if (++Side==2) return Finish();
            Stage=EStep::Start; break;
        }
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaIntercomTest,"Aquila.Input.ShipIntercom",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaIntercomTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    FString Dir;
    if (FParse::Value(FCommandLine::Get(),TEXT("AquilaIntercomFrames="),Dir))
    { Names.Add(TEXT("BothCarriers")); Commands.Add(TEXT("BothCarriers")); }
}
bool FAquilaIntercomTest::RunTest(const FString&)
{
    FString Dir;
    FParse::Value(FCommandLine::Get(),TEXT("AquilaIntercomFrames="),Dir);
    auto* W=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* G=W ? W->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    auto* PC=W ? W->GetFirstPlayerController() : nullptr;
    auto* P=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    if (!TestTrue(TEXT("Isolated Windows duel"),G && PC && P && G->Session()==EAquilaSession::Simulator)) return false;
    FString Reference;
    if (FParse::Value(FCommandLine::Get(),TEXT("AquilaCastReference="),Reference) && !CheckCastLibrary(*this,Reference)) return false;
    IFileManager::Get().MakeDirectory(*Dir,true);
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaIntercomVisit(*this,*P,*G,*PC,Dir));
    return true;
}
#endif
