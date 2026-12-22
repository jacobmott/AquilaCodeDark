#include "AquilaDepotTour.inl"
    template<typename TPress>
    bool WarningRun(A& Map,int32 N,bool Linked,bool Film,TPress& Press)
    {
        using Trap=FAquilaOrbitBattle::EAmbush;
        using Channel=A::ECall;
        auto& Y=Map.Yard;
        auto& B=Y.Battle;
        const TCHAR* Chapter=nullptr;
        if (Phase==2)
        {
            // Complete the actual rescue on sortie three. Shorten transit, never grant a rescue flag.
            if (!Y.Mayday(B.World) || !Order(A::Mine) || !Order(A::Collect) ||
                !Press(A::HailMine) || !Press(A::ProposeRescue) || !Press(A::SignSplit) ||
                !Press(A::EndCall) || !Press(A::ApproachPod)) return Fail(TEXT("Rescue before ambush"));
            Map.RunRaid(7.8f);
            Map.Draw();
            if (B.Rescue!=FAquilaOrbitBattle::ERescue::Aboard || !Press(A::Extract))
                return Fail(TEXT("Pick up the crew"));
            Map.RunRaid(4.2f);
            Map.Draw();
            if (Y.bActive || Y.ShipLost() || !Y.Load(Mode.ShipyardDirectory()) || !Mode.LoadCargo() ||
                InVault()!=2 || Y.Bases[ContactGalaxy].Stock!=22 || !ViewPort(A::Outfitting) ||
                !Order(A::Launch) || !B.Incoming()) return Fail(TEXT("Return to friendly mine"));
            Next();
            return false;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaDepotReview")))
            return DepotRun(Map,N,Linked,Film,Press);
        if (Phase==3 && !N)
        {
            if (!Y.bActive || !B.Incoming() || Map.Call!=Channel::Warning || !Map.Exchange ||
                !Map.Exchange->bDelegateFirst || !ClearChannel(Map)) return Fail(TEXT("Automatic crew call"));
            Map.RunRaid(30.f);
            if (B.Fuse()!=240 || B.Shield!=100.f || B.CanShare() || B.DeployGuards() || B.TakeRoute())
                return Fail(TEXT("Fight must pause during warning"));
            auto* Device=Pawn.GetWorld()->GetAudioDeviceRaw();
            if (!Device) return Fail(TEXT("Missing warning audio"));
            Device->StartRecording(nullptr,55.f);
            FirstSample=ContactFrames;
            Chapter=TEXT("contact");
        }
        else if ((Phase==3 && B.Incoming()) || Phase==5)
        {
            if (!Map.Exchange || !ClearChannel(Map)) return Fail(TEXT("Warning interface"));
            const auto& Mix=*Map.Exchange;
            if (Mix.bStarted && Mix.Sound.Reply<.4) return Fail(TEXT("Missing crew voice"));
            if (Mix.bStarted && Mix.Sound.Energy(Mix.Elapsed)>.09)
                ++Talking[int32(Mix.Elapsed>=Mix.Sound.Reply)];
            if (Phase==3 && !DialogueBeat && Mix.bStarted && Mix.Elapsed>=Mix.Sound.Reply+.1)
            {
                Chapter=TEXT("reply");
                ++DialogueBeat;
            }
            if (Phase==5 && Map.HeardExchange())
            {
                if (Talking[0]<8 || Talking[1]<8 || !Press(A::EndCall) || !Press(A::Extract) || B.EscapeLeft<=0.f)
                    return Fail(TEXT("Return from survivor call"));
                Chapter=TEXT("jump");
                Next();
            }
        }
        else if (Phase==3)
        {
            if (DialogueBeat!=1 || Talking[0]<8 || Talking[1]<8 || Map.Call!=Channel::Closed ||
                !B.Armed() || B.Fuse()<238 || !B.Exposed() || !Order(A::Mine) || !Order(A::Collect) ||
                !ReadSeal(Map,A::EvadeMines)) return Fail(TEXT("Fuse and route instrument"));
            Talking[0]=Talking[1]=0;
            Chapter=TEXT("mines");
            Next();
        }
        else if (Phase==4)
        {
            if (N>330 || !Y.bActive || B.Landed || B.Ore || B.Ambush==Trap::Hit)
                return Fail(TEXT("Missed safe course"));
            if (N==41)
            {
                if (!Press(A::EvadeMines) || !B.bMoving || !B.Waypoint.Equals(B.SafePoint()))
                    return Fail(TEXT("Follow rescue lights"));
                Chapter=TEXT("course");
            }
            if (N==73)
            {
                const int32 Left=B.Fuse();
                Map.SaveRun();
                if (Map.bPortFault || !Y.Load(Mode.ShipyardDirectory()) || !B.Armed() ||
                    B.Fuse()!=Left || !B.bMoving || !B.Waypoint.Equals(B.SafePoint()))
                    return Fail(TEXT("Resume course and fuse"));
            }
            if (DialogueBeat==1 && !B.Exposed())
            {
                Chapter=TEXT("clear");
                ++DialogueBeat;
            }
            if (B.Fuse()<=-6 && DialogueBeat==2)
            {
                FAquilaShipyard Saved;
                if (!Saved.Load(Mode.ShipyardDirectory()) || Saved.Battle.Ambush!=Trap::Evaded ||
                    B.Ambush!=Trap::Evaded || !B.CanShare()) return Fail(TEXT("Evaded blast"));
                Chapter=TEXT("blast");
                ++DialogueBeat;
            }
            if (B.Fuse()<=-48)
            {
                if (DialogueBeat!=3 || !Press(A::HailMine) || !Map.Exchange || Map.Exchange->bDelegateFirst)
                    return Fail(TEXT("Hail survivors after blast"));
                Chapter=TEXT("hail");
                Next();
            }
        }
        else if (Phase==6 && !Y.bActive)
        {
            const auto Ocean=AquilaAtlas::Describe(ContactGalaxy,ContactStar,1);
            if (Map.Plane!=A::Berth || Y.ShipLost() || Y.DeliveryId.IsValid() || !Mode.LoadCargo() ||
                InVault()!=2 || !Y.Load(Mode.ShipyardDirectory()) || Y.Bases[ContactGalaxy].Secured!=2 ||
                Y.Bases[ContactGalaxy].Stock!=22 || !Y.Helped(Ocean) || Y.ExpectWarning(Ocean) ||
                Y.Mayday(Ocean) || Y.Resolve()) return Fail(TEXT("Warning memory"));
            Chapter=TEXT("home");
            Next();
        }
        else if (Phase==7 && N==36)
        {
            if (!Map.Outcome.Contains(TEXT("Minefield avoided.")) || !ReadSeal(Map,A::Manifest))
                return Fail(TEXT("Read escape receipt"));
            Chapter=TEXT("receipt");
        }
        else if (Phase==7 && N>=108)
        {
            if (!FinishMix()) return Fail(TEXT("Warning mix"));
            UE_LOG(LogTemp,Display,TEXT("Warning verified | %d frames | %s | pause, route, fuse reload, evasion, 2 crates, 22 supplies"),
                ContactFrames,Linked ? TEXT("Kes") : TEXT("Neri"));
            return true;
        }
        if (Chapter) UE_LOG(LogTemp,Display,TEXT("Warning mark | %s | %d"),Chapter,ContactFrames);
        if (Film || Chapter)
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Call%04d.png"),ContactFrames++),true,false);
        return false;
    }
