#include "AquilaAtlas.h"
#include "AquilaGameMode.h"
#include "Components/TextRenderComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

namespace AquilaChart
{
    const FColor Ice(140,215,253), Bright(232,248,255), Mint(86,255,209), Gold(255,193,94), Pale(156,187,224);
    constexpr double U=.00094194256;
    static const TCHAR* Traits[]={TEXT("Speed"),TEXT("Blast radius"),TEXT("Hit density"),TEXT("Kinetic"),TEXT("Explosive"),TEXT("Shields")};
    static const TCHAR* Effects[]={TEXT("Closes faster. Rapid fire."),TEXT("Damages nearby targets."),TEXT("Concentrates damage."),TEXT("Pierces shields."),TEXT("Breaks heavy hulls. Splash damage."),TEXT("Recharges shields in combat.")};
    static const TCHAR* Traffic[]={TEXT("Scout fighter"),TEXT("Lone carrier"),TEXT("Carrier and escort"),TEXT("Carrier pair and escort"),TEXT("Three carriers and escort")};
}

void AAquilaAtlas::Button(int32 Key,double X,double Y,const FString& Text,const FString& Hint,bool bOn,double Width,int32 Symbol)
{
    using namespace AquilaChart;
    const bool Hover=Focus==Key;
    if (Hover) Width+=18.;
    const double Depth=Hover ? 183. : 210.+7.*FMath::Sin(.65*Time+Key);
    const double Scale=U*Depth;
    const double Height=56.;
    const FLinearColor C=Hover ? FLinearColor(1.f,.51f,.09f) :
        bOn ? FLinearColor(.07f,1.f,.73f) : FLinearColor(.13f,.61f,1.f);
    const FVector Center=Aim(X,Y,Depth);
    Nodes.Add({Key,Center,Width*.5*Scale,Height*.5*Scale,Hint});
    const double Icon=X-Width*.5+24.;
    Mask(Panel,Center,Width*Scale,Height*Scale,(Hover || bOn) ?
        FLinearColor(.012f,.086f,.13f,1.25f) : FLinearColor(.005f,.026f,.066f,1.22f),0.,3);
    Mask(Symbol,Aim(Icon,Y,Depth-3.),42.*Scale,42.*Scale,C,Symbol==Burst ? 19.*Time : 0.,5);
    Mask(Ring,Aim(Icon,Y,Depth-2.),49.*Scale,49.*Scale,{C.R,C.G,C.B,Hover || bOn ? .96f : .49f},Time*18.,4);
    Gem(Aim(Icon,Y,Depth-4.),Scale*(Hover ? 4. : 2.5),C,bOn || Hover ? 6.f : 2.f);
    Label(X+18.,Y,Text,Hover ? 25. : 23.,Hover ? Gold : bOn ? Mint : Bright,Width-52.);
}

