#include "AquilaAtlas.h"
#include "AquilaExchange.h"
#include "AquilaFlightPawn.h"
#include "AquilaOrbitStage.h"
#include "AquilaTune.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"

namespace AquilaContact
{
    // Pan short bridge signals relative to the ship in the player's current
    // view. Keep both channels audible and leave the spoken mix untouched.
    static FVector2D Bearing(const FRotator& View,FVector Offset)
    {
        const double Width=AquilaTune::Get(AquilaTune::CallStereo)*.01;
        const double Pan=Width*View.UnrotateVector(Offset.GetSafeNormal()).Y;
        return {FMath::Sqrt(1.-Pan),FMath::Sqrt(1.+Pan)};
    }
}

void AAquilaAtlas::CloseChannel()
{
    if (Call==ECall::Closed) return;
    Call=ECall::Closed;
    if (IsValid(ChannelAudio)) ChannelAudio->Stop();
    Exchange.Reset();
    if (IsValid(Projections)) Projections->SetVisibility(false);
    if (IsValid(Host))
        if (auto* PC=Cast<APlayerController>(Host->GetController())) PC->bShowMouseCursor=bBridgeCursor;
    Eye=BridgeEye;
    Look=BridgeLook;
}

bool AAquilaAtlas::ContactOrder(int32 Key)
{
    auto& B=Yard.Battle;
    if (Call==ECall::Closed)
    {
        if (Key!=HailMine) return false;
        if (bGround || (!B.Incoming() && !B.CanHail())) return true;
        BridgeEye=Eye;
        BridgeLook=Look;
        if (auto* PC=Cast<APlayerController>(Host->GetController()))
        {
            bBridgeCursor=PC->bShowMouseCursor;
            PC->bShowMouseCursor=false;
        }
        ChannelTime=0.f;
        Call=B.Incoming() ? ECall::Warning : ECall::Greeting;
        BeginExchange();
    }
    else if (Key==EndCall)
    {
        const bool Alert=Call==ECall::Warning;
        CloseChannel();
        if (Alert)
        {
            B.Ambush=FAquilaOrbitBattle::EAmbush::Armed;
            SaveRun();
        }
        else if (B.Assisting() || B.Tracking()) BeaconTone();
    }
    else if (Key==ProposeSplit && Call==ECall::Greeting && B.CanShare())
    {
        Call=ECall::Terms;
        BeginExchange();
    }
    else if (Key==ProposeDesign && Call==ECall::Greeting && B.CanShare() &&
        Yard.OfferedDesign(B.World)!=EAquilaCutterKit::Stock)
    {
        Call=ECall::DesignTerms;
        BeginExchange();
    }
    else if (Key==ProposeRescue && Call==ECall::Greeting && !B.bSharedMine &&
        B.Rescue==FAquilaOrbitBattle::ERescue::None && Yard.Mayday(B.World))
    {
        Call=ECall::RescueTerms;
        BeginExchange();
    }
    else if (Key==ProposeDepot && Call==ECall::Greeting && !B.bSharedMine &&
        B.Trace==FAquilaOrbitBattle::ETrace::None && Yard.TrailAvailable())
    {
        Call=ECall::DepotTerms;
        BeginExchange();
    }
    else if (Key==ProposeRebuild && Call==ECall::Greeting && Yard.CanRebuild())
    {
        Call=ECall::RebuildTerms;
        BeginExchange();
    }
    else if (Key==ProposeVisit && Call==ECall::Greeting && Yard.CanVisitShore())
    {
        Call=ECall::VisitTerms;
        BeginExchange();
    }
    else if (Key==SignSplit && Call==ECall::VisitTerms)
    {
        if (Yard.CanVisitShore()) BeginVisit();
    }
    else if (Key==SignSplit && HearingTerms() && (Call==ECall::RebuildTerms ? Yard.ReturnSupplies() :
        Call==ECall::DepotTerms ? Yard.AcceptTrail() :
        Call==ECall::RescueTerms ? Yard.AcceptRescue() : Yard.SignMine(Call==ECall::DesignTerms)))
    {
        SinceCheckpoint=0.f;
        Call=Call==ECall::RebuildTerms ? ECall::Restoring : ECall::Greeting;
        BeginExchange();
    }
    if (Yard.bFault) { bPortFault=true; CloseChannel(); }
    if (Call==ECall::Closed && !bGround && Stage)
    {
        const auto* W=Yard.WreckAt(B.World);
        Stage->Render(B,B.World,Time,W ? W->Tier : INDEX_NONE);
    }
    Focus=INDEX_NONE;
    SurveyRay=FVector::ZeroVector;
    bTurning=false;
    TurningTime=0.f;
    return true;
}

