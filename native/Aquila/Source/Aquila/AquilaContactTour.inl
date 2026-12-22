    // Check the projected characters and the game mix, without a microphone or system capture.
    int32 DialogueBeat=0,ReturnFrame=0,FirstSample=0;
    int32 Talking[6]={};
    bool ClearChannel(const A& R)
    {
        auto* PC=Cast<APlayerController>(Pawn.GetController());
        return !R.TextCount && !R.PlateCount && R.Nodes.IsEmpty() && R.Inlays.IsEmpty() &&
            R.PinIndex==INDEX_NONE && PC && !PC->bShowMouseCursor &&
            R.Projections && R.Projections->IsVisible() && R.Projections->GetProcMeshSection(0) &&
            R.Projections->GetProcMeshSection(0)->ProcVertexBuffer.Num()>5000;
    }
    bool FinishMix()
    {
        auto* Device=Pawn.GetWorld()->GetAudioDeviceRaw();
        if (!Device) return false;
        float Channels=0.f,Rate=0.f;
        const auto& Buffer=Device->StopRecording(nullptr,Channels,Rate);
        if (Channels!=2.f || Rate<22050.f || Buffer.Num()<Rate*Channels) return false;
        TArray<int16> PCM;
        PCM.Reserve(Buffer.Num());
        int32 Peak=0;
        for (float X:Buffer)
        {
            const int16 Sample=int16(FMath::Clamp(X,-1.f,1.f)*32767.f);
            PCM.Add(Sample);
            Peak=FMath::Max(Peak,FMath::Abs(int32(Sample)));
        }
        TArray<uint8> Bytes;
        SerializeWaveFile(Bytes,reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*2,int32(Channels),int32(Rate));
        UE_LOG(LogTemp,Display,TEXT("Hail mix | frame %d | %d samples | %d Hz | peak %d"),FirstSample,PCM.Num()/2,int32(Rate),Peak);
        return FFileHelper::SaveArrayToFile(Bytes,*(FPaths::GetPath(Dir)/TEXT("Channel.wav"))) && Peak>1000;
    }
    int32 ContactFrames=0,ContactGalaxy=TourGalaxy,ContactStar=TourStar;