// These lenses stay at fixed depths around the initial viewpoint. Their projected
// size and separation change as you fly. They can also be approached from behind.
void AAquilaAtlas::Lens(int32 Key,double X,double Y,const FString& Name,const FString& Hint,bool On,int32 Symbol)
{
    using namespace AquilaChart;
    const bool Wide=Plane==Universe;
    const bool Clear=Key==Reset;
    const bool Hover=Key==Focus;
    const int32 N=Key-Trait;
    const double Depth=Clear ? 920. : 1210.+133.*FMath::Cos(N*2.03);
    const FVector At=FVector(-2800.,0.,0.)+FVector(Depth,(X-800.)*Depth*U,(450.-Y)*Depth*U);
    const double Base=U*Depth;
    const FVector View=Look.UnrotateVector(At-Eye);
    if (View.X<160. || FMath::Abs(View.Y)/View.X>1.1 || FMath::Abs(View.Z)/View.X>.72) return;
    const double Ratio=Depth/View.X;
    const double Size=Wide && !Clear ? 48. : 31.;
    const double Radius=Base*Size*(Hover ? 1.14 : 1.);
    const double PX=800.+View.Y/(U*View.X), PY=450.-View.Z/(U*View.X);
    const double V=Time*(Hover ? 2.5 : 1.)+Key;
    FLinearColor Hue=On ? FLinearColor(.04f,1.f,.62f) : FLinearColor(.09f,.6f,1.f);
    if (Hover || Clear || (!Wide && N>2 && !On)) Hue={1.f,.53f,.16f};
    const FQuat Face=Look.Quaternion();
    const FVector Right=Face.GetRightVector(), Up=Face.GetUpVector(), Toward=-Face.GetForwardVector();
    const double LabelSpace=Wide && !Clear ? 0. : 100.*Base;
    const double Drop=Wide && !Clear ? 68.*Base : 0.;
    Nodes.Add({Key,At+Right*LabelSpace*.73-Up*Drop*.33,Base*(Wide && !Clear ? 101. : 122.),Base*(Wide && !Clear ? 78. : 37.),Hint});
    if (Clear && Flash>.16f) return;

    Mask(Fog,At,Radius*5.8,Radius*5.8,{.003f,.012f,.041f,1.77f},0.,1);
    Mask(Ring,At,Radius*2.3,Radius*2.3,Hue,V*13.,2);
    Mask(Symbol,At+Toward*Radius*.13,Radius*1.58,Radius*1.58,Hue,Symbol==Burst ? V*18. : 0.,3);
    if (On || Hover)
    {
        Mask(Ring,At,Radius*2.71,Radius*2.71,{Hue.R,Hue.G,Hue.B,.66f},-V*28.,2);
        Mask(Fog,At,Radius*2.8,Radius*2.8,{Hue.R,Hue.G,Hue.B,.25f},0.,2);
    }
    // Different moving models for jets, shock front, focus, rounds, detonation and barrier.
    const int32 Count=Wide && !Clear ? 12 : 5;
    for (int32 I=0;I<Count;++I)
    {
        const double T=double(I)/Count;
        const double A=T*2.*PI+V;
        const double Step=FMath::Frac(Time*.78+T);
        FVector P=Right*FMath::Cos(A)+Up*FMath::Sin(A);
        if (Clear || N==4)
        {
            const double Phase=FMath::Frac(Time*1.3+I*.33);
            P=P*(.18+Phase*.79)+Toward*(Phase*.27);
        }
        else if (Wide && N==0)
            P=Right*((I%4)*.19-.73)+Up*((I/4-1)*.22)+Toward*(.2+.1*FMath::Sin(5.*V));
        else if (Wide && N==1)
            P*=.21+.67*FMath::Frac(Time*.71);
        else if (Wide && N==2)
            P=P*(1.-Step)*.91+Toward*(.2*Step);
        else if (Wide && N==3)
            P=(Right+Up*.58)*(Step*1.4-.7)+Toward*.2;
        else
            P=Right*FMath::Cos(A)*.57+Up*FMath::Sin(A)*.71+Toward*FMath::Cos(A)*.5;
        Gem(At+P*Radius,Radius*(.037+.036*(I%3==0)),Hue,On || Hover ? 6.f : 2.f);
    }
    const double TextX=PX+(LabelSpace/Base)*Ratio, TextY=PY+(Drop/Base)*Ratio;
    const double S=FMath::Clamp(Ratio,.7,1.5);
    Mask(Fog,Aim(TextX,TextY,198.),S*73.,S*16.,{.002f,.008f,.024f,1.64f},0.,2);
    Label(TextX,TextY,Name,(Wide ? 25. : 22.)*S,Hover ? Gold : On ? Mint : Bright,(Wide ? 221. : 158.)*S);
}

