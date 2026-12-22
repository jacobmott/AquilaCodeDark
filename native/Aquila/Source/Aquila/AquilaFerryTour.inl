bool FerryDone=false;
    int32 FerryBeat=0;
    bool Crossing(A& Map,const TCHAR*& Chapter)
    {
        using namespace AquilaFerry;
        auto& Y=Map.Yard;
        const auto& Site=Y.Battle.World;
        if (!FerryBeat)
        {
            FAquilaShipyard Stale,Saved;
            if (Y.FerryOpen(Site) || !Stale.Load(Mode.ShipyardDirectory()) || Stale.FerryOpen(Site) ||
                !Map.SignalFerry() || !Map.bFirstCrossing || Map.FerryTime!=0. ||
                !Y.FerryOpen(Site) || Y.ReopenFerry() || Stale.ReopenFerry() || !Stale.bFault ||
                !Saved.Load(Mode.ShipyardDirectory()) || !Saved.FerryOpen(Site) ||
                Saved.FerryOpen(AquilaAtlas::Describe(ContactGalaxy,ContactStar+12,1)) ||
                !Saved.CanVisitShore() || Saved.Battle.Fuse()!=ShoreClock || !Saved.Battle.CanShare() ||
                !Saved.MineBrief(Site).Contains(TEXT("Ferry running"))) return false;
            Map.Draw();
            Chapter=TEXT("beacon");
            ++FerryBeat;
            return true;
        }
        const double T=Map.FerryTime;
        if (!Y.FerryOpen(Site) || !Map.bFirstCrossing || Map.ShoreView!=A::EShoreView::Ferry ||
            !Map.ChannelAudio || T>35. || (Ramp(T)>0. && Travel(T)!=0.)) return false;
        for (int32 I=0;I<4;++I)
        {
            const FVector P=Passenger(T,I,true,AquilaInspection::ReducedMotion());
            if (P.Y>=-67. && P.Y<=-66. && (Ramp(T)!=1. || FMath::Abs(P.Z-FloorZ)>.001)) return false;
            if (T<=Open && Passage(T,I)>0.) return false;
            if (T>=Close && P.Y<-58.) return false;
        }
        if (FerryBeat==1 && T>5.)
        {
            if (!Map.SignalFerry() || Map.FerryTime!=T || !Map.ChannelAudio->IsPlaying()) return false;
            Chapter=TEXT("crossing");
        }
        else if (FerryBeat==2 && T>10.1) Chapter=TEXT("berth");
        else if (FerryBeat==3 && T>13.1) Chapter=TEXT("ramp");
        else if (FerryBeat==4 && T>18.) Chapter=TEXT("families");
        else if (FerryBeat==5 && T>23.6) Chapter=TEXT("reunion");
        else if (FerryBeat==6 && T>31.) Chapter=TEXT("sailing");
        else if (FerryBeat==7 && T>32.2) FerryDone=true;
        if (Chapter) ++FerryBeat;
        return true;
    }
