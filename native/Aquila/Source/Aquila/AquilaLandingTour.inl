    // Windows development capture. Exercise live expedition orders, surface
    // followers and the free flight integrator without synthesizing input.
    int32 LandFrames=0,LastTick=0,Survivors=0;
    bool ReviewGround()
    {
        using View=A::EGroundLens;
        const bool Second=FParse::Param(FCommandLine::Get(),TEXT("AquilaSecondRun"));
        if (++Frames>2600+(Second ? FAquilaLanding::Extra : 0) || Mode.bCargoFault) return Fail(TEXT("Landing deadline or cargo fault"));
        if (Wait>0) { --Wait; return false; }
        if (!Phase)
        {
            if (!Mode.LoadCargo() || InVault() || !DispatchRay(A::Expedition)) return Fail(TEXT("Fresh expedition"));
            Next();
            return false;
        }
        A* R=Pawn.Atlas.Get();
        if (!R || R->bPortFault) return Fail(TEXT("Chart or port fault"));
        if (R->Warp>0.f || !R->ChartReady()) return false;
        auto& Y=R->Yard;
        auto& B=Y.Battle;
        auto& L=B.Landing;
        const bool Film=FParse::Param(FCommandLine::Get(),TEXT("AquilaLandingFilm"));
        const bool Drill=FParse::Param(FCommandLine::Get(),TEXT("AquilaIronMine"));
        const bool Forest=FParse::Param(FCommandLine::Get(),TEXT("AquilaForest"));
        if (Forest && (Drill || Second)) return Fail(TEXT("Choose one surface worker"));
        const int32 ExpectedIron=Second ? 4 : Drill ? 2 : 0;
        const TCHAR* Chapter=nullptr;
        const int32 N=CueFrame++;
        if (Phase==1)
        {
            using Job=EAquilaWalkerOrder;
            if (!N)
            {
                R->DockAt(TourGalaxy,TourStar,1);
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
            if (!Y.bActive || R->Plane!=A::Raid || !B.World.HasColony() || B.World.Danger!=1)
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
                if (Drill && (!R->FollowMiner() || !B.bDrilling || B.DrilledIron() ||
                    R->GroundLens!=View::Miner || B.Fit.Gear[0]!=Packs-1)) return Fail(TEXT("Drill dispatch"));
                if (Forest && (!R->FollowForester() || R->FollowMiner() || !B.bLogging || B.bDrilling ||
                    R->GroundLens!=View::Miner || B.Fit.Gear[0]!=Packs-1)) return Fail(TEXT("Forester dispatch"));
                Next();
                return false;
            }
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
                if (!B.bLogging || B.bDrilling || L.bSecondRun || Mode.Cargo.Timber || Mode.Cargo.Units(0) ||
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
                Cut(961,View::Lander,TEXT("lift"));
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
                        if (!R->SendMinerBack() || !L.bSecondRun || R->SendMinerBack() ||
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
                    if (LastTick<969 && L.Tick>=969)
                    {
                        if (L.Units.Num()!=16 || !L.EnemyAlive()) return Fail(TEXT("No counterattack"));
                        R->Watched=2;
                    }
                    Cut(969,View::Chase,TEXT("counter"));
                    if (LastTick<1061 && L.Tick>=1061) R->Watched=3;
                    Cut(1061,View::Chase,TEXT("guard"));
                    if (LastTick<1090 && L.Tick>=1090)
                    {
                        R->SaveRun();
                        FAquilaShipyard Saved;
                        if (!Saved.Load(Mode.ShipyardDirectory()) || !Saved.Battle.Landing.bSecondRun ||
                            Saved.Battle.Landing.Tick!=L.Tick || Saved.Battle.Landing.Units.Num()!=16 ||
                            Saved.Battle.Landing.EnemyAlive()!=L.EnemyAlive() || Saved.Battle.DrilledIron())
                            return Fail(TEXT("Counterattack checkpoint"));
                    }
                    if (LastTick<1137 && L.Tick>=1137)
                    {
                        if (!R->FollowMiner() || R->GroundLens!=View::Miner) return Fail(TEXT("Find miner during second load"));
                        Chapter=TEXT("again");
                    }
                    Cut(1250,View::Miner,TEXT("secondface"));
                    Cut(1327,View::Cutter,TEXT("secondcut"));
                    Cut(1380,View::Miner,TEXT("secondbin"));
                    Cut(1450,View::Miner,TEXT("secondback"));
                    Cut(1511,View::Miner,TEXT("secondout"));
                    Cut(1610,View::Miner,TEXT("board"));
                    Cut(1681,View::Lander,TEXT("lift"));
                }
                else Cut(961,View::Lander,TEXT("lift"));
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
            if (L.PickupTick()>=1060)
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
                if (!L.bWon || B.ShoreCargo!=2 || L.EnemyAlive() || B.Wave!=1 || B.Threats() ||
                    B.DrilledIron()!=ExpectedIron || B.HarvestedTimber()!=(Forest ? 2 : 0))
                    return Fail(TEXT("Ground pickup and orbital wave"));
                Survivors=L.FriendlyAlive();
                R->ToggleSurface();
                R->Draw();
                if (R->bGround || !ReadSeal(*R,A::SendGuards)) return Fail(TEXT("Return to orbit"));
                Chapter=TEXT("return");
                Next();
            }
        }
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
                if (!Saved.Load(Mode.ShipyardDirectory()) || Saved.Battle.HarvestedTimber()!=2 ||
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
                if (Mode.Cargo.Timber!=2 || Mode.Cargo.Units(0) || !Mode.LoadCargo() ||
                    Mode.Cargo.Timber!=2 || Mode.Cargo.Units(0) || InVault()!=Boxes || Y.DeliveryId.IsValid())
                    return Fail(TEXT("Timber receipt after reload"));
                UE_LOG(LogTemp,Display,TEXT("Timber delivered | 2 timber | 0 iron | guard crates 2 | forest reload | forester reconnect"));
            }
            if (Drill)
            {
                if (Mode.Cargo.Stock[0][0]!=ExpectedIron || !Mode.LoadCargo() || Mode.Cargo.Stock[0][0]!=ExpectedIron ||
                    InVault()!=Boxes || Y.DeliveryId.IsValid()) return Fail(TEXT("Mine receipt after reload"));
                if (Second)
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
            UE_LOG(LogTemp,Display,TEXT("Landing verified | %d frames | %d crates | %d guards"),LandFrames,Boxes,Survivors);
            return true;
        }
        if (Chapter) UE_LOG(LogTemp,Display,TEXT("Landing mark | %s | %d"),Chapter,LandFrames);
        if (Film || Chapter)
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Land%04d.png"),LandFrames++),true,false);
        return false;
    }
