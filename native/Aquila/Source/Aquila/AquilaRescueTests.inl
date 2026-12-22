    {
        using Aid=FAquilaOrbitBattle::ERescue;
        const auto Mera=AquilaAtlas::Describe(0,0,1);
        const auto Choir=AquilaAtlas::Describe(0,6,1);
        for (bool Lost : {false,true})
        {
            const FString Bay=Root/(Lost ? TEXT("LostSurvivors") : TEXT("Survivors"));
            FAquilaShipyard Port,Stale;
            auto& B=Port.Battle;
            auto Reload=[&](){return Port.Load(Bay);};
            auto Return=[&]()
            {
                B.Ships.RemoveAll([](const auto& S){return !S.bFriendly;});
                B.Extract();
                B.Tick(4.2f);
                return Port.Save() && Reload() && Port.Resolve() && !Port.Resolve() && Reload() &&
                    (!Port.DeliveryId.IsValid() || (Port.AckDelivery() && Reload()));
            };
            if (!TestTrue(TEXT("Earn trust, then import plans before a distress call"),
                Reload() && Port.Found(0) && Port.Launch(Mera) && !Port.AcceptRescue() &&
                Port.SignMine() && Return() && !Port.Mayday(Mera) && Port.Launch(Mera) &&
                Port.SignMine(true) && !Port.AcceptRescue() && Return() && Port.Mayday(Mera) &&
                !Port.Mayday(Choir) && !Port.Mayday(AquilaAtlas::Describe(0,12,1)) &&
                Port.Launch(Mera) && !B.ApproachPod() && Stale.Load(Bay) && Port.AcceptRescue() &&
                !Stale.AcceptRescue() && Stale.bFault && Reload() && B.Assisting() &&
                B.AirLeft==540 && !Port.AcceptRescue() && !Port.SignMine() && !B.DeployGuards())) return false;
            auto Invalid=Port;
            Invalid.Battle.AirLeft=541;
            if (!TestTrue(TEXT("Reject invalid air supply"),!Invalid.Save())) return false;
            Invalid=Port;
            Invalid.Battle.Transfer=1;
            if (!TestTrue(TEXT("Reject impossible boarding"),!Invalid.Save())) return false;
            B.Ships.Reset();
            B.bHarvesting=B.bSalvaging=B.bMiner=false;
            auto Timeout=B;
            Timeout.Tick(18.01f);
            if (!TestTrue(TEXT("Beacon expires. Early departure pays nothing. Try again"),
                Timeout.Rescue==Aid::Missed && !Timeout.ApproachPod() && !Timeout.ShareMine() &&
                Timeout.RescueValid() && Return() && Port.Bases[0].Stock==18 && Port.Mayday(Mera) &&
                Port.Launch(Mera) && Port.AcceptRescue() && B.ApproachPod())) return false;
            B.Ships.Reset();
            B.bHarvesting=B.bSalvaging=B.bMiner=false;
            for (int32 I=0;I<240 && B.Transfer<28;++I) B.Tick(1.f/30.f);
            const int32 Air=B.AirLeft,Hold=B.Transfer;
            if (!TestTrue(TEXT("Resume air and transfer exactly in flight"),Hold==28 && Port.Save() &&
                Reload() && B.AirLeft==Air && B.Transfer==Hold && !Port.Helped(Mera))) return false;
            B.Navigate(FVector::ZeroVector);
            if (!TestTrue(TEXT("Moving breaks the transfer"),!B.Transfer && B.ApproachPod())) return false;
            B.AirLeft=90;
            B.Tick(2.97f);
            if (!TestTrue(TEXT("Still exposed before the final tick"),B.Assisting() && B.AirLeft==1 && B.Transfer==89))
                return false;
            B.Tick(.04f);
            if (!TestTrue(TEXT("Last breath succeeds. No cargo or credit until safe"),
                B.Rescue==Aid::Aboard && !B.Landed && !B.Ore && Port.Save() && Reload() &&
                !Port.Helped(Mera) && Port.Bases[0].Stock<18)) return false;
            if (Lost)
            {
                B.Extract();
                B.EscapeLeft=B.Shield=B.Hull=0.f;
                B.bLost=true;
                if (!TestTrue(TEXT("A lost ship cannot deliver survivors"),
                    Port.Save() && Reload() && Port.Resolve() && Reload() && Port.Mayday(Mera) &&
                    Port.WreckAt(Mera) && Port.Bases[0].Stock<18)) return false;
            }
            else
            {
                if (!TestTrue(TEXT("One rescue per partner"),
                    Return() && !Port.Mayday(Mera) && Port.Helped(Mera) && !Port.Helped(Choir) &&
                    Port.Bases[0].Stock==22 && Port.Bases[0].Secured==2 && !Port.DeliveryId.IsValid()))
                    return false;
#include "AquilaAmbushTests.inl"
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Rescue tests | air, interruption, resume, loss, retry, stale writer and one payment verified"));
    }
