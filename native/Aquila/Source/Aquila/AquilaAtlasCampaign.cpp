#include "AquilaAtlas.h"
#include "AquilaWood.h"
#include "AquilaGameMode.h"
#include "AquilaOrbitStage.h"
#include "Engine/World.h"

namespace AquilaPorts
{
    int32 Cycle(const TMap<int32,FAquilaBase>& Bases,int32 After,int32 Exclude=INDEX_NONE)
    {
        int32 First=MAX_int32, Next=MAX_int32;
        for (const auto& Port : Bases)
        {
            if (Port.Key==Exclude) continue;
            First=FMath::Min(First,Port.Key);
            if (Port.Key>After) Next=FMath::Min(Next,Port.Key);
        }
        return Next!=MAX_int32 ? Next : First!=MAX_int32 ? First : INDEX_NONE;
    }
}

// The local shipyard and the shared Treasure Room are separate journals. Keep
// the pending delivery until both the boxes and their single-use ID are durable.
bool AAquilaAtlas::Deliver()
{
    auto& Hold=Mode->Cargo;
    if (Yard.bActive && Yard.CrewTicket.IsValid())
        return !Mode->bCargoFault && Hold.Board(Yard.CrewTicket);
    if (!Yard.DeliveryId.IsValid()) return true;
    if (Mode->bCargoFault || !(Yard.CrewTicket.IsValid() ?
        Hold.ReturnCrew(Yard.CrewTicket,Yard.bScoutLost,Yard.ShipLost(),Yard.Delivery,Yard.DeliveryIron,
            Yard.DeliveryTimber,Yard.DeliveryWoodKind,Yard.DeliveryForestDanger) :
        Hold.Deposit(Yard.Delivery,Yard.DeliveryId,Yard.DeliveryIron,Yard.DeliveryTimber,
            Yard.DeliveryWoodKind,Yard.DeliveryForestDanger)))
    {
        Mode->bCargoFault=true;
        return false;
    }
    return Yard.AckDelivery();
}

void AAquilaAtlas::OpenCampaign()
{
    HeldRecall[0]=HeldRecall[1]=0;
    Outcome.Reset();
    Yard=FAquilaShipyard();
    SinceCheckpoint=0.f;
    bPortFault=Mode->bCargoFault || !Yard.Load(Mode->ShipyardDirectory()) ||
        (Yard.bActive && Yard.Battle.Landing.CoverTick && !Mode->Cargo.HasCover()) || !Deliver();
    if (bPortFault)
    {
        ReturnToMap(Universe);
        return;
    }
    if (Yard.TimberRun.Active())
    {
        const auto& Plan=Yard.TimberRun;
        DockAt(Plan.Port,Plan.Star,Plan.Planet);
        OpenKestrel();
        return;
    }
    if (Yard.bActive)
    {
        const auto& D=Yard.Battle.World;
        HomePort=Region=D.Galaxy;
        Star=D.System;
        Sector=Star/AquilaAtlas::Stars;
        Planet=D.Planet;
        AtStage(Raid);
        return;
    }
    if (!Yard.Bases.Contains(HomePort)) HomePort=AquilaPorts::Cycle(Yard.Bases,INDEX_NONE);
    if (Plane==Berth && Yard.Bases.Contains(Region)) DockAt(Region,Star,Planet);
    else if (Plane>=Orbit) ReturnToMap(Universe);
}

void AAquilaAtlas::SaveRun()
{
    if (!bCampaign || (!Yard.bActive && !Yard.TimberRun.Active()) || bPortFault) return;
    if (!Yard.Save()) bPortFault=true;
    SinceCheckpoint=0.f;
}

void AAquilaAtlas::AtStage(int32 LayerIndex)
{
    Plane=LayerIndex;
    bDirty=true;
    Frame();
    if (!Stage) Stage=GetWorld()->SpawnActor<AAquilaOrbitStage>(GetActorLocation(),FRotator::ZeroRotator);
    if (Stage) Stage->SetActorHiddenInGame(false);
}

void AAquilaAtlas::ReturnToMap(int32 LayerIndex)
{
    if (Stage) Stage->SetActorHiddenInGame(true);
    Plane=LayerIndex;
    bDirty=true;
    Frame();
}

