    {
        using State=FAquilaOrbitBattle::ERecovery;
        const FString Bay=Root/TEXT("Beacon");
        FAquilaShipyard Port,Stale;
        const auto Sea=AquilaAtlas::Describe(0,0,1);
        const auto Other=AquilaAtlas::Describe(1,0,1);
        auto Reload=[&](){return Port.Load(Bay);};
        auto& B=Port.Battle;
        auto Sink=[&]()
        {
            B.Extract();
            B.EscapeLeft=B.Hull=B.Shield=0.f;
            B.bLost=true;
            return Port.Save() && Reload() && Port.Resolve() && !Port.Resolve() && Reload() && Port.ShipLost();
        };
        auto Calm=[&]()
        {
            B.Ships.Reset();
            B.bSalvaging=B.bHarvesting=false;
        };
        auto Arrive=[&]()
        {
            B.Extract();
            B.Tick(4.1f);
            return B.bExtracted && Port.Save() && Reload() && Port.Resolve() && Reload();
        };
        if (!TestTrue(TEXT("Same serial in two regions. Same system, different planet. Loss never pays."),
            Reload() && Port.Found(0) && Port.Found(1) && Port.Launch(Sea) && !B.OrderRecovery() &&
            Port.SignMine() && Sink() && !Port.DeliveryId.IsValid() && Port.Bases[0].Stock==8 &&
            Port.Launch(Other) && Sink() && Port.WreckAt(Sea) && Port.WreckAt(Sea)->Grade==Sea.Danger &&
            Port.WreckAt(Other) && Port.WreckAt(Other)->Grade==0 && !Port.WreckAt(Site) &&
            Port.FirstWreck()->Galaxy==0 && Port.FirstWreck(1)->Serial==1 &&
            Port.LastVisit(Sea)==FAquilaShipyard::EVisit::Shared)) return false;
        if (!TestTrue(TEXT("New hull can return to the loss site"),
            Port.Build(0,0) && Port.Work(0) && Port.Work(0) && Port.Launch(Sea) && Port.Serial==2 &&
            B.Recovery==State::Ready && Stale.Load(Bay))) return false;
        Calm();
        B.Landed=B.Delivered[0]=B.Fit.Capacity();
        if (!TestTrue(TEXT("No space, no order"),!B.OrderRecovery())) return false;
        --B.Landed;
        --B.Delivered[0];
        if (!TestTrue(TEXT("Outbound reservation blocks a competing deal"),
            B.OrderRecovery() && !B.OrderRecovery() && !B.CanShare() && B.FreeSlots()==0)) return false;
        // Discard only the artificial full-hold fixture. Resume the actual deployment.
        if (!Reload() || !B.OrderRecovery() || !Port.Save() || !Reload() ||
            B.Recovery!=State::Ordered || !Stale.Battle.OrderRecovery() || Stale.Save() || !Stale.bFault) return false;
        Calm();
        B.Tick(2.4f);
        if (!TestTrue(TEXT("Reload inbound. A jump before docking leaves the original beacon"),
            B.Recovery==State::Inbound && B.ShuttleLoad()==1 && !B.Landed && Port.Save() && Reload() &&
            B.Recovery==State::Inbound && Arrive() && Port.WreckAt(Sea) && !Port.DeliveryId.IsValid() &&
            !Port.Bases[0].Secured && Port.Launch(Sea,FGuid::NewGuid()) && B.OrderRecovery())) return false;
        B.Ships.RemoveAll([](const auto& Unit){return !Unit.bFriendly;});
        B.bHarvesting=B.bSalvaging=false;
        B.Tick(2.4f);
        B.ShuttleHull=0.f;
        B.Tick(.1f);
        if (!TestTrue(TEXT("A broken shuttle leaves one ordinary scrap. Retry without a second crate"),
            B.Recovery==State::Ordered && !B.ShuttleLoad() && B.Unclaimed()==1 && Port.Save() && Reload())) return false;
        B.Tick(13.f);
        if (!TestTrue(TEXT("Docking keeps the original grade with no ore. Reload and bank once with crew"),
            B.Recovery==State::Aboard && B.Landed==1 && B.Delivered[Sea.Danger]==1 && !B.Ore &&
            Port.Save() && Reload() && !B.OrderRecovery() && Arrive() && !Port.WreckAt(Sea) &&
            Port.WreckAt(Other) && Port.CrewTicket.IsValid() && Port.DeliveryId==Port.CrewTicket &&
            Port.Delivery[Sea.Danger]==1 && Port.Bases[0].Secured==1 && !Port.Resolve() &&
            Port.AckDelivery() && !Port.AckDelivery() && Reload() && !Port.WreckAt(Sea))) return false;
        if (!TestTrue(TEXT("Unrelated return with an outstanding wreck cannot trigger recovery"),
            Port.Launch(Site) && !B.OrderRecovery())) return false;
        Calm();
        if (!Arrive() || !Port.Launch(Sea)) return false;
        B.Landed=3;
        B.Delivered[1]=2;
        B.Delivered[4]=1;
        if (!TestTrue(TEXT("Only the highest grade survives"),
            Sink() && Port.WreckAt(Sea) && Port.WreckAt(Sea)->Grade==4 && Port.Work(0) && Port.Build(0,0) &&
            Port.Work(0) && Port.Work(0) && Port.Work(0) && Port.Work(0) &&
            Port.Launch(Sea) && B.OrderRecovery())) return false;
        Calm();
        B.Tick(5.f);
        if (!TestTrue(TEXT("Losing the recovery vessel after docking moves the claim to its serial"),
            B.Delivered[4]==1 && Sink() && Port.WreckAt(Sea) && Port.WreckAt(Sea)->Serial==3 &&
            Port.WreckAt(Sea)->Grade==4 && !Port.DeliveryId.IsValid())) return false;
        UE_LOG(LogTemp,Display,TEXT("Wreck recovery | isolation, space, stale writer, early jump, shuttle loss, crew, grade, second loss verified"));
    }
    {
        const FString Bay=Root/TEXT("OrderedWrecks");
        FAquilaShipyard Port;
        if (!Port.Load(Bay) || !Port.Found(0) || !Port.Build(0,0) || !Port.Pick(0,0)) return false;
        for (int32 Id : {1,2})
        {
            if (Id==2 && (!Port.Work(0) || !Port.Work(0))) return false;
            if (!Port.Launch(Site) || Port.Serial!=Id) return false;
            auto& B=Port.Battle;
            B.Landed=B.Delivered[5-Id]=1;
            B.Hull=B.Shield=0.f;
            B.bLost=true;
            if (!Port.Resolve() || !Port.Load(Bay)) return false;
        }
        if (!Port.Work(0) || !Port.Work(0) || !Port.Build(0,0)) return false;
        // Two wreck rows, no visit history. Damage only the newest revision
        // in fresh copies and update its checksum to exercise field validation.
        TArray<uint8> Slots[2];
        uint32 Revisions[2]={};
        for (int32 I=0;I<2;++I)
        {
            if (!FFileHelper::LoadFileToArray(Slots[I],*(Bay/FString::Printf(TEXT("Shipyard%d.aqy"),I))) ||
                Slots[I].Num()<57) return false;
            FMemory::Memcpy(Revisions+I,Slots[I].GetData()+4,4);
        }
        const int32 Latest=Revisions[1]>Revisions[0] ? 1 : 0;
        for (int32 Case=0;Case<5;++Case)
        {
            const FString BadBay=Root/FString::Printf(TEXT("InvalidWreck%d"),Case);
            for (int32 I=0;I<2;++I)
            {
                auto Bytes=Slots[I];
                if (I==Latest)
                {
                    uint8* Row=Bytes.GetData()+Bytes.Num()-29;
                    if (Case==0) FMemory::Memcpy(Row+12,Row-12,4);
                    else if (Case==1) Row[12]=3; // Still docked
                    else if (Case==2) Row[20]=6;
                    else if (Case==3) Row[8]=AquilaAtlas::Planets;
                    else FMemory::Memset(Row-28,0x7f,4);
                    const uint32 Check=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()-4);
                    FMemory::Memcpy(Row+25,&Check,4);
                }
                if (!FFileHelper::SaveArrayToFile(Bytes,*(BadBay/FString::Printf(TEXT("Shipyard%d.aqy"),I)))) return false;
            }
            FAquilaShipyard Invalid;
            if (!TestTrue(TEXT("Reject malformed wreck roster"),!Invalid.Load(BadBay) && Invalid.bFault && !Invalid.Save()))
                return false;
        }
        if (!Port.Work(0) || !Port.Work(0) || !Port.Work(0) || !Port.Launch(Site) || Port.Serial!=3) return false;
        auto& B=Port.Battle;
        B.Ships.Reset();
        B.bHarvesting=false;
        B.Wrecks.Add({B.Flagship,false,3});
        B.Tick(.04f);
        if (!TestTrue(TEXT("Queue recovery behind three ordinary crates, reserve both loads"),
            B.ShuttleLoad()==3 && B.OrderRecovery() && B.FreeSlots()==6 && Port.Save() && Port.Load(Bay))) return false;
        B.Tick(8.f);
        if (!TestTrue(TEXT("Oldest of two signals aboard"),
            B.Landed==4 && B.Delivered[4]>=1 && B.Recovery==FAquilaOrbitBattle::ERecovery::Aboard &&
            Port.WreckAt(Site) && Port.WreckAt(Site)->Serial==1 && !B.OrderRecovery())) return false;
        B.Extract();
        B.Tick(4.1f);
        if (!TestTrue(TEXT("Leave the second signal for a later trip"),
            Port.Resolve() && Port.AckDelivery() && Port.Load(Bay) && Port.WreckAt(Site) &&
            Port.WreckAt(Site)->Serial==2 && Port.WreckAt(Site)->Grade==3 && Port.Bases[0].Secured==4)) return false;
        UE_LOG(LogTemp,Display,TEXT("Wreck queue | two signals, loaded shuttle and five malformed rosters verified"));
    }
