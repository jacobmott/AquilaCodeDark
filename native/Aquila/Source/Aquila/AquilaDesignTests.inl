    {
        using Kit=EAquilaCutterKit;
        FString Bay=Root/TEXT("Designs");
        const auto Mera=AquilaAtlas::Describe(0,0,1);
        const auto Choir=AquilaAtlas::Describe(0,6,1);
        FAquilaShipyard Port,Stale;
        auto& B=Port.Battle;
        auto Reload=[&](){return Port.Load(Bay);};
        auto Return=[&](bool Lost=false)
        {
            B.Ships.RemoveAll([](const auto& S){return !S.bFriendly;});
            B.Extract();
            if (Lost)
            {
                B.EscapeLeft=B.Shield=B.Hull=0.f;
                B.bLost=true;
            }
            else B.Tick(4.2f);
            return Port.Save() && Reload() && Port.Resolve() && !Port.Resolve() && Reload() &&
                Port.PendingDesign==Kit::Stock && (!Port.DeliveryId.IsValid() ||
                (Port.AckDelivery() && !Port.AckDelivery() && Reload()));
        };
        if (!TestTrue(TEXT("Only a trusted settlement can trade a design"),
            Reload() && Port.Found(0) && Port.Found(1) && Port.Launch(Mera) && !Port.SignMine(true) &&
            Port.SignMine() && Return() && Port.OfferedDesign(Mera)==Kit::Silk &&
            Port.OfferedDesign(Choir)==Kit::Stock && Port.Launch(Mera,FGuid::NewGuid()) &&
            Stale.Load(Bay) && Port.SignMine(true) && !Stale.SignMine(true) && Stale.bFault &&
            !Port.SignMine() && !Port.SignMine(true) && Reload() && !B.Ore && B.Landed==1 &&
            !B.DeployGuards() && !Port.Bases[0].Plans && Port.PendingDesign==Kit::Silk)) return false;
        auto Invalid=Port;
        Invalid.PendingDesign=Kit::Ice;
        if (!TestTrue(TEXT("Reject a different design on reload"),!Invalid.Save() && Reload())) return false;
        Invalid=Port;
        Invalid.PendingDesign=Kit::Stock;
        if (!TestTrue(TEXT("No changing a trade into a zero ore reconciliation"),!Invalid.Save())) return false;
        if (!TestTrue(TEXT("Crew and plan return once, to one port. Keep the normal ore deal"),
            Return() && Port.Bases[0].Plans==1 && Port.Bases[0].Stock==18 && !Port.Bases[1].Plans &&
            !Port.RefitCutter(1,1,Kit::Silk) && Port.OfferedDesign(Mera)==Kit::Stock &&
            Port.Launch(Mera) && !Port.SignMine(true) && Port.SignMine() && B.Ore==2 && Return() &&
            Port.Launch(Choir) && Port.SignMine() && Return() && Port.OfferedDesign(Choir)==Kit::Ice &&
            Port.Launch(Choir) && Port.SignMine(true) && Return() && Port.Bases[0].Plans==3)) return false;
        Invalid=Port;
        Invalid.Bases[0].Plans=4;
        if (!TestTrue(TEXT("Reject unknown plans"),!Invalid.Save())) return false;
        if (!TestTrue(TEXT("Two imported designs, one mount per serial, plans survive destruction"),
            Port.RefitCutter(0,1,Kit::Silk) && !Port.RefitCutter(0,1,Kit::Ice) && Port.Build(0,0) &&
            Port.RefitCutter(0,2,Kit::Ice) && Reload() && Port.Bases[0].Kit(1)==Kit::Silk &&
            Port.Launch(Choir) && Reload() && B.Kit==Kit::Ice && Return(true) &&
            Port.Bases[0].Kit(2)==Kit::Stock && Port.Bases[0].Kit(1)==Kit::Silk &&
            Port.Bases[0].Plans==3 && Port.WreckAt(Choir))) return false;

        // Cross an AQY6 parent with a local kit into an AQY7 trade, then lose it.
        Bay=Root/TEXT("MixedPlans");
        const auto Sea=AquilaAtlas::Describe(1433,264,1);
        if (!TestTrue(TEXT("Loss discards unreturned plans. Trust allows another attempt"),
            Reload() && Port.Found(1433) && Port.RefitCutter(1433,1,Kit::Silk) &&
            Port.Launch(Sea) && Port.SignMine() && Return() && Port.Launch(Sea) &&
            Port.SignMine(true) && Reload() && B.Kit==Kit::Silk && Port.PendingDesign==Kit::Ice &&
            Return(true) && Port.WreckAt(Sea) && !Port.Bases[1433].Plans &&
            Port.OfferedDesign(Sea)==Kit::Ice && Port.Bases[1433].Retrofitted.IsEmpty())) return false;
        UE_LOG(LogTemp,Display,TEXT("Design trade | trust, crew, two plans, serials, loss, retry and stale writer verified"));
    }
