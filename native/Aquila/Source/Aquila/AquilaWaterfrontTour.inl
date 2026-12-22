#include "AquilaFerryTour.inl"
#include "AquilaIslandTour.inl"
    int32 ShoreClock=0,ShoreStock=0,ShoreGear=0;
    FVector PausedMiner=FVector::ZeroVector;
    template<typename TPress>
    bool WaterfrontRun(A& Map,int32 N,bool Linked,bool Film,TPress& Press)
    {
        using Channel=A::ECall;
        auto& Y=Map.Yard;
        auto& B=Y.Battle;
        auto* PC=Cast<APlayerController>(Pawn.GetController());
        const bool Ferry=FParse::Param(FCommandLine::Get(),TEXT("AquilaFerryReview"));
        const bool Islands=FParse::Param(FCommandLine::Get(),TEXT("AquilaIslandsReview"));
        const bool Observatory=FParse::Param(FCommandLine::Get(),TEXT("AquilaObservatoryReview"));
        if (!PC || !Map.Stage) return Fail(TEXT("Missing visit stage"));
        const TCHAR* Chapter=nullptr;
        if (Phase==4)
        {
            if (!N)
            {
                if (Map.SignalFerry() || Y.FerryOpen(B.World) || !Y.CanVisitShore() || !B.CanShare() || !ReadSeal(Map,A::HailMine) ||
                    !Press(A::HailMine) || !Press(A::ProposeSplit) || Map.Call!=Channel::Terms ||
                    !Press(A::EndCall) || !Press(A::HailMine) || !Press(A::ProposeVisit) ||
                    Map.Call!=Channel::VisitTerms || !Press(A::EndCall) || Map.bGround || !Y.CanVisitShore())
                    return Fail(TEXT("Trade, decline visit and call again"));
                auto Probe=Y;
                Probe.Bases[ContactGalaxy].RestoredAt[AquilaShipyard::Partner(B.World)-1]=INDEX_NONE;
                if (Probe.CanVisitShore()) return Fail(TEXT("Another port offered a visit"));
                Probe=Y;
                if (!Probe.Battle.ShareMine(2) || Probe.CanVisitShore()) return Fail(TEXT("Visit after signing"));
                if (!Film)
                {
                    if (!Press(A::HailMine) || !Press(A::ProposeVisit) || !Press(A::SignSplit) ||
                        !Map.bVisiting) return Fail(TEXT("Early approach"));
                    Map.LiftOff();
                    Map.RunRaid(0.f);
                    Map.Draw();
                    if (Map.bVisiting || Map.bGround || B.Landing.Tick || !B.CanShare() || !Y.CanVisitShore() ||
                        PC->bShowMouseCursor!=Map.bBridgeCursor) return Fail(TEXT("Abort approach and retry"));
                }
                if (Islands)
                {
                    using Trip=A::EPassage;
                    if (!Press(A::HailMine) || !Press(A::ProposeVisit) || !Press(A::SignSplit) || Map.RideFerry())
                        return Fail(TEXT("No boarding in flight"));
                    Map.RunRaid(9.f);
                    if (Map.RideFerry() || !Map.SignalFerry() || !Map.RideFerry() ||
                        !Map.RideFerry() || Map.Passage!=Trip::None || !Map.RideFerry())
                        return Fail(TEXT("Wait for a working boat or cancel"));
                    Map.RunRaid(23.f);
                    if (Map.Passage!=Trip::Waiting || !Map.bFirstCrossing) return Fail(TEXT("Families first"));
                    Map.RunRaid(1.f);
                    if (Map.Passage!=Trip::Outbound) return Fail(TEXT("Board after families"));
                    Map.LiftOff();
                    Map.LiftOff();
                    if (Map.Passage!=Trip::None || Map.RideFerry() || !Y.Load(Mode.ShipyardDirectory()) ||
                        !Y.FerryOpen(B.World)) return Fail(TEXT("Leave boat and reload open port"));
                    Map.RunRaid(0.f);
                    Map.Draw();
                }
                ShoreClock=B.Fuse();
                ShoreStock=Y.Bases[ContactGalaxy].Stock;
                ShoreGear=B.Fit.Gear[0];
                PausedMiner=B.Miner;
                if (!Press(A::HailMine) || !ClearChannel(Map)) return Fail(TEXT("Request invitation"));
                auto* Device=Pawn.GetWorld()->GetAudioDeviceRaw();
                if (!Device) return Fail(TEXT("Missing shore mixer"));
                Device->StartRecording(nullptr,Observatory ? 198.f : Islands ? 160.f : Ferry ? 130.f : 75.f);
                FirstSample=ContactFrames;
                Chapter=TEXT("contact");
            }
            else
            {
                if (!Map.Exchange || Map.Exchange->bDelegateFirst || !ClearChannel(Map))
                    return Fail(TEXT("Clear orbital invitation"));
                const auto& Mix=*Map.Exchange;
                if (Mix.bStarted && Mix.Sound.Energy(Mix.Elapsed)>.09)
                    ++Talking[int32(Mix.Elapsed>=Mix.Sound.Reply)];
                if (DialogueBeat==1 && Mix.bStarted && Mix.Elapsed>=Mix.Sound.Reply+.2)
                {
                    Chapter=TEXT("reply");
                    ++DialogueBeat;
                }
                else if (Map.HeardExchange())
                {
                    if (Talking[0]<8 || Talking[1]<8) return Fail(TEXT("Both invitation voices"));
                    Talking[0]=Talking[1]=0;
                    if (!DialogueBeat)
                    {
                        if (!Press(A::ProposeVisit) || Map.Call!=Channel::VisitTerms)
                            return Fail(TEXT("Ask to land"));
                        Chapter=TEXT("terms");
                        ++DialogueBeat;
                    }
                    else
                    {
                        if (DialogueBeat!=2 || !Press(A::SignSplit) || !Map.bVisiting || !Map.bGround ||
                            Map.Shuttle().Z<40. || Map.Call!=Channel::Closed || Map.SignalFerry()) return Fail(TEXT("Enter shuttle"));
                        Map.Choose(A::SendGuards);
                        Map.Choose(A::Extract);
                        Map.Choose(A::Mine);
                        FAquilaShipyard Saved;
                        if (Map.PlotCourse(Map.Look.Vector()) || !Saved.Load(Mode.ShipyardDirectory()) ||
                            !Saved.CanVisitShore() || Saved.Battle.Landing.Tick || Saved.Battle.Fuse()!=ShoreClock)
                            return Fail(TEXT("Keep the orbit checkpoint"));
                        Chapter=TEXT("descent");
                        Next();
                    }
                }
            }
        }
        else if (Phase==5 && Map.bVisiting)
        {
            if (!Map.bGround || !Map.Stage->IsHidden() || PC->bShowMouseCursor || !Map.Sky ||
                !Map.Sky->IsVisible() || !Map.Coast || !Map.Coast->IsVisible() || !Map.bInlet ||
                Map.TextCount || Map.PlateCount || !Map.Nodes.IsEmpty() || !Map.Inlays.IsEmpty() ||
                Map.Exchange || Map.Projections->IsVisible() || B.Landing.Tick || B.bSharedMine || B.Landed ||
                B.Fuse()!=ShoreClock || B.EscapeLeft>0.f || B.Miner!=PausedMiner || B.Fit.Gear[0]!=ShoreGear ||
                Y.Bases[ContactGalaxy].Stock!=ShoreStock || !Y.CanVisitShore())
                return Fail(TEXT("Scenery without controls, orders, payment or raid time"));
            const double S=Map.ShoreTime;
            if (S>(Observatory ? 144. : Islands ? 96. : Ferry ? 70. : 36.)) return Fail(TEXT("Shuttle failed to return"));
            if (Islands && DialogueBeat<8)
            {
                if (!IslandTrip(Map,Chapter,Observatory)) return Fail(TEXT("Outer island crossing"));
            }
            else if (DialogueBeat==2 && S>4.9)
            {
                if (Map.Shuttle().Z>=10. || !Map.ChannelAudio->IsPlaying()) return Fail(TEXT("Powered approach"));
                Chapter=TEXT("pier");
                ++DialogueBeat;
            }
            else if (DialogueBeat==3 && S>9.)
            {
                if (!Map.Shuttle().Equals(FVector(47.,-58.,1.52),.01)) return Fail(TEXT("Ramp on deck"));
                Chapter=TEXT("landing");
                ++DialogueBeat;
            }
            else if (DialogueBeat==4 && S>12.8)
            {
                if (!Map.ChannelAudio->IsPlaying()) return Fail(TEXT("Shore sound"));
                Chapter=TEXT("waterfront");
                ++DialogueBeat;
            }
            else if (DialogueBeat==5 && S>19.6)
            {
                Chapter=TEXT("steps");
                ++DialogueBeat;
            }
            else if (DialogueBeat==6 && S>24.)
            {
                Chapter=TEXT("harbour");
                ++DialogueBeat;
            }
            else if (Ferry && DialogueBeat==7 && S>26. && !FerryDone)
            {
                if (!Crossing(Map,Chapter)) return Fail(TEXT("Ferry service and family crossing"));
            }
            else if (DialogueBeat==7 && S>27.)
            {
                const FVector Before=Map.Eye;
                Map.ShoreView=A::EShoreView::Free;
                Map.FlySurface({1.,0.,0.},3.,1.,0.);
                Map.ShoreCamera();
                if (Map.Eye.Equals(Before)) return Fail(TEXT("Free pier camera"));
                Map.LiftOff();
                Map.Draw();
                ++DialogueBeat;
            }
            else if (DialogueBeat==8 && Map.LiftTime>2.6)
            {
                if (Map.Shuttle().Z<8.) return Fail(TEXT("Climb out"));
                Chapter=TEXT("ascent");
                ++DialogueBeat;
            }
        }
        else if (Phase==5)
        {
            if (DialogueBeat!=9 || Map.bGround || Map.Stage->IsHidden() || Map.Sky->IsVisible() ||
                PC->bShowMouseCursor!=Map.bBridgeCursor || !Map.Eye.Equals(Map.BridgeEye) ||
                B.Fuse()!=ShoreClock || !B.CanShare() || !Y.CanVisitShore() || InVault()!=2)
                return Fail(TEXT("Return to previous orbit"));
            Chapter=TEXT("orbit");
            if (Ferry && !Film)
            {
                // Revisit the same saved port. Later boats run without replaying the first reunion.
                Map.BeginVisit();
                Map.RunRaid(46.f);
                if (Map.bFirstCrossing || !Map.SignalFerry() || Map.FerryTime!=4. ||
                    Y.ReopenFerry() || !Y.FerryOpen(B.World)) return Fail(TEXT("Regular ferry timetable"));
                if (Islands)
                {
                    Map.RunRaid(25.f);
                    if (Map.Chimes || Map.HatchAt>=0. || Map.ChartAt>=0. || Map.ToggleObservatory() ||
                        !Map.RideFerry()) return Fail(TEXT("Fresh island visit"));
                    Map.RunRaid(25.f);
                    if (Map.Passage!=A::EPassage::Waiting) return Fail(TEXT("Wait for next boat"));
                    Map.RunRaid(1.f);
                    Map.RunRaid(18.f);
                    Map.RunRaid(90.f);
                    Map.VisitLookout(4);
                    if (Map.Chimes!=2 || Map.ToggleObservatory()) return Fail(TEXT("Grove first"));
                    Map.VisitLookout(2);
                    if (Observatory)
                    {
                        const double FirstUnlock=Map.HatchAt;
                        Map.VisitLookout(2);
                        if (Map.HatchAt!=FirstUnlock || !Map.ToggleObservatory() || Map.BelowWater() ||
                            !Map.ToggleObservatory() || Map.DiveAt>=0. || !Map.ToggleObservatory())
                            return Fail(TEXT("Wait for hatch and cancel"));
                        Map.RunRaid(6.2f);
                        Map.Draw();
                        if (!Map.BelowWater() || !Map.bDepthScene || Map.Eye.Z>=0. || Map.ChartAt>=0.)
                            return Fail(TEXT("Dive after reverse bell order"));
                        Map.LiftOff();
                        Map.Draw();
                        if (Map.bDepthScene || Map.BelowWater() || Map.ToggleObservatory() || Map.ChartAt>=0.)
                            return Fail(TEXT("Lift off underwater"));
                        Map.LiftOff();
                        Map.BeginVisit();
                        Map.RunRaid(13.f);
                        if (Map.ToggleObservatory() || !Map.RideFerry()) return Fail(TEXT("Reset hatch"));
                        Map.RunRaid(18.f);
                        Map.RunRaid(1.1f);
                        Map.VisitLookout(2);
                        Map.VisitLookout(4);
                        if (!Map.ToggleObservatory()) return Fail(TEXT("Repeat dive"));
                        Map.RunRaid(8.f);
                    }
                    if (Map.Chimes!=3 || !Map.RideFerry()) return Fail(TEXT("Answer from lighthouse"));
                    if (Map.BelowWater() || Map.ToggleObservatory()) return Fail(TEXT("No diving from ferry"));
                }
                Map.LiftOff();
                Map.LiftOff();
                if (Map.bVisiting || Map.SignalFerry()) return Fail(TEXT("Leave working ferry"));
                Map.Draw();
            }
            Next();
        }
        else if (Phase==6 && N==39)
        {
            if (B.Fuse()>=ShoreClock || !Press(A::Extract)) return Fail(TEXT("Resume and jump"));
            Chapter=TEXT("jump");
            Next();
        }
        else if (Phase==7 && !Y.bActive)
        {
            if (Map.Plane!=A::Berth || Y.ShipLost() || !Mode.LoadCargo() || InVault()!=2 ||
                !Y.Load(Mode.ShipyardDirectory()) || Y.Bases[ContactGalaxy].Stock!=22 ||
                Y.Bases[ContactGalaxy].Secured!=2 || !Y.Restored(AquilaAtlas::Describe(ContactGalaxy,ContactStar,1)))
                return Fail(TEXT("No additional payout"));
            if (Y.FerryOpen(AquilaAtlas::Describe(ContactGalaxy,ContactStar,1))!=Ferry)
                return Fail(TEXT("Only the beacon reopens the route"));
            Chapter=TEXT("home");
            Next();
        }
        else if (Phase==8 && N==55)
        {
            if (!FinishMix()) return Fail(TEXT("Record shore sound"));
            if (Observatory)
            {
                UE_LOG(LogTemp,Display,TEXT("Observatory verified | %d frames | %s | both bells, observatory, 2 crates, 22 supplies"),
                    ContactFrames,Linked ? TEXT("Kes") : TEXT("Neri"));
            }
            else if (Islands)
            {
                UE_LOG(LogTemp,Display,TEXT("Islands verified | %d frames | %s | two islands, round trip, 2 crates, 22 supplies"),
                    ContactFrames,Linked ? TEXT("Kes") : TEXT("Neri"));
            }
            else if (Ferry)
            {
                UE_LOG(LogTemp,Display,TEXT("Ferry verified | %d frames | %s | route reopened, families home, 2 crates, 22 supplies"),
                    ContactFrames,Linked ? TEXT("Kes") : TEXT("Neri"));
            }
            else
            {
                UE_LOG(LogTemp,Display,TEXT("Waterfront verified | %d frames | %s | peaceful visit, orbit resumed, 2 crates, 22 supplies"),
                    ContactFrames,Linked ? TEXT("Kes") : TEXT("Neri"));
            }
            return true;
        }
        if (Chapter) UE_LOG(LogTemp,Display,TEXT("%s mark | %s | %d"),Observatory ? TEXT("Observatory") :
            Islands ? TEXT("Islands") : Ferry ? TEXT("Ferry") : TEXT("Waterfront"),Chapter,ContactFrames);
        if (Film || Chapter)
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Call%04d.png"),ContactFrames++),true,false);
        return false;
    }
