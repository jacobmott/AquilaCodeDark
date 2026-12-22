#include "AquilaWaterfrontTour.inl"
    template<typename TPress>
    bool RebuildRun(A& Map,int32 N,bool Linked,bool Film,TPress& Press)
    {
        using Leg=FAquilaOrbitBattle::ETrace;
        using Channel=A::ECall;
        auto& Y=Map.Yard;
        auto& B=Y.Battle;
        const auto Ocean=AquilaAtlas::Describe(ContactGalaxy,ContactStar,1);
        const bool Shore=FParse::Param(FCommandLine::Get(),TEXT("AquilaWaterfrontReview"));
        if (Shore && Phase>=4) return WaterfrontRun(Map,N,Linked,Film,Press);
        const TCHAR* Chapter=nullptr;
        if (Phase==3)
        {
            // Earn the cache before starting the film. Skip dialogue, never set reward flags.
            if (!N)
            {
                if (!B.Incoming() || !Press(A::EndCall) || !Order(A::Mine) || !Order(A::Collect) ||
                    !Press(A::EvadeMines)) return Fail(TEXT("Escape before rebuilding"));
                Map.RunRaid(9.6f);
                Map.Draw();
                if (!Press(A::HailMine) || !Press(A::ProposeDepot) || !Press(A::SignSplit) ||
                    !Press(A::EndCall) || Y.CanRebuild()) return Fail(TEXT("No early gift"));
                for (int32 I=0;I<3;++I)
                {
                    if (!Press(A::TrackSignal)) return Fail(TEXT("Acquire supplies"));
                    Map.RunRaid(5.f);
                    Map.Draw();
                }
                if (!B.HasCache() || !Y.CanRebuild() || Y.Restored(Ocean) || !Y.Load(Mode.ShipyardDirectory()) ||
                    !B.HasCache()) return Fail(TEXT("Reload cache before gift"));
                if (Shore)
                {
                    if (Y.CanVisitShore() || !Press(A::HailMine) || !Press(A::ProposeRebuild) ||
                        !Press(A::SignSplit) || Y.CanVisitShore() || !Press(A::EndCall) || !Press(A::Extract))
                        return Fail(TEXT("Repair before shore leave"));
                    Map.RunRaid(4.2f);
                    Map.Draw();
                    if (Y.bActive || !Y.Load(Mode.ShipyardDirectory()) || !Y.Restored(Ocean) ||
                        !Mode.LoadCargo() || InVault()!=2 || Y.Bases[ContactGalaxy].Stock!=22 ||
                        !ViewPort(A::Outfitting) || !Order(A::Launch))
                        return Fail(TEXT("Return to repaired town"));
                    Next();
                    return false;
                }
            }
            if (N==30 && (!Press(A::HailMine) || !Press(A::ProposeRebuild) ||
                Map.Call!=Channel::RebuildTerms || !Press(A::EndCall) || !B.HasCache() || Y.Restored(Ocean)))
                return Fail(TEXT("Decline without losing supplies"));
            if (N<50) return false;
            if (!Press(A::HailMine) || !Map.Exchange || !ClearChannel(Map)) return Fail(TEXT("Offer cache"));
            auto* Device=Pawn.GetWorld()->GetAudioDeviceRaw();
            if (!Device) return Fail(TEXT("Missing rebuilding audio"));
            Device->StartRecording(nullptr,75.f);
            FirstSample=ContactFrames;
            Chapter=TEXT("contact");
            Next();
        }
        else if (Phase==4 || Phase==7)
        {
            if (!Map.Exchange || !ClearChannel(Map) || Map.Exchange->bDelegateFirst || InVault()!=2)
                return Fail(TEXT("Rebuilding holograms"));
            const auto& Mix=*Map.Exchange;
            if (Mix.bStarted && Mix.Sound.Reply<.4) return Fail(TEXT("Missing crew reply"));
            if (Mix.bStarted && Mix.Sound.Energy(Mix.Elapsed)>.09)
                ++Talking[int32(Mix.Elapsed>=Mix.Sound.Reply)];
            if (DialogueBeat==1 && Mix.Elapsed>=Mix.Sound.Reply+.2)
            {
                Chapter=TEXT("reply");
                ++DialogueBeat;
            }
            else if (DialogueBeat==3 && Mix.Elapsed>=3.7)
            {
                Chapter=TEXT("rising");
                ++DialogueBeat;
            }
            else if (DialogueBeat==4 && Mix.Elapsed>=8.1)
            {
                Chapter=TEXT("restored");
                ++DialogueBeat;
            }
            else if (Phase==7 && DialogueBeat==5 && Mix.Elapsed>=Mix.Sound.Reply+.2)
            {
                Chapter=TEXT("thanks");
                ++DialogueBeat;
            }
            else if (Map.HeardExchange())
            {
                if (Talking[0]<8 || Talking[1]<8) return Fail(TEXT("Rebuild voices"));
                Talking[0]=Talking[1]=0;
                if (!DialogueBeat)
                {
                    if (!Press(A::ProposeRebuild) || Map.Call!=Channel::RebuildTerms || !B.HasCache())
                        return Fail(TEXT("Hear the price"));
                    Chapter=TEXT("terms");
                    ++DialogueBeat;
                }
                else if (DialogueBeat==2)
                {
                    if (!Press(A::SignSplit) || Map.Call!=Channel::Restoring || B.Trace!=Leg::Given ||
                        !Y.Restored(Ocean) || Y.ReturnSupplies() || B.CanShare() || B.DeployGuards())
                        return Fail(TEXT("Give all five exactly once"));
                    const int32 Clock=B.Fuse();
                    Map.RunRaid(30.f);
                    FAquilaShipyard Saved;
                    if (B.Fuse()!=Clock || !Saved.Load(Mode.ShipyardDirectory()) || !Saved.Restored(Ocean) ||
                        Saved.Battle.HasCache() || Saved.ReturnSupplies()) return Fail(TEXT("Persistent delivery"));
                    Chapter=TEXT("pledge");
                    ++DialogueBeat;
                }
                else if (Phase==4)
                {
                    if (DialogueBeat!=5 || !Press(A::EndCall) || !Press(A::Extract)) return Fail(TEXT("Jump after gift"));
                    Chapter=TEXT("jump");
                    Next();
                }
                else
                {
                    if (DialogueBeat!=6 || !FinishMix() || !Press(A::EndCall) || !Press(A::Extract))
                        return Fail(TEXT("Close final call"));
                    Map.RunRaid(4.2f);
                    if (Y.bActive || !Y.Load(Mode.ShipyardDirectory()) || !Y.Restored(Ocean) ||
                        Y.Bases[ContactGalaxy].Stock!=22 || Y.Bases[ContactGalaxy].Secured!=2)
                        return Fail(TEXT("Return without extra payout"));
                    UE_LOG(LogTemp,Display,TEXT("Rebuild verified | %d frames | %s | supplies returned, restored, revisit, 2 crates, 22 supplies"),
                        ContactFrames,Linked ? TEXT("Kes") : TEXT("Neri"));
                    return true;
                }
            }
        }
        else if (Phase==5 && !Y.bActive)
        {
            if (Map.Plane!=A::Berth || Y.ShipLost() || Y.DeliveryId.IsValid() || !Mode.LoadCargo() ||
                InVault()!=2 || !Y.Load(Mode.ShipyardDirectory()) || Y.Bases[ContactGalaxy].Secured!=2 ||
                Y.Bases[ContactGalaxy].Stock!=22 || Y.Bases[ContactGalaxy].Depots!=(Linked ? 1 : 2) ||
                !Y.Restored(Ocean) || Y.Resolve()) return Fail(TEXT("Five given, none banked"));
            Chapter=TEXT("home");
            Next();
        }
        else if (Phase==6 && N==36)
        {
            if (!Map.Outcome.Contains(Linked ? TEXT("Relay restored") : TEXT("Sea wall restored")) ||
                !ReadSeal(Map,A::Manifest)) return Fail(TEXT("Read restoration receipt"));
            Chapter=TEXT("receipt");
        }
        else if (Phase==6 && N==126)
        {
            if (!ViewPort(A::Outfitting) || !Order(A::Launch)) return Fail(TEXT("Revisit rebuilt town"));
            Map.Advance(.7f);
            if (Map.Plane!=A::Raid || !Y.Restored(B.World) || Y.CanRebuild() || Y.TrailAvailable() ||
                !B.CanShare() || !Press(A::HailMine)) return Fail(TEXT("Trade reopens after gift"));
            Chapter=TEXT("return");
            Next();
        }
        if (Chapter) UE_LOG(LogTemp,Display,TEXT("Rebuild mark | %s | %d"),Chapter,ContactFrames);
        if (Film || Chapter)
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Call%04d.png"),ContactFrames++),true,false);
        return false;
    }