void AAquilaAtlas::FiltersAndSectors()
{
    using namespace AquilaChart;
    const bool Wide=Plane==Universe;
    if (!Wide) Label(153,144,TEXT("DANGER"),22,Ice,215);
    if (Wide)
    {
        const int32 Symbols[]={Chevron,Burst,Force,Rail,Nova,Ring};
        static const TCHAR* Tips[]={TEXT("Top speed of local patrols"),TEXT("Distance to nearby targets caught in a blast"),
            TEXT("Damage concentrated at the point of impact"),TEXT("Strength of local kinetic fire"),
            TEXT("Damage at the edge of an explosion"),TEXT("Local shield resilience")};
        for (int32 I=0;I<6;++I)
        {
            FString Title=Traits[I];
            if (Filters[I]) Title+=FString::Printf(TEXT(" %d+"),Filters[I]);
            Lens(Trait+I,I<3 ? 152. : 1448.,197+(I%3)*188,Title,
                FString(Tips[I])+TEXT("    /    Click for 50, 70, 90 or off"),Filters[I]>0,Symbols[I]);
        }
    }
    else
    {
        for (int32 I=0;I<5;++I)
        {
            const FString Title=FString::Printf(TEXT("%d    %s"),I+1,I==0 ? TEXT("Low") : I==1 ? TEXT("Guarded") :
                I==2 ? TEXT("Hostile") : I==3 ? TEXT("Severe") : TEXT("Extreme"));
            Lens(Trait+I,78,215+I*92,Title,Traffic[I],Risk==I+1,Force);
        }
        Mask(Fog,Aim(1442,332),123.,195.,{.002f,.006f,.019f,1.29f},0.,1);
        Mask(Fog,Aim(1442,612),107.,125.,{.002f,.006f,.019f,1.49f},0.,1);
        Label(1442,250,TEXT("SECTOR"),22,Ice,174);
        Label(1442,297,FString::Printf(TEXT("%04d   /   1024"),Sector+1),27,Bright,214);
        Button(Previous,1380,369,TEXT("-1"),TEXT("Previous sector"),false,110);
        Button(Next,1502,369,TEXT("+1"),TEXT("Next sector"),false,110);
        Button(JumpBack,1380,439,TEXT("-32"),TEXT("Back 32 sectors"),false,110);
        Button(Jump,1502,439,TEXT("+32"),TEXT("Advance 32 sectors"),false,110);
        Label(1442,511,TEXT("1,024 stars"),20,Pale,200);
        const auto D=AquilaAtlas::Describe(Region);
        Label(1442,589,D.Resource,22,Gold,251);
        Label(1442,623,D.Weapon,22,Ice,237);
        Label(1442,657,D.Hull+TEXT(" class"),21,Bright,230);
    }
    Lens(Reset,69,719,TEXT("Clear filters"),TEXT("Release all filters in this view"),false,Burst);
    if (Flash>0.f)
    {
        if (Flash>.38f) Mask(Nova,BurstOrigin,760,760,{1.f,.42f,.08f,Flash},Time*50.,8);
        auto* Sparks=Swarms[8].Get();
        Sparks->ClearInstances();
        for (int32 J=0;J<65;++J)
        {
            const double A=J*2.399, R=(1.-Flash)*(57.+J*4.);
            Stamp(8,BurstOrigin+Look.RotateVector(FVector((J-33)*R*.014,R*FMath::Cos(A),R*FMath::Sin(A))),Flash*(1.+.046*J));
        }
    }
    else if (Swarms[8]->GetInstanceCount()) Swarms[8]->ClearInstances();
}

FString AAquilaAtlas::DescribeMark(int32 Key) const
{
    const int32 Index=Key-Point;
    if (!Marks.IsValidIndex(Index)) return {};
    if (Plane==Universe)
    {
        const auto D=AquilaAtlas::Describe(Index);
        return FString::Printf(TEXT("%s    /    %s class    /    %s    /    %s"),*AquilaAtlas::Region(Index),*D.Hull,*D.Weapon,*D.Resource);
    }
    if (Plane==Galaxy)
    {
        const int32 ID=Sector*AquilaAtlas::Stars+Index;
        const int32 D=AquilaAtlas::Risk(Region,ID);
        return FString::Printf(TEXT("%s     /     Danger %d     /     %s"),*AquilaAtlas::StarName(Region,ID),D,AquilaChart::Traffic[D-1]);
    }
    return AquilaAtlas::Describe(Region,Star,Index).Name+TEXT("    /    Select planet for orbital survey");
}

void AAquilaAtlas::Details()
{
    using namespace AquilaChart;
    if (Planet==INDEX_NONE) return;
    const auto D=AquilaAtlas::Describe(Region,Star,Planet);
    constexpr double X=1380.;
    Mask(Panel,Aim(X,426),.1931*386.,.1931*486.,{.005f,.018f,.045f,1.21f},0.,2);
    Label(X,235,D.Name,34,Bright,330);
    Label(X,282,FString::Printf(TEXT("%s    /    Danger %d"),*D.Terrain,D.Danger),22,Ice,330);
    Label(X,345,D.Resource,26,Gold,315);
    Label(X,384,FString::Printf(TEXT("%d ore + 1 sealed crate per trip"),D.OrePerTrip),19,Bright,345);
    Label(X,452,Traffic[D.Danger-1],21,Mint,344);
    Label(X,488,D.Hull+TEXT("    /    ")+D.Weapon,21,Ice,320);
    Label(X,522,Effects[D.Tech],18,Pale,330);
    Button(Explore,X,608,TEXT("Explore orbit"),TEXT("Enter orbit with your carrier, escort and shuttle"),true,278,Chevron);
}

