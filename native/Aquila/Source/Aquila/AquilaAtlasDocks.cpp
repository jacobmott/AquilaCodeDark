#include "AquilaAtlas.h"
#include "AquilaGameMode.h"
#include "AquilaOrbitStage.h"

void AAquilaAtlas::DrawRaid()
{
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
    const bool Clear=B.BreakLeft>0.f && !Jumping;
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
    const int32 State=Fault ? Scarlet : Jumping ? Blue : Clear ? Mint : Hostiles ? Amber : Ice;
    Strut(Slate,{175.,0.,68.},{175.,0.,51.},8.);
    for (double S : {-1.,1.})
    {
        Strut(Slate,{96.,S*73.,43.},{166.,S*44.,64.},8.);
        Strut(Steel,{120.,S*72.,44.},{166.,S*51.,61.},2.1);
        Strut(Slate,{166.,S*44.,64.},{178.,0.,61.},9.);
        Strut(State,{163.,S*41.,61.},{171.,S*8.,58.},.45);
        Strut(Dark,{93.,S*78.,27.},{106.,S*63.,43.},6.8);
        Strut(Steel,{97.,S*67.,34.},{110.,S*63.,46.},3.);
        Strut(Ice,{95.,S*66.,35.},{105.,S*62.,43.},.36);
    }
    Socket({98.,-65.,33.},3.8,Menu,Tool::Return,RaidMode ?
        TEXT("Save and exit. Cargo stays at risk until extraction.") :
        TEXT("Menu. Open delivered crates in the Treasure Room."),false);
    Socket({98.,65.,33.},3.8,Home,Tool::Beacon,
        TEXT("Resume automatic framing. Drag right to look. Scroll to zoom. Click space to set course."),bAutoFrame);
    if (RaidMode && D.HasColony() && !Jumping)
    {
        const bool Started=B.Landing.Tick>0;
        FString H=TEXT("Salt Reach  /  G\n");
        if (!Started) H+=B.Fit.Gear[0]>0 ? TEXT("Infantry, walkers and drones.\nCosts one fighter pack.\nHold for 40 s. Up to two crates.") :
            TEXT("Pack fighter stores for a landing.");
        else if (B.Landing.Tick<FAquilaLanding::End)
            H+=FString::Printf(TEXT("Guard robots %d / opposition %d\nReconnect. Early jump leaves them."),B.Landing.FriendlyAlive(),B.Landing.EnemyAlive());
        else H+=B.Landing.bWon ? FString::Printf(TEXT("Mine held. %d crates aboard."),B.ShoreCargo) : TEXT("Mine overrun.");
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
    // Port engine telegraphs. The same gauge becomes a service control
    // when the wave ends. A repair never moves the released control.
    const auto& Fit=B.Fit;
    auto Health=[&](int32 Index,FVector P,double R,int32 Kind,const FString& MeterText,double Percent)
    {
        static const TCHAR* const Jobs[]={TEXT("Fix fighters"),TEXT("Reload"),TEXT("Recharge shields"),TEXT("Patch hull")};
        const bool Serviceable=Clear && Fit.Gear[Index]>0 && B.BreakLeft>20.f && Percent<100.;
        FString Tip=MeterText;
        if (RaidMode)
        {
            Tip+=FString::Printf(TEXT("\n%s. Packs %d. "),Jobs[Index],Fit.Gear[Index]);
            Tip+=Clear ? TEXT("1 pack and 20 seconds.") : TEXT("Service between waves.");
        }
        Socket(P,R,Clear ? Service+Index : INDEX_NONE,Kind,Tip,Serviceable);
        Dial(P,R,FMath::CeilToInt32(Percent*.1),10,Percent<25. ? Scarlet : Percent<55. ? Amber : Mint);
    };
    if (RaidMode)
    {
        Health(0,{96.,-64.,-10.},3.56,Tool::Fighter,
            FString::Printf(TEXT("Fighters %.0f%%"),B.WingHealth()),B.WingHealth());
        Health(1,{108.,-60.,-15.},4.,Tool::Magazine,
            FString::Printf(TEXT("%d shots left"),B.Ammo),100.*B.Ammo/(22+Fit.Tier*4));
    }
    Health(2,{119.,-54.,-22.},4.4,Tool::Shield,FString::Printf(TEXT("Shield %.0f%%"),B.Shield),B.Shield);
    Health(3,{130.,-46.,-31.},4.8,Tool::Wrench,FString::Printf(TEXT("Hull %.0f%%"),B.Hull),B.Hull);

    if (Clear)
    {
        Socket({76.,-49.,-20.},3.25,StartWave,Tool::Fighter,
            TEXT("Start next wave. Skip remaining service time."),true);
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
        const FString JumpHint=Clear ? TEXT("Extract. Clear route.") : TEXT("Extract under fire.");
        Socket(GatePort,6.5,Jumping ? INDEX_NONE : Extract,Tool::Gate,
            Jumping ? Phase : JumpHint+TEXT("\nSurvive four seconds. Only cargo aboard comes home."),!Fault);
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