void AAquilaAtlas::DockAt(int32 G,int32 SystemId,int32 PlanetId)
{
    Draft=FAquilaLandingPlan{};
    Selection[Universe]=Point+G;
    Selection[Galaxy]=Point+SystemId%AquilaAtlas::Stars;
    Region=G;
    Star=SystemId;
    Sector=Star/AquilaAtlas::Stars;
    Planet=PlanetId;
    if (Yard.Bases.Contains(G)) HomePort=G;
    FreightTarget=AquilaPorts::Cycle(Yard.Bases,INDEX_NONE,G);
    AtStage(Berth);
}

void AAquilaAtlas::PatrolRoute(int32 G)
{
    // Offer an approachable first trip without changing the chart's generated danger.
    int32 Candidate=0;
    while (Candidate+1<AquilaAtlas::Stars*AquilaAtlas::Sectors && AquilaAtlas::Risk(G,Candidate)!=1)
        ++Candidate;
    DockAt(G,Candidate,0);
}

bool AAquilaAtlas::CampaignOrder(int32 Key)
{
    if (bPortFault || Mode->bCargoFault) return true;
    if (Plane==Raid)
    {
        auto& B=Yard.Battle;
        if (B.EscapeLeft>0.f || !Yard.bActive) return true;
        if (ContactOrder(Key)) return true;
        if (Key==SendGuards)
        {
            if (!B.Landing.Tick)
            {
                if (!B.DeployGuards()) return true;
                SaveRun();
                if (bPortFault) return true;
            }
            ToggleSurface();
            return true;
        }
        if (Key==Extract) B.Extract();
        else if (Key==ApproachPod) { if (!B.ApproachPod()) return true; }
        else if (Key==EvadeMines) { if (!B.TakeRoute()) return true; }
        else if (Key==TrackSignal) { if (!B.FollowSignal()) return true; }
        else if (Key==WreckSignal) { if (!B.OrderRecovery()) return true; }
        else if (Key==Hunt) B.Hunt();
        else if (Key==Defend) B.Defend();
        else if (Key==Mine) B.Harvest();
        else if (Key==Collect) B.Salvage();
        else if (Key==StartWave) B.SkipBreak();
        else if (Key>=Service && Key<Service+4) B.Service(Key-Service);
        else return true;
        SaveRun();
        return true;
    }
    Outcome.Reset();
    if (Key==WreckSignal && Plane<=Galaxy)
    {
        if (const auto* W=Yard.FirstWreck(Plane==Universe ? INDEX_NONE : Region))
            DockAt(W->Galaxy,W->System,W->Planet);
        return true;
    }
    if (Plane==System && Planet>=0 && Key==Explore)
    {
        DockAt(Region,Star,Planet);
        return true;
    }
    if (Key==LocalBase)
    {
        PatrolRoute(Plane==Universe ? FMath::Max(HomePort,0) : Region);
        return true;
    }
    if (Plane!=Berth) return Key==Resume;
    if (Key>=Visit && Key<Visit+ViewCount)
    {
        VisitDeck(Key-Visit);
        return true;
    }
    if (Key==ExitDeck) { VisitDeck(ApproachView); return true; }
    if (Key==Manifest) { VisitDeck(Navigation); return true; }
    // The arrow keys can change the subject without planting a second
    // catalog in the sky. Only inspection is available through this path.
    if (Deck==Construction && Course<=0.f && !bPortFault && !Mode->bCargoFault &&
        Key>=Catalog && Key<=Catalog+AquilaShipyard::HarvesterTier) return FoundryOrder(Key);
    if (!Nodes.ContainsByPredicate([Key](const auto& N){ return N.Key==Key; })) return true;
    if (Deck==Muster && Key>=RoleSwitch && Key<RoleSwitch+8)
    {
        Draft.Roles[(Key-RoleSwitch)/4]=EAquilaWalkerOrder((Key-RoleSwitch)%4);
        return true;
    }
    if (Key==CashSupply || Key==FitRecycler || Key==FitRelay)
    {
        const int64 Now=FDateTime::UtcNow().ToUnixTimestamp();
        if (Key==CashSupply)
        {
            if (Yard.CollectSupplies(Region,Now)) Discharge=1.f;
        }
        else Yard.ToggleModule(Region,Key==FitRecycler ? AquilaShipyard::Recycler : AquilaShipyard::Relay,Now);
        bPortFault=Yard.bFault;
        return true;
    }
    if (Deck==Construction && FoundryOrder(Key)) return true;
    if (Key>=Inspect) return true;
    bool Accepted=true;
    if (Key==Chart) ReturnToMap(Galaxy);
    else if (Key==Bread) ReturnToMap(Universe);
    else if (Key==Bread+System) ReturnToMap(System);
    else if (Key==NextPort)
    {
        const int32 Next=AquilaPorts::Cycle(Yard.Bases,Region,Region);
        if (Next!=INDEX_NONE) PatrolRoute(Next);
    }
    else if (Key==FoundBase)
    {
        if (Yard.Found(Region)) { HomePort=Region; VisitDeck(ApproachView); }
    }
    else if (Key==Growth) Accepted=Yard.Grow(Region);
    else if (Key==Shift) Accepted=Yard.Work(Region);
    else if (Key==PortNext) FreightTarget=AquilaPorts::Cycle(Yard.Bases,FreightTarget,Region);
    else if (Key==Freight) Accepted=Yard.Send(Region,FreightTarget);
    else if (Key>=SelectHull && Key<SelectHull+4) Accepted=Yard.Pick(Region,Key-SelectHull);
    else if (Key>=Pack && Key<Pack+5) Accepted=Yard.Gear(Region,Key-Pack,1);
    else if (Key>=Unpack && Key<Unpack+5) Accepted=Yard.Gear(Region,Key-Unpack,-1);
    else if (Key==Launch && Yard.Launch(AquilaAtlas::Describe(Region,Star,Planet),Mode->Cargo.NextEscort(),Draft))
    {
        Draft=FAquilaLandingPlan{};
        if (!Deliver()) { bPortFault=true; Mode->bCargoFault=true; return true; }
        SinceCheckpoint=0.f;
        Travel(Launch);
    }
    bPortFault=Yard.bFault;
    if (Plane==Berth && Key!=NextPort && Key!=PortNext && (!Accepted || Key==Growth || Key==Shift || Key==Freight))
    {
        LastDockOrder=Key;
        Feedback=Yard.Status;
        Notice=2.f;
    }
    return true;
}

