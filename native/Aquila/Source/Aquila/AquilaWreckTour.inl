    // A real ship loss followed by a second cutter at the same planet.
    // Shorten the losing waves through the normal fixed-step simulation.
    int32 WreckFrames=0;
    bool ReviewWreck()
    {
        using State=FAquilaOrbitBattle::ERecovery;
        const bool Film=FParse::Param(FCommandLine::Get(),TEXT("AquilaWreckFilm"));
        if (Mode.bCargoFault || ++Frames>2300) return Fail(TEXT("Wreck deadline or cargo fault"));
        if (Wait>0) { --Wait; return false; }
        if (!Phase)
        {
            if (!Mode.LoadCargo() || InVault() || !DispatchRay(A::Expedition)) return Fail(TEXT("Fresh wreck profile"));
            Next();
            return false;
        }
        auto* R=Pawn.Atlas.Get();
        if (!R || R->bPortFault) return Fail(TEXT("Wreck port fault"));
        if ((R->Plane<=A::System && !R->ChartReady()) || R->Warp>0.f) return false;
        auto& Y=R->Yard;
        auto& B=Y.Battle;
        const auto Site=AquilaAtlas::Describe(TourGalaxy,TourStar,1);
        const int32 N=CueFrame++;
        const TCHAR* Chapter=nullptr;
        auto Reload=[&](){return Y.Load(Mode.ShipyardDirectory()) && Mode.LoadCargo();};
        auto Signal=[&]()
        {
            const auto* W=Y.WreckAt(Site);
            return W && W->Tier==0 && W->Serial==1 && W->Grade==1 && !InVault();
        };
        if (Phase==1)
        {
            R->DockAt(TourGalaxy,TourStar,1);
            R->Draw();
            if (!Order(A::FoundBase) || !ViewPort(A::Outfitting) || !Order(A::Launch)) return Fail(TEXT("First cutter"));
            Next();
            return false;
        }
        if (Phase==2)
        {
            if (!N)
            {
                if (!Order(A::Collect) || !Order(A::Mine) || !Order(A::HailMine) || !Order(A::ProposeSplit) ||
                    !Order(A::SignSplit) || B.Delivered[1]!=1 || B.Landed!=1 || Y.Serial!=1) return Fail(TEXT("Cargo at risk"));
                Chapter=TEXT("cargo");
            }
            if (N==70)
            {
                if (!Order(A::EndCall)) return Fail(TEXT("Close channel"));
                for (int32 Step=0;Step<1200 && Y.bActive && B.Hull>30.f;++Step)
                {
                    if (B.BreakLeft>0.f) B.SkipBreak();
                    R->RunRaid(.25f);
                }
                R->Draw();
                if (!Y.bActive || B.Hull>30.f || B.Landed!=1) return Fail(TEXT("Fight to low hull"));
                UE_LOG(LogTemp,Display,TEXT("Wreck hit | cutter %d | wave %d | %d aboard"),Y.Serial,B.Wave,B.Landed);
                Chapter=TEXT("hit");
            }
            if (N>70 && Y.bActive && B.BreakLeft>0.f) B.SkipBreak();
            if (N>70 && !Y.bActive)
            {
                if (!Reload() || !Signal() || !Y.ShipLost() || Y.Bases[TourGalaxy].Stock!=8 ||
                    Y.Bases[TourGalaxy].Docked() || !R->Outcome.Contains(TEXT("1 crate\nWreck marked on chart.")) ||
                    !ReadSeal(*R,A::Manifest)) return Fail(TEXT("Wreck receipt"));
                UE_LOG(LogTemp,Display,TEXT("Wreck saved | 1433 264 1 | cutter 1 | grade 1 | 0 banked"));
                Chapter=TEXT("lost");
                Next();
            }
        }
        else if (Phase==3)
        {
            if (N==67)
            {
                if (!ViewPort(A::Navigation) || !Order(A::Bread)) return Fail(TEXT("Show recovery chart"));
                Next();
                return false;
            }
        }
        else if (Phase==4)
        {
            if (!N)
            {
                R->Frame();
                if (!Signal() || !ReadSeal(*R,A::WreckSignal)) return Fail(TEXT("Chart signal"));
                Chapter=TEXT("chart");
            }
            if (N==100)
            {
                if (!Order(A::WreckSignal) || R->Region!=TourGalaxy || R->Star!=TourStar || R->Planet!=1 ||
                    !ViewPort(A::Construction) || !Order(A::BuildHull) || !Order(A::Shift) || !Order(A::Shift) ||
                    Y.Bases[TourGalaxy].Stock!=8 || Y.Bases[TourGalaxy].Berths[0][0]!=2) return Fail(TEXT("Replacement"));
                Chapter=TEXT("rebuild");
            }
            if (N==160)
            {
                if (!ViewPort(A::Outfitting) || !ReadSeal(*R,A::Launch)) return Fail(TEXT("Marked destination"));
                Chapter=TEXT("fit");
            }
            if (N==240)
            {
                if (!Order(A::Launch)) return Fail(TEXT("Launch recovery"));
                Next();
                return false;
            }
        }
        else if (Phase==5)
        {
            if (R->Plane!=A::Raid || !Y.bActive || Y.Serial!=2 || !Signal()) return Fail(TEXT("Recovery flight"));
            if (!N)
            {
                if (B.Recovery!=State::Ready || !Order(A::Collect) || !Order(A::Mine)) return Fail(TEXT("Beacon missing"));
                Chapter=TEXT("wreck");
            }
            if (N==42)
            {
                if (!ReadSeal(*R,A::WreckSignal)) return Fail(TEXT("Tug information"));
                Chapter=TEXT("inspect");
            }
            if (N==120)
            {
                if (!Order(A::WreckSignal) || B.Recovery!=State::Ordered || B.FreeSlots()!=9 ||
                    !Reload() || B.Recovery!=State::Ordered) return Fail(TEXT("Dispatch rescue"));
                Chapter=TEXT("send");
            }
            if (B.Recovery==State::Inbound)
            {
                R->SaveRun();
                if (!Reload() || B.Recovery!=State::Inbound || B.Landed || B.ShuttleLoad()!=1 ||
                    B.OrderRecovery() || !Signal()) return Fail(TEXT("Reload inbound beacon"));
                Chapter=TEXT("inbound");
                Next();
            }
        }
        else if (Phase==6 && B.Recovery==State::Aboard)
        {
            if (!Reload() || B.Recovery!=State::Aboard || B.Landed!=1 || B.Delivered[1]!=1 ||
                B.Ore || !Signal() || B.OrderRecovery() || !ReadSeal(*R,A::WreckSignal)) return Fail(TEXT("Docked beacon"));
            UE_LOG(LogTemp,Display,TEXT("Wreck aboard | cutter 2 | ordered, inbound and docked reloads | 1 green | 0 banked"));
            Chapter=TEXT("aboard");
            Next();
        }
        else if (Phase==7)
        {
            if (N==80)
            {
                if (!Order(A::Extract) || B.EscapeLeft<=0.f) return Fail(TEXT("Extract recovered crate"));
                Chapter=TEXT("jump");
            }
            if (!Y.bActive)
            {
                if (!Reload() || Y.ShipLost() || Y.FirstWreck() || Y.DeliveryId.IsValid() ||
                    InVault()!=1 || Mode.Cargo.Boxes[1]!=1 || Y.Bases[TourGalaxy].Secured!=1 ||
                    Y.Bases[TourGalaxy].Losses!=1 || Y.Bases[TourGalaxy].Stock!=9) return Fail(TEXT("Rescue payout"));
                Chapter=TEXT("home");
                Next();
            }
        }
        else if (Phase==8)
        {
            if (N==36)
            {
                if (!R->Outcome.Contains(TEXT("1 crate  /  0 ore\nWreck cargo recovered.")) ||
                    !ReadSeal(*R,A::Manifest)) return Fail(TEXT("Recovery receipt"));
                Chapter=TEXT("receipt");
            }
            if (N==108)
            {
                if (!Reload() || Y.WreckAt(Site) || InVault()!=1 || Y.Resolve() || Y.AckDelivery() ||
                    Y.LastVisit(Site)!=FAquilaShipyard::EVisit::Shared) return Fail(TEXT("Repeat wreck payout"));
                UE_LOG(LogTemp,Display,TEXT("Wreck verified | %d frames | 1 loss | 1 green banked | 9 supplies | 0 markers"),WreckFrames);
                return true;
            }
        }
        if (Chapter) UE_LOG(LogTemp,Display,TEXT("Wreck mark | %s | %d"),Chapter,WreckFrames);
        if (Film || Chapter)
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Wreck%04d.png"),WreckFrames++),true,false);
        return false;
    }