void AAquilaAtlas::ContactInput(APlayerController& PC)
{
    if (PC.WasInputKeyJustPressed(EKeys::Escape) || PC.WasInputKeyJustPressed(EKeys::H) ||
        PC.WasInputKeyJustPressed(EKeys::RightMouseButton))
    {
        Choose(EndCall);
        return;
    }
    // A new click after the spoken offer is required. Never sign on a held button or double click.
    if (!HeardExchange()) return;
    const bool Click=PC.WasInputKeyJustPressed(EKeys::LeftMouseButton);
    if (HearingTerms())
    {
        if (Click || PC.WasInputKeyJustPressed(EKeys::Enter)) Choose(SignSplit);
    }
    else if (PC.WasInputKeyJustPressed(EKeys::Two))
        Choose(Yard.CanVisitShore() ? ProposeVisit : Yard.CanRebuild() ? ProposeRebuild : Yard.TrailAvailable() ? ProposeDepot :
            Yard.Mayday(Yard.Battle.World) ? ProposeRescue : ProposeDesign);
    else if (Click || PC.WasInputKeyJustPressed(EKeys::One))
    {
        Choose(Yard.Battle.CanShare() ? ProposeSplit : EndCall);
    }
}

void AAquilaAtlas::BeginExchange()
{
    if (ChannelAudio) ChannelAudio->Stop();
    const auto& B=Yard.Battle;
    const bool Linked=B.World.LinkedEnvoy();
    const int32 Ore=B.bSharedMine ? B.SignedOre : Yard.OfferedOre(B.World);
    using Aid=FAquilaOrbitBattle::ERescue;
    bool Incoming=false;
    FString Core,Answer;
    if (Call==ECall::Warning)
    {
        Incoming=true;
        Core=Linked ? TEXT("Aquila! Kes here, from the pod. My relay found a trap. Mines on your position! Eight seconds. Follow the blue lights.") :
            TEXT("Aquila! It's Neri, one of the singers you saved. Raiders mined your approach! Eight seconds. Follow the blue lights.");
        Answer=Linked ? TEXT("I see the path, Kes. Stay on the relay.") :
            TEXT("I hear you, Neri. Keep those lights on.");
    }
    else if (Call==ECall::DepotTerms)
    {
        Core=Linked ? TEXT("Kes, can you trace their engines?") : TEXT("Neri, where did the raiders go?");
        Answer=Linked ? TEXT("My relay caught two drive signals. Scan both to find their depot. Bring home five supplies. Interested?") :
            TEXT("I heard two echoes. Scan both to find their depot. You can take five supplies home. Are you in?");
    }
    else if (B.Tracking())
    {
        Core=ChannelTime>0.f ? TEXT("I'm in. Send me the trail.") : TEXT("I'm listening. Where to next?");
        Answer=B.Trace==FAquilaOrbitBattle::ETrace::Depot ? TEXT("That's their depot. Stop by the loading bay.") :
            Linked ? TEXT("Follow the violet lights. Stop at each signal. I'll keep the relay open.") :
            TEXT("Follow the violet lights. Stop at each echo. I'll be singing you home.");
    }
    else if (Call==ECall::RebuildTerms)
    {
        Core=B.HasCache() ? TEXT("What could you do with all five supplies?") :
            TEXT("What if I sent five supplies from my port instead of trading?");
        Answer=Linked ? TEXT("We could rebuild the relay. The outer islands would hear us again. Will you send them down?") :
            TEXT("We could seal the gap in the sea wall before high tide. Will you send them down?");
    }
    else if (Call==ECall::Restoring)
    {
        Core=TEXT("They're yours. Sending five supplies down now.");
        Answer=Linked ? TEXT("The mast is up. Wait. That's my sister on the line. I haven't heard her voice in weeks.") :
            TEXT("The gates are closing. Look, Aquila. The lights are coming on. We can go home tonight.");
    }
    else if (Call==ECall::Greeting && Yard.CanRebuild())
    {
        Core=B.HasCache() ? TEXT("We found your supplies in the depot. How bad is the damage?") :
            TEXT("We brought the supplies home. How are you holding up?");
        Answer=Linked ? TEXT("The relay went dark. I can see the islands, but I can't reach them.") :
            TEXT("The sea broke through, Aquila. We moved everyone up the hill.");
    }
    else if (Call==ECall::VisitTerms)
    {
        Core=Linked ? TEXT("Kes, may I send a shuttle down to the relay?") :
            TEXT("Neri, may I come down and see the wall?");
        if (Yard.FerryOpen(B.World))
        {
            Core=Linked ? TEXT("Kes, may I take the ferry out to the islands?") :
                TEXT("Neri, could I ride out to the islands?");
            Answer=Linked ? TEXT("Yes. Ring both bells by the bridge. My sister charts the stars down there. Wake the lens and you'll see our sky.") :
                TEXT("Of course. Ring the lighthouse bell and the chimes across the bridge. Our observatory opens beneath the waves. Wake the lens to see the stars.");
        }
        else
            Answer=Linked ? TEXT("Yes. Follow the amber lights. My sister's family is on the ferry. Once you land, light the beacon to guide them home.") :
                TEXT("Yes, Aquila. Leave your guards in orbit. Follow the amber lights. Once you land, light the beacon. Our families can come home.");
    }
    else if (Call==ECall::Greeting && !B.bSharedMine && Yard.Restored(B.World) && Yard.Helped(B.World))
    {
        if (Yard.FerryOpen(B.World))
        {
            Core=Linked ? TEXT("Kes, did your sister make it home?") : TEXT("Neri, did the ferry get through?");
            Answer=Linked ? TEXT("She did. My niece ran straight into my arms. The ferry runs every day now.") :
                TEXT("It did. Last night every seat at our table was taken. The ferry runs every day now.");
        }
        else
        {
            Core=Linked ? TEXT("Kes, can the islands hear me?") : TEXT("Neri, did the wall hold?");
            Answer=Linked ? TEXT("All six of them. They're calling this frequency Aquila.") :
                TEXT("It did. This morning the children sang on the steps where the water used to be.");
        }
        if (B.CanShare()) Answer+=TEXT(" Your ore is ready.");
        if (Yard.CanVisitShore()) Answer+=TEXT(" Would you like to visit?");
    }
    else if (B.Assisting())
    {
        Core=ChannelTime>0.f ? TEXT("We're coming. Keep that beacon lit.") : TEXT("Guide me in.");
        Answer=Linked ? TEXT("Look for the gold ring. Both minds are still with us.") :
            TEXT("Follow the gold ring. I can still hear both of them singing.");
    }
    else if (B.Rescue==Aid::Aboard)
    {
        Core=TEXT("Both survivors are aboard. I'm taking them home.");
        Answer=Linked ? TEXT("Two heartbeats. Two signals. Thank you, Aquila.") :
            TEXT("I hear them, Aquila. The choir is whole again.");
    }
    else if (B.Rescue==Aid::Missed)
    {
        Core=TEXT("I've lost the beacon. Are you still receiving?");
        Answer=TEXT("Nothing. We'll keep searching. Get your ship home, Aquila.");
    }
    else if (Call==ECall::RescueTerms)
    {
        Core=TEXT("How much time do they have?");
        Answer=TEXT("Eighteen seconds. Hold beside the pod for three. Bring them home for four supplies. Can you do it?");
    }
    else if (!B.bSharedMine && Call==ECall::Greeting && Yard.Mayday(B.World))
    {
        Incoming=true;
        Core=Linked ? TEXT("Mayday, Aquila. It's Mera. Two relay engineers are adrift. Their pod is losing air.") :
            TEXT("Mayday! Aquila, our skiff broke apart. Two singers are trapped in the escape pod.");
        Answer=TEXT("I hear you. Is the beacon still working?");
    }
    else if (B.bSharedMine && Yard.PendingDesign!=EAquilaCutterKit::Stock)
    {
        Core=ChannelTime>0.f ? TEXT("Agreed. I'll take the plans home.") : TEXT("Salt Reach, confirm the plans.");
        Answer=Linked ? TEXT("Silk drive plans aboard. Make the jump, Aquila. Give your cutters wings.") :
            TEXT("Ice shield plans aboard. Get home safe, Aquila. Next time, you can shelter your own.");
    }
    else if (B.bSharedMine)
    {
        Core=ChannelTime>0.f ? TEXT("Agreed. My guards stay in orbit.") : TEXT("Salt Reach, confirm the transfer.");
        Answer=Ore==0 ? TEXT("Your crate is aboard. We can trade again, Aquila.") :
            Linked ? TEXT("Cargo delivered. Both halves of me thank you.") :
            TEXT("Your share is aboard. The wall will hold tonight.");
    }
    else if (Call==ECall::Greeting && Yard.TrailAvailable())
    {
        Core=B.Ambush==FAquilaOrbitBattle::EAmbush::Hit ? TEXT("We caught the blast. We're still here.") :
            B.Ambush==FAquilaOrbitBattle::EAmbush::Evaded ?
                (Linked ? TEXT("Kes, we're clear. Your relay saw them before my sensors did.") :
                    TEXT("We're clear, Neri. You got us out of there.")) :
            TEXT("Aquila calling. Any news on those raiders?");
        Answer=Linked ? TEXT("I still have their drive signatures. ") :
            TEXT("Their engines left a song in the static. ");
        Answer+=B.CanShare() ? TEXT("Take your ore, or follow them to their depot.") :
            TEXT("No room for ore. Want to track them to their depot?");
    }
    else if (!B.CanShare())
    {
        Core=TEXT("Salt Reach, can we trade?");
        Answer=TEXT("Your hold is full, Aquila. Come back with room for a crate.");
    }
    else if (Call==ECall::DesignTerms)
    {
        Core=Linked ? TEXT("Could my shipyard build that drive?") : TEXT("Could you teach us to shield our shuttles?");
        Answer=Linked ? TEXT("Yes. One crate and the silk drive plans. We keep both units of ore. Agreed?") :
            TEXT("Hold your cutter still, and the shield will cover them. One crate and the plans. We keep both units of ore. Deal?");
    }
    else if (Call==ECall::Terms)
    {
        Core=Ore==0 ? TEXT("What would it take to earn your trust?") :
            Ore==2 ? TEXT("You remembered. What's our share this time?") : TEXT("How do we split the shipment?");
        Answer=Ore==0 ? TEXT("One crate for you. We keep all the ore. No more troops. Agreed?") :
            Ore==2 ? TEXT("One crate and two units of ore for you. Your guards stay in orbit. Agreed?") :
            TEXT("One crate and one unit of ore each. Your guards stay in orbit. Do we have a deal?");
    }
    else if (Ore==0)
    {
        Core=TEXT("Salt Reach, this is Aquila. I'm here to talk.");
        Answer=Linked ? TEXT("Your troops silenced my relay. Why should I trust you?") :
            TEXT("We saw your troops, Aquila. We closed the crossing.");
    }
    else if (Yard.OfferedDesign(B.World)!=EAquilaCutterKit::Stock)
    {
        Core=Linked ? TEXT("Mera, it's Aquila. How's the relay?") : TEXT("Salt Reach, it's Aquila. Did the wall hold?");
        Answer=Linked ? TEXT("Listen to it sing. You can take two units of ore, or the plans for our silk drive.") :
            TEXT("It held. We owe you, Aquila. Take two units of ore, or the plans for our ice shield.");
    }
    else if (Yard.Helped(B.World))
    {
        Core=TEXT("Salt Reach, how are the two we brought home?");
        Answer=Linked ? TEXT("Back on the relay. They saved you the best ore.") :
            TEXT("They're singing on the sea wall. Your share is waiting.");
    }
    else if (Ore==2)
    {
        Core=TEXT("Salt Reach, it's Aquila. How did the repairs go?");
        Answer=Linked ? TEXT("My relay is singing again. I saved you some extra ore.") :
            TEXT("The tide came in. The wall held. We saved you some extra ore.");
    }
    else
    {
        Core=TEXT("Salt Reach, this is Aquila. Do you read me?");
        Answer=Linked ? TEXT("I'm Mera. Two minds, one voice. I need ore for my relay. Can we trade?") :
            TEXT("The Tide Choir hears you. Our sea wall cracked at dawn. We need ore. Can you help?");
    }
    Exchange=MakeShared<FAquilaExchange>();
    Exchange->Start(Core,Answer,Linked,Incoming);
#if WITH_DEV_AUTOMATION_TESTS
    UE_LOG(LogTemp,Display,TEXT("Hail lines | %s | %d | %s | %s"),Linked ? TEXT("Mera") : TEXT("Choir"),Ore,*Core,*Answer);
#endif
}

