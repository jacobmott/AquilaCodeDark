#include "AquilaMemoryRoom.h"
#include "AquilaGameMode.h"
#include "AquilaFlightPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace AquilaMemory
{
const FColor Blue(142,222,255), Ivory(228,244,255), Gold(255,192,100), Muted(103,152,174);
FString Hull(const FAquilaBattleRecord& Record,int32 Side)
{
    if (Record.bArena) return Side ? TEXT("GLACIER FIGHTER") : TEXT("DELTA FIGHTER");
    return Side ? TEXT("GLACIER TONGUE") : TEXT("DELTA TREE");
}
FString Clock(int32 Seconds)
{
    return FString::Printf(TEXT("%02d:%02d"),Seconds/60,Seconds%60);
}
}

void AAquilaMemoryRoom::AddKey(EKey Key,const FTransform& Face,double Width,double Height,double Font)
{
    auto& B=Keys[Key];
    B.Face=Face; B.Width=Width; B.Height=Height;
    if (Key==ScreenKey) return;
    if (Key<ScreenKey)
    {
        Part(Face.TransformPosition(FVector(-.047,0,0)),{.022,Width+.036,Height+.036},Spine,false,Face.Rotator());
        Part(Face.TransformPosition(FVector(.004,.5*Width-.036,0)),{.008,.013,Height*.66},Key==Play || Key==Exit ?
            Amber : Ice,false,Face.Rotator());
    }
    B.Plate=NewObject<UStaticMeshComponent>(this);
    B.Plate->SetupAttachment(RootComponent);
    B.Plate->SetStaticMesh(Cube);
    B.Plate->SetRelativeLocationAndRotation(Face.TransformPosition(FVector(-.022,0,0))*100.,Face.GetRotation());
    B.Plate->SetRelativeScale3D(FVector(.04,Width,Height));
    B.Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    B.Plate->SetCastShadow(false);
    B.Plate->RegisterComponent();
    B.Ink=Sign(TEXT(""),Face.TransformPosition(FVector(.009,0,0)),Font,AquilaMemory::Ivory);
    B.Ink->SetRelativeRotation(Face.GetRotation());
}

