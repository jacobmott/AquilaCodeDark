#include "AquilaAtlas.h"
#include "AquilaWood.h"
#include "AquilaGameMode.h"
#include "AquilaOrbitStage.h"
#include "AquilaTune.h"

void AAquilaAtlas::DrawRaid()
{
    if (Call!=ECall::Closed) { DrawContact(); return; }
    // Patrol and extraction share the same pilot's chair. Its sockets change
    // tools with the mission, never the underlying orders or save state.
    Commands();
}

void AAquilaAtlas::Commands()
{
    namespace Tool=AquilaDockArt;
    using namespace AquilaOrbitArt;
    const bool RaidMode=Plane==Raid;
    const auto& B=RaidMode ? Yard.Battle : Visited.FindChecked(Current).Battle;
    const auto& D=B.World;
    const bool Jumping=B.EscapeLeft>0.f;
    const bool Clear=B.BreakLeft>0.f && !Jumping && !B.Armed();
    const bool Active=!B.bAway && !Jumping;
    const bool Fault=bPortFault || Mode->bCargoFault;

    // The canopy is part of the observer's vehicle. Local centimetres, X forward.
    // The roof is farthest away. The two hand rests slope down towards the seat.
    const FQuat Cabin=Look.Quaternion();
    auto WorldAt=[&](FVector P){ return Eye+Cabin.RotateVector(P); };
    auto Mount=[&](FVector P)
    {
        return Cabin*FRotationMatrix::MakeFromXZ(-P,FVector::UpVector).ToQuat();
    };
    auto Strut=[&](int32 Paint,FVector A,FVector C,double Width)
    {
        const FVector Span=C-A;
        Metal(Paint,WorldAt((A+C)*.5),{Span.Size(),Width,Width},Cabin*Span.ToOrientationQuat());
    };
    auto Socket=[&](FVector P,double R,int32 Key,int32 Kind,const FString& Tip,bool Lit)
    {
        const FQuat Face=Mount(P);
        const FVector At=WorldAt(P);
        Metal(Slate,At-Face.GetForwardVector()*R*.62,{R*.81,R*1.44,R*1.44},Face);
        Metal(Steel,At-Face.GetForwardVector()*R*1.62,{R*1.7,R*.91,R*.91},Face);
        Instrument(Key,At,R,Kind,Tip,Lit,Face);
    };
    // Individual shutter lamps on the lip of a drum. Even an empty drum
    // retains its sockets, with a separate warning lamp in the lower gap.
    auto Dial=[&](FVector P,double R,int32 Lit,int32 Slots,int32 Hue)
    {
        const FVector At=WorldAt(P);
        const FQuat Face=Mount(P);
        for (int32 J=0; J<Slots; ++J)
        {
            const double Angle=4.64*(double(J)/(Slots-1)-.5);
            const FQuat Turn=Face*FQuat(FVector::ForwardVector,Angle);
            const FVector Pin=At+Turn.GetUpVector()*R*1.19;
            const double Span=R*5.5/(Slots-1);
            Metal(Steel,Pin-Turn.GetForwardVector()*R*.29,{R*.58,Span,R*.39},Turn);
            Metal(J<Lit ? Hue : Slate,Pin+Turn.GetForwardVector()*R*.03,
                  {R*.08,Span*.61,R*.24},Turn);
        }
        Metal(Lit ? Hue : Scarlet,At-Face.GetUpVector()*R*1.08,{R*.23,R*.39,R*.14},Face);
    };

    // Overhead yoke. The same drum counts hostiles, ten-second intervals
    // between waves, then quarter seconds until extraction.
    const FVector Clock(166.,0.,50.);
    const int32 Hostiles=B.Threats();
    const int32 Ticks=Jumping ? FMath::CeilToInt(B.EscapeLeft*4.f) :
        Clear ? FMath::CeilToInt(B.BreakLeft*.1f) : Hostiles;
    const int32 LeadSeconds=int32(AquilaTune::Get(AquilaTune::OrbitAlarm));
    const bool Incoming=RaidMode && Clear && B.BreakLeft<=LeadSeconds;
    const int32 State=Fault ? Scarlet : Jumping ? Blue : Incoming ? Amber : Clear ? Mint : Hostiles ? Amber : Ice;
    Strut(Slate,{175.,0.,68.},{175.,0.,51.},8.);
    for (double S : {-1.,1.})
    {
        Strut(Slate,{96.,S*73.,43.},{166.,S*44.,64.},8.);
        Strut(Steel,{120.,S*72.,44.},{166.,S*51.,61.},2.1);
        Strut(Slate,{166.,S*44.,64.},{178.,0.,61.},9.);
        Strut(State,{163.,S*41.,61.},{171.,S*8.,58.},.45);
        if (Incoming)
        {
            // One pair of inlaid chevrons per second remaining. The last
            // pair stays beside the clock until the new wave is present.
            for (int32 I=0;I<LeadSeconds;++I)
            {
                const double Y=S*(12.+6.*I);
                const int32 Paint=I<B.BreakLeft ? Amber : Slate;
                for (double End : {-1.,1.})
                    Strut(Paint,{161.,Y+2.8*S,53.5+2.4*End},{161.,Y,53.5},1.15);
            }
        }
        Strut(Dark,{93.,S*78.,27.},{106.,S*63.,43.},6.8);
        Strut(Steel,{97.,S*67.,34.},{110.,S*63.,46.},3.);
        Strut(Ice,{95.,S*66.,35.},{105.,S*62.,43.},.36);
    }
    Socket({98.,-65.,33.},3.8,Menu,Tool::Return,RaidMode ?
        TEXT("Save and exit. Cargo stays at risk until extraction.") :
        TEXT("Menu. Open delivered crates in the Treasure Room."),false);
    Socket({98.,65.,33.},3.8,Home,Tool::Beacon,
        TEXT("Resume automatic framing. Drag right to look. Scroll to zoom. Click space to set course."),bAutoFrame);
    using RecoveryState=FAquilaOrbitBattle::ERecovery;
    if (RaidMode && B.Recovery!=RecoveryState::None && !Jumping)
    {
        const auto* W=Yard.WreckAt(D);
        const bool Ready=B.Recovery==RecoveryState::Ready;
        const bool Aboard=B.Recovery==RecoveryState::Aboard;
        const TCHAR* Hint=Aboard ? TEXT("Crate aboard\nJump home to keep it.") :
            B.Recovery==RecoveryState::Inbound ? TEXT("Crate inbound\nWait for docking.") :
            !Ready ? TEXT("Shuttle assigned\nOne slot reserved.") :
            B.FreeSlots()<=0 ? TEXT("Hold full\nTry next trip.") :
            TEXT("Send shuttle  [R]\nWait for a green light.");
        const FVector Signal(135.,22.,43.);
        Strut(Steel,{135.,22.,54.},Signal,3.);
        Socket(Signal,6.6,WreckSignal,Tool::Tug,(W ? W->Label()+TEXT("\n") : FString())+Hint,
            !Ready || B.FreeSlots()>0);
        Strut(Dark,{132.,19.,34.},{132.,28.,34.},2.1);
        Strut(Aboard ? Mint : Ready ? Amber : Ice,{130.8,19.6,33.8},{130.8,27.4,33.8},1.2);
    }
    using Aid=FAquilaOrbitBattle::ERescue;
    using TrailState=FAquilaOrbitBattle::ETrace;
    const TCHAR* TrailHint=B.Supplied() ? (D.LinkedEnvoy() ? TEXT("Relay restored.\nFive supplies delivered.") :
        TEXT("Sea wall restored.\nFive supplies delivered.")) :
        Jumping ? (B.HasCache() ? TEXT("Five supplies aboard.") : TEXT("Trail left open.")) :
        B.HasCache() ? TEXT("Jump to keep five supplies.\nHail [H] to give them back.") :
        B.Trace==TrailState::Depot ? TEXT("2 of 2 scanned. Dock [B]\nStop for five supplies.") :
        B.Trace==TrailState::Second ? TEXT("1 of 2 scanned. Next [B]\nStop at the violet light.") :
        TEXT("Scan both signals. Go [B]\nStop at each violet light.");
    FString RescueHint;
    const int32 HoldLeft=B.TransferTicks-B.Transfer;
    const int32 SpareTicks=B.AirLeft-HoldLeft;
    if (B.Assisting())
    {
        // Transfer wins a tie on the final tick. A new course resets the
        // transfer, so show the cost of moving before the player breaks lock.
        RescueHint=FString::Printf(TEXT("Air %.1f s\n"),((B.AirLeft+2)/3)*.1);
        if (SpareTicks<0) RescueHint+=TEXT("Too late to finish.\nRetry next trip.");
        else if (B.InReach())
            RescueHint+=FString::Printf(TEXT("Stay still for %.1f s\nMoving resets pickup."),((HoldLeft+2)/3)*.1);
        else if (SpareTicks<3) RescueHint+=TEXT("Stop at the pod now [B]");
        else RescueHint+=FString::Printf(TEXT("Approach pod [B]\nStop within %.1f s\nHold still for 3 s."),(SpareTicks/3)*.1);
    }
    else if (B.Rescue==Aid::Aboard) RescueHint=TEXT("Two aboard.\nFour supplies at home.");
    else if (B.Rescue==Aid::Missed) RescueHint=TEXT("Beacon lost.\nRetry next trip.");
    if (RaidMode && B.CanHail())
    {
        Strut(Steel,{135.,45.,55.},{135.,45.,44.},4.);
        FString Hail;
        if (Yard.CanVisitShore())
        {
            Hail=D.LinkedEnvoy() ? TEXT("Call Kes [H]") : TEXT("Call Neri [H]");
            Hail+=B.CanShare() ? TEXT("\nOre [1]   Visit [2]") : TEXT("\nVisit [2]");
            Hail+=TEXT("\nLand [Enter]   Orbit [G]");
            Hail+=Yard.FerryOpen(D) ? TEXT("\nFerry [B]   Ride [R]") : TEXT("\nBeacon [B]   Ride [R]");
            Hail+=TEXT("\nBells [2,4] Dive [6] Lens [3]");
        }
        else if (Yard.CanRebuild())
        {
            if (B.HasCache()) Hail=TEXT("Keep five by jumping home.\nHail [H]   Give back [2]");
            else
            {
                Hail=FString::Printf(TEXT("Send five from port [H]\n%d left if sent."),
                    Yard.Bases.FindChecked(D.Galaxy).Stock-AquilaShipyard::DepotReward);
                Hail+=B.CanShare() ? TEXT("\nOre [1]   Rebuild [2]") : TEXT("\nHold full. Rebuild [2]");
            }
            Hail+=D.LinkedEnvoy() ? TEXT("\nRestore the relay") : TEXT("\nRepair the sea wall");
            Hail+=TEXT("\nConfirm [Enter]   End [Esc]");
        }
        else if (B.Trace!=TrailState::None) Hail=FString(TEXT("Hail [H]   Leave [Esc]\n"))+TrailHint;
        else if (Yard.TrailAvailable() && !B.bSharedMine)
        {
            Hail=B.Ambush==FAquilaOrbitBattle::EAmbush::Hit ?
                TEXT("Mine blast  /  45 damage") : B.Ambush==FAquilaOrbitBattle::EAmbush::Evaded ?
                TEXT("Clear of the mines") : TEXT("Raider trail");
            Hail+=D.LinkedEnvoy() ? TEXT("\nCall Kes [H]") : TEXT("\nCall Neri [H]");
            Hail+=B.CanShare() ? TEXT("\nOre [1] or trail [2]") : TEXT("\nHold full. Trail [2]");
            Hail+=TEXT("\nBring home five supplies.\nAgree [Enter]   End [Esc]\nFollow signal [B]");
        }
        else if (B.Rescue!=Aid::None) Hail=TEXT("Hail [H]   Leave [Esc]\n")+RescueHint;
        else if (!B.bSharedMine && Yard.Mayday(D))
        {
            Dial({135.,45.,44.},6.6,18,18,Amber);
            Hail=Yard.MineBrief(D);
            Hail+=B.CanShare() ? TEXT("\nOre [1] or rescue [2]") : TEXT("\nHold full. Rescue [2]");
            Hail+=TEXT("\n18 s air. Hold 3 s.\nFour supplies on return.\nAgree [Enter]   End [Esc]\nApproach pod [B]");
        }
        else if (Yard.PendingDesign!=EAquilaCutterKit::Stock)
            Hail=Yard.PendingDesign==EAquilaCutterKit::Silk ? TEXT("Silk drive plans  [H]\n1 crate aboard. Extract to keep both.") :
                TEXT("Ice shield plans  [H]\n1 crate aboard. Extract to keep both.");
        else if (B.bSharedMine)
            Hail=FString::Printf(TEXT("Salt Reach  /  Agreement  [H]\n1 crate and %d ore aboard.\nNo landing. Extract to keep them."),B.SignedOre);
        else if (!B.CanShare())
            Hail=TEXT("Salt Reach [H]\nNo free slot for a crate.\nTrade next trip.");
        else
            Hail=Yard.MineBrief(D)+TEXT("\nHail [H]   Leave [Esc]")+
                (Yard.OfferedDesign(D)!=EAquilaCutterKit::Stock ? TEXT("\nOre [1]   Plans [2]\nAfter reply, agree [Enter]") :
                    TEXT("\nAfter each reply\nTalk [1]   Agree [Enter]"));
        Socket({135.,45.,44.},6.6,HailMine,Tool::Dish,Hail,true);
    }
    if (RaidMode && B.Armed())
    {
        const FVector Route(135.,-45.,44.);
        Strut(Steel,{135.,-45.,55.},Route,4.);
        const int32 Left=(B.Fuse()+29)/30;
        const bool OnRoute=B.bMoving && B.Waypoint.Equals(B.SafePoint());
        FString Guidance=FString::Printf(TEXT("Blast in %.1f s\n%s\n"),((B.Fuse()+2)/3)*.1,
            B.Exposed() ? TEXT("Inside the red ring.") : TEXT("Clear. Stay outside."));
        if (B.Exposed() && !Jumping)
        {
            const float Spill=FMath::Max(0.f,B.MineDamage-B.Shield);
            if (Spill>=B.Hull) Guidance+=TEXT("Lethal at current shield.\n");
            else if (Spill>0.f) Guidance+=FString::Printf(TEXT("Hull at risk  %.1f\n"),Spill);
            else Guidance+=FString::Printf(TEXT("Shield at risk  %.0f\n"),B.MineDamage);
        }
        Guidance+=Jumping ? TEXT("Jump charging.") : OnRoute ? TEXT("Following blue lights.") : TEXT("Follow blue lights [B]");
        Socket(Route,6.6,Jumping ? INDEX_NONE : EvadeMines,Tool::Beacon,Guidance,true);
        Dial(Route,6.6,Left,8,B.Exposed() ? Scarlet : Mint);
    }
    else if (RaidMode && B.Trace!=TrailState::None)
    {
        const FVector Signal(135.,-45.,44.);
        Strut(Steel,{135.,-45.,55.},Signal,4.);
        Socket(Signal,6.6,B.Tracking() && !Jumping ? TrackSignal : INDEX_NONE,
            B.Supplied() ? Tool::Tower : B.HasCache() ? Tool::Crate : Tool::Beacon,TrailHint,true);
        Dial(Signal,6.6,B.Supplied() ? 16 : 4*int32(B.Trace),16,B.Tracking() ? Amber : Mint);
    }
    else if (RaidMode && B.Rescue!=Aid::None)
    {
        const FVector Signal(135.,-45.,44.);
        Strut(Steel,{135.,-45.,55.},Signal,4.);
        Socket(Signal,6.6,B.Assisting() ? ApproachPod : INDEX_NONE,Tool::Pod,RescueHint,B.Rescue!=Aid::Missed);
        const bool Urgent=SpareTicks<0 || (!B.Transfer && B.AirLeft<=30*AquilaTune::Get(AquilaTune::CallLowAir));
        Dial(Signal,6.6,B.Rescue==Aid::Aboard ? 18 : (B.AirLeft+29)/30,18,
            Urgent ? Scarlet : B.Transfer ? Mint : Amber);
        if (B.Assisting())
        {
            // The air drum empties while these three lamps fill independently.
            for (int32 I=0;I<3;++I)
            {
                const double Y=Signal.Y+4.*(I-1);
                Strut(Steel,{132.,Y-1.7,33.8},{132.,Y+1.7,33.8},2.);
                const double Amount=FMath::Clamp(B.Transfer*3./B.TransferTicks-I,0.,1.);
                if (Amount>0.) Strut(SpareTicks<0 ? Scarlet : Mint,{130.8,Y-1.6,33.8},{130.8,Y-1.6+3.2*Amount,33.8},1.2);
            }
        }
    }
    else if (RaidMode && D.HasColony() && !Jumping && !B.bSharedMine)
    {
        const bool Started=B.Landing.Tick>0;
        FString H=TEXT("Salt Reach  /  G\n");
        if (!Started || B.ToolBerthOpen()) H+=AquilaWood::Survey(B.World)+AquilaWood::Protection(B.World,B.Fit.Tier)+TEXT("\n");
        if (!Started) H+=B.Fit.Gear[0]>0 ? TEXT("One pack. Mine becomes wary.\nWithin 10 s on the surface\nL for timber or M for iron.\nTimber takes up to 3 trips.") :
            TEXT("Pack fighter stores for a landing.");
        else if (B.Landing.Tick<B.Landing.FinishTick())
            H+=FString::Printf(TEXT("Guard robots %d / opposition %d\nReconnect. Early jump leaves them."),B.Landing.FriendlyAlive(),B.Landing.EnemyAlive());
        else H+=B.Landing.bWon ? FString::Printf(TEXT("Road held. %d crates aboard."),B.ShoreCargo) : TEXT("Road overrun.");
        if (B.ToolBerthOpen()) H+=B.FreeSlots()>0 ? TEXT("\nL for timber or M for iron.") : TEXT("\nNo room for timber or iron.");
        if ((!Started && B.Fit.Gear[0]>0) || B.CanDeployCover())
            H+=Mode->Cargo.HasCover() ? TEXT("\nY on surface for guard cover.") :
                FString::Printf(TEXT("\nGuard cover / %d of %d logs\nY spends common wood first."),
                    FMath::Min(Mode->Cargo.Timber,FAquilaCargo::CoverCost),FAquilaCargo::CoverCost);
        if (B.ConvoySize()>1 && ((!Started && B.Fit.Gear[0]>0) || B.ToolBerthOpen()) && B.FreeSlots()>0)
        {
            H+=FString::Printf(TEXT("\nJ for %d harvesters under fire."),B.ConvoySize());
            if (B.Fit.Tier>0) H+=FString::Printf(TEXT("\nMine reinforcements delayed %d s."),B.Fit.Tier*8);
        }
        if (B.Fit.Tier==3 && ((!Started && B.Fit.Gear[0]>0) || B.ToolBerthOpen()))
            H+=B.FreeSlots()>=4 ? TEXT("\nU on surface for two ships.") : TEXT("\nTwo ships need four slots.");
        if (B.Landing.Fleet())
        {
            const auto& L=B.Landing;
            for (int32 I=0;I<2;++I)
            {
                H+=FString::Printf(TEXT("\n%s   %d logs   %s"),I ? TEXT("Kestrel") : TEXT("Blue"),
                    2*L.Lift(I).Harvesters*L.StowedLoads(I),*L.PickupMessage(I,HeldRecall[I]!=0));
            }
            H+=FString::Printf(TEXT("\nJump saves %d logs in orbit."),B.HarvestedTimber());
            if (L.RecallLead().IsSet()) H+=TEXT("\nRecall now / ")+L.RecallForecast();
        }
        else if (B.HarvestedTimber()) H+=FString::Printf(TEXT("\n%d logs aboard. Jump to keep."),B.HarvestedTimber());
        else if (B.Landing.bTransportLost) H+=B.bDrilling ? TEXT("\nDropship lost with all iron.") : TEXT("\nDropship lost with all timber.");
        else if (B.Landing.DefendedMine() && B.Landing.Tick<B.Landing.FinishTick())
        {
            const auto& L=B.Landing;
            H+=FString::Printf(TEXT("\nMine wave %d  /  Hull %d%%  /  %d iron"),L.Wave,
                (100*L.TransportHP+L.TransportMaxHP-1)/L.TransportMaxHP,L.StowedLoads()*L.MineSlots);
            if (L.PickupState(0,HeldRecall[0]!=0)!=FAquilaLanding::EPickup::Working)
                H+=TEXT("\n")+L.PickupMessage(0,HeldRecall[0]!=0)+TEXT("  ")+L.RecallForecast();
            if (B.CanOrderSecondRun()) H+=TEXT("\nN on surface for another load.");
            else if (!L.bRecalled && L.MineTrips()>L.MineIndex()+1) H+=TEXT("\nNext load ordered.");
        }
        else if (B.Landing.Convoy() && B.Landing.Tick<B.Landing.FinishTick())
        {
            const auto& L=B.Landing;
            H+=FString::Printf(TEXT("\nWave %d  /  Hull %d%%  /  %d logs"),L.Wave,
                (100*L.TransportHP+L.TransportMaxHP-1)/L.TransportMaxHP,L.StowedLoads()*2*L.Harvesters);
            if (L.PickupState(0,HeldRecall[0]!=0)!=FAquilaLanding::EPickup::Working)
                H+=TEXT("\n")+L.PickupMessage(0,HeldRecall[0]!=0)+TEXT("  ")+L.RecallForecast();
        }
        else if (B.Landing.TimberLoads && B.Landing.Tick<B.Landing.FinishTick())
        {
            const auto& L=B.Landing;
            H+=FString::Printf(TEXT("\nL on surface for forester views.\nTimber / Trip %d of %d. %d s left."),
                FMath::Clamp(1+(L.Tick-220)/L.LoggingCycle,1,L.TimberLoads),L.TimberLoads,(L.FinishTick()-L.Tick+29)/30);
        }
        else if (B.bLogging && B.Landing.Tick<B.Landing.FinishTick()) H+=TEXT("\nL on surface for forester views.");
        else if (B.DrilledIron()) H+=FString::Printf(TEXT("\n%d iron aboard. Jump to keep."),B.DrilledIron());
        else if (Started && B.bDrilling && B.Landing.Tick<B.Landing.FinishTick())
        {
            H+=TEXT("\nM on surface for miner views.");
            if (B.Landing.bSecondRun) H+=TEXT("\nDefend both loads until pickup.");
            else if (B.Landing.Tick<=B.Landing.SecondClose) H+=TEXT("\nN on return for a second load.");
        }
        if (!Started && B.Opening.Custom()) H+=TEXT("\n")+B.Opening.Summary();
        H+=TEXT("\n7/8 walker   V fly  C assault  Z siege\nR scout   B dock   K strike   G orbit");
        Strut(Steel,{135.,-45.,55.},{135.,-45.,44.},4.);
        Socket({135.,-45.,44.},6.6,SendGuards,Tool::SurveyRobot,H,Started || B.Fit.Gear[0]>0);
    }
    if (!RaidMode)
    {
        Socket({113.,-63.,40.},3.9,Bread,Tool::Spiral,TEXT("Recall fleet. Return to universe filters."),false);
        Socket({130.,-59.,47.},4.3,Bread+Galaxy,Tool::Orrery,
            TEXT("Recall fleet. Return to ")+AquilaAtlas::Region(Region),false);
        Socket({145.,-49.,53.},4.7,Bread+System,Tool::Planetary,
            TEXT("Recall fleet. Survey ")+AquilaAtlas::StarName(Region,Star),false);
    }
    FString Phase;
    if (Jumping) Phase=FString::Printf(TEXT("Jump in %.1f seconds"),B.EscapeLeft);
    else if (Clear)
    {
        const int32 Left=FMath::CeilToInt(B.BreakLeft);
        Phase=FString::Printf(TEXT("Wave %d in %d:%02d"),B.Wave+1,Left/60,Left%60);
    }
    else if (RaidMode) Phase=FString::Printf(TEXT("Wave %d. Hostiles %d"),B.Wave,Hostiles);
    else Phase=FString::Printf(TEXT("%d hostiles. %d raids"),Hostiles,B.Raids);
    const FString Forecast=RaidMode ? TEXT("Next wave. ")+B.Forecast(D.Danger,B.Wave+1) : D.Weapon;
    Socket(Clock,6.8,INDEX_NONE,Jumping ? Tool::Gate : Clear ? Tool::Dish : Tool::Beacon,
        Phase+TEXT("\n")+D.Name+FString::Printf(TEXT(" / Danger %d\n"),D.Danger)+Forecast,true);
    Dial(Clock,6.8,Ticks,Jumping ? 16 : Clear ? 12 : 18,State);
    if (B.bMoving && Active)
    {
        // Leave a chain of illuminated buoys along the actual course.
        for (int32 I=1; I<=13; ++I)
            Gem(FMath::Lerp(B.Flagship,B.Waypoint,I/13.),I==13 ? 11. : 3.6,{.09f,1.f,.65f},1.4f);
    }

    // Parallel ribs, visible fuel lines and cross-braces support both arms.
    for (double S : {-1.,1.})
    {
        const FVector Joint(104.,S*70.,-11.), Nose(143.,S*51.,-34.);
        Strut(Slate,{95.,S*79.,-9.},Joint,9.);
        Strut(Dark,Joint,Nose,7.);
        Strut(Steel,Joint+FVector(0.,0.,3.),Nose+FVector(0.,0.,3.),1.2);
        Strut(Ice,Joint+FVector(0.,0.,4.),Nose+FVector(0.,0.,4.),.45);
        // Keep the backing rail behind the nearest selector and all inlay faces.
        Strut(Slate,{124.,S*83.,-39.},{163.,S*54.,-47.},4.);
        Strut(Steel,{120.,S*80.,-47.},{167.,S*54.,-54.},3.);
        Strut(Lamp,{120.,S*81.,-45.},{167.,S*54.,-52.},.39);
        Strut(Dark,{99.,S*42.,-51.},{140.,S*50.,-34.},7.);
        Strut(Steel,{115.,S*48.,-55.},{134.,S*47.,-37.},3.3);
        for (int32 I=0; I<6; ++I)
        {
            const FVector Foot(88.+I*3.1,S*(52.-I*2.4),-32.-I*2.3);
            Strut(I==0 ? Lamp : Steel,Foot,Foot+FVector(0.,S*7.,-1.),1.6);
        }
    }
    // Mechanical repeaters on the two armrests track the real ramp,
    // ascent and delivery. Only the recovered crew locks cargo into its cradle.
    if (RaidMode && !Fault && Active && !B.bLost && !B.bExtracted && B.Landing.Defended())
    {
        const auto& L=B.Landing;
        using Phase=FAquilaLanding::EPickup;
        for (int32 I=0;I<(L.Fleet() ? 2 : 1);++I)
        {
            const auto Step=L.PickupState(I,HeldRecall[I]!=0);
            if (Step==Phase::Working) continue;
            const bool Safe=Step==Phase::Recovered,Lost=Step==Phase::Lost;
            const double S=I ? 1. : -1.;
            const int32 Hue=Lost ? Scarlet : I ? Amber : Ice;
            const double Y=S*14.4;
            const double Rise=Safe ? 1. : Lost ? 0. : FMath::SmoothStep(1060.,1200.,double(L.PickupTick(I)));
            const double Lock=Lost ? 0. : Safe ? 1. : 1.-L.Ramp(I);
            const double X=101.;
            const FVector Base(X,Y,-37.6);
            Strut(Slate,{125.,S*47.,-40.},Base+FVector(0.,10.4*S,0.),2.4);
            Strut(Steel,Base+FVector(0.,-12.8,0.),Base+FVector(0.,12.8,0.),1.4);
            const FVector Axle=Base+FVector(-1.,10.4*S,1.1);
            const FVector Rail=Axle+FVector(0.,0.,7.6);
            Strut(Dark,Axle,Rail,2.1);
            Strut(Steel,Axle+FVector(-1.2,0.,0.),Rail+FVector(-1.2,0.,0.),.5);
            const FVector Car=Axle+FVector(-2.,0.,1.2+5.1*Rise);
            Metal(Alloy,WorldAt(Car),{2.4,3.6,2.64},Cabin);
            for (int32 Bar=0;Bar<=I;++Bar)
                Metal(Hue,WorldAt(Car+FVector(-1.28,0.,Bar*.89-.45*I)),{.28,3.,.5},Cabin);
            for (double End : {-1.,1.})
            {
                const FVector Joint=Car+FVector(0.,End*1.7,0.);
                const FVector Tip=Joint+FVector(-.75,End*(1.8-1.6*Lock),2.7*Lock);
                Strut(Steel,Joint,Tip,.81);
                Metal(Lost ? Scarlet : Safe ? Mint : Hue,WorldAt(Tip),{.89,.89,.93},Cabin);
            }
            if (Safe)
            {
                const int32 Loads=L.StowedLoads(I);
                for (int32 K=0;K<Loads;++K)
                {
                    const FVector Piece=Car+FVector(-.33,(K-(Loads-1)*.5)*1.05,2.05);
                    Metal(L.MineSlots ? Alloy : Bark,WorldAt(Piece),{3.5,.98,1.04},Cabin);
                    Metal(L.MineSlots ? Steel : Sapwood,WorldAt(Piece+FVector(-1.81,0.,0.)),{.16,.78,.82},Cabin);
                }
            }
            if (Step==Phase::Ready)
            {
                const double Fraction=double(L.WindowLeft(I))/L.RecallWindow;
                Strut(Hue,Base+FVector(-.91,-11.5,0.),Base+FVector(-.91,-11.5+21.*Fraction,0.),.46);
            }
            const TCHAR* Name=L.Fleet() ? (I ? TEXT("KESTREL") : TEXT("BLUE")) : L.DefendedMine() ? TEXT("MINE") : TEXT("CREW");
            const int32 Count=L.StowedLoads(I)*(L.DefendedMine() ? L.MineSlots : 2*L.Lift(I).Harvesters);
            const FString Load=FString::Printf(TEXT("%s   %d %s"),Name,Count,L.DefendedMine() ? TEXT("iron") : TEXT("logs"));
            const FVector Label(X-3.,Y-S*2.2,-33.5);
            const FQuat Front=Cabin*FRotator(0.,180.,0.).Quaternion();
            auto Engrave=[&](FVector Pos,const FString& Text,FColor Ink)
            {
                for (double Edge : {-1.,1.})
                    WriteAt(WorldAt(Pos+FVector(.12,.14*Edge,-.2)),Front,Text,2.36,FColor(1,6,12),true);
                WriteAt(WorldAt(Pos),Front,Text,2.36,Ink,true);
            };
            Engrave(Label+FVector(0.,0.,3.15),Load,FColor::White);
            Engrave(Label,L.PickupMessage(I,HeldRecall[I]!=0),Safe ? FColor(144,255,208) : FColor::White);
        }
    }
    // Port engine telegraphs. The same gauge becomes a service control
    // when the wave ends. A repair never moves the released control.
    const auto& Fit=B.Fit;
    auto Health=[&](int32 Index,FVector P,double R,int32 Kind,const FString& MeterText,double Percent)
    {
        static const TCHAR* const Jobs[]={TEXT("Fix fighters"),TEXT("Reload"),TEXT("Recharge shields"),TEXT("Patch hull")};
        using EService=FAquilaOrbitBattle::EService;
        const auto Job=B.ServiceState(Index);
        const bool Serviceable=Job==EService::Ready;
        FString Tip=MeterText;
        if (RaidMode)
        {
            Tip+=FString::Printf(TEXT("\n%s  /  %d %s"),Jobs[Index],Fit.Gear[Index],
                Fit.Gear[Index]==1 ? TEXT("pack") : TEXT("packs"));
            switch (Job)
            {
            case EService::Ready:
                Tip+=FString::Printf(TEXT("\nUse 1 pack and 20 s\n%s left before wave %d"),
                    *B.ServiceMargin(),B.Wave+1);
                break;
            case EService::Full: Tip+=TEXT("\nAlready full"); break;
            case EService::NoPack: Tip+=TEXT("\nNo spares aboard"); break;
            case EService::Late: Tip+=TEXT("\nToo late for 20 s of service"); break;
            default: Tip+=TEXT("\nService between waves"); break;
            }
        }
        Socket(P,R,Clear ? Service+Index : INDEX_NONE,Kind,Tip,Serviceable);
        Dial(P,R,FMath::CeilToInt32(Percent*.1),10,Percent<25. ? Scarlet : Percent<55. ? Amber : Mint);
    };
    if (RaidMode)
    {
        FString Wing=FString::Printf(TEXT("Fighters %.0f%%"),B.WingHealth());
        if (Yard.CrewTicket.IsValid()) Wing+=B.ScoutRounds<0 ? TEXT("\nScout lost. Hauler aboard.") :
            FString::Printf(TEXT("\nScout / %d heavy rounds"),B.ScoutRounds);
        Health(0,{96.,-64.,-10.},3.56,Tool::Fighter,Wing,B.WingHealth());
        Health(1,{108.,-60.,-15.},4.,Tool::Magazine,
            FString::Printf(TEXT("%d shots left\n%s"),B.Ammo,B.BatteryWait()>0.f ?
                *FString::Printf(TEXT("Reload %.1f s"),FMath::CeilToInt(B.BatteryWait()*10.f)*.1) :
                TEXT("Gun ready  /  white diamond")),100.*B.Ammo/B.Magazine());
    }
    Health(2,{119.,-54.,-22.},4.4,Tool::Shield,FString::Printf(TEXT("Shield %.0f%%"),B.Shield),B.Shield);
    Health(3,{130.,-46.,-31.},4.8,Tool::Wrench,FString::Printf(TEXT("Hull %.0f%%"),B.Hull),B.Hull);

    if (Clear)
    {
        Socket({76.,-49.,-20.},3.25,StartWave,Tool::Fighter,
            FString::Printf(TEXT("Start wave %d now\nSkip %.1f s of service\n%s"),B.Wave+1,B.BreakLeft,
                *FAquilaOrbitBattle::Forecast(D.Danger,B.Wave+1)),true);
    }
    else if (Active)
    {
        Socket({76.,-49.,-20.},3.25,Hunt,Tool::Fighter,RaidMode ?
            TEXT("Pursue. Close to firing range.") : TEXT("Hunt a patrol. Close to firing range."),B.bHunting);
        Socket({85.,-46.,-26.},3.5,Defend,Tool::Shield,
            TEXT("Defend. Hold position and intercept thieves."),!B.bHunting && !B.bMoving);
    }
    const FString Alert=Fault ? TEXT("Save blocked. Return to menu and reopen.") :
        !Message.IsEmpty() ? Message : B.Status;
    if (RaidMode)
    {
        Socket({96.,-41.,-30.},3.6,INDEX_NONE,Tool::Hull0+Fit.Tier,
            FString::Printf(TEXT("%s %d\n%s"),FAquilaRaidFit::Name(Fit.Tier),Yard.Serial,*Alert),Fault);
    }
    else
    {
        Socket({96.,-64.,-10.},3.56,INDEX_NONE,Tool::Hull0+3,Alert,Fault);
        if (Active)
        {
            static const TCHAR* const Gains[]={TEXT("Faster approach and fire."),TEXT("Damages nearby targets."),
                TEXT("Concentrates damage."),TEXT("Pierces shields."),TEXT("Splash damage against heavy hulls."),
                TEXT("Recharges shields in combat.")};
            Socket({108.,-60.,-15.},4.,Upgrade,Tool::Magazine,
                FString::Printf(TEXT("%s / %s\n%s"),B.bUpgraded ? TEXT("Refit online") : TEXT("Refit for 3 ore"),
                    *D.Weapon,Gains[D.Tech]),B.bUpgraded);
        }
    }

    // Starboard cargo boom and escape gate. A bright ring counts occupied
    // bays. Wrecks and shuttle cargo never count towards a safe extraction.
    const FVector HoldPort(96.,64.,-10.);
    const FString ManifestText=RaidMode ?
        FString::Printf(TEXT("Cargo at risk. %d of %d crates.\n%d exposed. %d stolen."),B.Landed,Fit.Capacity(),B.Unclaimed(),B.Stolen) :
        FString::Printf(TEXT("%d delivered. %d exposed. %d stolen."),B.Landed,B.Unclaimed(),B.Stolen);
    Socket(HoldPort,3.56,INDEX_NONE,Tool::Crate,ManifestText,B.Landed>0);
    if (RaidMode)
        Dial(HoldPort,3.56,FMath::CeilToInt32(10.*B.Landed/Fit.Capacity()),10,B.Landed>=Fit.Capacity() ? Amber : Ice);
    const FString Mining=Active ? (B.bHarvesting ? TEXT("Stop mining") : TEXT("Mine planet")) : TEXT("Mining stopped");
    Socket({108.,60.,-15.},4.,Active ? Mine : INDEX_NONE,Tool::Planetary,
        FString::Printf(TEXT("%s / %s %d\n%s"),*Mining,*D.Resource,B.Ore,RaidMode ?
            TEXT("Mining robots need cargo space.") : TEXT("Robots bring ore and crates until recalled.")),B.bHarvesting);
    const FString Recovery=Active ? (B.bSalvaging ? TEXT("Stop salvage") : TEXT("Salvage wrecks")) : TEXT("Salvage stopped");
    Socket({119.,54.,-22.},4.4,Active ? Collect : INDEX_NONE,Tool::Tug,
        FString::Printf(TEXT("%s. Shuttle carries %d of 4.\nMy recovery robots finish loaded trips."),*Recovery,B.ShuttleLoad()),
        B.bSalvaging);
    if (!RaidMode && Mode->History.IsValidIndex(Pending) && Active)
    {
        const auto& Record=Mode->History[Pending];
        const FString Salvage=bConfirm ? TEXT("Claim once. Uncollected loot expires on quit.") :
            Record.bArena ? TEXT("Bring the last unclaimed fighter wreck here.") : TEXT("Bring the last unclaimed carrier wreck here.");
        Socket({76.,49.,-20.},3.25,bConfirm ? Confirm : History,Tool::Vault,Salvage,bConfirm);
    }
    const FVector GatePort(123.,44.,-34.);
    if (RaidMode)
    {
        FString JumpHint=Clear ? TEXT("Extract. Clear route.") : TEXT("Extract under fire.");
        if (B.Armed() && B.Exposed())
            JumpHint+=B.Fuse()<=120 ? TEXT("\nBlast before departure!\nJump stops your ship.") :
                TEXT("\nJump now beats the blast.");
        if (B.Assisting()) JumpHint+=TEXT("\nLeave both survivors behind.");
        if (B.Tracking()) JumpHint+=TEXT("\nLeave the cache. Retry later.");
        if (B.HasCache()) JumpHint+=TEXT("\nKeep five or hail [H] to return them.");
        if (B.Supplied()) JumpHint+=TEXT("\nFive already delivered to Salt Reach.");
        if (B.Rescue==Aid::Aboard) JumpHint+=TEXT("\nBring two home for four supplies.");
        if (B.bLogging || B.bDrilling)
        {
            const auto& Site=B.Landing;
            JumpHint+=B.bLogging ? FString::Printf(TEXT("\n%d logs aboard"),B.HarvestedTimber()) :
                FString::Printf(TEXT("\n%d iron aboard"),B.DrilledIron());
            // GroundStep stops during a jump. Even the final tick of a lift
            // must finish before the player commits to leaving.
            if (Site.AnyExposed())
            {
                const TCHAR* Who=!Site.Fleet() ? TEXT("Dropship") : !Site.LiftExposed(0) ? TEXT("Kestrel") :
                    !Site.LiftExposed(1) ? TEXT("Blue") : TEXT("Both ships");
                JumpHint+=FString::Printf(TEXT("\n%s still out / lose that cargo"),Who);
            }
        }
        if (B.ShuttleLoad()>0) JumpHint+=TEXT("\nLose the shuttle load.");
        Socket(GatePort,6.5,Jumping ? INDEX_NONE : Extract,Tool::Gate,
            Jumping ? Phase : JumpHint+TEXT("\nSurvive 4 s to keep cargo aboard.")+
                (B.Recovery==RecoveryState::Ordered || B.Recovery==RecoveryState::Inbound ?
                    TEXT("\nWreck crate will stay behind.") : TEXT("")),!Fault);
        Dial(GatePort,6.5,Jumping ? FMath::CeilToInt(B.EscapeLeft*4.f) : 16,16,
             Jumping ? Blue : Clear ? Mint : Amber);
    }
    else
    {
        Socket(GatePort,6.5,Flee,Tool::Gate,B.bAway ?
            TEXT("Dry dock. Return at 35% hull to contest remaining wrecks.") :
            TEXT("Retreat to repair. Raiders keep looting."),!B.bAway || B.Hull>=35.f);
    }
}