bool AAquilaAtlas::HeardExchange() const
{
    return Exchange && Exchange->Finished();
}

void AAquilaAtlas::AdvanceExchange(float Seconds)
{
    ChannelTime+=Seconds;
    if (!Exchange) return;
    auto& Scene=*Exchange;
    if (Scene.bStarted)
    {
        Scene.Elapsed+=Seconds;
        if (Scene.Finished() && ChannelAudio && ChannelAudio->IsPlaying()) ChannelAudio->Stop();
        if (Call==ECall::Warning && Scene.Elapsed>=Scene.Sound.Length()+.5) Choose(EndCall);
        return;
    }
    if (!Scene.Pending.IsReady()) return;
    Scene.Sound=Scene.Pending.Consume();
    Scene.bStarted=true;
    auto& Sound=Scene.Sound;
    if (Sound.Stereo.IsEmpty())
    {
        UE_LOG(LogTemp,Warning,TEXT("No local contact voice. Check installed English speech."));
        return;
    }
    PlayRadio(Sound.Stereo,Sound.Rate);
#if WITH_DEV_AUTOMATION_TESTS
    UE_LOG(LogTemp,Display,TEXT("Hail voice | %.4f | %.4f | playing %d"),Sound.Reply,Sound.Length(),int32(ChannelAudio->IsPlaying()));
#endif
}

