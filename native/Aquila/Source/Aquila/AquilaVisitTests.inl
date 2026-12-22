    {
        using Visit=FAquilaShipyard::EVisit;
        const FString Bay=Root/TEXT("Settlements");
        const auto Ocean=AquilaAtlas::Describe(0,0,1);
        const auto Neighbor=AquilaAtlas::Describe(0,12,1);
        const auto Far=AquilaAtlas::Describe(1,0,1);
        FAquilaShipyard Port,Stale;
        auto Reload=[&](){return Port.Load(Bay);};
        auto Home=[&]()
        {
            Port.Battle.Ships.Reset();
            Port.Battle.Extract();
            Port.Battle.Tick(4.1f);
            if (!Port.Save() || !Reload() || !Port.Resolve() || Port.Resolve() || !Reload()) return false;
            return !Port.DeliveryId.IsValid() || (Port.AckDelivery() && !Port.AckDelivery() && Reload());
        };
        auto Sign=[&](int32 Ore)
        {
            return Port.SignMine() && !Port.SignMine() && Reload() && Port.Battle.bSharedMine &&
                Port.Battle.SignedOre==Ore && Port.Battle.Ore==Ore && Port.Battle.Landed==1 &&
                !Port.Battle.DeployGuards() && !Port.SignMine() && !Port.DeliveryId.IsValid();
        };
        if (!TestTrue(TEXT("First agreement on an older yard persists once and only at its own mine"),
            Reload() && Port.Found(0) && Port.Found(1) && Port.Launch(Ocean) && Port.OfferedOre(Ocean)==1 &&
            Stale.Load(Bay) && Sign(1) && !Stale.SignMine() && Stale.bFault && !Stale.Battle.bSharedMine &&
            Port.LastVisit(Ocean)==Visit::Unknown && Home() && Port.LastVisit(Ocean)==Visit::Shared &&
            Port.OfferedOre(Ocean)==2 && Port.LastVisit(Neighbor)==Visit::Unknown &&
            Port.LastVisit(Far)==Visit::Unknown && Port.LastVisit(Site)==Visit::Unknown &&
            Port.Bases[0].Stock==17 && Port.Bases[1].Stock==15)) return false;
        if (!TestTrue(TEXT("Leaving without action keeps trust. A crewed return carries the bonus once"),
            Port.Launch(Ocean) && Home() && Port.LastVisit(Ocean)==Visit::Shared &&
            Port.Launch(Ocean,FGuid::NewGuid()) && Sign(2) && Port.CrewTicket.IsValid() &&
            Port.Battle.ScoutRounds==12)) return false;
        // A returning pilot requires a live lead fighter during the jump.
        Port.Battle.Ships.RemoveAll([](const auto& Ship){return !Ship.bFriendly;});
        Port.Battle.Extract();
        Port.Battle.Tick(4.1f);
        if (!TestTrue(TEXT("Agreement and crew delivery survive through the same revision"),
            Port.Save() && Reload() && Port.Resolve() && Reload() && Port.CrewTicket==Port.DeliveryId &&
            Port.Delivery[Ocean.Danger]==1 && Port.AckDelivery() && Reload() &&
            Port.Bases[0].Stock==20 && Port.Bases[0].Secured==2 && Port.LastVisit(Ocean)==Visit::Shared))
            return false;
        if (!TestTrue(TEXT("Guard order on another mine survives an early jump, no landing rewards"),
            Port.Launch(Neighbor) && Port.Battle.DeployGuards() && Port.Save() && Reload() && Home() &&
            Port.LastVisit(Neighbor)==Visit::Guards && Port.OfferedOre(Neighbor)==0 &&
            Port.LastVisit(Ocean)==Visit::Shared && Port.Bases[0].Secured==2)) return false;
        if (!TestTrue(TEXT("The settlement remembers sending guards. An empty trip cannot erase distrust"),
            Port.Launch(Ocean) && Port.Battle.DeployGuards() && Home() && Port.Launch(Ocean) &&
            Home() && Port.LastVisit(Ocean)==Visit::Guards)) return false;
        const int32 Before=Port.Bases[0].Stock;
        if (!TestTrue(TEXT("Restitution keeps one crate with no ore and restores future terms"),
            Port.Launch(Ocean) && Sign(0) && Port.LastVisit(Ocean)==Visit::Guards && Home() &&
            Port.LastVisit(Ocean)==Visit::Shared && Port.Bases[0].Stock==Before+1 &&
            Port.LastVisit(Neighbor)==Visit::Guards && Port.Launch(Ocean) && Sign(2) && Home() &&
            Port.Bases[0].Stock==Before+4 && Port.Bases[0].Secured==4)) return false;
        if (!TestTrue(TEXT("Reject a changed offer and recover the previous active revision"),
            Port.Launch(Neighbor) && Port.Battle.ShareMine(2) && !Port.Save() &&
            Reload() && !Port.Battle.bSharedMine && Port.OfferedOre(Neighbor)==0 && Sign(0) && Home())) return false;
        // Independent invalid latest slots. Compute a fresh file checksum so
        // the row parser itself must reject invalid states and addresses.
        TArray<uint8> Clean;
        for (int32 Side=0;Side<2;++Side)
        {
            TArray<uint8> SlotData;
            if (!FFileHelper::LoadFileToArray(SlotData,*(Bay/FString::Printf(TEXT("Shipyard%d.aqy"),Side)))) return false;
            if (SlotData.Num()<32) return false;
            uint32 Version=0,Number=0,PriorNumber=0;
            FMemory::Memcpy(&Version,SlotData.GetData(),4);
            if (Version!=0x34595141u) return false;
            FMemory::Memcpy(&Number,SlotData.GetData()+4,4);
            if (!Clean.IsEmpty()) FMemory::Memcpy(&PriorNumber,Clean.GetData()+4,4);
            if (Number>PriorNumber) Clean=MoveTemp(SlotData);
        }
        int32 Rows=0;
        FMemory::Memcpy(&Rows,Clean.GetData()+Clean.Num()-26,4);
        if (!TestEqual(TEXT("Two distinct recorded sites"),Rows,2)) return false;
        for (int32 Case=0;Case<4;++Case)
        {
            TArray<uint8> Bad=Clean;
            auto* End=Bad.GetData()+Bad.Num()-4;
            if (!Case) End[-1]=99;
            if (Case==1) FMemory::Memcpy(End-9,End-18,8);
            if (Case==2) FMemory::Memzero(End-9,8);
            if (Case==3) FMemory::Memset(End-22,0x7f,4);
            const uint32 Check=FCrc::MemCrc32(Bad.GetData(),Bad.Num()-4);
            FMemory::Memcpy(End,&Check,4);
            // Copy both revisions to a distinct test directory.
            const FString BadBay=Root/FString::Printf(TEXT("BadVisit%d"),Case);
            for (int32 Side=0;Side<2;++Side)
            {
                const FString Name=FString::Printf(TEXT("Shipyard%d.aqy"),Side);
                TArray<uint8> Original;
                if (!FFileHelper::LoadFileToArray(Original,*(Bay/Name)) ||
                    !FFileHelper::SaveArrayToFile(Original==Clean ? Bad : Original,*(BadBay/Name))) return false;
            }
            FAquilaShipyard BrokenPort;
            if (!TestTrue(TEXT("Reject damaged visit table"),!BrokenPort.Load(BadBay) &&
                BrokenPort.bFault && !BrokenPort.Save())) return false;
        }
        UE_LOG(LogTemp,Display,TEXT("Settlement memory | two sites, crew, stale writer, no action, early jump, reconciliation, four invalid tables verified"));
    }