void AAquilaMemoryRoom::BuildPanels()
{
    using namespace AquilaMemory;
    const FRotator Front(0,180,0);
    // The switches stay readable under the projector, even with a bright shield flash on screen.
    const FLinearColor Palette[]={{.006f,.015f,.028f},{.026f,.066f,.104f},{.038f,.23f,.35f},
        {.39f,.116f,.022f},{.055f,.37f,.34f},{.008f,.024f,.04f}};
    for (const auto& Color : Palette)
    {
        auto* Paint=UMaterialInstanceDynamic::Create(Materials[Window]->Parent,this);
        Paint->SetVectorParameterValue(TEXT("Color"),Color);
        Paint->SetScalarParameterValue(TEXT("Glow"),.66f);
        KeysPaint.Add(Paint);
    }
    Part({6.47,0,3.08},{.35,8.38,4.75},Graphite);
    Part({6.265,0,3.08},{.075,8.17,4.65},Window,false);
    for (double S : {-1.,1.})
    {
        Part({6.213,S*4.066,3.08},{.025,.022,4.52},Ice,false);
        Part({6.213,S*4.066,5.02},{.033,.045,.53},Amber,false);
        Part({6.25,0,3.08+S*2.285},{.07,8.22,.027},Ice,false);
    }
    AddKey(ScreenKey,FTransform(Front,FVector(6.21,0,3.08)),8.,4.5,0.);
    Empty[0]=Sign(TEXT(""),{6.12,0,3.83},.49,Ivory,180);
    Empty[1]=Sign(TEXT(""),{6.12,0,3.04},.29,Blue,180);
    Empty[2]=Sign(TEXT(""),{6.12,0,2.36},.235,Gold,180);
    Title=Sign(TEXT(""),{6.13,0,.40},.225,Ivory,180);
    Wayfinding=Sign(TEXT(""),{-8.31,0,3.78},.14,Blue,0.);
    Progress=NewObject<UStaticMeshComponent>(this);
    Progress->SetupAttachment(RootComponent);
    Progress->SetStaticMesh(Cube);
    Progress->SetMaterial(0,Materials[Amber]);
    Progress->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Progress->SetCastShadow(false);
    Progress->RegisterComponent();

    for (int32 Panel=0; Panel<2; ++Panel)
    {
        const double S=Panel ? 1. : -1.;
        const FRotator Look(0,180.+S*50.,0.);
        const FTransform Face(Look,FVector(4.65,5.42*S,2.8));
        auto P=[&](double X,double Y,double Z){return Face.TransformPosition(FVector(X,-Y,Z));};
        Part(P(-.22,0,0),{.36,4.15,5.02},Graphite,true,Look);
        Part(P(-.02,0,0),{.062,3.99,4.88},Window,false,Look);
        Part(P(.03,0,1.79),{.035,3.67,.026},Panel ? Amber : Ice,false,Look);
        for (double Y : {-1.935,1.935})
        {
            Part(P(.02,Y,0),{.055,.032,4.8},Trim,false,Look);
            for (int32 I=0; I<5; ++I)
                Part(P(.056,Y,1.38-I*.53),{.025,.04,.12},Panel ? Amber : Ice,false,Look);
        }
        Sign(Panel ? TEXT("BATTLE LOG") : TEXT("SHIP INDEX"),P(.06,0,2.12),.34,Panel ? Gold : Blue,Look.Yaw);
        for (int32 Row=0; Row<5; ++Row)
            AddKey(EKey((Panel ? BattleRows : ShipRows)+Row),FTransform(Look,P(.078,0,1.39-Row*.53)),3.65,.477,.219);
        Details[Panel]=Sign(TEXT(""),P(.061,0,-1.19),.199,Ivory,Look.Yaw);
        Headers[Panel]=Sign(TEXT(""),P(.06,0,-1.59),.225,Panel ? Gold : Blue,Look.Yaw);
        Footers[Panel]=Sign(TEXT(""),P(.06,0,-2.07),.161,Muted,Look.Yaw);
    }

    // Three banks of raised, sloping switches. Each label and its hit plane share one transform.
    for (int I=-1; I<=1; ++I)
    {
        const double Y=I*1.71;
        const FRotator R(57.,180.+I*17.,0.);
        const FTransform Face(R,FVector(-1.69-.26*FMath::Abs(I),Y,.89));
        auto P=[&](double X,double U,double V){return Face.TransformPosition(FVector(X,-U,V));};
        Part({-1.53-.26*FMath::Abs(I),Y,.37},{.64,1.38,.74},Spine,true,FRotator(0,I*17.,0));
        Part({-1.53-.26*FMath::Abs(I),Y,.08},{.90,1.55,.16},Graphite,true,FRotator(0,I*17.,0));
        Part(P(-.18,0,0),{.29,1.70,1.05},Trim,true,R);
        Part(P(-.028,0,0),{.047,1.64,.98},Window,false,R);
        Part(P(.008,0,.449),{.022,1.47,.022},I>0 ? Amber : Ice,false,R);
        auto Button=[&](EKey K,double U,double V,double Width,double Height,double Font)
        {
            AddKey(K,FTransform(R,P(.066,U,V)),Width,Height,Font);
        };
        if (I==0)
        {
            Button(Play,0.,.20,1.48,.39,.175);
            Button(Restart,-.38,-.22,.71,.33,.114);
            Button(Speed,.38,-.22,.71,.33,.114);
        }
        else
        {
            if (I<0) Button(Filter,0.,.21,1.47,.35,.117);
            else
            {
                Button(EnterReplay,-.23,.21,1.01,.35,.108);
                Button(Exit,.535,.21,.4,.35,.108);
            }
            Button(I<0 ? PreviousShip : PreviousBattle,-.38,-.205,.70,.353,.122);
            Button(I<0 ? NextShip : NextBattle,.38,-.205,.70,.353,.122);
        }
    }
    Part({-2.37,0,.408},{.10,2.99,.38},Spine,true);
    Part({-2.43,0,.408},{.031,2.91,.315},Window,false);
    Counter=Sign(TEXT(""),{-2.47,0,.481},.114,Ivory,180);
    Hint=Sign(TEXT(""),{-2.47,0,.334},.085,Gold,180);
    Lamp({-2.38,0,3.13},FColor(184,217,255),420,4.);
}

void AAquilaMemoryRoom::Label(int32 Key,const FString& Text,bool Enabled)
{
    Keys[Key].Enabled=Enabled;
    if (Keys[Key].Ink) Keys[Key].Ink->SetText(FText::FromString(Text));
    Paint(Key);
}