#include "AquilaVisitTour.inl"
#include "AquilaRescueTour.inl"
    bool ReviewContact()
    {
        using Channel=A::ECall;
        const int32 Limit=FParse::Param(FCommandLine::Get(),TEXT("AquilaObservatoryReview")) ? 6750 :
            FParse::Param(FCommandLine::Get(),TEXT("AquilaIslandsReview")) ? 5400 : 4600;
        if (Mode.bCargoFault || ++Frames>Limit)
            return Fail(TEXT("Contact deadline or cargo fault"));
        if (Wait>0) { --Wait; return false; }
        if (!Phase)
        {
            if (!Mode.LoadCargo() || InVault() || !DispatchRay(A::Expedition)) return Fail(TEXT("Fresh contact profile"));
            Next();
            return false;
        }
        A* R=Pawn.Atlas.Get();
        if (!R || R->bPortFault) return Fail(TEXT("Contact port fault"));
        if (!R->ChartReady() || R->Warp>0.f) return false;
        auto& Y=R->Yard;
        auto& B=Y.Battle;
        const bool Film=FParse::Param(FCommandLine::Get(),TEXT("AquilaContactFilm"));
        // Exercise a second real delegate in the reduced-motion review.
        // The game always picks by address alone.
        const bool Linked=AquilaInspection::ReducedMotion();
        const bool Trade=FParse::Param(FCommandLine::Get(),TEXT("AquilaDesignReview"));
        const auto Design=!Trade ? EAquilaCutterKit::Stock : Linked ? EAquilaCutterKit::Silk : EAquilaCutterKit::Ice;
        const int32 Offer=Trade ? A::ProposeDesign : A::ProposeSplit;
        const auto Terms=Trade ? Channel::DesignTerms : Channel::Terms;
        const int32 Share=Trade ? 0 : 1;
        const int32 N=CueFrame++;
        auto Press=[&](int32 Key)
        {
            if (R->Call!=Channel::Closed) return ClearChannel(*R) && Order(Key);
            for (const auto& Node:R->Nodes) if (Node.Key==Key)
            {
                const FVector Ray=(Node.Center-R->Eye).GetSafeNormal();
                const FVector Local=R->Look.UnrotateVector(Ray);
                if (Local.X<=0. || FMath::Abs(Local.Y)>.753*Local.X || FMath::Abs(Local.Z)>.423*Local.X ||
                    R->FindInlay(Ray)!=INDEX_NONE) return false;
                return Order(Key);
            }
            return false;
        };
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaVisitReview")))
            return VisitMine(*R,N,Linked,Film,Press);
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaRescueReview")) ||
            FParse::Param(FCommandLine::Get(),TEXT("AquilaWarningReview")))
            return RescueRun(*R,N,Linked,Film,Press);
        const TCHAR* MarkName=nullptr;
        if (Phase==1)
        {
            if (!N)
            {
                // Visit another real danger-one ocean for the second delegate.
                if (Linked)
                {
                    ContactGalaxy=TourGalaxy-1;
                    ContactStar=0;
                    while (ContactStar<1024 && AquilaAtlas::Risk(ContactGalaxy,ContactStar)!=1) ContactStar+=12;
                    if (ContactStar>=1024) return Fail(TEXT("No linked site"));
                }
                R->DockAt(ContactGalaxy,ContactStar,1);
                R->Draw();
                if (!Order(A::FoundBase) || !ViewPort(A::Outfitting)) return Fail(TEXT("Contact berth"));
                MarkName=TEXT("yard");
            }
            if (N==49)
            {
                if (!Order(A::Launch)) return Fail(TEXT("Launch to hail"));
                Next();
                return false;
            }
        }
        else if (Phase==2)
        {
            if (!Y.bActive || R->Plane!=A::Raid || !B.CanHail() || B.World.LinkedEnvoy()!=Linked || InVault()!=Boxes)
                return Fail(TEXT("Wrong contact site"));
            if (Trade && !Boxes)
            {
                // Earn the return offer through the normal first shipment and cargo receipt.
                if (!Press(A::HailMine) || !Press(A::ProposeDesign) || R->Call!=Channel::Greeting ||
                    !Press(A::ProposeSplit) || !Press(A::SignSplit) || !Press(A::EndCall) ||
                    !Press(A::Extract)) return Fail(TEXT("First shipment before trade"));
                R->RunRaid(4.2f);
                R->Draw();
                if (Y.bActive || Y.ShipLost() || !Y.Load(Mode.ShipyardDirectory()) || !Mode.LoadCargo() ||
                    InVault()!=1 || Y.Bases[ContactGalaxy].Stock!=17 || !ViewPort(A::Outfitting) ||
                    !Order(A::Launch)) return Fail(TEXT("Return to trusted port"));
                Boxes=1;
                CueFrame=0;
                return false;
            }
            if (!N)
            {
                if (!ReadSeal(*R,A::HailMine)) return Fail(TEXT("Contact dish"));
                MarkName=TEXT("bridge");
            }
            if (N==62)
            {
                if (!Press(A::HailMine) || R->Call!=Channel::Greeting || !ClearChannel(*R) || !B.CanShare())
                    return Fail(TEXT("Incoming call"));
                const int32 Packs=B.Fit.Gear[0];
                const float Shield=B.Shield;
                const FVector Position=B.Miner;
                R->RunRaid(30.f);
                R->Choose(A::SignSplit);
                R->Choose(A::SendGuards);
                R->Choose(A::Extract);
                if (B.Shield!=Shield || B.Miner!=Position || B.Landing.Tick || B.EscapeLeft || B.bSharedMine ||
                    B.Fit.Gear[0]!=Packs || !Press(Offer) || R->Call!=Terms ||
                    !Press(A::EndCall) || R->Call!=Channel::Closed || B.bSharedMine || B.Landed || Y.PendingDesign!=EAquilaCutterKit::Stock ||
                    !Press(A::HailMine) || R->Call!=Channel::Greeting)
                    return Fail(TEXT("Pause, reject shortcuts, withdraw and hail again"));
                auto* Device=Pawn.GetWorld()->GetAudioDeviceRaw();
                if (!Device) return Fail(TEXT("Contact requires offline audio"));
                Device->StartRecording(nullptr,42.f);
                FirstSample=ContactFrames;
                MarkName=TEXT("contact");
            }
            if (N>62 && DialogueBeat<4)
            {
                if (!R->Exchange || !ClearChannel(*R)) return Fail(TEXT("Visible instrument during contact"));
                const auto& Mix=*R->Exchange;
                if (Mix.bStarted && Mix.Sound.Reply<.4) return Fail(TEXT("Missing core or reply"));
                if (Mix.bStarted && Mix.Sound.Energy(Mix.Elapsed)>.09)
                {
                    const int32 Turn=DialogueBeat==0 ? 0 : DialogueBeat==3 ? 4 : 2;
                    ++Talking[Turn+int32(Mix.Elapsed>=Mix.Sound.Reply)];
                }
                if (Mix.bStarted && Mix.Elapsed>.25 && Mix.Elapsed<.36 && (!R->ChannelAudio || !R->ChannelAudio->IsPlaying()))
                    return Fail(TEXT("Voice component did not start"));
                if (!DialogueBeat && R->HeardExchange())
                {
                    if (!Press(Offer) || B.bSharedMine || R->Call!=Terms)
                        return Fail(TEXT("Offer without commitment"));
                    MarkName=TEXT("terms");
                    ++DialogueBeat;
                }
                else if (DialogueBeat==1 && Mix.bStarted && Mix.Elapsed>=Mix.Sound.Reply+.2)
                {
                    if (B.Landed || B.bSharedMine || !ClearChannel(*R)) return Fail(TEXT("Hearing terms spent cargo"));
                    MarkName=TEXT("reply");
                    ++DialogueBeat;
                }
                else if (DialogueBeat==2 && R->HeardExchange())
                {
                    if (!Press(A::SignSplit) || !B.bSharedMine || R->bPortFault ||
                        B.Fit.Gear[0]!=1 || B.Landed!=1 || B.Ore!=Share || B.Landing.Tick || InVault()!=Boxes)
                        return Fail(TEXT("Signed shipment"));
                    FAquilaShipyard Saved;
                    if (!Saved.Load(Mode.ShipyardDirectory()) || !Saved.bActive || !Saved.Battle.bSharedMine ||
                        Saved.Battle.DeployGuards() || Saved.Battle.ShareMine() || Saved.Battle.Landed!=1 ||
                        Saved.Battle.Ore!=Share || Saved.Battle.Fit.Gear[0]!=1 || Saved.DeliveryId.IsValid() ||
                        Saved.PendingDesign!=Design || Saved.Bases[ContactGalaxy].Plans)
                        return Fail(TEXT("Saved agreement"));
                    UE_LOG(LogTemp,Display,TEXT("Contact signed | %s | %d %d | 1 crate %d ore 1 pack | pause, decline and reload verified"),
                        Linked ? TEXT("cybernetic") : TEXT("biological"),ContactGalaxy,ContactStar,Share);
                    MarkName=TEXT("signed");
                    ++DialogueBeat;
                }
                else if (DialogueBeat==3 && R->HeardExchange())
                {
                    ++DialogueBeat;
                    ReturnFrame=N+12;
                }
            }
            if (ReturnFrame && N==ReturnFrame)
            {
                for (int32 Count:Talking) if (Count<8) return Fail(TEXT("Missing mouth animation"));
                UE_LOG(LogTemp,Display,TEXT("Hail motion | %d %d %d %d %d %d | no interface"),
                    Talking[0],Talking[1],Talking[2],Talking[3],Talking[4],Talking[5]);
                if (!FinishMix()) return Fail(TEXT("Channel mix was not captured"));
                const auto OriginalEye=R->BridgeEye;
                const auto OriginalLook=R->BridgeLook;
                if (!Press(A::EndCall) || !R->Eye.Equals(OriginalEye) || !R->Look.Equals(OriginalLook) ||
                    R->Projections->IsVisible() || R->Exchange || R->ChannelAudio->IsPlaying() ||
                    !Press(A::HailMine) || !Press(A::EndCall))
                    return Fail(TEXT("Recall signed terms"));
                R->Choose(A::SendGuards);
                if (!ReadSeal(*R,A::HailMine) || B.Landed!=1) return Fail(TEXT("Receipt on bridge"));
                if (R->bGround || B.Landing.Tick || B.Fit.Gear[0]!=1 ||
                    R->Nodes.ContainsByPredicate([](const auto& Node){return Node.Key==A::SendGuards;}))
                    return Fail(TEXT("No double reward"));
                MarkName=TEXT("receipt");
            }
            if (ReturnFrame && N==ReturnFrame+57)
            {
                Boxes+=B.Landed;
                if (B.Landed<1 || !Press(A::Extract) || B.EscapeLeft<=0.f) return Fail(TEXT("Jump with shared cargo"));
                MarkName=TEXT("jump");
                Next();
            }
        }
        else if (Phase==3 && !Y.bActive)
        {
            if (R->Plane!=A::Berth || Y.ShipLost() || Y.Bases.FindChecked(ContactGalaxy).Secured!=Boxes ||
                Y.Bases.FindChecked(ContactGalaxy).Stock!=15+Boxes+1 || InVault()!=Boxes ||
                Y.DeliveryId.IsValid() || !Mode.LoadCargo() || InVault()!=Boxes ||
                !Y.Load(Mode.ShipyardDirectory()) || Y.Bases[ContactGalaxy].Plans!=uint8(Design))
                return Fail(TEXT("Exactly one safe delivery"));
            OldStock=Y.Bases[ContactGalaxy].Stock;
            MarkName=TEXT("home");
            Next();
        }
        else if (Phase==4 && Trade && N==60)
        {
            if (!ViewPort(A::Outfitting) || !Order(A::OpenTrial) || !R->Trial ||
                (!Linked && !Order(A::ChangeTactic)) || !Order(Linked ? A::TrySilk : A::TryIce))
                return Fail(TEXT("Try imported kit"));
            for (int32 I=0;I<14;++I) R->Trial->Advance(1.f);
            R->Draw();
            if (!Order(A::QuoteKit) || !R->Trial->bQuote || Y.Bases[ContactGalaxy].Stock!=18)
                return Fail(TEXT("Quote imported kit"));
            MarkName=TEXT("quote");
        }
        else if (Phase==4 && Trade && N==96)
        {
            if (!Order(A::BuyKit) || !Y.Load(Mode.ShipyardDirectory()) ||
                Y.Bases[ContactGalaxy].Kit(1)!=Design || Y.Bases[ContactGalaxy].Stock!=14)
                return Fail(TEXT("Pay for imported kit"));
            MarkName=TEXT("installed");
        }
        else if (Phase==4 && Trade && N==126)
        {
            if (!Order(A::LeaveTrial) || !Order(A::Launch) || !Y.Load(Mode.ShipyardDirectory()) ||
                B.Kit!=Design || Y.Serial!=1 || Y.OfferedDesign(B.World)!=EAquilaCutterKit::Stock)
                return Fail(TEXT("Fly imported kit"));
            UE_LOG(LogTemp,Display,TEXT("Design flown | kit %d | cutter 1 | 15 to 17 to 18 to 14"),int32(Design));
            MarkName=TEXT("flight");
        }
        else if (Phase==4 && N>=(Trade ? 162 : 60))
        {
            UE_LOG(LogTemp,Display,TEXT("Contact verified | %d frames | %d crates | %d supplies"),ContactFrames,Boxes,OldStock);
            return true;
        }
        if (MarkName) UE_LOG(LogTemp,Display,TEXT("Contact mark | %s | %d"),MarkName,ContactFrames);
        if (Film || MarkName)
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Call%04d.png"),ContactFrames++),true,false);
        return false;
    }
