    int32 TrialFrames=0;
    bool ReviewRefit()
    {
        using Kit=EAquilaCutterKit;
        const bool Film=FParse::Param(FCommandLine::Get(),TEXT("AquilaRefitFilm"));
        const bool Ice=AquilaInspection::ReducedMotion();
        const int32 G=Ice ? 5 : TourGalaxy;
        const Kit Design=Ice ? Kit::Ice : Kit::Silk;
        if (Mode.bCargoFault || ++Frames>3400) return Fail(TEXT("Refit deadline or cargo fault"));
        if (Wait>0) { --Wait; return false; }
        if (!Phase)
        {
            if (!Mode.LoadCargo() || InVault() || !DispatchRay(A::Expedition)) return Fail(TEXT("Fresh refit profile"));
            Next();
            return false;
        }
        auto* R=Pawn.Atlas.Get();
        if (!R || R->bPortFault) return Fail(TEXT("Refit port fault"));
        if ((R->Plane<=A::System && !R->ChartReady()) || R->Warp>0.f) return false;
        auto& Y=R->Yard;
        const int32 N=CueFrame++;
        const TCHAR* Chapter=nullptr;
        if (Phase==1)
        {
            if (!N)
            {
                R->DockAt(G,TourStar,Ice ? 1 : 0);
                R->Draw();
                if (!Order(A::FoundBase) || !ViewPort(A::Outfitting) || !ReadSeal(*R,A::OpenTrial))
                    return Fail(TEXT("Trial wrench"));
                Chapter=TEXT("yard");
            }
            if (N==56)
            {
                if (!Order(A::OpenTrial) || !R->Trial || !Order(A::LeaveTrial) || R->Trial ||
                    !Y.Load(Mode.ShipyardDirectory()) || !Order(A::OpenTrial)) return Fail(TEXT("Cancel trial"));
                Next();
                return false;
            }
        }
        else if (Phase>=2 && Phase<=5)
        {
            if (!R->Trial || Y.bActive || InVault() || Y.Bases[G].Stock!=15 ||
                Y.Bases[G].Trips || Y.Bases[G].Losses || Y.FirstWreck() || !Y.Bases[G].Retrofitted.IsEmpty())
                return Fail(TEXT("Trial escaped simulator"));
            auto& Run=*R->Trial;
            if (!N)
            {
                if (Phase==3 && !Order(A::TrySilk)) return Fail(TEXT("Silk switch"));
                if (Phase==4 && (!Order(A::ChangeTactic) || !Order(A::TryStock))) return Fail(TEXT("Hold switch"));
                if (Phase==5 && !Order(A::TryIce)) return Fail(TEXT("Ice switch"));
                if (int32(Run.Battle.Kit)!=(Phase==3 ? 1 : Phase==5 ? 2 : 0) ||
                    Run.bGuard!=(Phase>=4) || Run.Tick>2) return Fail(TEXT("Reset practice"));
                R->Choose(A::BuyKit);
            }
            if (N==50) Chapter=Phase==2 ? TEXT("stock") : Phase==3 ? TEXT("silk") :
                Phase==4 ? TEXT("hold") : TEXT("ice");
            if (N==302) Chapter=Phase==2 ? TEXT("jump") : Phase==3 ? TEXT("drive") :
                Phase==4 ? TEXT("fire") : TEXT("cover");
            if (N==400)
            {
                if (!Run.Done() || !Y.Load(Mode.ShipyardDirectory()) || Y.Bases[G].Stock!=15 ||
                    Y.bActive || !Run.Results[int32(Run.bGuard)][int32(Run.Battle.Kit)].bComplete)
                    return Fail(TEXT("Trial score or paid stock"));
                Chapter=Phase==2 ? TEXT("standard") : Phase==3 ? TEXT("speed") :
                    Phase==4 ? TEXT("baseline") : TEXT("cooling");
            }
            if (N==452) Next();
        }
        else if (Phase==6)
        {
            if (!N && !Ice && (!Order(A::ChangeTactic) || !Order(A::TrySilk))) return Fail(TEXT("Local design"));
            if (!Ice && N==1)
            {
                for (int32 I=0;I<14;++I) R->Trial->Advance(1.f);
                R->Draw();
            }
            if (N==6)
            {
                R->Choose(A::BuyKit);
                if (Y.Bases[G].Stock!=15 || !Order(A::QuoteKit) || !R->Trial->bQuote ||
                    !Order(A::QuoteKit) || R->Trial->bQuote || !Order(A::QuoteKit) || Y.Bases[G].Stock!=15)
                    return Fail(TEXT("Cancel quote"));
                Chapter=TEXT("quote");
            }
            if (N==68)
            {
                if (!Order(A::BuyKit)) return Fail(TEXT("Confirm payment"));
                R->Choose(A::BuyKit);
                if (!Y.Load(Mode.ShipyardDirectory()) || Y.Bases[G].Stock!=11 ||
                    !Y.Bases[G].Retrofitted.Contains(1) || InVault()) return Fail(TEXT("Saved equipment"));
                Chapter=TEXT("paid");
            }
            if (N==125)
            {
                if (!Order(A::LeaveTrial) || R->Trial) return Fail(TEXT("Exit practice"));
                R->VisitDeck(A::Gantry,true);
                R->Draw();
                if (R->Deck!=A::Gantry || R->TextCount) return Fail(TEXT("Inspect installation"));
                Chapter=TEXT("hull");
            }
            if (N>=125 && N<205)
            {
                // Follow the real fitting from the inspection gantry. Keep the
                // high angle still when reduced motion is enabled.
                const double Angle=Ice ? .32 : .26+.84*FMath::SmoothStep(0.,1.,(N-125.)/79.);
                const FVector Aim=AquilaDockArt::Anchor(0);
                R->Eye=Aim+FVector(-304.*FMath::Cos(Angle),-304.*FMath::Sin(Angle),187.);
                R->Look=(Aim-R->Eye).Rotation();
                R->Draw();
            }
            if (N==205)
            {
                R->VisitDeck(A::Outfitting,true);
                R->Draw();
                if (!Order(A::Launch)) return Fail(TEXT("Launch cutter"));
                Next();
                return false;
            }
        }
        else if (Phase==7)
        {
            if (!N)
            {
                if (R->Plane!=A::Raid || !Y.bActive || Y.Battle.Kit!=Design || Y.Bases[G].Stock!=4 ||
                    !Order(Ice ? A::Defend : A::Hunt) || !Y.Load(Mode.ShipyardDirectory()) || Y.Battle.Kit!=Design)
                    return Fail(TEXT("Refit in orbit"));
            }
            if (N==58) Chapter=TEXT("live");
            if (N==110)
            {
                UE_LOG(LogTemp,Display,TEXT("Refit verified | %d frames | kit %d | four trials free | 15 to 11 to 4 | installed on cutter 1"),TrialFrames,int32(Design));
                return true;
            }
        }
        if (Chapter) UE_LOG(LogTemp,Display,TEXT("Refit mark | %s | %d"),Chapter,TrialFrames);
        if (Film || Chapter)
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Refit%04d.png"),TrialFrames++),true,false);
        return false;
    }
