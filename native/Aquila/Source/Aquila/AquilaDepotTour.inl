#include "AquilaRebuildTour.inl"
    template<typename TPress>
    bool DepotRun(A& Map,int32 N,bool Linked,bool Film,TPress& Press)
    {
        using Leg=FAquilaOrbitBattle::ETrace;
        using Channel=A::ECall;
        auto& Y=Map.Yard;
        auto& B=Y.Battle;
        const TCHAR* Chapter=nullptr;
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaRebuildReview")))
            return RebuildRun(Map,N,Linked,Film,Press);
        if (Phase==3 && !N)
        {
            // The separate warning tour plays the whole call. Take its escape route here.
            if (!B.Incoming() || Map.Call!=Channel::Warning || !Press(A::EndCall) ||
                !Order(A::Mine) || !Order(A::Collect) || !Press(A::EvadeMines))
                return Fail(TEXT("Start escape"));
            Map.RunRaid(9.6f);
            Map.Draw();
            if (B.Ambush!=FAquilaOrbitBattle::EAmbush::Evaded || !Y.TrailAvailable() ||
                !Press(A::HailMine) || !Press(A::ProposeDepot) || Map.Call!=Channel::DepotTerms ||
                !Press(A::EndCall) || B.Tracking() || !B.CanShare() || !Press(A::HailMine))
                return Fail(TEXT("Decline trail and call back"));
            auto* Device=Pawn.GetWorld()->GetAudioDeviceRaw();
            if (!Device) return Fail(TEXT("No depot audio"));
            Device->StartRecording(nullptr,65.f);
            FirstSample=ContactFrames;
            Chapter=TEXT("contact");
        }
        else if (Phase==3)
        {
            if (!Map.Exchange || !ClearChannel(Map) || Map.Exchange->bDelegateFirst || InVault()!=2)
                return Fail(TEXT("Depot holograms"));
            const auto& Mix=*Map.Exchange;
            if (Mix.bStarted && Mix.Sound.Reply<.4) return Fail(TEXT("Missing depot voice"));
            if (Mix.bStarted && Mix.Sound.Energy(Mix.Elapsed)>.09)
                ++Talking[int32(Mix.Elapsed>=Mix.Sound.Reply)];
            if (DialogueBeat==1 && Mix.bStarted && Mix.Elapsed>=Mix.Sound.Reply+.2)
            {
                Chapter=TEXT("reply");
                ++DialogueBeat;
            }
            else if (Map.HeardExchange())
            {
                if (Talking[0]<8 || Talking[1]<8) return Fail(TEXT("Unvoiced depot turn"));
                Talking[0]=Talking[1]=0;
                if (!DialogueBeat)
                {
                    if (!Press(A::ProposeDepot) || Map.Call!=Channel::DepotTerms || B.Tracking())
                        return Fail(TEXT("Ask for signal"));
                    Chapter=TEXT("terms");
                    ++DialogueBeat;
                }
                else if (DialogueBeat==2)
                {
                    if (!Press(A::SignSplit) || B.Trace!=Leg::First || B.CanShare() || B.DeployGuards())
                        return Fail(TEXT("Accept trail alone"));
                    const int32 Clock=B.Fuse();
                    Map.RunRaid(30.f);
                    if (Clock!=B.Fuse()) return Fail(TEXT("Frozen channel"));
                    Chapter=TEXT("signed");
                    ++DialogueBeat;
                }
                else
                {
                    if (!Press(A::EndCall) || !ReadSeal(Map,A::TrackSignal)) return Fail(TEXT("Read signal"));
                    Chapter=TEXT("trail");
                    Next();
                }
            }
        }
        else if (Phase>=4 && Phase<=6)
        {
            if (!Y.bActive || N>240 || B.Landed || B.Ore) return Fail(TEXT("Signal timeout or cargo"));
            if (N==36)
            {
                if (!Press(A::TrackSignal) || !B.bMoving) return Fail(TEXT("Follow signal"));
                if (Phase==4) Chapter=TEXT("course");
            }
            if (Phase==5 && N==65)
            {
                const FVector Goal=B.Waypoint;
                Map.SaveRun();
                if (Map.bPortFault || !Y.Load(Mode.ShipyardDirectory()) || B.Trace!=Leg::Second ||
                    !B.bMoving || !B.Waypoint.Equals(Goal)) return Fail(TEXT("Resume second leg"));
            }
            if (int32(B.Trace)==Phase-2)
            {
                FAquilaShipyard Saved;
                if (B.bMoving || !Saved.Load(Mode.ShipyardDirectory()) || Saved.Battle.Trace!=B.Trace ||
                    Saved.Bases[ContactGalaxy].Depots || InVault()!=2) return Fail(TEXT("Checkpoint each signal"));
                Chapter=Phase==4 ? TEXT("signal") : Phase==5 ? TEXT("depot") : TEXT("aboard");
                Next();
            }
        }
        else if (Phase==7 && N==59)
        {
            if (!B.HasCache() || !Press(A::Extract) || B.EscapeLeft<=0.f) return Fail(TEXT("Extract cache"));
            Next();
        }
        else if (Phase==8 && !Y.bActive)
        {
            if (Map.Plane!=A::Berth || Y.ShipLost() || Y.DeliveryId.IsValid() || !Mode.LoadCargo() ||
                InVault()!=2 || !Y.Load(Mode.ShipyardDirectory()) || Y.Bases[ContactGalaxy].Secured!=2 ||
                Y.Bases[ContactGalaxy].Stock!=27 || Y.Bases[ContactGalaxy].Depots!=(Linked ? 1 : 2) ||
                Y.Resolve()) return Fail(TEXT("Depot memory and stock"));
            Chapter=TEXT("home");
            Next();
        }
        else if (Phase==9 && N==36)
        {
            if (!Map.Outcome.Contains(TEXT("Raider depot  /  +5 supplies")) || !ReadSeal(Map,A::Manifest))
                return Fail(TEXT("Depot receipt"));
            Chapter=TEXT("receipt");
        }
        else if (Phase==9 && N>=120)
        {
            if (!FinishMix()) return Fail(TEXT("Depot mix"));
            UE_LOG(LogTemp,Display,TEXT("Depot verified | %d frames | %s | two signals, reload, cache, 2 crates, 27 supplies"),
                ContactFrames,Linked ? TEXT("Kes") : TEXT("Neri"));
            return true;
        }
        if (Chapter) UE_LOG(LogTemp,Display,TEXT("Depot mark | %s | %d"),Chapter,ContactFrames);
        if (Film || Chapter)
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Call%04d.png"),ContactFrames++),true,false);
        return false;
    }