void AAquilaAtlas::BeaconTone()
{
    const auto& B=Yard.Battle;
    const bool Safe=B.Rescue==FAquilaOrbitBattle::ERescue::Aboard || B.HasCache();
    const bool Lost=B.Rescue==FAquilaOrbitBattle::ERescue::Missed;
    const FVector Target=B.Tracking() ? B.SignalPoint() :
        B.Assisting() && !B.InReach() ? B.Lifeboat() : B.Flagship;
    const FVector2D Gains=AquilaContact::Bearing(Look,Target-B.Flagship)*(AquilaTune::Get(AquilaTune::CallCueVolume)*.01);
    constexpr int32 Rate=22050;
    const bool LowAir=B.AirLeft<=30*AquilaTune::Get(AquilaTune::CallLowAir);
    const int32 Notes=Safe ? 3 : B.Tracking() ? 1 : Lost || LowAir ? 2 : 1;
    const int32 Span=Rate/(Safe || Lost ? 4 : 6);
    TArray<int16> Stereo;
    Stereo.Reserve(Notes*Span*2);
    for (int32 Note=0;Note<Notes;++Note)
    {
        constexpr double Chord[]={523.25,659.25,784.};
        const double Hz=Safe ? Chord[Note] : B.Tracking() ? Chord[B.Trace==FAquilaOrbitBattle::ETrace::Second ? 0 : 1] :
            Lost ? 294.-98.*Note :
            B.Transfer ? 523.+B.Transfer*3. : 440.;
        for (int32 I=0;I<Span;++I)
        {
            const double Envelope=FMath::Sin(UE_PI*I/Span);
            const double Phase=UE_TWO_PI*I*Hz/Rate;
            const double V=4600.*Envelope*Envelope*(FMath::Sin(Phase)+.23*FMath::Sin(Phase*2.));
            Stereo.Add(int16(V*Gains.X));
            Stereo.Add(int16(V*Gains.Y));
        }
    }
    PlayRadio(Stereo,Rate);
    ChannelAudio->StopDelayed(float(Notes*Span)/Rate);
}