void AAquilaAtlas::Commands()
{
    using namespace AquilaChart;
    const auto& B=Visited.FindChecked(Current).Battle;
    const auto& D=B.World;
    Label(159,171,FString::Printf(TEXT("HULL  %.0f     SHIELD  %.0f"),B.Hull,B.Shield),20,B.Hull<38.f ? Gold : Ice,265);
    if (!B.bAway)
    {
        Label(800,118,TEXT("Click space to set a course"),19,Ice,498);
        if (B.bMoving)
        {
            Mask(Ring,B.Waypoint,105.,105.,{.15f,1.f,.75f,.97f},Time*36.,2);
            for (int32 I=1;I<13;++I)
                Gem(FMath::Lerp(B.Flagship,B.Waypoint,I/13.),3.6,{.09f,1.f,.65f},1.4f);
        }
        Button(Hunt,157,240,TEXT("Hunt patrol"),TEXT("Search for ships and close to firing range"),B.bHunting,248,Chevron);
        Button(Defend,157,312,TEXT("Defend"),TEXT("Hold position and target nearby thieves first"),!B.bHunting && !B.bMoving,248,Force);
        Button(Mine,157,384,B.bHarvesting ? TEXT("Stop mining") : TEXT("Mine planet"),TEXT("Send the shuttle for ore and crates until recalled"),B.bHarvesting,248,Rail);
        Button(Collect,157,456,B.bSalvaging ? TEXT("Stop salvage") : TEXT("Salvage"),TEXT("Bring home up to four crates per flight"),B.bSalvaging,248,Diamond);
        Button(Upgrade,157,528,B.bUpgraded ? TEXT("Refit online") : TEXT("Refit   /   3 ore"),Effects[D.Tech],B.bUpgraded,248,Nova);
    }
    else
    {
        Label(157,304,TEXT("DRY DOCK"),26,Gold,232);
        Label(157,345,TEXT("Repairs in progress"),21,Bright,232);
        Label(157,380,TEXT("Return at 35 hull"),19,Ice,232);
    }
    Button(Flee,157,621,B.bAway ? TEXT("Return") : TEXT("Retreat"),B.bAway ?
        TEXT("Rejoin the fight before the wrecks empty") : TEXT("Withdraw and repair. Raiders keep looting."),B.bAway,248,Burst);
    constexpr double X=1432.;
    Mask(Panel,Aim(X,320),.1931*275.,.1931*317.,{.004f,.023f,.045f,1.08f},0.,2);
    Label(X,204,FString::Printf(TEXT("DANGER   %d"),D.Danger),22,Gold,236);
    Label(X,256,FString::Printf(TEXT("Hostile ships     %d"),B.Threats()),22,Bright,237);
    Label(X,302,FString::Printf(TEXT("Exposed     %d"),B.Unclaimed()),23,Gold,237);
    Label(X,347,FString::Printf(TEXT("Delivered     %d"),B.Landed),23,Mint,237);
    Label(X,393,FString::Printf(TEXT("Stolen     %d"),B.Stolen),22,Bright,237);
    Label(X,441,FString::Printf(TEXT("Raids     %d"),B.Raids),20,Ice,237);
    Label(X,519,FString::Printf(TEXT("%s   %d"),*D.Resource,B.Ore),23,Mint,274);
    Label(X,562,D.Weapon,23,Ice,261);
    if (Mode->History.IsValidIndex(Pending) && !B.bAway)
    {
        const auto& Record=Mode->History[Pending];
        Button(bConfirm ? Confirm : History,X,674,bConfirm ? TEXT("Claim once") :
            Record.bArena ? TEXT("Fighter wreck") : TEXT("Carrier wreck"),
            TEXT("Bring the latest unclaimed simulator wreck here. Uncollected crates expire on quit."),bConfirm,263,Diamond);
        if (bConfirm) Label(X,724,TEXT("Quit loses uncollected loot"),17,Gold,300);
    }
}

