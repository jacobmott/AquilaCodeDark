    int32 IslandBeat=0,DeepBeat=0;
    bool IslandTrip(A& Map,const TCHAR*& Chapter,bool Observatory)
    {
        using Trip=A::EPassage;
        const double S=Map.ShoreTime;
        if (!Map.Yard.FerryOpen(Map.Yard.Battle.World) || Map.bFirstCrossing || !Map.ChannelAudio) return false;
        if (!IslandBeat && S>8.6)
        {
            if (!Map.Shuttle().Equals(FVector(47.,-58.,1.52),.01) || !Map.ChannelAudio->IsPlaying()) return false;
            Chapter=TEXT("landing");
        }
        else if (IslandBeat==1 && S>10.3)
        {
            if (!Map.RideFerry() || Map.Passage!=Trip::Waiting) return false;
            Chapter=TEXT("ticket");
        }
        else if (IslandBeat==2 && S>13.2)
        {
            if (Map.Passage!=Trip::Outbound || Map.RideFerry() || Map.SignalFerry()) return false;
            Chapter=TEXT("board");
        }
        else if (IslandBeat==3 && S>18.1) Chapter=TEXT("channel");
        else if (IslandBeat==4 && S>23.5) Chapter=TEXT("islands");
        else if (IslandBeat>=5 && IslandBeat<=11)
        {
            if (Map.Passage!=Trip::Exploring) return S<30.;
            if (Map.FerryTime!=AquilaFerry::Period || !Map.ChannelAudio->IsPlaying()) return false;
            const double T=Map.DockTime;
            if (IslandBeat==5)
            {
                if (Map.RideFerry() || Map.Chimes || Map.ToggleObservatory()) return false;
                Chapter=TEXT("berth");
            }
            else if (IslandBeat==6 && T>2.4)
            {
                const auto Before=Map.Eye;
                Map.ShoreView=A::EShoreView::Free;
                Map.FlySurface({2.,0.,.5},2.,0.,0.);
                Map.ShoreCamera();
                if (Map.Eye.Equals(Before)) return false;
                Chapter=TEXT("jetty");
            }
            else if (IslandBeat==7 && T>5.6)
            {
                Map.VisitLookout(2);
                if (Map.Chimes!=1 || Map.ToggleObservatory()) return false;
                Chapter=TEXT("lighthouse");
            }
            else if (IslandBeat==8 && T>11.3)
            {
                Map.VisitLookout(3);
                if (Map.Chimes!=1) return false;
                Chapter=TEXT("bridge");
            }
            else if (IslandBeat==9 && T>16.6)
            {
                Map.VisitLookout(4);
                if (Map.Chimes!=3 || Map.LastChime!=2) return false;
                Chapter=TEXT("bells");
            }
            else if (IslandBeat==10 && T>19.)
            {
                Map.VisitLookout(3);
                Chapter=TEXT("harmony");
            }
            else if (IslandBeat==11 && T>23.2)
            {
                Map.VisitLookout(5);
                Chapter=TEXT("overlook");
            }
        }
        else if (IslandBeat==12 && Observatory && Map.DockTime<=66.)
        {
            const double T=Map.DockTime;
            if (Map.Passage!=Trip::Exploring || Map.Chimes!=3 || Map.HatchAt<0. || !Map.ChannelAudio->IsPlaying()) return false;
            if (DeepBeat==0 && T>28.)
            {
                if (!Map.ToggleObservatory() || Map.BelowWater()) return false;
                Chapter=TEXT("hatch");
            }
            else if (DeepBeat==1 && T>30.9)
            {
                if (!Map.BelowWater() || Map.Eye.Z>=0. || Map.ChartAt>=0.) return false;
                Chapter=TEXT("dive");
            }
            else if (DeepBeat==2 && T>37.1)
            {
                if (!Map.bDepthScene || Map.Coast->GetRelativeLocation().Z!=-32.) return false;
                Map.VisitLookout(1);
                Chapter=TEXT("reef");
            }
            else if (DeepBeat==3 && T>42.)
            {
                Map.ShoreView=A::EShoreView::Free;
                Map.FlySurface({0.,0.,-80.},1.,0.,0.);
                if (Map.Eye.Z!=-30.) return false;
                Map.FlySurface({0.,0.,80.},1.,0.,0.);
                if (FMath::Abs(Map.Eye.Z+1.1)>.001) return false;
                Map.VisitLookout(2);
                if (Map.ChartAt>=0.) return false;
                Chapter=TEXT("lens");
            }
            else if (DeepBeat==4 && T>47.1)
            {
                Map.VisitLookout(3);
                if (Map.ChartAt<0.) return false;
                Chapter=TEXT("stars");
            }
            else if (DeepBeat==5 && T>55.7)
            {
                const double Lit=Map.ChartAt;
                Map.VisitLookout(3);
                if (Map.ChartAt!=Lit || S-Lit<8.) return false;
                Map.VisitLookout(4);
                Chapter=TEXT("shoal");
            }
            else if (DeepBeat==6 && T>62.)
            {
                if (!Map.ToggleObservatory() || Map.BelowWater() || Map.Eye.Z<=0.) return false;
                Chapter=TEXT("surface");
            }
            if (Chapter) { ++DeepBeat; Map.Draw(); }
            return Map.bDepthScene==Map.BelowWater();
        }
        else if (IslandBeat==12 && Map.DockTime>29.)
        {
            if (Observatory && (DeepBeat!=7 || Map.bDepthScene || Map.Coast->GetRelativeLocation().Z!=0.)) return false;
            if (!Map.RideFerry() || Map.Passage!=Trip::Returning || Map.RideFerry()) return false;
            Chapter=TEXT("return");
        }
        else if (IslandBeat==13 && Map.FerryTime>6.8) Chapter=TEXT("crossing");
        else if (IslandBeat==14 && Map.FerryTime>13.2)
        {
            if (Map.Passage!=Trip::None || AquilaFerry::Ramp(Map.FerryTime)!=1.) return false;
            Chapter=TEXT("pier");
        }
        else if (IslandBeat==15 && Map.FerryTime>16.4)
        {
            Map.LiftOff();
            if (Map.RideFerry()) return false;
            Map.Draw();
            DialogueBeat=8;
        }
        if (Chapter) { ++IslandBeat; Map.Draw(); }
        return true;
    }
