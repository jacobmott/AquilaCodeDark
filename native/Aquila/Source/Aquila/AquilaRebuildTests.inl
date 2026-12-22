                // The cache was banked in the previous format. Nothing moves on inspection.
                const int32 Stored=Port.Bases[0].Stock;
                if (!TestTrue(TEXT("Offer five from stores on a later visit"),Port.Launch(Mera) &&
                    Reload() && Port.CanRebuild() && !Port.CanVisitShore() && !Port.Restored(Mera) && B.CanShare() &&
                    Stale.Load(Bay))) return false;
                Invalid=Port;
                Invalid.Bases[0].Ferries=1;
                if (!TestTrue(TEXT("No ferry without repairs"),!Port.ReopenFerry() && !Invalid.Save()))
                    return false;
                Invalid=Port;
                Invalid.Bases[0].Stock=4;
                if (!TestTrue(TEXT("Never spend the deployed gear or borrow supplies"),
                    !Invalid.CanRebuild() && !Invalid.ReturnSupplies() && Invalid.Bases[0].Stock==4)) return false;
                Invalid=Port;
                Invalid.Bases[0].RestoredAt[0]=AquilaShipyard::LocalAddress(Choir);
                if (!TestTrue(TEXT("Reject a repair for a different civilization"),!Invalid.Save())) return false;
                Invalid=Port;
                Invalid.Bases[0].RestoredAt[0]=AquilaShipyard::LocalAddress(AquilaAtlas::Describe(0,12,1));
                if (!TestTrue(TEXT("Reject repair of an unvisited town"),!Invalid.Save())) return false;
                if (!TestTrue(TEXT("Transfer once, even with a stale shipyard"),Port.ReturnSupplies() &&
                    !Stale.ReturnSupplies() && Stale.bFault && Reload() && B.Trace==Leg::Funded &&
                    !Port.AcceptTrail() && !B.CanShare() && !B.DeployGuards() && !Port.ReturnSupplies() &&
                    Port.Restored(Mera) && !Port.CanVisitShore() && !Port.Restored(Choir) && Port.Bases[0].Stock==Stored-B.Fit.Cost()-5))
                    return false;
                const int32 AfterGift=Port.Bases[0].Stock;
                B.Extract();
                B.EscapeLeft=B.Shield=B.Hull=0.f;
                B.bLost=true;
                if (!TestTrue(TEXT("The town keeps its relay even if the cutter is lost"),
                    Port.Save() && Reload() && Port.Resolve() && Reload() && !Port.Resolve() &&
                    Port.Bases[0].Stock==AfterGift && Port.Restored(Mera) && !Port.Restored(Choir) &&
                    !Port.Restored(AquilaAtlas::Describe(0,12,1)) && Port.Bases[0].Depots==1 &&
                    Port.OfferedOre(Mera)==2 && Port.MineBrief(Mera).Contains(TEXT("Relay online"))))
                    return false;
                UE_LOG(LogTemp,Display,TEXT("Rebuild tests | banked cache, short funds, stale writer, exact address, loss and one transfer verified"));
                Invalid=Port;
                Invalid.Bases[0].Ferries=2;
                if (!TestTrue(TEXT("Ferry needs the correct partner"),!Invalid.Save() && !Port.ReopenFerry()))
                    return false;
                Invalid=Port;
                Invalid.Bases[0].Ferries=128;
                if (!TestTrue(TEXT("Reject unknown ferry bits"),!Invalid.Save())) return false;
                UE_LOG(LogTemp,Display,TEXT("Ferry tests | repair required, wrong partner and unknown flags rejected"));
