    {
        using Kit=EAquilaCutterKit;
        FAquilaRefitTrial Trial;
        for (int32 Guard=0;Guard<2;++Guard)
        {
            Trial.bGuard=Guard!=0;
            for (int32 I=0;I<3;++I)
            {
                Trial.Start(Kit(I));
                if (Trial.Battle.World.Danger!=1 || Trial.Battle.Shield!=15.f ||
                    Trial.Battle.Recovery!=FAquilaOrbitBattle::ERecovery::Ordered) return false;
                for (int32 T=0;T<390;++T) Trial.Advance(1.f/30.f);
                const auto S=Trial.Results[Guard][I];
                if (!TestTrue(TEXT("Trial finishes"),Trial.Done() && S.bComplete)) return false;
                UE_LOG(LogTemp,Display,TEXT("Trial score | guard %d | kit %d | dock %d | damage %d | shield %d | saved %d | fire %d | shuttle %d"),
                    Guard,I,S.DockTick,S.Damage,S.Shield,int32(S.bSaved),S.ShotTick,S.Shuttle);
                Trial.Start(Kit(I));
                for (int32 T=0;T<52;++T) Trial.Advance(.25f);
                const auto& Replay=Trial.Results[Guard][I];
                if (!TestTrue(TEXT("Render rate never changes trial"),Trial.Done() && Replay.DockTick==S.DockTick &&
                    Replay.ShotTick==S.ShotTick && Replay.Shuttle==S.Shuttle &&
                    Replay.Damage==S.Damage && Replay.Shield==S.Shield && Replay.bSaved==S.bSaved)) return false;
            }
        }
        const auto& Attack=Trial.Results[0];
        const auto& Hold=Trial.Results[1];
        if (!TestTrue(TEXT("Earlier intercept with silk, better cover when ice holds"),
            Attack[0].bSaved && Attack[1].bSaved && Hold[0].bSaved && Hold[2].bSaved &&
            Attack[1].ShotTick>0 && Attack[1].ShotTick<Attack[0].ShotTick &&
            Attack[1].DockTick<Attack[0].DockTick && Attack[1].Damage<Attack[0].Damage &&
            Hold[2].Damage<Hold[0].Damage && Hold[2].Shuttle>Hold[0].Shuttle &&
            Attack[0].Damage==Attack[2].Damage && Hold[1].Damage==Hold[0].Damage)) return false;
        FAquilaOrbitBattle Stock,Fast,Tank;
        Stock.BeginRaid(Site,{});
        Stock.Ships.Reset();
        Stock.Navigate({0.,660.,0.});
        Fast=Tank=Stock;
        Fast.Kit=Kit::Silk;
        Tank.Kit=Kit::Ice;
        Tank.Shield=20.f;
        Stock.Tick(1.01f); Fast.Tick(1.01f); Tank.Tick(1.01f);
        if (!TestTrue(TEXT("Silk covers 85 percent more ground. Ice needs hold"),
            FMath::IsNearlyEqual(Fast.Flagship.Y+540.,(Stock.Flagship.Y+540.)*1.85,.01) &&
            Stock.Flagship.Equals(Tank.Flagship) && Tank.Shield==20.f)) return false;
        Tank.Defend();
        Tank.Tick(1.f);
        Tank.bShuttle=true;
        Tank.Shuttle=Tank.Flagship;
        if (!TestTrue(TEXT("Holding restores four shield per second and links the shuttle"),
            FMath::IsNearlyEqual(Tank.Shield,24.f,.001f) && Tank.CoveringShuttle())) return false;
        Tank.Shuttle.X+=621.;
        if (Tank.CoveringShuttle()) return false;
        Tank.Shuttle=Tank.Flagship;
        Tank.Shuttle.X+=400.;
        auto& Gun=Tank.Ships.AddDefaulted_GetRef();
        Gun.Position=Tank.Shuttle;
        FAquilaOrbitBattle Bare=Tank;
        Bare.Kit=Kit::Stock;
        Tank.Tick(.04f); Bare.Tick(.04f);
        if (!TestTrue(TEXT("Shuttle takes a shot only when uncovered"),
            Bare.ShuttleHull<100.f && Tank.ShuttleHull==100.f && Tank.Shield<24.f)) return false;

        const FString Bay=Root/TEXT("Cutter");
        FAquilaShipyard Port,Stale;
        constexpr int32 Silk=1433, Ice=5;
        const auto Sea=AquilaAtlas::Describe(Silk,264,1);
        const auto Frost=AquilaAtlas::Describe(Ice,0,1);
        auto Reload=[&](){return Port.Load(Bay);};
        if (!TestTrue(TEXT("Reject wrong design, site, serial, stale writer and duplicate purchase"),
            Reload() && Port.Found(Silk) && Port.Found(Ice) && Port.Found(0) && Stale.Load(Bay) &&
            !Port.RefitCutter(Silk,1,Kit::Ice) && !Port.RefitCutter(0,1,Kit::Silk) &&
            !Port.RefitCutter(Silk,2,Kit::Silk) && !Port.RefitCutter(Ice,1,Kit::Stock) &&
            Port.RefitCutter(Silk,1,Kit::Silk) && !Stale.RefitCutter(Silk,1,Kit::Silk) && Stale.bFault &&
            Stale.Bases[Silk].Stock==15 && Reload() && !Port.RefitCutter(Silk,1,Kit::Silk) &&
            Port.Bases[Silk].Stock==11 && Port.Bases[Ice].Retrofitted.IsEmpty() &&
            Port.RefitCutter(Ice,1,Kit::Ice) && Port.Build(Silk,0) && Reload() &&
            Port.Bases[Silk].Stock==7 && Port.Bases[Ice].Stock==11)) return false;
        auto& B=Port.Battle;
        if (!TestTrue(TEXT("Kit follows the serial across launches, crew, shared mines and reloads"),
            Port.Pick(Silk,0) && Port.Launch(Sea,FGuid::NewGuid()) && Port.Serial==1 &&
            !Port.RefitCutter(Silk,2,Kit::Silk) && Port.SignMine() && Reload() && B.Kit==Kit::Silk)) return false;
        B.Ships.SetNum(1);
        B.bHarvesting=B.bSalvaging=false;
        B.Extract();
        B.Tick(4.2f);
        if (!Port.Resolve() || !Reload() || !Port.AckDelivery() || !Port.Pick(Silk,0) ||
            !Port.Launch(Sea) || Port.Serial!=2 || B.Kit!=Kit::Stock || !Reload() || B.Kit!=Kit::Stock) return false;
        auto Lose=[&]()
        {
            B.Extract();
            B.EscapeLeft=B.Shield=B.Hull=0.f;
            B.bLost=true;
            return Port.Save() && Reload() && Port.Resolve() && Reload();
        };
        if (!TestTrue(TEXT("Losing a spare never removes the fitted sister ship"),
            Lose() && Port.WreckAt(Sea) && Port.Bases[Silk].Retrofitted.Contains(1) &&
            Port.LastVisit(Sea)==FAquilaShipyard::EVisit::Shared && Port.Launch(Frost) &&
            Reload() && B.Kit==Kit::Ice && Lose() && Port.Bases[Ice].Retrofitted.IsEmpty() &&
            Port.Build(Ice,0) && !Port.RefitCutter(Ice,2,Kit::Ice) && !Port.Bases[Ice].Stock &&
            Port.Bases[Silk].Retrofitted.Contains(1))) return false;
        auto Invalid=Port;
        Invalid.Bases[Ice].Retrofitted.Add(1,Kit::Ice);
        if (!TestTrue(TEXT("No kit on retired serial"),!Invalid.Save())) return false;
        Invalid=Port;
        Invalid.Bases[0].Retrofitted.Add(1,Kit::Silk);
        if (!TestTrue(TEXT("No kit in nonproducing region"),!Invalid.Save())) return false;
        if (!Port.Work(Silk) || !Port.Work(Silk) || !Port.Work(Silk) || !Port.Launch(Sea) ||
            !B.OrderRecovery() || !Port.Save() || !Reload() || B.Kit!=Kit::Silk ||
            B.Recovery!=FAquilaOrbitBattle::ERecovery::Ordered || !Lose() || !Port.Bases[Silk].Retrofitted.IsEmpty()) return false;
        UE_LOG(LogTemp,Display,TEXT("Cutter refits | both regions, orders, shuttle cover, stale writer, reload, retirement and legacy return verified"));
    }
