#include "AquilaWarningTour.inl"
    // Earn both prerequisite receipts before recording a rescue or its aftermath.
    template<typename TPress>
    bool RescueRun(A& Map,int32 N,bool Linked,bool Film,TPress& Press)
    {
        using Aid=FAquilaOrbitBattle::ERescue;
        using Channel=A::ECall;
        auto& Y=Map.Yard;
        auto& B=Y.Battle;
        const TCHAR* Chapter=nullptr;
        if (Phase==1)
        {
            if (Linked) { ContactGalaxy=TourGalaxy-1; ContactStar=24; }
            Map.DockAt(ContactGalaxy,ContactStar,1);
            Map.Draw();
            if (!Order(A::FoundBase) || !ViewPort(A::Outfitting) || !Order(A::Launch))
                return Fail(TEXT("Rescue berth"));
            Next();
            return false;
        }
        if (Phase==2 && Boxes<2)
        {
            if (!Y.bActive || B.World.LinkedEnvoy()!=Linked || B.World.Danger!=1 || Y.Mayday(B.World) ||
                !Press(A::HailMine) || !Press(Boxes ? A::ProposeDesign : A::ProposeSplit) ||
                !Press(A::SignSplit) || !Press(A::EndCall) || !Press(A::Extract))
                return Fail(TEXT("Opening trade"));
            Map.RunRaid(4.2f);
            Map.Draw();
            ++Boxes;
            if (Y.bActive || Y.ShipLost() || !Y.Load(Mode.ShipyardDirectory()) || !Mode.LoadCargo() ||
                InVault()!=Boxes || Y.Bases[ContactGalaxy].Stock!=16+Boxes ||
                !ViewPort(A::Outfitting) || !Order(A::Launch)) return Fail(TEXT("Bank shipment and return"));
            CueFrame=0;
            return false;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaWarningReview")))
            return WarningRun(Map,N,Linked,Film,Press);
        if (Phase==2 && !N)
        {
            if (!Y.Mayday(B.World) || (B.bHarvesting && !Order(A::Mine)) ||
                (B.bSalvaging && !Order(A::Collect)) || !ReadSeal(Map,A::HailMine) ||
                !Press(A::HailMine) || !Press(A::ProposeRescue) || Map.Call!=Channel::RescueTerms ||
                !Press(A::EndCall) || B.Assisting() || !Press(A::HailMine) ||
                !Map.Exchange || !Map.Exchange->bDelegateFirst) return Fail(TEXT("Mayday, decline and answer"));
            auto* Device=Pawn.GetWorld()->GetAudioDeviceRaw();
            if (!Device) return Fail(TEXT("Missing mixer"));
            Device->StartRecording(nullptr,65.f);
            FirstSample=ContactFrames;
            Chapter=TEXT("contact");
        }
        else if (Phase==2 || Phase==4)
        {
            if (!Map.Exchange || !ClearChannel(Map) || InVault()!=2) return Fail(TEXT("Rescue projections"));
            const auto& Mix=*Map.Exchange;
            if (Mix.bStarted && Mix.Sound.Reply<.4) return Fail(TEXT("Missing rescue voice"));
            if (Mix.bStarted && Mix.Sound.Energy(Mix.Elapsed)>.09)
                ++Talking[int32(Mix.Elapsed>=Mix.Sound.Reply)];
            if (DialogueBeat==1 && Mix.bStarted && Mix.Elapsed>=Mix.Sound.Reply+.2)
            {
                Chapter=TEXT("reply");
                ++DialogueBeat;
            }
            else if (Map.HeardExchange())
            {
                if (Talking[0]<8 || Talking[1]<8) return Fail(TEXT("Unvoiced rescue turn"));
                Talking[0]=Talking[1]=0;
                if (!DialogueBeat)
                {
                    if (!Press(A::ProposeRescue) || Map.Call!=Channel::RescueTerms ||
                        Map.Exchange->bDelegateFirst || B.Assisting()) return Fail(TEXT("Request rescue terms"));
                    Chapter=TEXT("terms");
                    ++DialogueBeat;
                }
                else if (DialogueBeat==2)
                {
                    if (!Press(A::SignSplit) || !B.Assisting() || B.Landed || B.Ore || B.bSharedMine ||
                        B.CanShare() || B.DeployGuards()) return Fail(TEXT("Accept rescue alone"));
                    Map.RunRaid(30.f);
                    Chapter=TEXT("accepted");
                    ++DialogueBeat;
                }
                else if (Phase==2)
                {
                    FAquilaShipyard Saved;
                    if (B.AirLeft!=540 || !Saved.Load(Mode.ShipyardDirectory()) || !Saved.Battle.Assisting() ||
                        Saved.Battle.AirLeft!=540 || !Press(A::EndCall) || !ReadSeal(Map,A::ApproachPod))
                        return Fail(TEXT("Air pauses on channel"));
                    Chapter=TEXT("bridge");
                    Next();
                }
                else
                {
                    if (!Press(A::EndCall) || !Press(A::Extract) || B.EscapeLeft<=0.f)
                        return Fail(TEXT("Jump with two survivors"));
                    Chapter=TEXT("jump");
                    Next();
                }
            }
        }
        else if (Phase==3)
        {
            if (N>360 || !Y.bActive || B.Rescue==Aid::Missed || B.Landed || B.Ore)
                return Fail(TEXT("Missed the pod"));
            if (N==32)
            {
                if (!Press(A::ApproachPod) || !B.bMoving) return Fail(TEXT("Pod course"));
                Chapter=TEXT("course");
            }
            if (DialogueBeat==3 && B.Transfer>=25)
            {
                const int32 Hold=B.Transfer,Air=B.AirLeft;
                Map.SaveRun();
                if (Map.bPortFault || !Y.Load(Mode.ShipyardDirectory()) || !B.Assisting() ||
                    B.Transfer!=Hold || B.AirLeft!=Air || Y.Helped(B.World)) return Fail(TEXT("Transfer reload"));
                Chapter=TEXT("tether");
                ++DialogueBeat;
            }
            if (DialogueBeat==4 && B.Rescue==Aid::Aboard)
            {
                FAquilaShipyard Saved;
                if (!Saved.Load(Mode.ShipyardDirectory()) || Saved.Battle.Rescue!=Aid::Aboard ||
                    Saved.Helped(B.World) || Saved.Bases[ContactGalaxy].Stock>=18)
                    return Fail(TEXT("No early payment"));
                ReturnFrame=N+43;
                Chapter=TEXT("aboard");
                ++DialogueBeat;
            }
            if (ReturnFrame && ReturnFrame==N)
            {
                if (!Press(A::HailMine) || Map.Exchange->bDelegateFirst) return Fail(TEXT("Survivor call"));
                Chapter=TEXT("thanks");
                Next();
            }
        }
        else if (Phase==5 && !Y.bActive)
        {
            const auto Ocean=AquilaAtlas::Describe(ContactGalaxy,ContactStar,1);
            if (Map.Plane!=A::Berth || Y.ShipLost() || Y.DeliveryId.IsValid() || !Mode.LoadCargo() ||
                InVault()!=2 || !Y.Load(Mode.ShipyardDirectory()) || Y.Bases[ContactGalaxy].Secured!=2 ||
                Y.Bases[ContactGalaxy].Stock!=22 || !Y.Helped(Ocean) || Y.Mayday(Ocean) || Y.Resolve())
                return Fail(TEXT("Rescue receipt"));
            Chapter=TEXT("home");
            Next();
        }
        else if (Phase==6 && N==36)
        {
            if (!Map.Outcome.Contains(TEXT("Two rescued  /  +4 supplies")) || !ReadSeal(Map,A::Manifest))
                return Fail(TEXT("Read rescue receipt on arrival"));
            Chapter=TEXT("receipt");
        }
        else if (Phase==6 && N>=108)
        {
            if (!FinishMix()) return Fail(TEXT("Rescue mix"));
            UE_LOG(LogTemp,Display,TEXT("Rescue verified | %d frames | %s | pause, decline, transfer reload, 2 survivors, 2 crates, 22 supplies"),
                ContactFrames,Linked ? TEXT("Mera") : TEXT("Choir"));
            return true;
        }
        if (Chapter) UE_LOG(LogTemp,Display,TEXT("Rescue mark | %s | %d"),Chapter,ContactFrames);
        if (Film || Chapter)
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Call%04d.png"),ContactFrames++),true,false);
        return false;
    }