void AAquilaAtlas::MineTone()
{
    const auto& B=Yard.Battle;
    const bool Burst=!B.Armed();
    const bool Evaded=B.Ambush==FAquilaOrbitBattle::EAmbush::Evaded;
    const FVector Target=Burst ? B.MineCenter() : B.Exposed() ? B.SafePoint() : B.Flagship;
    const FVector2D Gains=AquilaContact::Bearing(Look,Target-B.Flagship)*(AquilaTune::Get(AquilaTune::CallMineVolume)*.01);
    const double Hz=B.Exposed() ? double(AquilaTune::Get(AquilaTune::CallMinePeak))-B.Fuse() : 392.;
    constexpr int32 Rate=22050;
    const int32 Span=Burst ? Rate : Rate/6;
    TArray<int16> Stereo;
    Stereo.Reserve(Span*2);
    FRandomStream Noise(108);
    double Bass=0.;
    for (int32 I=0;I<Span;++I)
    {
        const double T=double(I)/Rate;
        double Sample;
        if (Burst)
        {
            Bass=.91*Bass+.09*Noise.FRandRange(-1.f,1.f);
            Sample=FMath::Min(1.,T*200.)*FMath::Exp(-5.*T)*
                (.48*FMath::Sin(UE_TWO_PI*(97.-49.*T)*T)+Bass);
            // Hear the distant detonation on the minefield side. A rising
            // pair confirms a clean escape instead of repeating the hit sound.
            if (Evaded)
            {
                Sample*=.24;
                const double Beat=T-.18;
                if (Beat>0. && Beat<.48)
                {
                    const double Note=Beat<.24 ? Beat : Beat-.24;
                    Sample+=.29*FMath::Square(FMath::Sin(UE_PI*Note/.24))*
                        FMath::Sin(UE_TWO_PI*(Beat<.24 ? 523.25 : 784.)*Note);
                }
            }
        }
        else
        {
            Sample=.35*FMath::Square(FMath::Sin(UE_PI*I/Span))*FMath::Sin(UE_TWO_PI*Hz*T);
        }
        Stereo.Add(int16(Sample*13750.*Gains.X));
        Stereo.Add(int16(Sample*13750.*Gains.Y));
    }
    PlayRadio(Stereo,Rate);
    ChannelAudio->StopDelayed(float(Span)/Rate);
}

void AAquilaAtlas::PlayRadio(const TArray<int16>& Stereo,int32 Rate)
{
    if (!ChannelAudio)
    {
        ChannelAudio=NewObject<UAudioComponent>(this);
        ChannelAudio->bAutoActivate=false;
        ChannelAudio->bAllowSpatialization=false;
        ChannelAudio->bIsUISound=true;
        ChannelAudio->RegisterComponent();
    }
    else ChannelAudio->Stop();
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=2;
    Wave->SoundGroup=SOUNDGROUP_Voice;
    Wave->Duration=float(Stereo.Num())/(Rate*2);
    Wave->bLooping=false;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Stereo.GetData()),Stereo.Num()*sizeof(int16));
    // The same channel carries beacons, ferry engines and the ocean between
    // conversations. Reset its voice gain before any of those sounds start.
    ChannelAudio->SetVolumeMultiplier(Call==ECall::Closed ? 1.f : AquilaTune::Get(AquilaTune::CallVoiceVolume)*.01f);
    ChannelAudio->SetSound(Wave);
    ChannelAudio->Play();
}
