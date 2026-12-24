    // Windows development capture. Exercise live expedition orders, surface
    // followers and the free flight integrator without synthesizing input.
    int32 LandFrames=0,LastTick=0,Survivors=0;
    int32 MineReceipt=0,IronBeforeLanding=0;
    bool CoverStock()
    {
        // Run the foresters against a real garrison first. Leave orbital
        // gathering off so the one returned crate is the sealed six-log haul.
        FAquilaOrbitBattle ForestJob;
        FAquilaRaidFit Capital;
        Capital.Tier=3;
        ForestJob.BeginRaid(AquilaAtlas::Describe(TourGalaxy,TourStar,1),Capital);
        ForestJob.Opening.Roles[0]=EAquilaWalkerOrder::Siege;
        ForestJob.Opening.Roles[1]=EAquilaWalkerOrder::Flight;
        ForestJob.bHarvesting=ForestJob.bSalvaging=false;
        if (!ForestJob.DeployGuards() || !ForestJob.StartConvoy()) return false;
        for (int32 I=0;I<1600 && !ForestJob.bExtracted && !ForestJob.bLost;++I)
        {
            if (ForestJob.Landing.Tick==1170 && !ForestJob.RecallConvoy()) return false;
            ForestJob.Tick(1.f/30.f);
            if (ForestJob.ShoreCargo && ForestJob.EscapeLeft<=0.f && !ForestJob.bExtracted) ForestJob.Extract();
        }
        auto& Hold=Mode.Cargo;
        const int32 Logs=ForestJob.HarvestedTimber();
        if (!ForestJob.bExtracted || ForestJob.bLost || ForestJob.ShoreCargo!=1 || Logs!=6 ||
            !Hold.Deposit(ForestJob.Delivered,FGuid::NewGuid(),0,Logs,0,ForestJob.World.Danger) ||
            Hold.Timber || Hold.SealedTimber(1)!=6 || Hold.BuildCover() || !Hold.Open(1) ||
            Hold.Timber!=6 || InVault() || !Mode.LoadCargo() || Hold.HasCover()) return false;
        IronBeforeLanding=Hold.Stock[0][0];
        UE_LOG(LogTemp,Display,TEXT("Mine wood | 3 harvesters | 6 sealed | opened %d | starting iron %d"),
            Hold.Timber,IronBeforeLanding);
        return true;
    }
    bool ReviewForestScale(A& R)
    {
        // Same ocean sites for the comparison stills and the motion reel.
        // The stills also return to pine to check the renderer's cache.
        using View=A::EGroundLens;
        const bool Reel=FParse::Param(FCommandLine::Get(),TEXT("AquilaLandingFilm"));
        constexpr int32 Ticks[]={120,120,515,620,815,1090};
        const int32 Views=Reel ? 600 : UE_ARRAY_COUNT(Ticks);
        const int32 Visit=LandFrames/Views,Shot=LandFrames%Views;
        if (R.Yard.bActive || InVault() || Mode.Cargo.Timber) return Fail(TEXT("Survey touched cargo"));
        if (Reel && Visit==5)
        {
            UE_LOG(LogTemp,Display,TEXT("Forest film | %d frames | five systems | no payout"),LandFrames);
            return true;
        }
        if (Visit==6)
        {
            UE_LOG(LogTemp,Display,TEXT("Forest views | %d frames | five systems and pine revisit | no payout"),LandFrames);
            return true;
        }
        auto& Battle=R.Yard.Battle;
        if (!Shot)
        {
            const int32 Band=Visit%5+1;
            int32 SystemId=0;
            for (;SystemId<AquilaAtlas::Stars;++SystemId)
            {
                const auto Site=AquilaAtlas::Describe(0,SystemId,(7-SystemId%6)%6);
                if (Site.Danger!=Band || AquilaWood::Kind(Site)!=Band-1) continue;
                R.Region=Site.Galaxy;
                R.Star=Site.System;
                R.Planet=Site.Planet;
                FAquilaRaidFit Fit;
                if (Reel && Band==5) Fit.Tier=3;
                Battle.BeginRaid(Site,Fit);
                if (Reel && Band>=4)
                    Battle.Opening.Roles[0]=EAquilaWalkerOrder::Assault;
                else
                {
                    Battle.Opening.Roles[0]=EAquilaWalkerOrder::Siege;
                    Battle.Opening.Roles[1]=EAquilaWalkerOrder::Flight;
                }
                if (!Battle.DeployGuards() || !Battle.StartLogging() || Battle.Landing.TimberLoads!=3)
                    return Fail(TEXT("Survey dispatch"));
                R.Plane=A::Raid;
                R.bGround=R.bDirty=true;
                UE_LOG(LogTemp,Display,TEXT("Forest world | danger %d | system %d | planet %d | %s"),
                    Band,SystemId,Site.Planet,AquilaWood::Name(Band-1));
                break;
            }
            if (SystemId==AquilaAtlas::Stars) return Fail(TEXT("Missing wood on chart"));
        }
        auto& Ground=Battle.Landing;
        // Each cut advances the simulation through the omitted time. The
        // camera records consecutive 30 Hz ticks within every shot.
        int32 AtTick=0;
        View ForestLens=View::Miner;
        if (Reel)
        {
            if (Shot<75)       { AtTick=35+Shot; ForestLens=View::Free; }
            else if (Shot<165) { AtTick=110+Shot-75; ForestLens=View::Lander; }
            else if (Shot<380) { AtTick=405+Shot-165; }
            else if (Shot<445) { AtTick=789+Shot-380; ForestLens=View::Cutter; }
            else               { AtTick=975+Shot-445; }
        }
        else
        {
            AtTick=Ticks[Shot];
            ForestLens=!Shot ? View::Free : Shot==1 ? View::Lander : Shot==4 ? View::Cutter : View::Miner;
        }
        while (Ground.Tick<AtTick) Ground.Step();
        if (Ground.Tick!=AtTick) return Fail(TEXT("Forest camera clock"));
        R.SetLens(ForestLens);
        if (ForestLens==View::Free)
        {
            // Match the final overhead angle and height across all five shores.
            const double Drift=Reel ? 1.-FMath::SmoothStep(0.,74.,double(Shot)) : 0.;
            R.Eye=FVector(-104.,-22.,433.)+FVector(-40.,34.,37.)*Drift;
            R.Look=(FVector(-104.,-182.,0.)-R.Eye).Rotation();
        }
        R.Draw();
        if (!R.ForestTerrain || !R.ForestTerrain->IsVisible()) return Fail(TEXT("Hidden forest"));
        FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Stand%04d.png"),LandFrames++),true,false);
        Wait=Reel ? 0 : 3;
        return false;
    }

    bool ReviewGround()
    {
        // Continue from the recorded landing to the real seal in this save.
        if (Phase>=10) return Fly();
        using View=A::EGroundLens;
        const bool Second=FParse::Param(FCommandLine::Get(),TEXT("AquilaSecondRun"));
        const bool Forest=FParse::Param(FCommandLine::Get(),TEXT("AquilaForest"));
        constexpr int32 Cycle=FAquilaLanding::LoggingCycle;
        const bool Drill=FParse::Param(FCommandLine::Get(),TEXT("AquilaIronMine"));
        const bool Watch=Drill && Second && FParse::Param(FCommandLine::Get(),TEXT("AquilaMineWatch"));
        const bool Stay=Watch && FParse::Param(FCommandLine::Get(),TEXT("AquilaHoldMine"));
        int32 MineDanger=0;
        const bool Compare=Watch && FParse::Value(FCommandLine::Get(),TEXT("AquilaMineDanger="),MineDanger);
        if (Compare && MineDanger!=1 && MineDanger!=3) return Fail(TEXT("Unknown mine comparison"));
        const bool Walls=Compare && FParse::Param(FCommandLine::Get(),TEXT("AquilaTimberCover"));
        const int32 Delay=Forest ? Cycle*2+FAquilaLanding::UnloadDelay :
            Drill ? FAquilaLanding::RecallWindow+2*FAquilaLanding::MineCycle : 0;
        if (++Frames>2600+Delay || Mode.bCargoFault) return Fail(TEXT("Landing deadline or cargo fault"));
        if (Wait>0) { --Wait; return false; }
        if (!Phase)
        {
            if (!Mode.LoadCargo() || InVault() || (Walls && !CoverStock()) || !DispatchRay(A::Expedition))
                return Fail(TEXT("Fresh expedition or forest delivery"));
            Next();
            return false;
        }
        A* R=Pawn.Atlas.Get();
        if (!R || R->bPortFault) return Fail(TEXT("Chart or port fault"));
        if (R->Warp>0.f || !R->ChartReady()) return false;
        if (Forest && FParse::Param(FCommandLine::Get(),TEXT("AquilaCrewTrial")))
            return ReviewCrew(*R);
        if (Forest && FParse::Param(FCommandLine::Get(),TEXT("AquilaForestSurvey")))
            return ReviewForestScale(*R);
        auto& Y=R->Yard;
        auto& B=Y.Battle;
        auto& L=B.Landing;
        const bool Crew=Forest && FParse::Param(FCommandLine::Get(),TEXT("AquilaHarvestCrew"));
        const bool Fleet=Crew && FParse::Param(FCommandLine::Get(),TEXT("AquilaFleet"));
        const bool ShowPickup=Fleet && !FParse::Param(FCommandLine::Get(),TEXT("AquilaDialTour"));
        if (Fleet) ExpectedLogs=12;
        const bool Film=!Crew && FParse::Param(FCommandLine::Get(),TEXT("AquilaLandingFilm"));
        if (Forest && (Drill || Second)) return Fail(TEXT("Choose one surface worker"));
        const int32 ExpectedIron=Compare ? MineReceipt : Stay ? 0 : Second ? 4 : Drill ? 2 : 0;
        const TCHAR* Chapter=nullptr;
        const int32 N=CueFrame++;
        if (Phase==1)
        {
            using Job=EAquilaWalkerOrder;
            if (!N)
            {
                // Two chart addresses in Xanen. Neither site's danger is overridden.
                R->DockAt(TourGalaxy,MineDanger==3 ? 0x11a : TourStar,1);
                R->Draw();
                if (!Order(A::FoundBase) || !ViewPort(A::Outfitting) || R->Draft.Custom() ||
                    !ReadSeal(*R,A::Visit+A::Muster)) return Fail(TEXT("Walker deck entrance"));
                Chapter=TEXT("fitting");
            }
            if (N==60)
            {
                if (!Order(A::Visit+A::Muster) || R->Deck!=A::Muster || R->Course) return Fail(TEXT("Walker deck"));
                for (int32 K=0;K<8;++K)
                {
                    const int32 Key=A::RoleSwitch+K;
                    if (!ReadSeal(*R,Key) || R->Draft.Custom()) return Fail(TEXT("Read all eight roles without assigning"));
                    const auto* Button=R->Nodes.FindByPredicate([Key](const auto& Node){return Node.Key==Key;});
                    if (!Button) return Fail(TEXT("Missing walker control"));
                    const FVector Ray=(Button->Center-R->Eye).GetSafeNormal();
                    if (R->Hit(Ray)!=Key || R->FindInlay(Ray)!=INDEX_NONE) return Fail(TEXT("Obstructed role control"));
                }
                R->ResetInspection();
                R->SurveyRay=FVector::ZeroVector;
                R->Focus=INDEX_NONE;
                R->Draw();
                Chapter=TEXT("pair");
            }
            if (N==105)
            {
                if (!Order(A::RoleSwitch+2) || !Order(A::RoleSwitch+5) ||
                    R->Draft.Roles[0]!=Job::Assault || R->Draft.Roles[1]!=Job::Siege)
                    return Fail(TEXT("Swap openings"));
                Chapter=TEXT("swap");
            }
            if (N==162)
            {
                if (!Order(A::RoleSwitch+1) || !Order(A::RoleSwitch+7))
                    return Fail(TEXT("Assign siege and air cover"));
                Chapter=TEXT("wings");
            }
            if (N==212)
            {
                if (!ReadSeal(*R,A::RoleSwitch+7) || R->WingPreview[1]<.99 ||
                    R->Draft.Roles[0]!=Job::Siege || R->Draft.Roles[1]!=Job::Flight)
                    return Fail(TEXT("Air support preview"));
                Chapter=TEXT("brief");
            }
            if (N==276)
            {
                const auto& Base=Y.Bases.FindChecked(TourGalaxy);
                if (!Order(A::Visit+A::Outfitting) || R->Deck!=A::Outfitting || !ReadSeal(*R,A::Launch) ||
                    Base.Stock!=15 || Base.Fit.Gear[0]!=1 || Y.bActive)
                    return Fail(TEXT("Review without spending supplies"));
                Chapter=TEXT("ready");
            }
            if (N==346)
            {
                if (Crew || Compare)
                {
                    // This isolated review starts with the supplies to build
                    // the three hulls. Use the actual campaign from launch on.
                    auto& Depot=Y.Bases.FindChecked(TourGalaxy);
                    Depot.Stock=80;
                    Depot.Secured=30;
                    if (!Y.Build(TourGalaxy,1) || !Y.Build(TourGalaxy,2) || !Y.Build(TourGalaxy,3))
                        return Fail(TEXT("Crew hulls unavailable"));
                }
                if (!Order(A::Launch) || R->Draft.Custom() || !Y.bActive) return Fail(TEXT("Salt Reach launch"));
                FAquilaShipyard Saved;
                if (!Saved.Load(Mode.ShipyardDirectory()) || Saved.Battle.Opening.Roles[0]!=Job::Siege ||
                    Saved.Battle.Opening.Roles[1]!=Job::Flight || Saved.Battle.Landing.Tick ||
                    Saved.Battle.Fit.Gear[0]!=1) return Fail(TEXT("Pending plan reload"));
                Next();
                return false;
            }
        }
        else if (Phase==2)
        {
            if (!Y.bActive || R->Plane!=A::Raid || !B.World.HasColony() ||
                B.World.Danger!=(Compare ? MineDanger : 1) || (Compare && B.Fit.Tier!=3))
                return Fail(TEXT("Ocean world in orbit"));
            if (!N)
            {
                if (!ReadSeal(*R,A::SendGuards)) return Fail(TEXT("Missing landing seal"));
                Chapter=TEXT("orbital");
            }
            if (N==49)
            {
                R->ResetInspection();
                R->Focus=INDEX_NONE;
                R->Draw();
                const int32 Packs=B.Fit.Gear[0];
                if (!Order(A::SendGuards) || !R->bGround || L.Tick!=1 || Packs!=B.Fit.Gear[0]+1 ||
                    L.Units[2].Order!=EAquilaWalkerOrder::Siege || L.Units[3].Order!=EAquilaWalkerOrder::Flight)
                    return Fail(TEXT("Landing order"));
                if (Drill && (!R->FollowMiner() || !B.bDrilling || !L.DefendedMine() || L.MineSlots!=2 || B.DrilledIron() ||
                    R->GroundLens!=View::Miner || B.Fit.Gear[0]!=Packs-1)) return Fail(TEXT("Drill dispatch"));
                if (Compare)
                {
                    UE_LOG(LogTemp,Display,TEXT("Mine comparison | danger %d | star %d | hull %d | Siege Flight | delay %d"),
                        B.World.Danger,B.World.System,B.Fit.Tier,L.MineCoverTicks);
                }
                if (Fleet && (!R->FollowFleet() || !L.Fleet() || L.Harvesters!=2 || L.Wing.Harvesters!=2 ||
                    L.BookedLoads!=3 || L.Wing.BookedLoads!=3 || L.FriendlyAlive()!=6 || R->FollowMiner() ||
                    B.Fit.Gear[0]!=Packs-1)) return Fail(TEXT("Two crew dispatch"));
                if (Forest && !Fleet && (!R->FollowForester(Crew) || R->FollowMiner() || !B.bLogging || B.bDrilling ||
                    R->GroundLens!=View::Miner || B.Fit.Gear[0]!=Packs-1)) return Fail(TEXT("Forester dispatch"));
                Next();
                return false;
            }
        }
        else if (Phase==3 && Watch)
        {
            // Repeat the same flight in two independent slots. Both drills
            // book a third load. Only the early flight recalls the ship.
            if (!Y.bActive || !R->bGround || !L.DefendedMine() || B.bLost || InVault() ||
                (L.Tick<L.FinishTick() && (B.ShoreCargo || B.DrilledIron())) ||
                Mode.Cargo.Stock[0][0]!=IronBeforeLanding) return Fail(TEXT("Early iron transfer or mine interruption"));
            const int32 Now=L.Tick;
            auto Crossed=[&](int32 When){ return LastTick<When && Now>=When; };
            auto Cut=[&](int32 When,View Camera,const TCHAR* Label)
            {
                if (!Crossed(When)) return;
                R->SetLens(Camera);
                if (Compare ? When>=1788 : !Stay || When>=1850) Mark(Label);
            };
            auto Aim=[&](FVector From,FVector To)
            {
                R->Eye=From;
                R->Look=(To-From).Rotation();
                R->Draw();
            };
            auto Checkpoint=[&]()
            {
                R->SaveRun();
                FAquilaShipyard Saved;
                if (R->bPortFault || !Saved.Load(Mode.ShipyardDirectory())) return false;
                const auto& Ground=Saved.Battle.Landing;
                return Ground.MineSlots==2 && Ground.Tick==Now && Ground.MineTrips()==L.MineTrips() &&
                    Ground.CoverTick==L.CoverTick && Ground.CoverHP[0]==L.CoverHP[0] && Ground.CoverHP[1]==L.CoverHP[1] &&
                    Ground.StowedLoads()==L.StowedLoads() && Ground.RecallTick==L.RecallTick &&
                    Ground.Wave==L.Wave && Ground.TransportLostTick==L.TransportLostTick &&
                    Ground.TransportHP==L.TransportHP && Ground.FriendlyAlive()==L.FriendlyAlive() &&
                    Saved.Battle.DrilledIron()==B.DrilledIron();
            };
            Cut(110,View::Lander,TEXT("drop"));
            if (Walls && Now>=110 && Now<710)
            {
                if (Crossed(110)) Mark(TEXT("approach"));
                if (Crossed(230))
                {
                    if (!R->GuardCover() || L.CoverTick!=Now || !Mode.LoadCargo() ||
                        !Mode.Cargo.HasCover() || Mode.Cargo.Timber!=2 || !Checkpoint() ||
                        !R->GuardCover() || R->GroundLens!=View::Cover)
                        return Fail(TEXT("Timber cover order"));
                    Mark(TEXT("barricades"));
                }
                if (Crossed(310)) Mark(TEXT("reinforce"));
                if (Crossed(370))
                {
                    R->SetLens(View::Free);
                    Mark(TEXT("incoming"));
                }
                if (Now>=370 && Now<540)
                    Aim({8.50+.008*(Now-370),16.55,2.47},{3.50,12.44,1.02});
                if (Crossed(540))
                {
                    if (!R->GuardCover() || !R->GuardCover() || R->Watched!=0 || Mode.Cargo.Timber!=2 ||
                        !Checkpoint()) return Fail(TEXT("Inspect opposite wall"));
                    Mark(TEXT("opposite"));
                }
                LastTick=Now;
                FilmFrame();
                return false;
            }
            if (Walls && Crossed(710))
            {
                if (!Checkpoint()) return Fail(TEXT("Mine came back without barricades"));
                R->SetLens(View::Miner);
            }
            Cut(310,View::Miner,TEXT("miner"));
            Cut(404,View::Miner,TEXT("mountain"));
            Cut(471,View::Miner,TEXT("tunnel"));
            Cut(597,View::Cutter,TEXT("drill"));
            if (Crossed(623) && (!R->MineTerrain || !Checkpoint())) return Fail(TEXT("Mine replay at the seam"));
            Cut(654,View::Miner,TEXT("bin"));
            Cut(809,View::Miner,TEXT("returning"));
            Cut(948,View::Miner,TEXT("unload"));
            Cut(1010,View::Miner,TEXT("choose"));
            if (Crossed(1090) && (!L.CanRecall() || L.StowedLoads()!=1 || R->TextCount<2 ||
                !R->SendMinerBack() || R->SendMinerBack() || !Checkpoint()))
                return Fail(TEXT("Mine second trip"));
            Cut(1130,View::Free,TEXT("gate"));
            if (Now>=1130 && Now<1230)
                Aim({22.+.066*(Now-1130),-12.,11.},{65.,0.,10.});
            Cut(1230,View::Free,TEXT("guards"));
            if (Now>=1230 && Now<1390)
                Aim({-12.+.095*(Now-1230),-14.,10.},{16.,0.,4.});
            Cut(1390,View::Miner,TEXT("deeper"));
            if (Crossed(1550) && (!R->SendMinerBack() || L.MineTrips()!=3 || !Checkpoint()))
                return Fail(TEXT("Mine third trip"));
            Cut(1788,View::Miner,TEXT("second"));
            Cut(1850,View::Miner,TEXT("choice"));
            if (Crossed(1920))
            {
                if (L.StowedLoads()!=2 || !L.CanRecall() || !Checkpoint())
                    return Fail(TEXT("Mine recall window"));
                UE_LOG(LogTemp,Display,TEXT("Mine fork | tick %d | wave %d | guards %d | hull %d | iron %d | orders %d %d"),
                    Now,L.Wave,L.FriendlyAlive(),L.TransportHP,L.StowedLoads()*L.MineSlots,L.MineOrders[0],L.MineOrders[1]);
                if (!Stay)
                {
                    if (!R->RecallDropship() || !L.bRecalled || R->RecallDropship() || !Checkpoint())
                        return Fail(TEXT("Recall mine dropship"));
                    Mark(TEXT("lift"));
                }
            }
            if (Stay && Compare)
            {
                Cut(1970,View::Miner,TEXT("third"));
                Cut(2180,View::Cutter,TEXT("thirdCut"));
                Cut(2340,View::Free,TEXT("gateRush"));
                if (Now>=2340 && Now<2490)
                    Aim({21.+.046*(Now-2340),-12.,11.},{62.,0.,9.});
                Cut(2490,View::Free,TEXT("line"));
                if (Now>=2490 && Now<2620)
                    Aim({-12.+.064*(Now-2490),-14.,10.},{16.,0.,4.});
                Cut(2620,View::Miner,TEXT("lastBin"));
                Cut(2770,View::Free,TEXT("finalLift"));
                if (Now>=2770)
                {
                    const double U=FMath::Clamp((Now-2770.)/230.,0.,1.);
                    Aim({-6.-10.*U,26.+6.*U,16.+7.*U},L.Ship()+FVector(0.,0.,4.));
                }
                if (L.bTransportLost && Crossed(L.TransportLostTick))
                {
                    if (B.ShoreCargo || L.StowedLoads() || !Checkpoint()) return Fail(TEXT("Wreck kept iron"));
                    Mark(TEXT("wreck"));
                }
            }
            else if (Stay)
            {
                Cut(1970,View::Free,TEXT("wave"));
                if (Now>=1970 && Now<2090)
                    Aim({11.,-12.,10.},{48.,0.,5.});
                Cut(2090,View::Miner,TEXT("third"));
                Cut(2220,View::Free,TEXT("breach"));
                if (Now>=2220)
                {
                    const double U=FMath::Clamp((Now-2220.)/230.,0.,1.);
                    Aim({-6.-10.*U,26.+6.*U,16.+7.*U},{-46.,0.,5.});
                }
                if (L.bTransportLost && Crossed(L.TransportLostTick))
                {
                    if (B.ShoreCargo || L.StowedLoads() || !Checkpoint()) return Fail(TEXT("Wreck kept iron"));
                    Mark(TEXT("wreck"));
                }
            }
            LastTick=Now;
            if (Now==L.FinishTick())
            {
                if (Walls)
                {
                    if (!L.CoverTick || !Mode.Cargo.HasCover() || Mode.Cargo.Timber!=2 ||
                        L.CoverHP[0]+L.CoverHP[1]>=2*L.CoverMaxHP) return Fail(TEXT("No timber interception"));
                    UE_LOG(LogTemp,Display,TEXT("Mine cover | issued %d | timber %d | blocked %d | walls %d %d"),
                        L.CoverTick,Mode.Cargo.Timber,2*L.CoverMaxHP-L.CoverHP[0]-L.CoverHP[1],L.CoverHP[0],L.CoverHP[1]);
                }
                const bool Lost=Compare ? L.bTransportLost : Stay;
                MineReceipt=Lost ? 0 : Stay ? 6 : 4;
                if (L.bTransportLost!=Lost || L.bWon==Lost || B.DrilledIron()!=(Compare ? MineReceipt : ExpectedIron) ||
                    B.ShoreCargo!=(Lost ? 0 : 2) || !Checkpoint()) return Fail(TEXT("Mine defense outcome"));
                UE_LOG(LogTemp,Display,TEXT("Mine outcome | tick %d | wave %d | guards %d | hull %d | iron %d | lost %d | recall %d"),
                    Now,L.Wave,L.FriendlyAlive(),L.TransportHP,B.DrilledIron(),L.TransportLostTick,L.RecallTick);
                Survivors=L.FriendlyAlive();
                R->ToggleSurface();
                R->Draw();
                Next();
                return false;
            }
            if (Now>=(Compare ? 1788 : Stay ? 1850 : 110)) FilmFrame();
            return false;
        }
        else if (Phase==3 && Fleet)
        {
            const int32 Now=L.Tick;
            auto Crossed=[&](int32 When){ return LastTick<When && Now>=When; };
            auto Resume=[&]()
            {
                R->SaveRun();
                FAquilaShipyard Saved;
                if (R->bPortFault || !Saved.Load(Mode.ShipyardDirectory())) return false;
                const auto& Copy=Saved.Battle.Landing;
                if (!Copy.Fleet() || Copy.Tick!=Now || B.FreeSlots()!=Saved.Battle.FreeSlots() ||
                    Saved.Battle.HarvestedTimber()!=B.HarvestedTimber()) return false;
                for (int32 I=0;I<2;++I)
                    if (Copy.Lift(I).RecallTick!=L.Lift(I).RecallTick || Copy.Lift(I).TransportHP!=L.Lift(I).TransportHP ||
                        Copy.StowedLoads(I)!=L.StowedLoads(I) || Copy.LiftEnd(I)!=L.LiftEnd(I)) return false;
                return true;
            };
            if (ShowPickup && Crossed(1960))
            {
                R->ToggleSurface();
                R->Draw();
            }
            if (!Y.bActive || R->bGround==(ShowPickup && Now>=1960) || !L.Fleet() || B.bLost || L.bTransportLost || L.Wing.bTransportLost ||
                InVault() || Mode.Cargo.Timber || B.ShoreCargo!=(Now<1360 ? 0 : Now<L.FinishTick() ? 1 : 3))
                return Fail(TEXT("Two ship cargo timing or transport lost"));
            if (Crossed(110)) Mark(TEXT("fleet"));
            if (Crossed(246)) Mark(TEXT("guards"));
            if (Crossed(310)) Mark(TEXT("ramps"));
            if (Crossed(400)) { Mark(TEXT("trail")); R->SetLens(View::Free); }
            if (Now>=400 && Now<540)
            {
                const double Out=FMath::SmoothStep(400.,539.,double(Now));
                R->Eye=FVector(33.-28.*Out,-27.,77.-13.*Out);
                R->Look=(FVector(-24.,-35.-20.*Out,2.)-R->Eye).Rotation();
                R->Draw();
            }
            if (Crossed(540))
            {
                if (!R->FollowFleet() || R->ForestSide!=0) return Fail(TEXT("Blue forest camera"));
                Mark(TEXT("cut"));
            }
            if (Crossed(673))
            {
                if (!R->FollowFleet() || R->ForestSide!=1) return Fail(TEXT("Gold forest camera"));
                Mark(TEXT("gold"));
            }
            if (Crossed(849)) { R->SetLens(View::Lander); Mark(TEXT("returning")); }
            if (Crossed(950)) { R->SetLens(View::Miner); Mark(TEXT("load")); }
            if (Crossed(1080))
            {
                if (!L.CanRecall(0) || !L.CanRecall(1) || L.StowedLoads()!=1 || L.StowedLoads(1)!=1 ||
                    R->TextCount<6 || !Resume()) return Fail(TEXT("Two live pickup orders"));
                if (!ShowPickup) R->SetLens(View::Lander);
                Mark(TEXT("decision"));
            }
            if (Crossed(1170))
            {
                if (Now!=1170 || !R->RecallDropship(0) || R->RecallDropship(0) || !L.CanRecall(1) ||
                    L.Wing.bRecalled || !Resume()) return Fail(TEXT("Independent Blue lift"));
                if (ShowPickup)
                {
                    if (R->ForestSide!=1 || R->GroundLens!=View::Miner) return Fail(TEXT("Lost Gold while recalling Blue"));
                    R->Draw();
                    UE_LOG(LogTemp,Display,TEXT("Pickup | Following Gold | Blue %s | Gold %s | orbit %d"),
                        *L.PickupMessage(),*L.PickupMessage(1),B.HarvestedTimber());
                }
                Mark(TEXT("lift"));
            }
            // Stay on Gold for the reply. Then choose Blue's camera for boarding.
            if (ShowPickup && Crossed(1181))
            {
                if (!R->FollowFleet() || R->ForestSide!=0) return Fail(TEXT("Inspect Blue ramp"));
                R->Draw();
            }
            if (ShowPickup && (Crossed(1221) || Crossed(2076)))
                UE_LOG(LogTemp,Display,TEXT("Pickup | %d | Blue %s | Gold %s | orbit %d"),
                    Now,*L.PickupMessage(),*L.PickupMessage(1),B.HarvestedTimber());
            if (Crossed(1360))
            {
                if (B.HarvestedTimber()!=4 || L.LiftRecovered(1) || !L.LiftRecovered(0) || !Resume() ||
                    !R->FollowFleet() || R->ForestSide!=1) return Fail(TEXT("Blue cargo while Gold works"));
                Mark(TEXT("orbit"));
                UE_LOG(LogTemp,Display,TEXT("Forest fleet | Blue 4 in orbit | Gold active | wave %d | reloaded"),L.Wave);
            }
            if (Crossed(1540)) { R->SetLens(View::Field); Mark(TEXT("road")); }
            if (Crossed(1790)) { R->SetLens(View::Miner); Mark(TEXT("second")); }
            if (Crossed(1980))
            {
                if (L.CanRecall() || !L.CanRecall(1) || L.StowedLoads(1)!=2) return Fail(TEXT("Gold decision"));
                Mark(TEXT("lastCall"));
            }
            if (Crossed(2025))
            {
                if (!R->RecallDropship(1) || R->RecallDropship(1) || !Resume()) return Fail(TEXT("Independent Gold lift"));
                if (ShowPickup)
                {
                    R->Draw();
                    UE_LOG(LogTemp,Display,TEXT("Pickup | From orbit | Blue %s | Gold %s | orbit %d"),
                        *L.PickupMessage(),*L.PickupMessage(1),B.HarvestedTimber());
                }
                Mark(TEXT("secondLift"));
            }
            LastTick=Now;
            if (Now==L.FinishTick())
            {
                if (!L.bWon || !L.LiftRecovered(1) || B.HarvestedTimber()!=ExpectedLogs || !Resume())
                    return Fail(TEXT("Both crews back"));
                Survivors=L.FriendlyAlive();
                UE_LOG(LogTemp,Display,TEXT("Forest fleet | Blue 4 Gold 8 | %d logs | wave %d | %d guards | hulls %d %d"),
                    B.HarvestedTimber(),L.Wave,Survivors,L.TransportHP,L.Wing.TransportHP);
                if (R->bGround) R->ToggleSurface();
                R->Draw();
                Next();
                return false;
            }
            if (Now>=110) FilmFrame();
            return false;
        }
        else if (Phase==3 && Crew)
        {
            if (!Y.bActive || !R->bGround || !L.Convoy() || L.Harvesters!=3 || L.bTransportLost ||
                InVault() || (L.Tick<L.FinishTick() && (B.ShoreCargo || B.HarvestedTimber())))
                return Fail(TEXT("Crew landing or cargo"));
            const int32 Now=L.Tick;
            auto Crossed=[&](int32 When){return LastTick<When && Now>=When;};
            if (!Take && Now>=120) Mark(TEXT("arrival"));
            if (Crossed(310)) Mark(TEXT("ramps"));
            if (Crossed(468)) Mark(TEXT("cut"));
            if (Crossed(950)) Mark(TEXT("load"));
            if (Crossed(1090))
            {
                if (!L.CanRecall() || L.StowedLoads()!=1 || R->TextCount<2) return Fail(TEXT("Crew decision"));
                Mark(TEXT("decision"));
            }
            if (Crossed(1170))
            {
                if (!R->RecallDropship() || R->RecallDropship() || !L.bRecalled)
                    return Fail(TEXT("Recall from the landing"));
                FAquilaShipyard Saved;
                if (!Saved.Load(Mode.ShipyardDirectory()) || Saved.Battle.Landing.RecallTick!=Now ||
                    Saved.Battle.Landing.TransportHP!=L.TransportHP || Saved.Battle.Landing.Harvesters!=3 ||
                    Saved.Battle.HarvestedTimber()) return Fail(TEXT("Recall did not survive reload"));
                Mark(TEXT("lift"));
            }
            LastTick=Now;
            if (Now==L.FinishTick())
            {
                if (!L.bRecalled || !L.bWon || B.ShoreCargo!=1 || B.HarvestedTimber()!=6 || L.Wave<2)
                    return Fail(TEXT("Larger crew pickup failed"));
                Survivors=L.FriendlyAlive();
                UE_LOG(LogTemp,Display,TEXT("Crew recovered | 3 harvesters | 6 logs | wave %d | hull %d | recalled %d"),
                    L.Wave,L.TransportHP,L.RecallTick);
                R->ToggleSurface();
                R->Draw();
                Next();
                return false;
            }
            if (Now>=120) FilmFrame();
            return false;
        }
        else if (Phase==3)
        {
            if (!R->bGround || !Y.bActive || InVault() || (L.Tick<L.FinishTick() && B.ShoreCargo))
                return Fail(TEXT("Lost surface or early reward"));
            auto Cut=[&](int32 Tick,View Camera,const TCHAR* Label)
            {
                if (LastTick<Tick && Tick<=L.Tick) { R->SetLens(Camera); Chapter=Label; }
            };
            Cut(1,View::Lander,TEXT("drop"));
            Cut(212,View::Lander,TEXT("ramp"));
            Cut(249,View::Chase,TEXT("chase"));
            if (Forest)
            {
                if (!B.bLogging || L.TimberLoads!=3 || B.FreeSlots()<0 || B.bDrilling || L.bSecondRun || Mode.Cargo.Timber || Mode.Cargo.Units(0) ||
                    (L.Tick<L.FinishTick() && B.HarvestedTimber()))
                    return Fail(TEXT("Wrong worker or early timber"));
                Cut(311,View::Miner,TEXT("forester"));
                Cut(364,View::Miner,TEXT("turn"));
                Cut(407,View::Miner,TEXT("grove"));
                Cut(455,View::Miner,TEXT("clearing"));
                if (LastTick<515 && L.Tick>=515)
                {
                    const FVector From=R->Eye;
                    if (!R->ForestTerrain || !R->FollowForester() || R->GroundLens!=View::Cutter ||
                        From.Equals(R->Eye,.001)) return Fail(TEXT("Saw camera"));
                    Chapter=TEXT("saw");
                }
                Cut(560,View::Miner,TEXT("fall"));
                if (LastTick<590 && L.Tick>=590)
                {
                    R->SaveRun();
                    FAquilaShipyard Saved;
                    if (!Saved.Load(Mode.ShipyardDirectory()) || Saved.Battle.Landing.Tick!=L.Tick ||
                        !Saved.Battle.bLogging || Saved.Battle.bDrilling || Saved.Battle.HarvestedTimber() ||
                        Saved.Battle.DrilledIron() || Saved.Battle.ShoreCargo)
                        return Fail(TEXT("Falling tree checkpoint"));
                }
                Cut(626,View::Miner,TEXT("trim"));
                Cut(672,View::Miner,TEXT("grip"));
                if (LastTick<710 && L.Tick>=710 && R->SendMinerBack()) return Fail(TEXT("Second load in forest"));
                Cut(729,View::Miner,TEXT("stack"));
                Cut(790,View::Miner,TEXT("haul"));
                if (LastTick<809 && L.Tick>=809)
                {
                    if (!R->FollowForester() || R->GroundLens!=View::Cutter) return Fail(TEXT("Timber rack camera"));
                    Chapter=TEXT("rack");
                }
                Cut(859,View::Miner,TEXT("trail"));
                if (LastTick<870 && L.Tick>=870)
                {
                    const FVector From=R->Eye;
                    R->ToggleSurface();
                    R->ToggleSurface();
                    if (!R->FollowForester() || R->GroundLens!=View::Miner || !From.Equals(R->Eye,.001))
                        return Fail(TEXT("Forester reconnect"));
                }
                Cut(918,View::Miner,TEXT("board"));
                Cut(981,View::Miner,TEXT("unload"));
                Cut(1090,View::Miner,TEXT("stowed"));
                Cut(1180,View::Field,TEXT("guardRoad"));
                Cut(Cycle+341,View::Miner,TEXT("outAgain"));
                Cut(Cycle+450,View::Miner,TEXT("deepTrail"));
                Cut(Cycle+560,View::Miner,TEXT("nextTree"));
                Cut(Cycle+690,View::Cutter,TEXT("nextLogs"));
                Cut(Cycle+790,View::Miner,TEXT("nextHaul"));
                Cut(Cycle+978,View::Miner,TEXT("nextUnload"));
                Cut(Cycle+1090,View::Miner,TEXT("fourLogs"));
                Cut(2*Cycle+318,View::Miner,TEXT("lastRun"));
                Cut(2*Cycle+462,View::Miner,TEXT("farGrove"));
                Cut(2*Cycle+560,View::Miner,TEXT("lastTree"));
                Cut(2*Cycle+790,View::Miner,TEXT("lastHaul"));
                Cut(2*Cycle+981,View::Miner,TEXT("lastUnload"));
                Cut(2*Cycle+1090,View::Miner,TEXT("fullRack"));
                Cut(2*Cycle+1135,View::Lander,TEXT("lift"));
                for (int32 Check : {1020,Cycle+560,Cycle+1060,2*Cycle+1040})
                {
                    if (LastTick>=Check || L.Tick<Check) continue;
                    R->SaveRun();
                    FAquilaShipyard Saved;
                    const auto& Raid=Saved.Battle;
                    if (!Saved.Load(Mode.ShipyardDirectory()) || !Raid.bLogging || Raid.Landing.Tick!=L.Tick ||
                        Raid.Landing.TimberLoads!=3 || Raid.Landing.PickupTick()!=L.PickupTick() ||
                        Raid.Landing.FriendlyAlive()!=L.FriendlyAlive() || Raid.FreeSlots()!=B.FreeSlots() ||
                        Raid.ShoreCargo || Raid.HarvestedTimber() || L.Ramp()!=1. || L.Ship().Z!=0.)
                        return Fail(TEXT("Logging return checkpoint"));
                    UE_LOG(LogTemp,Display,TEXT("Timber replay | %d | 3 reserved | no early payout"),Check);
                }
            }
            else if (Drill)
            {
                if (!B.bDrilling || Mode.Cargo.Stock[0][0] || (L.Tick<L.FinishTick() && B.DrilledIron()))
                    return Fail(TEXT("Iron changed before successful return"));
                Cut(303,View::Miner,TEXT("miner"));
                Cut(375,View::Miner,TEXT("turn"));
                Cut(420,View::Miner,TEXT("portal"));
                Cut(471,View::Miner,TEXT("enter"));
                Cut(515,View::Miner,TEXT("tunnel"));
                Cut(559,View::Miner,TEXT("face"));
                Cut(603,View::Miner,TEXT("cut"));
                if (LastTick<623 && L.Tick>=623)
                {
                    R->SaveRun();
                    FAquilaShipyard Saved;
                    if (!Saved.Load(Mode.ShipyardDirectory()) || Saved.Battle.Landing.Tick!=L.Tick ||
                        !Saved.Battle.bDrilling || Saved.Battle.DrilledIron() || !R->FollowMiner() ||
                        R->GroundLens!=View::Cutter || !R->MineTerrain) return Fail(TEXT("Underground checkpoint"));
                    Chapter=TEXT("optic");
                }
                Cut(662,View::Miner,TEXT("bin"));
                if (Second)
                {
                    Cut(694,View::Miner,TEXT("commit"));
                    if (LastTick<800 && L.Tick>=800)
                    {
                        const int32 Stores=B.Fit.Gear[0];
                        if (!R->SendMinerBack() || L.MineTrips()!=2 || R->SendMinerBack() ||
                            B.Fit.Gear[0]!=Stores) return Fail(TEXT("Second load order"));
                    }
                }
                Cut(729,View::Miner,TEXT("back"));
                Cut(749,View::Cutter,TEXT("rear"));
                Cut(791,View::Miner,TEXT("loaded"));
                Cut(821,View::Miner,TEXT("out"));
                Cut(850,View::Miner,TEXT("daylight"));
                Cut(916,View::Miner,TEXT("returning"));
                if (Second)
                {
                    if (LastTick<1040 && L.Tick>=1040)
                    {
                        if (L.Units.Num()!=16 || !L.EnemyAlive()) return Fail(TEXT("No counterattack"));
                        R->Watched=2;
                    }
                    Cut(1040,View::Chase,TEXT("counter"));
                    if (LastTick<1061 && L.Tick>=1061) R->Watched=3;
                    Cut(1061,View::Chase,TEXT("guard"));
                    if (LastTick<1090 && L.Tick>=1090)
                    {
                        R->SaveRun();
                        FAquilaShipyard Saved;
                        if (!Saved.Load(Mode.ShipyardDirectory()) || Saved.Battle.Landing.MineTrips()!=2 ||
                            Saved.Battle.Landing.Tick!=L.Tick || Saved.Battle.Landing.Units.Num()!=16 ||
                            Saved.Battle.Landing.EnemyAlive()!=L.EnemyAlive() || Saved.Battle.DrilledIron())
                            return Fail(TEXT("Counterattack checkpoint"));
                    }
                    if (LastTick<1137 && L.Tick>=1137)
                    {
                        if (!R->FollowMiner() || R->GroundLens!=View::Miner) return Fail(TEXT("Find miner during second load"));
                        Chapter=TEXT("again");
                    }
                    Cut(1370,View::Miner,TEXT("secondface"));
                    Cut(1447,View::Cutter,TEXT("secondcut"));
                    Cut(1500,View::Miner,TEXT("secondbin"));
                    Cut(1570,View::Miner,TEXT("secondback"));
                    Cut(1631,View::Miner,TEXT("secondout"));
                    Cut(1810,View::Miner,TEXT("board"));
                    Cut(1970,View::Lander,TEXT("lift"));
                }
                else Cut(1130,View::Lander,TEXT("lift"));
                if (LastTick<808 && L.Tick>=808)
                {
                    const FVector From=R->Eye;
                    R->ToggleSurface();
                    R->ToggleSurface();
                    if (!R->FollowMiner() || !From.Equals(R->Eye,.001)) return Fail(TEXT("Miner reconnect"));
                }
            }
            else
            {
                // Follow the assigned air escort as it clears the ramp, then the siege gun.
                Cut(303,View::Free,TEXT("field"));
                Cut(392,View::Free,TEXT("sensor"));
                Cut(459,View::Free,TEXT("mine"));
                Cut(541,View::Free,TEXT("city"));
                Cut(650,View::Free,TEXT("flight"));
                if (R->GroundLens==View::Free && L.Tick<892)
                {
                    const auto& Gun=L.Units[2];
                    const auto& Striker=L.Units[3];
                    auto See=[&](FVector Eye,FVector Aim)
                    {
                        R->Eye=Eye;
                        R->Look=(Aim-Eye).Rotation();
                    };
                    if (L.Tick<392)
                    {
                        const double A=FMath::SmoothStep(303.,392.,double(L.Tick));
                        See(Striker.At+FVector(9.-18.*A,14.,4.+2.*A),Striker.At+FVector(.5,0.,3.9));
                    }
                    else if (L.Tick<459)
                    {
                        See(Gun.At+FVector(-12.,-9.,11.),Gun.At+FVector(16.,9.,5.6));
                    }
                    else if (L.Tick<512)
                    {
                        See(Striker.At+FVector(-9.+.12*(L.Tick-459),13.,6.),Striker.At+FVector(1.,0.,4.));
                    }
                    else if (L.Tick<650)
                    {
                        const double A=FMath::SmoothStep(512.,626.,double(L.Tick));
                        See(Gun.At+FVector(-7.-7.*A,-4.-10.*A,6.6),Gun.At+FVector(0.,0.,5.2));
                    }
                    else
                    {
                        if (Chapter) See({-13.,-24.,14.},{9.,1.,7.});
                        const FVector From=R->Eye;
                        R->FlySurface({.026,.123,.028},-.22,-.077,0.);
                        if (From.Equals(R->Eye)) return Fail(TEXT("Free flight stalled"));
                    }
                }
                if (LastTick<380 && L.Tick>=380)
                {
                    if (L.Units[2].Flight || !L.Units[2].bSiege || L.Units[3].Flight<.99 ||
                        L.Units[3].At.Z<7. || !L.Orders.IsEmpty()) return Fail(TEXT("Wrong roles after descent"));
                    UE_LOG(LogTemp,Display,TEXT("Opening verified | 8 m siege | 6.2 m flying | one pack"));
                }
                if (!Film && LastTick<912 && L.Tick>=912)
                {
                    // Force a fallen selection and require a live guard instead.
                    const int32 Fallen=0;
                    R->Watched=Fallen;
                    {
                        // Simulate loss for one lens update only on a no-loss run.
                        TGuardValue<int32> DropFeed(L.Units[Fallen].HP,0);
                        R->SetLens(View::Sensor);
                    }
                    if (R->Watched==Fallen || L.Units[R->Watched].bEnemy || !L.Units[R->Watched].HP)
                        return Fail(TEXT("Lost guard fallback"));
                    R->SetLens(View::Chase);
                    const FVector From=R->Eye;
                    R->FlySurface(FVector::ZeroVector,62.,-14.,2.);
                    R->UpdateLens();
                    if (From.Equals(R->Eye)) return Fail(TEXT("Chase orbit and zoom"));
                    const int32 Before=L.Tick;
                    R->ToggleSurface();
                    R->ToggleSurface();
                    if (L.Tick!=Before || !R->bGround) return Fail(TEXT("Orbit round trip"));
                }
                Cut(892,View::Lander,TEXT("lift"));
            }
            if (!Forest && !Drill && L.PickupTick()>=1060)
            {
                for (int32 I=0;I<2;++I)
                    if (!(L.Shipment(I)-L.Ship()).Equals(FVector(-3.,I ? 2. : -2.,1.35),.001))
                        return Fail(TEXT("Skimmer left the cargo bay"));
            }
            LastTick=L.Tick;
            if (L.Tick==L.FinishTick())
            {
                UE_LOG(LogTemp,Display,TEXT("Pickup | guards %d foes %d | wave %d threats %d | cargo %d iron %d"),
                    L.FriendlyAlive(),L.EnemyAlive(),B.Wave,B.Threats(),B.ShoreCargo,B.DrilledIron());
                if (!L.bWon || B.ShoreCargo!=(Forest ? 3 : 2) || (!Drill && L.EnemyAlive()) || B.Wave!=1 || B.Threats() ||
                    B.DrilledIron()!=ExpectedIron || B.HarvestedTimber()!=(Forest ? 6 : 0))
                    return Fail(TEXT("Ground pickup and orbital wave"));
                Survivors=L.FriendlyAlive();
                R->ToggleSurface();
                R->Draw();
                if (R->bGround || !ReadSeal(*R,A::SendGuards)) return Fail(TEXT("Return to orbit"));
                Chapter=TEXT("return");
                Next();
            }
        }
        else if (Phase==4 && ShowPickup && N<54) FilmFrame();
        else if (Phase==4 && N>=54)
        {
            R->ResetInspection();
            R->Focus=INDEX_NONE;
            R->Draw();
            Boxes=B.Landed;
            if (Forest)
            {
                R->SaveRun();
                FAquilaShipyard Saved;
                if (!Saved.Load(Mode.ShipyardDirectory()) || Saved.Battle.HarvestedTimber()!=ExpectedLogs ||
                    Saved.Battle.DrilledIron() || Saved.Battle.Landed!=Boxes || Mode.Cargo.Timber)
                    return Fail(TEXT("Timber still exposed in orbit"));
            }
            if (!Order(A::Extract) || B.EscapeLeft<=0.f || InVault()) return Fail(TEXT("Jump from the mine"));
            Chapter=TEXT("jump");
            Next();
        }
        else if (Phase==5 && !Y.bActive)
        {
            if (InVault()!=Boxes || R->Plane!=A::Berth || R->bGround) return Fail(TEXT("Guard payout"));
            if (Forest)
            {
                if (Mode.Cargo.Timber || Mode.Cargo.SealedTimber(1)!=ExpectedLogs || Mode.Cargo.Units(0) ||
                    !R->Outcome.Contains(FString::Printf(TEXT("%d logs sealed"),ExpectedLogs)) || !Mode.LoadCargo() ||
                    Mode.Cargo.Timber || Mode.Cargo.SealedTimber(1)!=ExpectedLogs || Mode.Cargo.Units(0) ||
                    InVault()!=Boxes || Y.DeliveryId.IsValid())
                    return Fail(TEXT("Timber receipt after reload"));
                if (Fleet)
                {
                    UE_LOG(LogTemp,Display,TEXT("Forest fleet | 12 sealed | 0 iron | port reload"));
                }
                else if (Crew)
                {
                    UE_LOG(LogTemp,Display,TEXT("Timber delivered | 6 timber | 0 iron | guard crates 1 | forest reload | crew recall"));
                }
                else
                {
                    UE_LOG(LogTemp,Display,TEXT("Timber delivered | 6 timber | 0 iron | guard crates 3 | forest reload | forester reconnect"));
                }
            }
            if (Drill)
            {
                if (Mode.Cargo.Stock[0][0]!=IronBeforeLanding+ExpectedIron || !Mode.LoadCargo() ||
                    Mode.Cargo.Stock[0][0]!=IronBeforeLanding+ExpectedIron ||
                    (Walls && (!Mode.Cargo.HasCover() || Mode.Cargo.Timber!=2)) ||
                    InVault()!=Boxes || Y.DeliveryId.IsValid()) return Fail(TEXT("Mine receipt after reload"));
                if (Watch)
                {
                    UE_LOG(LogTemp,Display,TEXT("Mine delivered | %d iron | %d crates | reloaded"),ExpectedIron,Boxes);
                }
                else if (Second)
                {
                    UE_LOG(LogTemp,Display,TEXT("Iron delivered | 4 iron | second load | counterattack reload | guard crates 2"));
                }
                else
                {
                    UE_LOG(LogTemp,Display,TEXT("Iron delivered | 2 iron | underground reload | guard crates 2 | miner reconnect"));
                }
            }
            Chapter=TEXT("home");
            Next();
        }
        else if (Phase==6 && N>=60)
        {
            UE_LOG(LogTemp,Display,TEXT("Landing verified | %d frames | %d crates | %d guards"),Watch || Crew ? Take : LandFrames,Boxes,Survivors);
            if (Forest)
            {
                if (!ViewPort(A::Navigation) || !Order(A::Menu) || Pawn.bCharting)
                    return Fail(TEXT("Return from forest to dispatch"));
                Phase=10;
                CueFrame=0;
                Wait=12;
                return false;
            }
            return true;
        }
        if (Watch || Crew)
        {
            if (Phase==6)
            {
                if (Chapter) Mark(TEXT("home"));
                FilmFrame();
            }
            return false;
        }
        if (Chapter) UE_LOG(LogTemp,Display,TEXT("Landing mark | %s | %d"),Chapter,LandFrames);
        if (Film || Chapter)
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Land%04d.png"),LandFrames++),true,false);
        return false;
    }