void AAquilaAtlas::TickWithRecalls(float Seconds)
{
    auto& B=Yard.Battle;
    if ((!HeldRecall[0] && !HeldRecall[1]) || !FMath::IsFinite(Seconds))
    {
        B.Tick(Seconds);
        return;
    }

    // Leave the accumulator in Battle. While a key is held, feed at most
    // one step per call, even on a slow frame. 1/32 is exact and below 1/30.
    Seconds=FMath::Min(Seconds,120.f);
    while (Seconds>0.f && (HeldRecall[0] || HeldRecall[1]))
    {
        const float Slice=FMath::Min(Seconds,1.f/32.f);
        B.Tick(Slice);
        Seconds-=Slice;
        const auto& L=B.Landing;
        if (B.bLost || B.bExtracted || B.EscapeLeft>0.f || !L.Defended() || L.Practice.bActive)
        {
            HeldRecall[0]=HeldRecall[1]=0;
            break;
        }
        for (int32 Side=0;Side<2;++Side)
        {
            const int32 Pickup=HeldRecall[Side];
            if (!Pickup || (L.Tick<Pickup && L.LiftExposed(Side))) continue;
            HeldRecall[Side]=0;
            // A loss on the stow tick wins. The normal command rechecks
            // legality and saves the same tick that replay will consume.
            if (L.Tick==Pickup && L.CanRecall(Side)) RecallDropship(Side);
            if (bPortFault) return;
        }
    }
    if (Seconds>0.f) B.Tick(Seconds);
}

