                using Leg=FAquilaOrbitBattle::ETrace;
                if (!TestTrue(TEXT("A later friendly visit offers the same trail, even after reloading"),
                    Port.Launch(Mera) && Reload() && !B.FollowSignal() && Stale.Load(Bay) &&
                    Port.AcceptTrail() && !Stale.AcceptTrail() && Stale.bFault && !Port.AcceptTrail() &&
                    !B.DeployGuards() && !Port.SignMine() && !Port.AcceptRescue() && B.Trace==Leg::First))
                    return false;
                Invalid=Port;
                Invalid.Battle.Trace=Leg(9);
                if (!TestTrue(TEXT("Reject an unknown signal"),!Invalid.Save())) return false;
                Invalid=Port;
                Invalid.Bases[0].Depots=2;
                if (!TestTrue(TEXT("Reject a cache from the wrong crew"),!Invalid.Save())) return false;
                B.Ships.Reset();
                B.bHarvesting=B.bSalvaging=B.bMiner=false;
                B.Navigate(B.SignalPoint()+FVector(211.,0.,0.));
                B.Tick(9.f);
                if (!TestTrue(TEXT("Stop in scan range or leave without supplies"),B.Trace==Leg::First &&
                    !B.bMoving && Return() && !Port.Bases[0].Depots && Port.Bases[0].Stock==25)) return false;
                for (bool LoseCache : {true,false})
                {
                    const int32 StockBefore=Port.Bases[0].Stock;
                    if (!TestTrue(TEXT("Retry without another warning"),Port.Launch(Mera) &&
                        B.Ambush==Trap::None && Port.AcceptTrail())) return false;
                    B.Ships.Reset();
                    B.bHarvesting=B.bSalvaging=B.bMiner=false;
                    B.Navigate(B.SignalPoint()+FVector(210.,0.,0.));
                    B.Tick(9.f);
                    if (!TestTrue(TEXT("Manual scan at the boundary, then save en route"),
                        B.Trace==Leg::Second && B.FollowSignal())) return false;
                    B.Tick(.5f);
                    const FVector Goal=B.Waypoint;
                    if (!TestTrue(TEXT("Resume flight to second signal"),Port.Save() && Reload() &&
                        B.Trace==Leg::Second && B.bMoving && B.Waypoint.Equals(Goal))) return false;
                    B.Tick(8.f);
                    if (!TestTrue(TEXT("Depot only after two signals"),Port.Save() && Reload() &&
                        B.Trace==Leg::Depot && B.FollowSignal())) return false;
                    B.Tick(8.f);
                    if (!TestTrue(TEXT("No credit yet"),Port.Save() && Reload() && B.HasCache() &&
                        !B.FollowSignal() && !B.Landed && !B.Ore && !Port.Bases[0].Depots &&
                        Port.Bases[0].Stock==StockBefore-B.Fit.Cost())) return false;
                    if (LoseCache)
                    {
                        B.Extract();
                        B.EscapeLeft=B.Shield=B.Hull=0.f;
                        B.bLost=true;
                        if (!TestTrue(TEXT("Loss leaves a wreck and no reward"),
                            Port.Save() && Reload() && Port.Resolve() && Reload() && !Port.Bases[0].Depots &&
                            Port.Bases[0].Stock<StockBefore && Port.WreckAt(Mera) && Port.Build(0,0))) return false;
                    }
                    else if (!TestTrue(TEXT("One reward, independent of a nearby wreck and vault"),
                        Return() && Port.Bases[0].Stock==StockBefore+5 && Port.Bases[0].Secured==3 &&
                        Port.Bases[0].Depots==1 && !Port.DeliveryId.IsValid() && Port.WreckAt(Mera) &&
                        Port.Launch(Mera) && Reload() && !Port.TrailAvailable() && !Port.AcceptTrail() &&
                        B.CanShare() && Return() && Port.Bases[0].Stock==StockBefore+5)) return false;
                }
                UE_LOG(LogTemp,Display,TEXT("Depot tests | scan boundary, resume, decline, loss, retry and one reward verified"));
#include "AquilaRebuildTests.inl"