void AAquilaMemoryRoom::Paint(int32 Key)
{
    using namespace AquilaMemory;
    if (Key<0 || Key>=KeyCount) return;
    const auto& B=Keys[Key];
    if (!B.Plate) return;
    const bool Highlight=B.Enabled && Key==Hover;
    const bool Choice=B.Enabled && (Key==Play || Key==EnterReplay || (Key>=ShipRows && Key<BattleRows && Key-ShipRows+ShipFirst==Ship)
        || (Key>=BattleRows && Key-BattleRows+BattleFirst==Battle));
    B.Plate->SetMaterial(0,KeysPaint[Highlight ? 4 : Choice ? (Key==Play || Key>=BattleRows ? 3 : 2) :
        B.Enabled ? 1 : Key<ScreenKey ? 0 : 5]);
    B.Ink->SetTextRenderColor(!B.Enabled ? FColor(60,103,130) : Key==Exit ? Gold : Ivory);
}

int32 AAquilaMemoryRoom::PointedAt(const FVector& Origin,const FVector& Aim) const
{
    int32 Result=INDEX_NONE;
    double Best=17.;
    if (Origin.X<-8.9) return Result;
    for (int32 K=0; K<KeyCount; ++K)
    {
        const auto& B=Keys[K];
        if (!B.Enabled) continue;
        const FVector Eye=B.Face.InverseTransformPosition(Origin), Ray=B.Face.InverseTransformVectorNoScale(Aim);
        if (Eye.X<0 || Ray.X>=-.01) continue;
        const double Distance=-Eye.X/Ray.X;
        if (Distance>=Best) continue;
        const FVector At=Eye+Ray*Distance;
        if (FMath::Abs(At.Y)>.5*B.Width || FMath::Abs(At.Z)>.5*B.Height) continue;
        Best=Distance;
        Result=K;
    }
    return Result;
}

void AAquilaMemoryRoom::Refresh()
{
    using namespace AquilaMemory;
    Dirty=true;
    LastSecond=INDEX_NONE;
    const bool Has=Selected()!=INDEX_NONE;
    const bool First=Hulls.IsEmpty() && !Live;
    const bool Loaded=Has || Live;
    const FHull* H=Has ? &Hulls[VisibleShips[Ship]] : nullptr;
    const int32 Count=H ? H->Battles.Num() : 0;
    const TCHAR* Filters[]={TEXT("ALL SHIPS"),TEXT("CARRIERS"),TEXT("FIGHTERS"),TEXT("DESTROYED")};
    Label(Filter,Filters[Category],!Hulls.IsEmpty());
    Label(EnterReplay,TEXT("ENTER REPLAY  [E]"),CanEnterReplay());
    Label(Exit,TEXT("EXIT"));
    Label(PreviousShip,TEXT("< SHIP"),Ship>0);
    Label(NextShip,TEXT("SHIP >"),Ship+1<VisibleShips.Num());
    Label(PreviousBattle,TEXT("< LOG"),Battle>0);
    Label(NextBattle,TEXT("LOG >"),Battle+1<Count);
    Label(Play,First ? TEXT("FIGHTERS") : WasFinished ? TEXT("REPLAY") :
        Loaded && !Mode->bPaused ? TEXT("PAUSE") : TEXT("PLAY"),Loaded || First);
    Label(Restart,First ? TEXT("CARRIERS") : TEXT("RESTART"),Has || First);
    Label(Speed,Mode->Arena ? (Mode->bSlowArena ? TEXT("0.25x") : TEXT("1x")) :
        (Loaded && Mode->bFastDuel ? TEXT("8x") : TEXT("1x")),Loaded && !WasFinished);
    Label(ScreenKey,FString(),Loaded);
    ShipFirst=FMath::Clamp(Ship-2,0,FMath::Max(0,VisibleShips.Num()-5));
    BattleFirst=FMath::Clamp(Battle-2,0,FMath::Max(0,Count-5));
    for (int I=0; I<5; ++I)
    {
        const bool ShipOk=VisibleShips.IsValidIndex(ShipFirst+I);
        FString Name,Log;
        if (ShipOk)
        {
            const auto& Row=Hulls[VisibleShips[ShipFirst+I]];
            const auto& R=Mode->History[Row.Battles[0]];
            Name=Hull(R,Row.Side)+TEXT("   /   ")+R.Ship[Row.Side].ToString(EGuidFormats::Digits).Left(8);
        }
        if (BattleFirst+I<Count)
        {
            const auto& R=Mode->History[H->Battles[BattleFirst+I]];
            const TCHAR* Result=R.Lost&(1<<H->Side) ? TEXT("FINAL BATTLE") : R.Lost ? TEXT("VICTORY") : TEXT("DRAW");
            Log=R.Date.ToString(TEXT("%m.%d  %H:%M"))+TEXT("   /   ")+Result;
        }
        Label(ShipRows+I,Name,ShipOk);
        Label(BattleRows+I,Log,BattleFirst+I<Count);
    }
    auto Say=[](UTextRenderComponent* Text,const FString& Message){ Text->SetText(FText::FromString(Message)); };
    FString ShipLine=Live ? TEXT("LIVE SIMULATION") : TEXT("NO SELECTION");
    FString BattleLine=Live ? TEXT("RECORDING") : TEXT("NO BATTLE");
    FString Status=First ? TEXT("START YOUR FIRST DUEL") : TEXT("CHANGE SHIP FILTER");
    if (Has)
    {
        const auto& R=Mode->History[Selected()];
        ShipLine=Mode->History[H->Battles[0]].Lost&(1<<H->Side) ? TEXT("DESTROYED") : TEXT("SURVIVED");
        BattleLine=TEXT("VS   ")+Hull(R,1-H->Side);
        Status=FString::Printf(TEXT("%s    /    %s    /    %s UTC"),*Hull(R,H->Side),
            *R.Ship[H->Side].ToString(EGuidFormats::Digits).Left(8),*R.Date.ToString(TEXT("%Y.%m.%d   %H:%M:%S")));
    }
    if (Live) Status=TEXT("LIVE    /    SAVES WHEN THE DUEL ENDS");
    Say(Title,Status);
    Say(Details[0],ShipLine); Say(Details[1],BattleLine);
    Say(Headers[0],FString::Printf(TEXT("%s    %d / %d"),Filters[Category],Has ? Ship+1 : 0,VisibleShips.Num()));
    Say(Headers[1],FString::Printf(TEXT("BATTLE    %d / %d"),Has ? Battle+1 : 0,Count));
    Say(Footers[0],Mode->UnreadableBattles ? FString::Printf(TEXT("%d UNREADABLE"),Mode->UnreadableBattles) : TEXT("WHEEL   SCROLL     /     SHIFT   100"));
    Say(Footers[1],TEXT("NEWEST FIRST     /     UTC"));
    Say(Hint,Live ? TEXT("CLICK OR F    /    WASD WALK    /    ESC EXIT") :
        TEXT("CLICK OR F    /    WASD WALK    /    N SHIP    /    ESC EXIT"));
    Say(Wayfinding,IsDeltaTree() ? TEXT("DELTA TREE    /    01") : TEXT("GLACIER TONGUE    /    01"));
    Screen->SetVisibility(Loaded);
    for (auto* Line : Empty) Line->SetVisibility(!Loaded);
    Say(Empty[0],First ? TEXT("NO BATTLES YET") : TEXT("NO MATCHING SHIPS"));
    Say(Empty[1],First ? TEXT("Choose FIGHTERS or CARRIERS below") : TEXT("Press the left filter to see other ships"));
    Say(Empty[2],TEXT("WASD    WALK        /        LOOK + CLICK    SELECT"));
    Progress->SetVisibility(Loaded);
    ShowClock();
}