void AAquilaAtlas::Draw()
{
    using namespace AquilaChart;
    if (bDirty) Rebuild();
    Nodes.Reset();
    PlateCount=StaticPlates;
    BeadCount=StaticBeads;
    TextCount=0;
    if (Warp>0.f)
    {
        const float Burn=FMath::Square(1.f-Warp);
        Mask(Nova,Aim(800,450),540,540,{.62f,.88f,1.f,Burn},Time*12.,6);
        for (int32 J=0;J<38;++J)
        {
            const double A=2.399*J, R=200.+580.*FMath::Frac(Time*2.+J*.17);
            Mask(Fog,Aim(800.+R*FMath::Cos(A),450.+R*FMath::Sin(A)),13.+66.*Burn,1.3,
                {.33f,.75f,1.f,.74f},FMath::RadiansToDegrees(A),5);
        }
    }
    else
    {
        Button(Menu,110,53,TEXT("Menu"),TEXT("Return to ship menu. Open delivered crates in the Treasure Room."),false,160);
        if (Plane>=Galaxy) Button(Bread,318,53,TEXT("Universe"),TEXT("Return to galaxy filters"),false,204,Spiral);
        if (Plane>=System) Button(Bread+Galaxy,554,53,AquilaAtlas::Region(Region),TEXT("Return to this galaxy and sector"),false,233,Spiral);
        if (Plane==Orbit) Button(Bread+System,840,53,AquilaAtlas::StarName(Region,Star),TEXT("Recall the fleet and survey the system"),false,297,Nova);
        Button(Home,1472,53,TEXT("Recenter"),TEXT("Restore the overview    /    Home"),false,201,Ring);
        if (Plane!=Orbit && Current!=INDEX_NONE) Button(Resume,1206,53,TEXT("Last orbit"),TEXT("Revisit the last salvage site"),false,220,Chevron);
        if (Plane==Universe || Plane==Galaxy)
        {
            const FString Title=Plane==Universe ? TEXT("STAR ATLAS") : AquilaAtlas::Region(Region).ToUpper();
            Mask(Fog,Aim(800,73),257.,68.,{.002f,.006f,.02f,1.4f},0.,1);
            Label(800,57,Title,38,Bright,489);
            Label(800,104,Plane==Universe ? TEXT("2,048 galaxies    /    Select a light to warp") :
                TEXT("1,048,576 systems    /    Select a star"),21,Ice,725);
            FiltersAndSectors();
        }
        if (Plane==System)
        {
            Label(990,55,AquilaAtlas::StarName(Region,Star),28,Bright,353);
            Details();
        }
        if (Plane==Orbit)
        {
            Label(1174,53,Visited.FindChecked(Current).Battle.World.Name,29,Bright,330);
            Commands();
        }
        FString Hint=Plane==Universe ? TEXT("Choose traits to light up the closest matches") :
            Plane==Galaxy ? TEXT("Choose a danger level. Bright stars match your search.") :
            Plane==System ? TEXT("Select a planet to survey its orbit") : Visited.FindChecked(Current).Battle.Status;
        if (Plane==System && Planet>=0) Hint=TEXT("Choose Explore orbit to fly in");
        if (Plane==Orbit && bConfirm) Hint=TEXT("One claim per battle. Uncollected crates expire on quit.");
        if (Marks.IsValidIndex(Focus-Point))
        {
            Hint=DescribeMark(Focus);
            if (Plane==Universe)
            {
                const auto D=AquilaAtlas::Describe(Focus-Point);
                Mask(Panel,Aim(800,753),197.,8.8,{.004f,.022f,.041f,1.22f},0.,1);
                Label(800,754,FString::Printf(TEXT("Speed %d     Radius %d     Density %d     Kinetic %d     Explosive %d     Shields %d"),
                    D.Traits[0],D.Traits[1],D.Traits[2],D.Traits[3],D.Traits[4],D.Traits[5]),20,Mint,993);
            }
        }
        for (const auto& Mark : Marks)
        {
            if (Mark.Key!=Focus && Plane!=System) continue;
            const FVector Local=Look.UnrotateVector(Mark.Center-Eye);
            if (Local.X<20.) continue;
            const double X=800.+Local.Y/(U*Local.X), Y=450.-Local.Z/(U*Local.X);
            const bool On=Mark.Key==Focus || Mark.Key==Planet+Point;
            const double Radius=FMath::Max(32.,Mark.Radius/(U*Local.X)*1.26);
            if (On) Mask(Ring,Aim(X,Y,218),U*218.*Radius*2.2,U*218.*Radius*2.2,{1.f,.7f,.09f,1.54f},Time*42.,1);
            if (Plane==System && Y<750. && X>30. && (Planet<0 || X<1192.))
                Label(X,Y+Radius+20.,AquilaAtlas::Describe(Region,Star,Mark.Key-Point).Name,On ? 23. : 19.,On ? Gold : Bright,206);
        }
        for (const auto& N : Nodes) if (N.Key==Focus) Hint=N.Tip;
        if (!Message.IsEmpty()) Hint=Message;
        if (Mode->bCargoFault) Hint=TEXT("Cargo unavailable. Operations paused. Reopen Star Atlas to reload.");
        Mask(Panel,Aim(800,825),U*205.*1140.,U*205.*99.,{.003f,.015f,.039f,1.25f},0.,2);
        Label(800,804,Hint,23,Mode->bCargoFault || bConfirm ? Gold : Bright,1090);
        Label(800,848,TEXT("WASD   Fly        Q / E   Height        Right drag   Look        Wheel   Zoom        Esc   Back"),18,Ice,1040);
    }
    for (int32 I=PlateCount;I<Plates.Num();++I) Plates[I]->SetVisibility(false);
    for (int32 I=TextCount;I<Words.Num();++I) Words[I]->SetVisibility(false);
    for (int32 I=BeadCount;I<Beads.Num();++I) Beads[I]->SetVisibility(false);
}
