    // Windows development automation only. Revisit the original coordinates even
    // when the ranking changes. Fail if a chart ray or the actual route breaks.
    static constexpr int32 TourGalaxy=1433; // Xanen
    static constexpr int32 TourStar=0x108;  // Alneth 000108
    int32 YardFrame=0;
    int32 KestrelFrame=0,SafeFrames=0,ContractTake=0,NextSealedLogs=0;
    int64 YardEpoch=0;
    int32 CueFrame=0, Take=0, Pick=INDEX_NONE, Opened=INDEX_NONE, Grade=INDEX_NONE, Ore=0;
    TWeakObjectPtr<ACameraActor> Lens;

    // A separate moving-camera take. No filters, warp, changes to the save or
    // advances to the main film's timecode. Use the same field and free camera.
    int32 FlybyFrame=0, PierFrame=0, GantryFrame=0;
    int32 BeforeCollection=0, InspectionFrame=0;
    double StartedAt=0.;
    bool Flyby(A& R)
    {
        constexpr int32 Length=180;
        const int32 Index=FlybyFrame-(Phase-1)*Length;
        if (Index>=Length) return false;
        const bool Wide=Phase==1;
        const double T=double(Index)/(Length-1);
        const double U=.32*T+.68*FMath::SmoothStep(0.,1.,T);
        const double Wave=FMath::Sin(T*UE_DOUBLE_PI);
        const FVector Origin(-2800.,0.,0.);
        const FVector Target=Wide ? R.Marks[TourGalaxy].Center : Origin+FVector(81000.,-8300.,1600.);
        R.Approach=0.f;
        if (Wide)
        {
            // Swing past the instruments before circling the near, tilted galaxy.
            const double Turn=FMath::SmoothStep(.34,1.,T);
            const double Radius=FMath::Lerp(15800.,3960.,FMath::SmoothStep(-.08,.89,T));
            const double Angle=-.16+.045*Wave+Turn*1.55;
            R.Eye=Target+FVector(-Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle),
                -1240.+Turn*2160.+1430.*Wave);
            R.Look=(Target-R.Eye).Rotation();
        }
        else
        {
            // Cross the near systems while looking through to the distant dust lanes.
            const double D=FMath::Lerp(-850.,45100.,.38*U+.62*U*U);
            R.Eye=Origin+FVector(D,-320.+.055*D+1750.*Wave,105.-.074*D+1650.*Wave);
            R.Look=(Target-R.Eye).Rotation();
        }
        R.Draw();
        FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Flight%04d.png"),FlybyFrame++),true,false);
        if (Index+1==Length) UE_LOG(LogTemp,Display,TEXT("Chart flight | %d frames"),FlybyFrame);
        return true;
    }

    void FilmFrame()
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaDialTour")))
            if (auto* Controller=Cast<AAquilaTuneController>(Pawn.GetController()))
                Controller->ReviewDials(Take);
        FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Loop%04d.png"),Take++),true,false);
    }
    int32 ExpectedLogs=6;
    void Mark(const TCHAR* Name)
    {
        UE_LOG(LogTemp,Display,TEXT("Extraction stop | %s | %d"),Name,Take);
    }
    void Next()
    {
        ++Phase;
        CueFrame=0;
    }
    bool Fly()
    {
        using T=AAquilaTreasureRoom;
        const bool CompareKestrel=FParse::Param(FCommandLine::Get(),TEXT("AquilaKestrelComparison"));
        if (Mode.bCargoFault || ++Frames>(CompareKestrel ? 10200 : 8500)) return Fail(TEXT("Capture deadline or cargo fault"));
        if (Wait>0) { --Wait; return false; }
        if (!Phase)
        {
            if (!CueFrame)
            {
                if (!Mode.LoadCargo() || Mode.Cargo.Total() || InVault()) return Fail(TEXT("Expected fresh profile"));
                Mark(TEXT("menu"));
            }
            if (CueFrame==15 && Pawn.Lobby)
            {
                auto& Lobby=*Pawn.Lobby;
                const auto* TMark=Lobby.Inlays.FindByPredicate([](const auto& I){return I.Key==A::Expedition;});
                if (TMark) Lobby.SurveyRay=(TMark->Center-Lobby.Eye).GetSafeNormal();
            }
            if (CueFrame==41 && Pawn.Lobby) Pawn.Lobby->SurveyRay=FVector::ZeroVector;
            if (CueFrame++<44) { FilmFrame(); return false; }
            if (!DispatchRay(A::Expedition)) return Fail(TEXT("Dispatch expedition"));
            Next();
            Wait=14;
            return false;
        }
        A* R=Pawn.Atlas.Get();
        if (!R || R->bPortFault) return Fail(TEXT("Chart or save fault"));
        if (Phase<=3 && !R->ChartReady()) return false;
        if (R->Warp>0.f) { FilmFrame(); return false; }
        if ((Phase==1 || Phase==2) && !CueFrame)
        {
            if (R->Marks.Num()!=(Phase==1 ? AquilaAtlas::Galaxies : AquilaAtlas::Stars)) return Fail(TEXT("Flight address"));
            if (Flyby(*R)) return false;
            R->Frame();
            R->Approach=1.f;
            R->ChartFlight(0.f);
            R->Draw();
        }
        auto& Y=R->Yard;
        auto& B=Y.Battle;
        auto Hover=[&](int32 Key){ R->SurveyRay=FVector::ZeroVector; R->Focus=Key; R->Draw(); };
        auto Fire=[&](int32 Key){ R->Focus=INDEX_NONE; return Order(Key); };
        auto PickStar=[&]()
        {
            if (Pick==INDEX_NONE || !R->Marks.IsValidIndex(Pick-A::Point) ||
                R->Hit((R->Marks[Pick-A::Point].Center-R->Eye).GetSafeNormal())!=Pick) return false;
            R->Choose(Pick);
            R->Draw();
            return true;
        };
        // Keep all frames of a long pan, with the same dwell on the equipment.
        if (R->Plane==A::Berth && R->Course>.52f) { FilmFrame(); return false; }
        const int32 N=CueFrame++;
        switch (Phase)
        {
        case 1:
            if (N==0)
            {
                if (R->Plane!=A::Universe || !Y.Bases.IsEmpty()) return Fail(TEXT("Start chart"));
                Mark(TEXT("universe"));
            }
            if (N==40) { Mark(TEXT("filters")); ReadSeal(*R,A::Trait); }
            if ((N==65 || N==92) && !Fire(A::Trait)) return Fail(TEXT("Speed lens"));
            if (N==77) Hover(A::Trait);
            if (N==111) ReadSeal(*R,A::Trait+1);
            if (N==136 && !Fire(A::Trait+1)) return Fail(TEXT("Blast lens"));
            if (N==153)
            {
                Pick=A::Point+TourGalaxy;
                if (!R->Results.Contains(Pick) || R->Filters[0]!=70 || R->Filters[1]!=50) return Fail(TEXT("Matching galaxy"));
                UE_LOG(LogTemp,Display,TEXT("Tour matches | %d"),R->Results.Num());
                Hover(Pick);
                UE_LOG(LogTemp,Display,TEXT("Extraction filter | galaxy %s | %d | speed 70 blast 50 | score %d"),
                    *AquilaAtlas::Region(Pick-A::Point),Pick-A::Point,R->Marks[Pick-A::Point].Strength);
            }
            if (N==200) { if (!PickStar()) return Fail(TEXT("Galaxy ray")); Next(); }
            break;
        case 2:
            if (!N)
            {
                if (R->Plane!=A::Galaxy || R->Region!=TourGalaxy || R->Sector!=0) return Fail(TEXT("Galaxy arrival"));
                Mark(TEXT("galaxy"));
            }
            if (N==28) Hover(A::Trait);
            if (N==53 && !Fire(A::Trait)) return Fail(TEXT("Danger lens"));
            if (N==72)
            {
                Pick=A::Point+TourStar;
                if (!R->Results.Contains(Pick) || R->Risk!=1) return Fail(TEXT("No reachable danger one star"));
                UE_LOG(LogTemp,Display,TEXT("Tour matches | %d"),R->Results.Num());
                Hover(Pick);
            }
            if (N==104) { if (!PickStar()) return Fail(TEXT("System ray")); Next(); }
            break;
        case 3:
            if (!N)
            {
                if (R->Plane!=A::System || R->Star!=TourStar || R->Marks.Num()!=6 || AquilaAtlas::Risk(R->Region,R->Star)!=1) return Fail(TEXT("Wrong system"));
                Mark(TEXT("planet"));
            }
            if (N==14) Hover(A::Survey);
            if (N==5) ReadSeal(*R,A::Survey);
            if (N==26 && !Fire(A::Survey)) return Fail(TEXT("Compare ore"));
            if (N==42) { Pick=A::Point+1; Hover(Pick); }
            if (N==59 && (!PickStar() || R->Planet!=1)) return Fail(TEXT("Planet ray"));
            if (N==108) Hover(A::Explore);
            if (N==134)
            {
                if (!Fire(A::Explore) || R->Plane!=A::Berth) return Fail(TEXT("Route plan"));
                Next();
            }
            break;
        case 4:
            if (!N) Mark(TEXT("base"));
            if (N==33) Hover(A::FoundBase);
            if (N==59 && !Fire(A::FoundBase)) return Fail(TEXT("Found base"));
            if (N==93) Mark(TEXT("loadout"));
            if (N==106) Hover(A::Visit+A::Concourse);
            if (N==125 && !Fire(A::Visit+A::Concourse)) return Fail(TEXT("Open central ring"));
            if (N==173) Hover(A::Visit+A::Outfitting);
            if (N==194 && !Fire(A::Visit+A::Outfitting)) return Fail(TEXT("Select cutter"));
            if (N==243) { Mark(TEXT("fitting")); ReadSeal(*R,A::Pack+4); }
            if (N==272) Hover(A::Unpack+4);
            if (N==289 && !Fire(A::Unpack+4)) return Fail(TEXT("Unload pod"));
            if (N==299) Hover(A::Pack+4);
            if (N==321 && !Fire(A::Pack+4)) return Fail(TEXT("Reload pod"));
            if (N==330) Hover(A::Launch);
            if (N==361)
            {
                if (!Fire(A::Launch) || !Y.bActive || B.Threats()!=5) return Fail(TEXT("Cutter launch"));
                UE_LOG(LogTemp,Display,TEXT("Extraction launch | %s | %s | planet %s | %s | %d supplies out"),
                    *AquilaAtlas::Region(R->Region),*AquilaAtlas::StarName(R->Region,R->Star),
                    *B.World.Name,*B.World.Resource,B.Fit.Cost());
                Next();
            }
            break;
        case 5:
        {
            if (!Y.bActive || R->Plane!=A::Raid || B.Wave!=1 || InVault()) return Fail(TEXT("Opening wave or early credit"));
            if (!N) Mark(TEXT("combat"));
            // Dolly in on the live formation. Keep every combatant between the orders.
            R->bAutoFrame=false;
            FBox Bounds(ForceInit);
            Bounds+=B.Flagship;
            for (const auto& Ship : B.Ships) Bounds+=Ship.Position;
            const double Arc=.33*FMath::Sin(N*.008);
            const FVector Axis=FVector(1.,Arc,-.40-.18*FMath::Sin(N*.007)).GetSafeNormal();
            const FVector Extent=Bounds.GetExtent();
            const double Range=FMath::Clamp(740.+2.48*Extent.Y+.75*Extent.X+Extent.Z*1.12,1260.,3060.);
            const FVector Pivot=FMath::Lerp(Bounds.GetCenter(),B.Flagship,.08);
            R->Look=FQuat::Slerp(R->Look.Quaternion(),Axis.Rotation().Quaternion(),.057).Rotator();
            R->Eye=FMath::Lerp(R->Eye,Pivot-R->Look.Vector()*Range,.058);
            R->Draw();
            if (B.BreakLeft>0.f)
            {
                R->bAutoFrame=true;
                UE_LOG(LogTemp,Display,TEXT("Extraction clear | frames %d | hull %.1f shield %.1f wing %.1f | cargo %d field %d"),
                    N,B.Hull,B.Shield,B.WingHealth(),B.Landed,B.Unclaimed());
                Next();
            }
            if (N>1950) return Fail(TEXT("First wave stalled"));
            break;
        }
        case 6:
            if (!Y.bActive || B.BreakLeft<=0.f || B.Wave!=1 || InVault()) return Fail(TEXT("Break or hold"));
            if (!N) Mark(TEXT("salvage"));
            if (N==52) Hover(A::Collect);
            if (N==85) Hover(INDEX_NONE);
            // Sample the quiet salvage interval at five times speed.
            if (N>=84 && N<204)
            {
                if (N==84) Mark(TEXT("fast"));
                if ((N-84)%5) return false;
            }
            if (N==204) { Mark(TEXT("repairs")); ReadSeal(*R,A::Service); }
            if (N==238 && !Fire(A::Service)) return Fail(TEXT("Wing service"));
            if (N==273) Hover(A::Service+2);
            if (N==304 && !Fire(A::Service+2)) return Fail(TEXT("Shield service"));
            if (N==335) Hover(A::Service+1);
            if (N==365 && !Fire(A::Service+1)) return Fail(TEXT("Gun service"));
            if (N==390)
            {
                UE_LOG(LogTemp,Display,TEXT("Extraction hold | %d | ore %d | time left %.1f"),B.Landed,B.Ore,B.BreakLeft);
                Next();
            }
            break;
        case 7:
            if (!Y.bActive || B.BreakLeft<=0.f || B.Wave!=1 || InVault()) return Fail(TEXT("Wait for harvest"));
            if ((B.Landed<8 || B.Ore==0) && B.BreakLeft>10.f)
            {
                if (!N) Mark(TEXT("haul"));
                if (N%10) return false;
            }
            else { Hover(A::Extract); Mark(TEXT("extract")); Next(); }
            break;
        case 8:
            if (N==40)
            {
                Boxes=B.Landed;
                Ore=B.Ore;
                if (Boxes<2 || !Ore || InVault() || !Fire(A::Extract) || B.EscapeLeft<3.f)
                    return Fail(TEXT("Undelivered manifest"));
            }
            if (!Y.bActive)
            {
                if (R->Plane!=A::Berth || Y.DeliveryId.IsValid() || InVault()!=Boxes ||
                    Y.Bases[R->Region].Secured!=Boxes) return Fail(TEXT("Receipt"));
                Mark(TEXT("return"));
                UE_LOG(LogTemp,Display,TEXT("Extraction home | %d crates %d ore | %d supplies | %d green"),
                    Boxes,Ore,Y.Bases[R->Region].Stock,Mode.Cargo.Boxes[1]);
                Next();
            }
            if (N>210) return Fail(TEXT("Departure stalled"));
            break;
        case 9:
        {
            // Stay in the normal port. Omit the real wait for the first supply
            // from the recording, without advancing the clock or granting stock.
            const auto& Port=Y.Bases.FindChecked(R->Region);
            // Show the front of the station from a moving free spectator, then
            // use the same station cameras and world rays players can select.
            if (N==0) Mark(TEXT("flyport"));
            if (N<=96)
            {
                const double U=FMath::SmoothStep(0.,1.,N/96.);
                R->Eye=FVector(-1850.+135.*U,-522.+195.*U,662.-104.*U);
                R->Look=(FVector(-82.,0.,51.)-R->Eye).Rotation();
                R->Draw();
            }
            if (N==73) Hover(A::Manifest);
            if (N==97 && PierFrame<156)
            {
                if (!PierFrame)
                {
                    if (!Fire(A::Visit+A::Pier)) return Fail(TEXT("Pier ray"));
                    Mark(TEXT("pier"));
                }
                const double U=FMath::SmoothStep(0.,1.,PierFrame/155.);
                // Keep the opening skyline, then bring the recovered module into view.
                const double Detail=FMath::SmoothStep(.21,.96,U);
                R->Eye=FVector(-877.+6.3*U,-109.-.45*U,14.15-.96*U);
                const FRotator LookAtRack=(FVector(-868.35,-110.54,13.01)-R->Eye).Rotation();
                R->Look=FMath::Lerp(FRotator(5.,3.,0.),LookAtRack,Detail);
                R->Draw();
                ++PierFrame;
                --CueFrame;
                FilmFrame();
                return false;
            }
            if (N==97) { R->VisitDeck(A::ApproachView,true); R->Draw(); }
            if (N==99) Hover(A::Visit+A::Logistics);
            if (N==121)
            {
                if (!Fire(A::Visit+A::Logistics)) return Fail(TEXT("Select freight tower"));
                Mark(TEXT("relay"));
            }
            if (N==171) Hover(A::EmptySocket);
            if (N==200) Hover(A::ExitDeck);
            if (N==211 && !Fire(A::ExitDeck)) return Fail(TEXT("Return from freight tower"));
            if (N==256) Hover(A::Visit+A::Industry);
            if (N==278)
            {
                if (!(Port.Recovered&AquilaShipyard::Recycler) || Port.Installed || !Fire(A::Visit+A::Industry))
                    return Fail(TEXT("Earn a recycler on the trip"));
                Mark(TEXT("modules"));
            }
            if (N==319 && InspectionFrame<32)
            {
                const auto* Mill=R->Inlays.FindByPredicate([](const auto& Item){ return Item.Key==A::FitRecycler; });
                if (!Mill) return Fail(TEXT("Approach recycler"));
                R->SurveyRay=(Mill->Center+Mill->Face.GetRightVector()*Mill->Width*.84-R->Eye).GetSafeNormal();
                R->Focus=A::FitRecycler;
                R->Draw();
                if (R->Reading!=INDEX_NONE || R->ApproachMark==INDEX_NONE ||
                    R->Inlays[R->ApproachMark].Key!=A::FitRecycler) return Fail(TEXT("Approach without opening"));
                if (!InspectionFrame) UE_LOG(LogTemp,Display,TEXT("Info ring | approach | %d"),Take);
                ++InspectionFrame;
                --CueFrame;
                FilmFrame();
                return false;
            }
            if (N==319) Hover(A::FitRecycler);
            if (N>=324 && N<336)
            {
                if (!ReadSeal(*R,A::FitRecycler)) return Fail(TEXT("Mounted recycler information"));
                if (N==324) UE_LOG(LogTemp,Display,TEXT("Inlay | installation | %d"),Take);
                if (N==335)
                {
                    if (!R->InspectClick(R->SurveyRay)) return Fail(TEXT("Pin by ray"));
                    UE_LOG(LogTemp,Display,TEXT("Info ring | pin | %d"),Take);
                    R->SurveyRay=FVector::ZeroVector;
                    R->Focus=INDEX_NONE;
                    R->Draw();
                }
            }
            if (N>=335 && N<354 && (R->PinKey!=A::FitRecycler || !R->TextCount || Port.Installed))
                return Fail(TEXT("Pin must survive away from the mark"));
            if (N==354)
            {
                if (!R->DismissInspection()) return Fail(TEXT("Dismiss before installation"));
                Hover(A::FitRecycler);
                if (R->TextCount || Port.Installed) return Fail(TEXT("Dismissing an instruction placed an order"));
                UE_LOG(LogTemp,Display,TEXT("Info ring | dismissed | %d"),Take);
            }
            if (N==359)
            {
                BeforeCollection=Port.Stock;
                if (!Fire(A::FitRecycler) || !Y.Bases[R->Region].Installed) return Fail(TEXT("Fit the earned module"));
                StartedAt=FPlatformTime::Seconds();
                Mark(TEXT("recycler"));
            }
            if (N==426)
            {
                if (FPlatformTime::Seconds()-StartedAt>95.) return Fail(TEXT("Production clock stalled"));
                if (Port.Production(FDateTime::UtcNow().ToUnixTimestamp())<AquilaShipyard::SecondsPerSupply)
                {
                    --Frames;
                    --CueFrame;
                    return false;
                }
                R->Draw();
                Mark(TEXT("ready"));
            }
            if (N==454) ReadSeal(*R,A::CashSupply);
            if (N==481)
            {
                if (!Fire(A::CashSupply) || Y.Bases[R->Region].Stock!=BeforeCollection+1 ||
                    InVault()!=Boxes || Fire(A::CashSupply)) return Fail(TEXT("Collect local production once"));
                FAquilaShipyard Check;
                if (!Check.Load(Mode.ShipyardDirectory()) || Check.Bases.FindChecked(R->Region).Stock!=BeforeCollection+1 ||
                    !Check.Bases.FindChecked(R->Region).Installed) return Fail(TEXT("Production reload"));
                Mark(TEXT("collect"));
                UE_LOG(LogTemp,Display,TEXT("Module collection | %d to %d supplies | %.2f real seconds | %d sealed"),
                    BeforeCollection,BeforeCollection+1,FPlatformTime::Seconds()-StartedAt,InVault());
            }
            if (N==517) Hover(A::Tank);
            if (N==548 && !Fire(A::ExitDeck)) return Fail(TEXT("Return to fitting"));
            if (N==591) Hover(A::Visit+A::Construction);
            if (N==611 && !Fire(A::Visit+A::Construction)) return Fail(TEXT("Open foundry"));
            if (Boxes>=8 && N==663)
            {
                // One second of recorded footage equals one second at the builder.
                const int32 Step=YardFrame++;
                if (!Step)
                {
                    YardEpoch=FDateTime::UtcNow().ToUnixTimestamp();
                    Mark(TEXT("yard"));
                }
                R->ReviewClock=double(YardEpoch)+Step/30.;
                R->Draw();
                // Each model starts its orbit through the same selection path.
                // Give the eight-second pass room to return before the next one.
                if (Step>=48 && Step<=813 && (Step-48)%255==0)
                {
                    const int32 ModelIndex=(Step-48)/255;
                    if (!Fire(A::Catalog+ModelIndex) || R->HullPass<0.) return Fail(TEXT("Display ship"));
                    const TCHAR* Names[]={TEXT("cutter"),TEXT("escort"),TEXT("frigate"),TEXT("flagship")};
                    Mark(Names[ModelIndex]);
                }
                if (Step==903) Mark(TEXT("flyby"));
                if (Step==933 && (R->HullPass<=0. || R->HullPass>=1. ||
                    R->Nodes.ContainsByPredicate([](const auto& Part){return Part.Key==A::PlaceOrder || Part.Key==A::Handover;}) ||
                    R->Eye.Equals(A::FoundryEye(),100.))) return Fail(TEXT("Outside camera"));
                if (Step==1070)
                {
                    if (R->HullPass>=0. || !R->Eye.Equals(A::FoundryEye(),.01) || R->DisplayTier!=3)
                        return Fail(TEXT("Return to shipbuilder"));
                    UE_LOG(LogTemp,Display,TEXT("Open shipyard | length %.0f %.0f %.0f %.0f m | flyby returned to Pax"),
                        AquilaDockArt::HullLength(0),AquilaDockArt::HullLength(1),AquilaDockArt::HullLength(2),AquilaDockArt::HullLength(3));
                }
                if (Step==1085)
                {
                    if (!Fire(A::Catalog+4) || R->HullPass<0.) return Fail(TEXT("Harvester"));
                    Mark(TEXT("machine"));
                }
                if (Step==1345 && !Fire(A::Consult)) return Fail(TEXT("Harvester quote"));
                if (Step==1420)
                {
                    if (!Fire(A::PlaceOrder) || Fire(A::Handover)) return Fail(TEXT("Build harvester"));
                    Mark(TEXT("weld"));
                }
                if (Step==1600 && (!Fire(A::Handover) || !Y.Bases.FindChecked(R->Region).bHarvester))
                    return Fail(TEXT("Pick up harvester"));
                if (Step==1656 && !Fire(A::Catalog+1)) return Fail(TEXT("Display corvette"));
                if (Step==1701 && !Fire(A::Consult)) return Fail(TEXT("Corvette quote"));
                if (Step==1780)
                {
                    if (!Fire(A::PlaceOrder) || Fire(A::Handover)) return Fail(TEXT("Lay keel"));
                    Mark(TEXT("keel"));
                }
                if (Step==2050)
                {
                    if (!Fire(A::Handover) || Fire(A::Handover)) return Fail(TEXT("Corvette"));
                    FAquilaShipyard Saved;
                    if (!Saved.Load(Mode.ShipyardDirectory()) || !Saved.Bases.Contains(R->Region))
                        return Fail(TEXT("Reload yard"));
                    const auto& Built=Saved.Bases.FindChecked(R->Region);
                    if (!Built.bHarvester || Built.Fit.Tier!=1 || Built.Fleet[1]!=1 || Built.OrderTier!=INDEX_NONE ||
                        Built.Stock!=BeforeCollection+1-12 || InVault()!=Boxes) return Fail(TEXT("Verify both deliveries"));
                    Mark(TEXT("corvette"));
                    UE_LOG(LogTemp,Display,TEXT("Shipbuilder | harvester and corvette | %d supplies left | %d sealed"),Built.Stock,Boxes);
                }
                if (Step<2109) --CueFrame;
                else R->ReviewClock=0.;
            }
            if (N==725 && !Fire(A::ExitDeck)) return Fail(TEXT("Return with corvette"));
            if (N==792 && GantryFrame<138)
            {
                if (!GantryFrame)
                {
                    R->VisitDeck(A::Gantry,true);
                    Mark(TEXT("gantry"));
                }
                const double U=FMath::SmoothStep(0.,1.,GantryFrame/137.);
                R->Eye=FVector(-364.-69.*U,-227.+174.*U,330.+53.*U);
                R->Look=(FVector(0.,0.,214.)-R->Eye).Rotation();
                R->Draw();
                ++GantryFrame;
                --CueFrame;
                FilmFrame();
                return false;
            }
            if (N==792 && !FParse::Param(FCommandLine::Get(),TEXT("AquilaForest")))
            {
                // A regular contract on this tour's own base. Use the same orders as a player.
                const int32 Shot=KestrelFrame++;
                const int32 LaunchAt=CompareKestrel ? 348 : 537;
                const int32 Gear=CompareKestrel && !ContractTake ? 0 : 1;
                const int32 Post=ContractTake==2 ? 1 : 0;
                if (!Shot)
                {
                    if (!ContractTake) R->Choose(A::TimberDeck);
                    else R->KestrelOrder(6); // Refit from the preceding outcome.
                    Mark(!ContractTake ? TEXT("kestrel") : ContractTake==1 ? TEXT("rackplan") : TEXT("rampplan"));
                }
                if (Shot==59) R->KestrelOrder(CompareKestrel ? 1 : 0);
                if (CompareKestrel)
                {
                    // Match the clock and camera. Change exactly one order between flights.
                    if (Shot==81) R->Kestrel.Hover=4+Gear;
                    if (Shot==104) R->KestrelOrder(4+Gear);
                    if (Shot==132) R->Kestrel.Hover=3;
                    if (Shot==158) R->KestrelOrder(Post);
                }
                else
                {
                    if (Shot==99) R->Kestrel.Hover=4;
                    if (Shot==124) R->KestrelOrder(4);
                    if (Shot==180) R->Kestrel.Hover=3;
                    if (Shot==214) R->KestrelOrder(1);
                    if (Shot==333) R->KestrelOrder(5);
                    if (Shot==397) R->KestrelOrder(0);
                }
                if (Shot==LaunchAt-31) R->Kestrel.Hover=6;
                if (Shot==LaunchAt)
                {
                    R->KestrelOrder(6);
                    if (!Y.TimberRun.Active()) return Fail(TEXT("Kestrel launch"));
                    Mark(!ContractTake ? TEXT("timberrun") : ContractTake==1 ? TEXT("rackrun") : TEXT("ramprun"));
                }
                if (Shot==LaunchAt+216 && Y.TimberRun.Active())
                {
                    const auto Locked=Y.TimberRun;
                    R->SaveRun();
                    if (R->bPortFault) return Fail(TEXT("Kestrel checkpoint"));
                    R->OpenCampaign();
                    if (R->bPortFault || Y.TimberRun.Receipt!=Locked.Receipt || R->Kestrel.Gear!=Gear ||
                        R->Kestrel.Job!=Post || R->Kestrel.Site!=int32(CompareKestrel) || R->Kestrel.Elapsed!=Locked.Seconds)
                        return Fail(TEXT("Kestrel resume"));
                    UE_LOG(LogTemp,Display,TEXT("Kestrel resumed | %.3f seconds | %s | %s | %s"),Locked.Seconds,
                        CompareKestrel ? TEXT("Thalsir") : TEXT("Kedom"),Gear ? TEXT("rack") : TEXT("armor"),
                        Post ? TEXT("ramp") : TEXT("escort"));
                }
                if (R->Kestrel.Step==FAquilaKestrelDeck::Recovered && ++SafeFrames>=66)
                {
                    const int32 Delivered=R->Kestrel.Load;
                    Boxes+=int32(Delivered>0);
                    ExpectedLogs=CompareKestrel ? 3 : 5;
                    if (InVault()!=Boxes || Mode.Cargo.SealedTimber(CompareKestrel ? 2 : 1)!=ExpectedLogs)
                        return Fail(TEXT("Kestrel timber"));
                    UE_LOG(LogTemp,Display,TEXT("Kestrel return | %d logs | wreck %d | %d sealed crates | %d frames"),
                        Delivered,int32(R->Kestrel.Wreck),InVault(),KestrelFrame);
                    if (CompareKestrel && ContractTake<2)
                    {
                        ++ContractTake;
                        SafeFrames=KestrelFrame=0;
                        --CueFrame;
                        return false;
                    }
                    if (CompareKestrel) NextSealedLogs=Delivered;
                    R->KestrelOrder(7);
                }
                else
                {
                    R->Draw();
                    --CueFrame;
                    FilmFrame();
                    return false;
                }
            }
            if (N==792) { R->VisitDeck(A::ApproachView,true); R->Draw(); }
            if (N==803) Hover(A::Visit+A::Navigation);
            if (N==821 && !Fire(A::Visit+A::Navigation)) return Fail(TEXT("Open observatory"));
            if (N==875) Hover(A::Menu);
            if (N==904)
            {
                Mark(TEXT("dockend"));
                if (!Fire(A::Menu) || Pawn.bCharting) return Fail(TEXT("Dock menu"));
                Next();
            }
            break;
        }
        case 10:
            if (N==35)
            {
                if (!DispatchRay(A::Treasure)) return Fail(TEXT("Dispatch treasure"));
                Next();
                return false;
            }
            break;
        case 11:
        {
            const bool Forestry=SafeFrames>0 || FParse::Param(FCommandLine::Get(),TEXT("AquilaForest"));
            auto* Deck=Pawn.TreasureRoom.Get();
            if (!Deck || !Deck->Visitor) return Fail(TEXT("Treasure deck"));
            if (Deck->Loading) { CueFrame=0; return false; }
            auto* PC=Cast<APlayerController>(Deck->Visitor->GetController());
            if (!PC) return Fail(TEXT("Deck controller"));
            if (!Lens.IsValid())
            {
                Lens=Mode.GetWorld()->SpawnActor<ACameraActor>();
                if (!Lens.IsValid()) return Fail(TEXT("Deck camera"));
                Lens->GetCameraComponent()->bConstrainAspectRatio=false;
                PC->SetViewTarget(Lens.Get());
                CueFrame=-18;
                return false;
            }
            if (N==0)
            {
                if (InVault()!=Boxes || Mode.Cargo.Total()!=0 || Deck->Tier<0) return Fail(TEXT("Same manifest"));
                if (Forestry && (Mode.Cargo.Timber || Mode.Cargo.SealedTimber(Deck->Tier)!=ExpectedLogs ||
                    !Deck->TimberSeal || !Deck->TimberSeal->IsVisible() || Deck->TimberRack->IsVisible()))
                    return Fail(TEXT("Sealed timber not ready"));
                Mark(TEXT("treasure"));
            }
            if (N==62)
            {
                if (!Deck->InspectSeal()) return Fail(TEXT("Seal information"));
            }
            if (N==97)
            {
                Mark(TEXT("reveal"));
                const FVector From(-5.4,0.,1.64);
                const FVector Target=Deck->KeyPose(T::OpenCrate).GetLocation();
                const auto Hit=Deck->PointedAt(From,(Target-From).GetSafeNormal());
                if (Hit!=T::OpenCrate) return Fail(TEXT("Crate ray"));
                Grade=Deck->Tier;
                Deck->Inspect(INDEX_NONE);
                Deck->Hover=INDEX_NONE;
                Deck->Highlight(T::OpenCrate);
                Deck->Activate(Hit);
                Opened=Mode.Cargo.Total();
                if (!Deck->bOpening || Opened<=0 || InVault()!=Boxes-1) return Fail(TEXT("Opening cargo"));
            }
            struct View {FVector Eye,Aim; double Fov;};
            const auto Move=[N](int32 Start,int32 End,View From,View To)->View
            {
                const double U=FMath::SmoothStep(double(Start),double(End),double(N));
                return {FMath::Lerp(From.Eye,To.Eye,U),FMath::Lerp(From.Aim,To.Aim,U),FMath::Lerp(From.Fov,To.Fov,U)};
            };
            const View Wide={{-6.1,0,1.99},{0,0,1.58},81};
            const View Latch={{-2.43,.54,1.66},{0,0,1.23},69};
            const View Center={{-4.57,0,1.91},{-.39,0,2.12},73};
            const View Show=Forestry ? View{{-3.69,.10,2.78},{-.45,0,2.61},68} :
                View{{-3.11,-.33,2.66},{-.39,0,2.53},68};
            const auto V=N<98 ? Move(4,90,Wide,Latch) : N<164 ? Move(102,164,Latch,Center) : Move(168,236,Center,Show);
            const auto Local=Deck->GetActorTransform();
            Lens->SetActorLocationAndRotation(Local.TransformPosition(V.Eye*100.),
                Local.TransformVectorNoScale(V.Aim-V.Eye).Rotation());
            Lens->GetCameraComponent()->SetFieldOfView(float(V.Fov));
            if (N<0) return false;
            if (N==259)
            {
                if (Deck->bOpening || Deck->Shown!=Grade+1 || InVault()!=Boxes-1) return Fail(TEXT("Reveal incomplete"));
                if (Forestry && (!Deck->TimberRack->IsVisible() || Deck->TimberSeal->IsVisible() ||
                    Mode.Cargo.LastTimber!=ExpectedLogs || Mode.Cargo.SealedTimber(Grade)!=NextSealedLogs || Mode.Cargo.Timber!=ExpectedLogs ||
                    Mode.Cargo.WoodUnits(Mode.Cargo.LastWoodKind)!=ExpectedLogs)) return Fail(TEXT("Timber reveal incomplete"));
                const int32 Wood=Mode.Cargo.LastWoodKind;
                PC->SetViewTarget(Deck->Visitor);
                Lens->Destroy();
                Pawn.LeaveTreasureRoom();
                if (!Mode.LoadCargo() || Mode.Cargo.Total()!=Opened || InVault()!=Boxes-1) return Fail(TEXT("Reload rewards"));
                if (Forestry)
                {
                    if (Mode.Cargo.LastWoodKind!=Wood || Mode.Cargo.Timber!=ExpectedLogs || Mode.Cargo.WoodUnits(Wood)!=ExpectedLogs ||
                        Mode.Cargo.SealedTimber(Grade)!=NextSealedLogs) return Fail(TEXT("Timber reveal reload"));
                    if (NextSealedLogs) UE_LOG(LogTemp,Display,TEXT("Kestrel next crate | %d logs still sealed"),Mode.Cargo.SealedTimber(Grade));
                    UE_LOG(LogTemp,Display,TEXT("Timber opened | %d frames | %d crates | %d %s | stock %d | sealed %d"),
                        Take,Boxes,ExpectedLogs,AquilaWood::Name(Wood),Opened,InVault());
                }
                for (int32 I=0;I<=Grade;++I)
                    UE_LOG(LogTemp,Display,TEXT("Extraction award | %s | %s | %d"),Mode.Cargo.Grade(I),
                        Mode.Cargo.Resource(Mode.Cargo.LastType[I]),Mode.Cargo.LastAmount[I]);
                UE_LOG(LogTemp,Display,TEXT("Extraction filmed | %d frames | %d crates | %d ore | grade %d | stock %d | sealed %d"),
                    Take,Boxes,Ore,Grade,Opened,InVault());
                return true;
            }
            break;
        }
        default: return Fail(TEXT("Bad tour phase"));
        }
        FilmFrame();
        return false;
    }
