    // Four real launches, each at the same address. Reload between trips.
    // Skip uneventful transit, retaining the ordinary fixed-step fight and jump.
    int32 TripIndex=0;
    template<typename TPress>
    bool VisitMine(A& Map,int32 N,bool Linked,bool Film,TPress& Press)
    {
        using Visit=FAquilaShipyard::EVisit;
        using Channel=A::ECall;
        auto& Y=Map.Yard;
        auto& B=Y.Battle;
        const Visit Prior[]={Visit::Unknown,Visit::Shared,Visit::Guards,Visit::Shared};
        const int32 ExpectedOre[]={1,2,0,2};
        const TCHAR* Greeting[]={TEXT("first"),TEXT("welcome"),TEXT("wary"),TEXT("restored")};
        const TCHAR* Terms[]={TEXT("split"),TEXT("bonus"),TEXT("repair"),TEXT("reward")};
        const TCHAR* Deal[]={TEXT("share"),TEXT("guards"),TEXT("peace"),TEXT("trusted")};
        const TCHAR* Chapter=nullptr;
        if (Phase==1)
        {
            if (!N)
            {
                if (!TripIndex)
                {
                    if (Linked)
                    {
                        ContactGalaxy=TourGalaxy-1;
                        ContactStar=24;
                    }
                    Map.DockAt(ContactGalaxy,ContactStar,1);
                    Map.Draw();
                    if (!Order(A::FoundBase)) return Fail(TEXT("Return visit base"));
                }
                if (!ViewPort(A::Outfitting)) return Fail(TEXT("Return visit fitting"));
                if (!TripIndex) Chapter=TEXT("yard");
            }
            if (N==32)
            {
                if (!Order(A::Launch)) return Fail(TEXT("Return launch order"));
                Next();
                return false;
            }
        }
        else if (Phase==2)
        {
            if (Map.Plane!=A::Raid || !Y.bActive || B.World.LinkedEnvoy()!=Linked || B.World.Danger!=1 ||
                Y.LastVisit(B.World)!=Prior[TripIndex] || Y.OfferedOre(B.World)!=ExpectedOre[TripIndex] || InVault()!=Boxes)
                return Fail(TEXT("Previous mine decision or cargo changed"));
            if (!N)
            {
                if (!Press(A::HailMine) || Map.Call!=Channel::Greeting || !ClearChannel(Map))
                    return Fail(TEXT("Returning greeting"));
                Chapter=Greeting[TripIndex];
            }
            if (N==102)
            {
                if (!Press(A::ProposeSplit) || Map.Call!=Channel::Terms || B.bSharedMine)
                    return Fail(TEXT("Return terms"));
                Chapter=Terms[TripIndex];
            }
            if (N==179)
            {
                if (TripIndex==1)
                {
                    if (!Press(A::EndCall) || !Press(A::SendGuards) || !Map.bGround ||
                        B.bSharedMine || B.Fit.Gear[0]!=0) return Fail(TEXT("Guard decision"));
                    Map.RunRaid(10.25f);
                    Map.SetLens(A::EGroundLens::Chase);
                    Map.Draw();
                }
                else
                {
                    if (!Press(A::SignSplit) || !B.bSharedMine || B.SignedOre!=ExpectedOre[TripIndex] ||
                        B.Ore!=B.SignedOre || B.Landed!=1 || B.Fit.Gear[0]!=1 || B.Landing.Tick)
                        return Fail(TEXT("Incorrect return shipment"));
                    FAquilaShipyard Saved;
                    if (!Saved.Load(Mode.ShipyardDirectory()) || Saved.LastVisit(B.World)!=Prior[TripIndex] ||
                        !Saved.Battle.bSharedMine || Saved.Battle.SignedOre!=B.SignedOre || Saved.SignMine() ||
                        Saved.Battle.DeployGuards()) return Fail(TEXT("Reload signed return"));
                }
                Chapter=Deal[TripIndex];
            }
            if (N==276)
            {
                if (Map.bGround)
                {
                    Map.RunRaid(29.f);
                    if (B.Landing.Tick!=FAquilaLanding::End || !B.Landing.bWon || B.ShoreCargo!=2)
                        return Fail(TEXT("Return surface victory"));
                    Map.ToggleSurface();
                    Map.Draw();
                }
                else if (!Press(A::EndCall)) return Fail(TEXT("Close return call"));
                Boxes+=B.Landed;
                UE_LOG(LogTemp,Display,TEXT("Visit order | %d | %s | %s | %d ore | %d hold | %d pack"),
                    TripIndex+1,Linked ? TEXT("Mera") : TEXT("Choir"),Deal[TripIndex],B.Ore,B.Landed,B.Fit.Gear[0]);
                if (!Press(A::Extract) || B.EscapeLeft<=0.f) return Fail(TEXT("Return jump"));
                Next();
            }
        }
        else if (Phase==3 && N>=14)
        {
            if (Y.bActive) Map.RunRaid(4.1f);
            const auto World=AquilaAtlas::Describe(ContactGalaxy,ContactStar,1);
            if (Y.bActive || Y.ShipLost() || Map.Plane!=A::Berth || Map.bPortFault || Y.DeliveryId.IsValid() ||
                !Y.Load(Mode.ShipyardDirectory()) || Y.LastVisit(World)!=(TripIndex==1 ? Visit::Guards : Visit::Shared) ||
                !Mode.LoadCargo() || InVault()!=Boxes || Y.Bases.FindChecked(ContactGalaxy).Secured!=Boxes)
                return Fail(TEXT("Reload resolved mine visit"));
            Map.Draw();
            UE_LOG(LogTemp,Display,TEXT("Visit home | %d | %d stored | %d supplies"),
                TripIndex+1,Boxes,Y.Bases.FindChecked(ContactGalaxy).Stock);
            if (++TripIndex<4) { Phase=1; CueFrame=0; }
            else { Chapter=TEXT("home"); Next(); }
        }
        else if (Phase==4 && N>=50)
        {
            UE_LOG(LogTemp,Display,TEXT("Visits verified | %d frames | %d crates | 4 trips | 4 reloads"),ContactFrames,Boxes);
            return true;
        }
        if (Chapter) UE_LOG(LogTemp,Display,TEXT("Visit mark | %s | %d"),Chapter,ContactFrames);
        if (Film || Chapter)
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Visit%04d.png"),ContactFrames++),true,false);
        return false;
    }
