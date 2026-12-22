    // Changing conversation screens has no economic effects. A signed split
    // is an alternative to the surface sortie, never an extra delivery.
    {
        const auto Inland=AquilaAtlas::Describe(0,Ocean.System,(Ocean.Planet+1)%AquilaAtlas::Planets);
        B.BeginRaid(Inland,Stock);
        TestFalse(TEXT("No inland deal"),B.CanHail() || B.ShareMine());
        B.Begin(Ocean);
        TestFalse(TEXT("No patrol deal"),B.CanHail() || B.ShareMine());
        TestTrue(TEXT("Delegate stable by site"),Ocean.LinkedEnvoy()!=AquilaAtlas::Describe(1,Ocean.System,Ocean.Planet).LinkedEnvoy() &&
            Ocean.LinkedEnvoy()==AquilaAtlas::Describe(0,Ocean.System,Ocean.Planet).LinkedEnvoy());
        StartCoast(1);
        B.Extract();
        TestFalse(TEXT("Never sign while jumping"),B.CanHail() || B.ShareMine());
        StartCoast(1);
        TestTrue(TEXT("Choosing force ends talks"),B.DeployGuards() && !B.CanHail() && !B.ShareMine());
        StartCoast(1);
        B.Landed=B.Delivered[0]=B.Fit.Capacity();
        TestTrue(TEXT("A full hold cannot sign"),B.CanHail() && !B.ShareMine() && !B.Ore && !B.bSharedMine);
        StartCoast(1);
        B.Landed=B.Delivered[0]=B.Fit.Capacity()-1;
        B.bSalvaging=true;
        B.Wrecks.Add({B.Flagship,false,1});
        B.Tick(.04f);
        if (!TestTrue(TEXT("Honor a shuttle reservation"),B.ShuttleLoad()==1 && !B.ShareMine() && !B.bSharedMine)) return false;
        for (int32 Band=1;Band<=5;++Band)
        {
            StartCoast(Band);
            B.Fit.Gear[0]=0;
            B.Landed=B.Delivered[0]=B.Fit.Capacity()-1;
            if (!TestTrue(TEXT("Trade without a pack, once per trip, at site grade"),
                B.CanShare() && B.ShareMine() && !B.ShareMine() && !B.Landing.Tick &&
                B.Landed==B.Fit.Capacity() && B.Delivered[Band]==1 && B.Ore==1 &&
                Save(B,Bytes) && RaidTag(Bytes)==0x36455657 && Restore(Copy,Bytes) &&
                Copy.bSharedMine && Copy.CanHail() && !Copy.ShareMine() && !Copy.DeployGuards() &&
                Save(Copy,Other) && Bytes==Other)) return false;
        }
        StartCoast(1);
        B.Opening.Roles[0]=EAquilaWalkerOrder::Siege;
        B.Opening.Roles[1]=EAquilaWalkerOrder::Flight;
        if (!TestTrue(TEXT("Keep the pack and the plan, block repeat deals and deployments"),
            B.ShareMine() && Save(B,Bytes) && Restore(Copy,Bytes) && !Copy.DeployGuards() &&
            !Copy.ShareMine() && Copy.Fit.Gear[0]==1 && Copy.Opening.Roles[1]==EAquilaWalkerOrder::Flight &&
            !Copy.Landing.Tick && Copy.Ore==1 && Copy.Landed==1)) return false;
        B.Ore=0;
        TestFalse(TEXT("Reject missing ore"),Save(B,Bytes));
        B.Ore=1;
        B.Delivered[0]=1;
        B.Delivered[1]=0;
        TestFalse(TEXT("Reject wrong grade"),Save(B,Bytes));
        B.Delivered[0]=0;
        B.Delivered[1]=1;
        B.Landing.Begin(1);
        TestFalse(TEXT("A signed receipt precludes a battle"),Save(B,Bytes));
        StartCoast(1);
        TestTrue(TEXT("No inherited contract"),!B.bSharedMine && B.CanShare() && B.DeployGuards());
        UE_LOG(LogTemp,Display,TEXT("First contact | five grades, shuttle reservation, eligibility, reload and exclusive rewards verified"));
    }