void AAquilaMemoryRoom::ShowClock()
{
    if (!Mode->InReplay() && !Live)
    {
        Counter->SetText(FText::FromString(IsDeltaTree() ? TEXT("DELTA TREE    /    N  SWITCH SHIP") :
            TEXT("GLACIER TONGUE    /    N  SWITCH SHIP")));
        return;
    }
    const double Time=Mode->Arena ? Mode->Arena->Time : Mode->Campaign.BattleTime;
    const int32 Second=FMath::FloorToInt(Time);
    const int32 Total=Live ? 0 : Mode->History[Selected()].Ticks;
    const double Fraction=Live ? 1. : FMath::Clamp(Time*120./FMath::Max(1,Total),.0001,1.);
    Progress->SetRelativeLocation(FVector(616.,(Fraction-1.)*400.,74.));
    Progress->SetRelativeScale3D(FVector(.035,8.*Fraction,.038));
    if (Second==LastSecond) return;
    LastSecond=Second;
    const FString Length=Live ? FString() : TEXT("  /  ")+AquilaMemory::Clock(Total/120);
    const FString State=WasFinished ? (Mode->HistoryStatus.Contains(TEXT("verified")) ?
        TEXT("REPLAY VERIFIED") : TEXT("RESULT DIFFERS")) : Mode->bPaused ?
        (NewSave ? TEXT("SAVED   /   PRESS PLAY") : TEXT("PAUSED")) : TEXT("MOVIE NIGHT");
    Counter->SetText(FText::FromString(State+TEXT("       ")+AquilaMemory::Clock(Second)+Length));
}
