    // Isolated Salt Reach field trial. Never enter a campaign or bank test timber.
    enum class ECrewView : uint8 { Arrival, Ramps, Route, Cut, Haul, Unload, Rack, Fort, Road, Lift, Siege, Wreck };
    struct FCrewTake
    {
        FAquilaOrbitBattle Raid;
        int32 Until;
        ECrewView View;
        const TCHAR* Title;
    };
    TArray<FCrewTake> CrewShots;
    int32 CrewShot=0, CrewOffset=0;

    bool StageCrewTrial()
    {
        using V=ECrewView;
        using Job=EAquilaWalkerOrder;
        FAquilaOrbitBattle Twins,Wide,ReturnNow,Hold,ReturnTwice;
        constexpr int32 Decision=1150;
        int32 Death=0;
        auto Advance=[](FAquilaLanding& L,int32 Stop)
        {
            while (L.Tick<Stop && L.Tick<L.FinishTick()) L.Step();
        };
        // Test all five actual coasts before selecting a split in which the
        // same party can save its first load but loses the ship by staying.
        for (int32 Band : {2,3,1,4,5})
        {
            int32 Which=0;
            for (;Which<AquilaAtlas::Stars;++Which)
            {
                const auto Site=AquilaAtlas::Describe(0,Which,(7-Which%6)%6);
                if (Site.Danger==Band && AquilaWood::Kind(Site)==Band-1) break;
            }
            if (Which==AquilaAtlas::Stars) return false;
            for (int32 Count : {2,3})
            {
                FAquilaOrbitBattle Raid;
                FAquilaRaidFit Fit;
                Fit.Tier=Band==1 ? 0 : Band==2 ? 1 : 3;
                Raid.BeginRaid(AquilaAtlas::Describe(0,Which,(7-Which%6)%6),Fit);
                if (Band==1)
                {
                    Raid.Opening.Roles[0]=Job::Siege;
                    Raid.Opening.Roles[1]=Job::Flight;
                }
                if (Band>=4) Raid.Opening.Roles[0]=Job::Assault;
                if (!Raid.DeployGuards() || !Raid.StartLogging() || Raid.Landing.TimberLoads!=3) return false;
                Raid.Landing.Harvesters=Count;
                FAquilaOrbitBattle Fork=Raid;
                auto& L=Fork.Landing;
                Advance(L,FAquilaLanding::StowTick-1);
                if (L.CanRecall() || L.RecallTransport() || L.StowedLoads() || L.ReturnedTimber()) return false;
                Advance(L,Decision);
                FAquilaOrbitBattle Early=Fork;
                auto& E=Early.Landing;
                const bool Called=E.RecallTransport();
                if (Called && (E.RecallTransport() || E.StowedLoads()!=1 || E.ReturnedTimber())) return false;
                auto Escaped=E;
                Advance(Escaped,4000);
                const int32 Safe=Called ? Escaped.ReturnedTimber() : 0;
                if (Safe && Safe!=2*Count) return false;
                auto Late=L;
                Advance(Late,1200);
                if (Late.CanRecall()) return false;
                Advance(Late,Decision+FAquilaLanding::LoggingCycle);
                auto SecondExit=Fork;
                SecondExit.Landing=Late;
                const bool Twice=SecondExit.Landing.RecallTransport();
                auto Second=SecondExit.Landing;
                Advance(Second,4000);
                const int32 Double=Twice ? Second.ReturnedTimber() : 0;
                if (Double && Double!=4*Count) return false;
                Advance(Late,4000);
                if (Late.Tick!=Late.FinishTick() || Late.Wave<2 ||
                    (Late.bTransportLost && (Late.ReturnedTimber() || Late.StowedLoads() || Late.TransportHP))) return false;
                if (Late.ReturnedTimber() && Late.ReturnedTimber()!=6*Count) return false;
                UE_LOG(LogTemp,Display,TEXT("Crew trial | danger %d | machines %d | first %d | second %d | stayed %d | waves %d | lost %d | guards %d"),
                    Band,Count,Safe,Double,Late.ReturnedTimber(),Late.Wave,Late.TransportLostTick,L.FriendlyAlive());
                if (Count==2 && Band==1 && Safe) Twins=Raid;
                if (Count==3 && (!Death || (!ReturnTwice.Landing.Tick && Double)) &&
                    Safe && Late.bTransportLost && Late.TransportLostTick>L.NextWaveTick()+260)
                {
                    Death=Late.TransportLostTick;
                    Wide=Raid;
                    ReturnNow=Early;
                    Hold=Fork;
                    if (Double) ReturnTwice=SecondExit;
                }
            }
        }
        if (!Twins.Landing.Tick || !Death || !ReturnTwice.Landing.Tick) return false;
        auto Shot=[&](const FAquilaOrbitBattle& Source,int32 Start,int32 Until,V View,const TCHAR* Title)
        {
            auto& Item=CrewShots.Add_GetRef(FCrewTake{Source,Until,View,Title});
            Advance(Item.Raid.Landing,Start);
        };
        Shot(Twins,85,212,V::Arrival,TEXT("twins"));
        Shot(Twins,306,411,V::Ramps,TEXT("twinGate"));
        Shot(Twins,477,621,V::Cut,TEXT("twoTrees"));
        Shot(Twins,961,1082,V::Unload,TEXT("twoCranes"));
        Shot(Twins,1082,1142,V::Rack,TEXT("fourLogs"));
        Shot(Wide,73,210,V::Arrival,TEXT("heavy"));
        Shot(Wide,211,306,V::Fort,TEXT("stronghold"));
        Shot(Wide,306,407,V::Ramps,TEXT("threeGates"));
        Shot(Wide,407,480,V::Route,TEXT("lanes"));
        Shot(Wide,480,624,V::Cut,TEXT("threeTrees"));
        Shot(Wide,646,784,V::Road,TEXT("defend"));
        Shot(Wide,789,922,V::Haul,TEXT("haul"));
        Shot(Wide,960,1082,V::Unload,TEXT("threeCranes"));
        Shot(Wide,1082,Decision+1,V::Rack,TEXT("choice"));
        Shot(ReturnNow,Decision+1,ReturnNow.Landing.FinishTick(),V::Lift,TEXT("leave"));
        Shot(Hold,Decision+1,Decision+134,V::Ramps,TEXT("stay"));
        const int32 Gate=Hold.Landing.NextWaveTick();
        if (Gate>1510) Shot(Hold,1370,1510,V::Cut,TEXT("nextCut"));
        Shot(Hold,Gate-12,Gate+93,V::Fort,TEXT("reinforce"));
        int32 FromTick=Gate+93;
        const int32 CallAt=ReturnTwice.Landing.Tick;
        Shot(Hold,FMath::Max(FromTick,1950),CallAt+1,V::Rack,TEXT("again"));
        Shot(ReturnTwice,CallAt+1,ReturnTwice.Landing.FinishTick(),V::Lift,TEXT("secondExit"));
        FromTick=CallAt+1;
        const int32 AssaultStart=FMath::Max(FromTick,Death-380);
        const int32 BreachAt=Death-FMath::Min(160,(Death-AssaultStart)/2);
        Shot(Hold,AssaultStart,BreachAt,V::Road,TEXT("lastStand"));
        Shot(Hold,BreachAt,Death,V::Siege,TEXT("breach"));
        Shot(Hold,Death,Death+90,V::Wreck,TEXT("lost"));
        UE_LOG(LogTemp,Display,TEXT("Crew split | danger %d | %s | tick %d | lost %d | %d shots"),
            Wide.World.Danger,AquilaWood::Name(Wide.ForestKind()),Decision,Death,CrewShots.Num());
        return true;
    }

    bool ReviewCrew(A& R)
    {
        using V=ECrewView;
        if (R.Yard.bActive || InVault() || Mode.Cargo.Timber) return Fail(TEXT("Crew trial touched campaign"));
        if (!CrewShots.Num() && !StageCrewTrial()) return Fail(TEXT("Crew landing outcomes"));
        if (CrewShot==CrewShots.Num())
        {
            UE_LOG(LogTemp,Display,TEXT("Crew filmed | %d frames | two dropships | forked landing | no payout"),LandFrames);
            return true;
        }
        const auto& Item=CrewShots[CrewShot];
        auto& Raid=R.Yard.Battle;
        if (!CrewOffset)
        {
            Raid=Item.Raid;
            R.Region=Raid.World.Galaxy;
            R.Star=Raid.World.System;
            R.Planet=Raid.World.Planet;
            R.Plane=A::Raid;
            R.bGround=R.bDirty=true;
            UE_LOG(LogTemp,Display,TEXT("Crew shot | %s | %d | %d | %d"),Item.Title,LandFrames,Raid.Landing.Tick,Item.Until);
        }
        auto& L=Raid.Landing;
        if (L.Tick!=Item.Raid.Landing.Tick+CrewOffset || L.Tick>=Item.Until || L.Tick>=L.FinishTick())
            return Fail(TEXT("Crew playback clock"));
        const double U=double(CrewOffset)/(Item.Until-Item.Raid.Landing.Tick);
        const double N=FMath::SmoothStep(0.,1.,U);
        const double Half=4.*(L.Harvesters-1);
        const FVector Ship=L.Ship()+FVector(0.,-Half,0.);
        const double Mid=-16.+Half;
        R.SetLens(A::EGroundLens::Free);
        auto Aim=[&](FVector From,FVector To){ R.Eye=From; R.Look=(To-From).Rotation(); };
        switch (Item.View)
        {
        case V::Arrival:
            Aim(Ship+FVector(46.-10.*N,36.,30.-12.*N),Ship+FVector(7.,-4.,2.)); break;
        case V::Ramps:
            Aim({-6.,25.-4.*N,23.},{-33.+N*8.,-Half-4.,2.}); break;
        case V::Route:
            Aim({Mid+1.,-1.,34.},{Mid,-22.-14.*N,1.}); break;
        case V::Cut:
        {
            const double South=L.Tick>1200 ? -60. : -39.;
            if (L.Harvesters==3 && L.Tick<1200)
            {
                Aim({Mid-18.+N*5.,South-18.,16.-N*6.},{Mid+2.,South+1.,4.});
                break;
            }
            Aim({Mid+7.-N*10.,South+23.,20.-6.*N},{Mid+1.,South-2.,5.-N*2.}); break;
        }
        case V::Haul:
            Aim({Mid-9.+N*12.,-12.+N*15.,21.},{Mid-7.*N,-37.+N*20.,1.}); break;
        case V::Unload:
            if (L.Harvesters==3)
            {
                Aim(Ship+FVector(-10.75,-2.5,7.7-1.6*N),Ship+FVector(4.,-2.5,1.8)); break;
            }
            Aim(Ship+FVector(19.-5.*N,2.,6.1),Ship+FVector(5.,-3.,1.8)); break;
        case V::Rack:
            Aim(Ship+FVector(-10.75,-1.75,4.6),Ship+FVector(5.,-1.75,2.)); break;
        case V::Fort:
            Aim({20.+N*7.,-11.+N*7.,11.},{65.,0.,13.}); break;
        case V::Road:
            Aim({-10.+N*18.,-23.,9.+5.*N},{12.+9.*N,0.,3.8}); break;
        case V::Lift:
            Aim(Ship+FVector(38.-21.*N,33.+N*8.,16.+N*9.),Ship+FVector(1.,0.,3.)); break;
        case V::Siege:
            Aim({15.-10.*N,23.,17.},{-22.-13.*N,-Half,4.}); break;
        case V::Wreck:
            Aim({-7.-N*8.,25.+N*5.,18.+N*7.},{-47.,-Half,7.}); break;
        }
        R.Draw();
        if (!R.ForestTerrain || !R.ForestTerrain->IsVisible()) return Fail(TEXT("Crew forest missing"));
        if (!CrewOffset || LandFrames%10==0 || L.Tick+1==Item.Until)
            UE_LOG(LogTemp,Display,TEXT("Crew state | %d | %d | %d | %d | %d | %d | %d"),
                LandFrames,L.Tick,L.Harvesters,L.Wave,L.FriendlyAlive(),L.TransportHP,2*L.Harvesters*L.StowedLoads());
        FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Crew%04d.png"),LandFrames++),true,false);
        ++CrewOffset;
        L.Step();
        if (L.Tick>=Item.Until)
        {
            if ((Item.View==V::Lift && L.ReturnedTimber()!=6*L.TimberLoads) ||
                (Item.View==V::Wreck && (!L.bTransportLost || L.ReturnedTimber())))
                return Fail(TEXT("Crew extraction result"));
            ++CrewShot;
            CrewOffset=0;
        }
        return false;
    }
