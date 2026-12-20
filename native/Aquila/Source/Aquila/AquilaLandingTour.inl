    // Windows development capture. Exercise live expedition orders, surface
    // followers and the free flight integrator without synthesizing input.
    int32 LandFrames=0,LastTick=0,Survivors=0;
    bool ReviewGround()
    {
        using View=A::EGroundLens;
        if (++Frames>2600 || Mode.bCargoFault) return Fail(TEXT("Landing deadline or cargo fault"));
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
        const TCHAR* Chapter=nullptr;
        const int32 N=CueFrame++;
        if (Phase==1)
        {
            R->DockAt(TourGalaxy,TourStar,1);
            R->Draw();
            if (!Order(A::FoundBase) || !ViewPort(A::Outfitting) || !Order(A::Launch))
                return Fail(TEXT("Salt Reach launch"));
            Next();
            return false;
        }
        if (Phase==2)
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
                if (!Order(A::SendGuards) || !R->bGround || L.Tick!=1 || Packs!=B.Fit.Gear[0]+1)
                    return Fail(TEXT("Landing order"));
                Next();
                return false;
            }
        }
        else if (Phase==3)
        {
            if (!R->bGround || !Y.bActive || InVault() || (L.Tick<L.End && B.ShoreCargo))
                return Fail(TEXT("Lost surface or early reward"));
            auto Cut=[&](int32 Tick,View Camera,const TCHAR* Label)
            {
                if (LastTick<Tick && Tick<=L.Tick) { R->SetLens(Camera); Chapter=Label; }
            };
            Cut(1,View::Lander,TEXT("drop"));
            Cut(212,View::Lander,TEXT("ramp"));
            Cut(249,View::Chase,TEXT("chase"));
            // The same live raid, filmed from the drop, the back of the
            // artillery walker, the impact, the duel and the unfolding wings.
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
                    See(Gun.At+FVector(9.-20.*A,-13.,3.+5.*A),Gun.At+FVector(1.,1.,4.8));
                }
                else if (L.Tick<459)
                {
                    See(Gun.At+FVector(-12.,-9.,11.),Gun.At+FVector(16.,9.,5.6));
                }
                else if (L.Tick<512)
                {
                    const FVector Center=(Striker.At+L.Units[10].At)*.5+FVector(0.,0.,3.15);
                    See(Center+FVector(-3.+.075*(L.Tick-459),-12.8,1.88),Center);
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
            if (L.Tick>=1060)
            {
                for (int32 I=0;I<2;++I)
                    if (!(L.Shipment(I)-L.Ship()).Equals(FVector(-3.,I ? 2. : -2.,1.35),.001))
                        return Fail(TEXT("Skimmer left the cargo bay"));
            }
            LastTick=L.Tick;
            if (L.Tick==L.End)
            {
                if (!L.bWon || B.ShoreCargo!=2 || L.EnemyAlive() || B.Wave!=1 || B.Threats())
                    return Fail(TEXT("Mine and orbital wave"));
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
            if (!Order(A::Extract) || B.EscapeLeft<=0.f || InVault()) return Fail(TEXT("Jump from the mine"));
            Chapter=TEXT("jump");
            Next();
        }
        else if (Phase==5 && !Y.bActive)
        {
            if (InVault()!=Boxes || R->Plane!=A::Berth || R->bGround) return Fail(TEXT("Guard payout"));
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