void AAquilaAtlas::RunRaid(float Seconds)
{
    // A channel freezes the entire raid together, including both collection crews.
    if (Call!=ECall::Closed) return;
    if (bVisiting) { AdvanceVisit(Seconds); return; }
    if (!Yard.bActive || bPortFault || Mode->bCargoFault) return;
    auto& B=Yard.Battle;
    if (B.Incoming())
    {
        Choose(HailMine);
        return;
    }
    const auto Ambush=B.Ambush;
    const int32 Fuse=B.Fuse();
    const int32 Before=B.Landed, WaveBefore=B.Wave;
    const auto Aid=B.Rescue;
    const auto Trail=B.Trace;
    const int32 Air=B.AirLeft, Held=B.Transfer;
    const bool Resting=B.BreakLeft>0.f;
    TickWithRecalls(Seconds);
    if (bPortFault) return;
    if (B.bLost || B.bExtracted)
    {
        const bool Lost=B.bLost;
        const auto MineResult=B.Ambush;
        const bool Cache=B.HasCache();
        const bool Donated=B.Supplied(),Relay=B.World.LinkedEnvoy();
        const bool Crewed=Yard.CrewTicket.IsValid(), PilotLost=B.ScoutRounds==INDEX_NONE;
        const int32 HullId=Yard.Serial, Haul=B.Landed, Ore=B.Ore, Iron=B.DrilledIron();
        const int32 Timber=B.HarvestedTimber();
        const bool SealedTimber=B.Landing.TimberLoads>0;
        const bool Rescued=B.Recovery==FAquilaOrbitBattle::ERecovery::Aboard;
        const auto Plans=Yard.PendingDesign;
        if (!Yard.Resolve() || !Deliver())
        {
            bPortFault=true;
            return;
        }
        ArrivalTime=Time;
        ReturnedCases=Lost ? -1 : Haul;
        const FString Cargo=AquilaShipyard::CrateCount(Haul);
        Outcome=Lost ? FString::Printf(TEXT("Ship %d lost  /  %s\nWreck marked on chart."),HullId,*Cargo) :
            FString::Printf(TEXT("Secured  %s  /  %d ore"),*Cargo,Ore);
        if (Plans!=EAquilaCutterKit::Stock)
            Outcome+=Lost ? TEXT("\nCutter plans lost.") : Plans==EAquilaCutterKit::Silk ?
                TEXT("\nSilk drive ready to try  [T]") : TEXT("\nIce shield ready to try  [T]");
        if (Rescued && !Lost) Outcome+=TEXT("\nWreck cargo recovered.");
        if (Iron && !Lost) Outcome+=FString::Printf(TEXT("\nMountain mine  /  +%d iron"),Iron);
        if (Timber && !Lost) Outcome+=SealedTimber ?
            FString::Printf(TEXT("\n%d logs sealed  /  Open in Treasure Room"),Timber) :
            FString::Printf(TEXT("\nForest  /  +%d Pine"),Timber);
        if (MineResult==FAquilaOrbitBattle::EAmbush::Evaded) Outcome+=TEXT("\nMinefield avoided.");
        if (MineResult==FAquilaOrbitBattle::EAmbush::Hit) Outcome+=TEXT("\nMine blast  /  45 damage");
        if (Donated) Outcome+=Relay ? TEXT("\nRelay restored  /  5 sent") : TEXT("\nSea wall restored  /  5 sent");
        else if (Cache) Outcome+=Lost ? TEXT("\nCache lost.") : TEXT("\nRaider depot  /  +5 supplies");
        else if (Trail!=FAquilaOrbitBattle::ETrace::None) Outcome+=TEXT("\nTrail left open.");
        if (Aid==FAquilaOrbitBattle::ERescue::Aboard)
            Outcome+=Lost ? TEXT("\nRescue lost.") : TEXT("\nTwo rescued  /  +4 supplies");
        else if (Aid==FAquilaOrbitBattle::ERescue::Missed) Outcome+=TEXT("\nBeacon lost.");
        if (Crewed) Outcome+=Lost ? TEXT("\nBoth robots lost") :
            PilotLost ? TEXT("\nScout lost") : TEXT("\nBoth robots home");
        DockAt(Region,Star,Planet);
        return;
    }
    SinceCheckpoint+=Seconds;
    if (Trail!=B.Trace || Aid!=B.Rescue || (B.Assisting() && (Air/30!=B.AirLeft/30 || (!Held && B.Transfer))))
        BeaconTone();
    if (Ambush!=B.Ambush || (B.Armed() && Fuse/30!=B.Fuse()/30)) MineTone();
    if (SinceCheckpoint>=5.f || Trail!=B.Trace || Aid!=B.Rescue || Ambush!=B.Ambush || B.Landed!=Before ||
        WaveBefore!=B.Wave || Resting!=(B.BreakLeft>0.f))
        SaveRun();
    if (bGround) { UpdateLens(); return; }
    if (bAutoFrame) Follow(B,Seconds);
    const auto* W=Yard.WreckAt(B.World);
    if (Stage) Stage->Render(B,B.World,Time,W ? W->Tier : INDEX_NONE);
}
