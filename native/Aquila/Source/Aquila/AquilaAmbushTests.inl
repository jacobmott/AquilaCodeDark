                using Trap=FAquilaOrbitBattle::EAmbush;
                if (!TestTrue(TEXT("Only a rescued ally at a friendly address calls back"),
                    Port.ExpectWarning(Mera) && !Port.ExpectWarning(Choir) &&
                    !Port.ExpectWarning(AquilaAtlas::Describe(0,12,1)) && Port.Launch(Mera) &&
                    Reload() && B.Incoming() && !Port.AcceptRescue() && !B.DeployGuards() &&
                    !Port.SignMine() && !Port.AcceptTrail() && !B.TakeRoute())) return false;
                B.Tick(30.f);
                if (!TestTrue(TEXT("No simulation under the warning"),B.Fuse()==240 && B.Shield==100.f)) return false;
                Invalid=Port;
                Invalid.Bases[0].Warned=2;
                if (!TestTrue(TEXT("A different crew cannot warn this port"),!Invalid.Save())) return false;
                Invalid=Port;
                Invalid.Battle.Ambush=Trap::Evaded;
                if (!TestTrue(TEXT("Reject a premature result"),!Invalid.Save())) return false;
                B.Ambush=Trap::Armed;
                B.Ships.Reset();
                B.bHarvesting=B.bSalvaging=B.bMiner=false;
                auto Jump=B;
                Jump.Extract();
                Jump.Tick(4.1f);
                if (!TestTrue(TEXT("A jump can beat the blast"),Jump.bExtracted && Jump.Shield==100.f &&
                    Jump.AmbushValid() && !Jump.TakeRoute())) return false;
                auto Fatal=B;
                Fatal.Shield=0.f;
                Fatal.Hull=40.f;
                Fatal.Tick(4.01f);
                Fatal.Extract();
                Fatal.Tick(4.f);
                if (!TestTrue(TEXT("Lethal blast beats simultaneous departure"),Fatal.bLost &&
                    !Fatal.bExtracted && Fatal.Ambush==Trap::Hit && Fatal.AmbushValid())) return false;
                auto Edge=B;
                Edge.Flagship=Edge.MineCenter()+FVector(Edge.BlastRadius,0.,0.);
                Edge.Shield=20.f;
                Edge.Tick(7.97f);
                if (!TestTrue(TEXT("One tick remains on the boundary"),Edge.Fuse()==1 && Edge.Shield==20.f))
                    return false;
                Edge.Tick(.04f);
                Edge.Tick(8.f);
                if (!TestTrue(TEXT("Only overflow hurts the hull, once"),Edge.Ambush==Trap::Hit &&
                    !Edge.Shield && Edge.Hull==75.f)) return false;
                auto Free=B;
                Free.Navigate(B.MineCenter()+FVector(B.BlastRadius+1.,0.,0.));
                Free.Tick(8.01f);
                if (!TestTrue(TEXT("Manual course clears the ring too"),Free.Ambush==Trap::Evaded &&
                    Free.Shield==100.f && !Free.TakeRoute())) return false;
                if (!TestTrue(TEXT("Take the survivor route"),B.TakeRoute() && !B.DeployGuards() && !B.CanHail()))
                    return false;
                B.Tick(1.4f);
                const int32 Fuse=B.Fuse();
                if (!TestTrue(TEXT("Exact saved fuse, waypoint and stale guard"),
                    Port.Save() && Stale.Load(Bay) && Reload() && B.Armed() && B.Fuse()==Fuse &&
                    B.bMoving && B.Waypoint.Equals(B.SafePoint()))) return false;
                B.Tick(7.f);
                if (!TestTrue(TEXT("One warning and same ore offer after blast"),
                    B.Ambush==Trap::Evaded && B.Shield==100.f && Port.Save() && !Stale.Save() &&
                    Reload() && !Port.AcceptRescue() && Port.TrailAvailable() && Port.SignMine() &&
                    !Port.AcceptTrail() && B.Ore==2 && Return() &&
                    Port.Bases[0].Stock==25 && !Port.ExpectWarning(Mera) && Port.Helped(Mera) &&
                    Port.Launch(Mera) && B.Ambush==Trap::None && B.CanShare() && Return())) return false;
                UE_LOG(LogTemp,Display,TEXT("Ambush tests | crew, freeze, saved fuse, boundary, blast, jump, manual course and one warning verified"));
#include "AquilaDepotTests.inl"
