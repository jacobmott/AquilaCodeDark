#include "AquilaPracticeHUD.h"

#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
#include "AquilaAtlas.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaPracticeDials.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"

struct FAquilaPracticeSession
{
    FAquilaPracticeDials Dials;
    TWeakObjectPtr<AAquilaAtlas> Scene;
    FString Message,Previous;
    double Credit=0.;
    float NoteTime=0.f, Repeat=0.f, SaveIn=0.f;
    int32 View=0, Attempts=0, ChoiceCount=0;
    bool bRunning=false,bReduced=false,bFast=false,bCompact=false,bReview=false,bReady=false,bFinished=false;
    int32 Scrub=INDEX_NONE;
    bool bDirty=false;
    void Note(FString Text){ Message=MoveTemp(Text); NoteTime=3.f; }
    void Flush()
    {
        if (!bDirty) return;
        if (!Dials.Remember()) Note(TEXT("Settings not saved. Check the practice folder."));
        bDirty=false;
    }
};

bool AAquilaPracticeHUD::Start(AAquilaAtlas& A)
{
    auto& P=*Lab;
    auto& B=A.Yard.Battle;
    // Exactly the featured address. No shipyard visit, ledger, reward or save path.
    A.Region=1433;
    A.Star=0x108;
    A.Planet=1;
    A.Plane=AAquilaAtlas::Raid;
    A.Yard.bActive=true;
    A.bGround=true;
    A.ForestSide=0;
    A.Watched=0;
    A.Time=0.f;
    FAquilaRaidFit Fit;
    Fit.Tier=3;
    B.BeginRaid(AquilaAtlas::Describe(A.Region,A.Star,A.Planet),Fit);
    B.Ships.Reset();
    B.bHarvesting=B.bSalvaging=false;
    B.Opening.Roles[0]=EAquilaWalkerOrder::Siege;
    B.Opening.Roles[1]=EAquilaWalkerOrder::Flight;
    if (B.World.Danger!=1 || !B.DeployGuards() || !B.StartFleet()) return false;
    auto& L=B.Landing;
    P.Dials.Apply(L.Practice);
    P.Credit=0.;
    P.NoteTime=0.f;
    P.ChoiceCount=0;
    P.Scrub=INDEX_NONE;
    P.bFinished=false;
    P.bReady=true;
    ++P.Attempts;
    Watch(A,P.View);
    UE_LOG(LogTemp,Display,TEXT("Forest practice | run %d | setup %d | automatic %d"),
        P.Attempts,P.Dials.ActiveSlot,int32(P.Dials.bAuto));
    return true;
}

void AAquilaPracticeHUD::Watch(AAquilaAtlas& A,int32 View)
{
    using Lens=AAquilaAtlas::EGroundLens;
    Lab->View=View;
    switch (View)
    {
        case 1:
            A.SetLens(Lens::Free);
            A.Eye=FVector(-26.,-14.,16.);
            A.Look=(FVector(56.,-10.,11.)-A.Eye).Rotation();
            break;
        case 2:
        case 3: A.ForestSide=View-2; A.SetLens(Lens::Miner); break;
        case 4: A.SetLens(Lens::Cutter); break;
        case 5: A.Watched=2; A.SetLens(Lens::Chase); break;
        case 6: A.SetLens(Lens::Field); break;
        case 7: A.SetLens(Lens::Cover); break;
        default: A.SetLens(Lens::Lander); break;
    }
}

void AAquilaPracticeHUD::Step(AAquilaAtlas& A)
{
    auto& P=*Lab;
    auto& L=A.Yard.Battle.Landing;
    if (P.bFinished) return;
    L.Practice.WaveClock+=L.Practice.WavePace;
    L.Step();
    A.Time=L.Tick/30.f;
    for (int32 I=0;I<2;++I)
    {
        if (P.Dials.bAuto && L.CanRecall(I) && L.StowedLoads(I)==I+1 &&
            L.Tick-L.LastStow(I)>=(I ? P.Dials.DelayTicks() : 90))
            L.RecallTransport(I);
        if (L.Lift(I).RecallTick==L.Tick)
            UE_LOG(LogTemp,Display,TEXT("Practice lift | %d | ordered %d | load %d"),I,L.Tick,L.StowedLoads(I));
    }
    if (L.Tick<L.FinishTick()) return;
    P.bFinished=true;
    P.bRunning=false;
    P.Credit=0.;
    P.Previous=FString::Printf(TEXT("Run %d    /    %d logs    %d guards    hull %d + %d    %.2f s"),
        P.Attempts,L.ReturnedTimber(),L.FriendlyAlive(),L.TransportHP,L.Wing.TransportHP,L.Tick/30.);
    UE_LOG(LogTemp,Display,TEXT("Practice result | %s | wave %d | redirected %d | ticks %d | adjustments %d"),
        *P.Previous,L.Wave,L.Practice.Retargets,L.Tick,P.ChoiceCount);
}

void AAquilaPracticeHUD::Advance(AAquilaFlightPawn& Pilot,float Seconds)
{
    auto* PC=Cast<APlayerController>(Pilot.GetController());
    if (!PC || !Pilot.Game()) return;
    if (!Lab)
    {
        Lab=MakeShared<FAquilaPracticeSession>();
        auto& P=*Lab;
        P.bReview=FParse::Param(FCommandLine::Get(),TEXT("AgentMode"));
        FString Folder;
        if (!FParse::Value(FCommandLine::Get(),TEXT("AquilaPracticeDir="),Folder) ||
            FPaths::IsRelative(Folder) || FPaths::GetCleanFilename(Folder)!=TEXT("ForestDials"))
        {
            UE_LOG(LogTemp,Error,TEXT("Forest practice needs a dedicated settings directory."));
            FPlatformMisc::RequestExit(false);
            return;
        }
        P.Dials.Load(Folder);
        Pilot.Atlas=GetWorld()->SpawnActor<AAquilaAtlas>(FVector(0.,0.,1550000.),FRotator::ZeroRotator);
        if (!Pilot.Atlas) { FPlatformMisc::RequestExit(false); return; }
        auto& A=*Pilot.Atlas;
        P.Scene=&A;
        A.Host=&Pilot;
        A.Mode=Pilot.Game();
        A.Boot();
        Pilot.bCharting=true;
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        PC->bShowMouseCursor=true;
        if (!Start(A))
        {
            UE_LOG(LogTemp,Error,TEXT("Could not deploy forest practice."));
            FPlatformMisc::RequestExit(false);
            return;
        }
    }
    auto& P=*Lab;
    if (!P.bReady || !P.Scene.IsValid()) return;
    auto& A=*P.Scene.Get();
    if (!P.bReview)
    {
        P.NoteTime-=Seconds;
        Input(A,Seconds);
        if (P.bDirty && (P.SaveIn-=Seconds)<=0.f) P.Flush();
        if (P.bRunning)
        {
            const double Rate=P.bFast ? 4. : P.bReduced ? .25 : 1.;
            P.Credit+=30.*Rate*FMath::Clamp(double(Seconds),0.,.25);
            while(P.Credit>=1. && !P.bFinished){P.Credit-=1.;Step(A);}
        }
    }
    A.UpdateLens();
    A.Draw();
}

void AAquilaPracticeHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Lab && !Lab->bReview) Lab->Flush();
    Super::EndPlay(Reason);
}

namespace AquilaForestPanel
{
constexpr float X=28.f, Width=350.f, First=161.f, Row=52.f;
constexpr float TileX=399.f, StripY=804.f;
const TCHAR* const Keys[]={TEXT("Mine"),TEXT("Stock"),TEXT("Earlier"),TEXT("Signal"),TEXT("Guard"),TEXT("Crews"),TEXT("Rush"),TEXT("Manual"),TEXT("Mine"),TEXT("Mine")};
const TCHAR* const Views[]={TEXT("Pads"),TEXT("Gate"),TEXT("Blue"),TEXT("Kestrel"),TEXT("Saw"),TEXT("Guard"),TEXT("Road"),TEXT("Wall")};
}

void AAquilaPracticeHUD::Input(AAquilaAtlas& A,float Seconds)
{
    using namespace AquilaForestPanel;
    auto& P=*Lab;
    auto& D=P.Dials;
    auto& L=A.Yard.Battle.Landing;
    auto& PC=*PlayerOwner;
    const auto Press=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
    const auto Held=[&](FKey Key){return PC.IsInputKeyDown(Key);};
    if (Press(EKeys::Escape)){P.Flush(); FPlatformMisc::RequestExit(false);return;}
    if (Press(EKeys::H)) P.bCompact=!P.bCompact;
    const bool Shift=Held(EKeys::LeftShift)||Held(EKeys::RightShift);
    int32 W=0,YSize=0;
    PC.GetViewportSize(W,YSize);
    const float S=FMath::Max(.01f,FMath::Min(W/1600.f,YSize/900.f));
    float MX=0,MY=0;
    const bool Located=PC.GetMousePosition(MX,MY);
    MX=(MX-W*.5f)/S+800.f;
    MY=(MY-YSize*.5f)/S+450.f;
    const bool Click=Located && Press(EKeys::LeftMouseButton);
    const auto Hit=[&](float Left,float Top,float Span,float Height)
        {return Click && MX>=Left && MY>=Top && MX<Left+Span && MY<Top+Height;};
    if (Press(EKeys::R) || Hit(1312,26,125,47)) {Start(A);P.bRunning=true;return;}
    if (Press(EKeys::SpaceBar) || Hit(1445,26,128,47))
    {
        if (P.bFinished) Start(A);
        P.bRunning=!P.bRunning;
    }
    if (Press(EKeys::Z) || Hit(1062,26,117,47)) {P.bReduced=!P.bReduced;P.bFast=false;}
    if (Press(EKeys::X) || Hit(1187,26,117,47)) {P.bFast=!P.bFast;P.bReduced=false;}
    if (Press(EKeys::Y))
    {
        if (L.Tick>300 || L.CoverTick) P.Note(TEXT("Restart to deploy cover in the first 10 seconds."));
        else {L.RaiseCover();P.Note(TEXT("Practice walls up. No wood spent."));}
    }
    const FKey Lenses[]={EKeys::F1,EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5,EKeys::F6,EKeys::F7,EKeys::F8};
    for (int32 I=0;I<UE_ARRAY_COUNT(Lenses);++I)
        if (Press(Lenses[I]) || Hit(TileX+147.f*I,747,141,43)) Watch(A,I);
    if (Press(EKeys::U)) Watch(A,P.View==2 ? 3 : 2);
    if (Press(EKeys::L)) Watch(A,4);
    for (int32 I=0;I<2;++I)
        if (Press(I ? EKeys::N : EKeys::J) || Hit(TileX+389.f*I,StripY,379,73))
        {
            const bool Accepted=L.PracticeRecall(I);
            P.Note(!Accepted ? TEXT("No pickup window. Check the remaining time.") :
                L.RecallQueued(I) ? TEXT("Early order held for this ship.") : TEXT("Recall accepted. Defend the climb."));
        }

    auto Changed=[&]()
    {
        D.Apply(L.Practice);
        P.bDirty=true; P.SaveIn=.32f;
        ++P.ChoiceCount;
        UE_LOG(LogTemp,Display,TEXT("Practice dial | tick %d | set %d | %s %s | bypass %d | auto %d"),
            L.Tick,D.ActiveSlot,*D.Name(D.Selected),*D.Value(D.Selected),int32(D.Bypassed(D.Selected)),int32(D.bAuto));
    };
    if (Press(EKeys::P) || Hit(TileX+778,StripY,396,73)) {D.bAuto=!D.bAuto;D.ActiveSlot=INDEX_NONE;Changed();}
    const FKey Numbers[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
        EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    for (int32 I=0;I<10;++I)
    {
        const bool Picked=Press(Numbers[I]) || (!P.bCompact && Hit(X+((I+9)%10%5)*70.f,73.f+((I+9)%10/5)*38,66,34));
        if (!Picked) continue;
        if (Shift && (I==8 || I==9 || !I))
        {
            const bool Saved=D.SaveSlot(I);
            if (Saved) P.bDirty=false;
            P.Note(Saved ? FString::Printf(TEXT("Saved to %d. Press %d to load."),I,I) : TEXT("Save failed. Previous settings preserved."));
        }
        else if (D.Use(I)) {Changed();P.Note(TEXT("Setup loaded. R restarts with these dials."));}
        else P.Note(TEXT("Hold Shift and press 8, 9 or 0 to save."));
    }
    if (Press(EKeys::BackSpace)){D.Reset(); Changed();P.Note(TEXT("Original values restored. R replays the landing."));}
    if (Press(EKeys::Up)) D.Selected=(D.Selected+D.Count-1)%D.Count;
    if (Press(EKeys::Down)) D.Selected=(D.Selected+1)%D.Count;
    if (Press(EKeys::Q) || (!P.bCompact && Hit(X,690,Width,52))) {D.Toggle();Changed();}
    if (!P.bCompact && Hit(X,First,Width,D.Count*Row))
    {
        D.Selected=int32((MY-First)/Row);
        if (MY-First-D.Selected*Row>27) P.Scrub=D.Selected;
    }
    if (!Located || !Held(EKeys::LeftMouseButton) || P.bCompact) P.Scrub=INDEX_NONE;
    if (P.Scrub>=0)
    {
        D.Selected=P.Scrub;
        if (D.SetFraction((MX-X-13)/(Width-26))) Changed();
    }
    const int32 Sign=int32(Held(EKeys::Right))-int32(Held(EKeys::Left));
    const bool NewPress=Press(EKeys::Right) || Press(EKeys::Left);
    if (Sign && (NewPress || (P.Repeat-=Seconds)<=0.f))
    {
        D.Turn(Sign*(Shift ? 5 : 1));
        Changed();
        P.Repeat=NewPress ? .32f : .075f;
    }
}

void AAquilaPracticeHUD::DrawHUD()
{
    Super::DrawHUD();
    if (Canvas && Lab && Lab->bReady && Lab->Scene.IsValid()) DrawPanel(*Lab->Scene.Get());
}

void AAquilaPracticeHUD::DrawPanel(AAquilaAtlas& A)
{
    using namespace AquilaForestPanel;
    const auto& P=*Lab;
    const auto& L=A.Yard.Battle.Landing;
    const auto& D=P.Dials;
    const float S=FMath::Min(Canvas->ClipX/1600.f,Canvas->ClipY/900.f);
    const float Ox=Canvas->ClipX*.5f-800.f*S, Oy=Canvas->ClipY*.5f-450.f*S;
    const FLinearColor Ink(.004f,.016f,.025f,.94f), Panel(.016f,.052f,.080f,.96f);
    const FLinearColor Mint(.25f,1.f,.73f), Ice(.25f,.74f,1.f), Gold(1.f,.65f,.20f), Alert(1.f,.29f,.14f);
    const FLinearColor Paper(.91f,.97f,1.f), Soft(.50f,.68f,.75f), Track(.08f,.17f,.21f);
    auto Box=[&](float Left,float Top,float Span,float Tall,FLinearColor Color)
    {
        DrawRect(Color,Ox+Left*S,Oy+Top*S,Span*S,Tall*S);
    };
    UFont* Font=GEngine->GetMediumFont();
    auto Label=[&](const FString& Text,float Left,float Top,float Span,float Tall,FLinearColor Color,bool Middle=false)
    {
        if (Text.IsEmpty()) return;
        float TW=0.f,TH=0.f;
        GetTextSize(Text,TW,TH,Font,1.f);
        const float Zoom=FMath::Min(Tall/FMath::Max(TH,1.f),Span/FMath::Max(TW,1.f));
        const float PX=Left+(Middle ? (Span-TW*Zoom)*.5f : 0.f);
        DrawText(Text,Color,Ox+PX*S,Oy+(Top+(Tall-TH*Zoom)*.5f)*S,Font,Zoom*S);
    };
    auto Button=[&](const FString& Title,float Left,float Top,float Span,float Tall,bool Lit)
    {
        Box(Left,Top,Span,Tall,Lit ? Mint : Panel);
        Label(Title,Left+5,Top+5,Span-10,Tall-10,Lit ? Ink : Paper,true);
    };
    if (!P.bCompact)
    {
        Box(X-6,20,Width+12,860,Ink);
        Box(X-6,20,Width+12,4,Mint);
        Label(TEXT("AQUILA   /   FOREST PRACTICE"),X+10,32,Width-20,28,Mint);
        for (int32 K=0;K<10;++K)
        {
            const int32 Slot=(K+1)%10;
            Button(FString::Printf(TEXT("%d %s"),Slot,D.Has(Slot) ? Keys[Slot] : TEXT("free")),
                X+(K%5)*70.f,73.f+(K/5)*38.f,66,34,D.ActiveSlot==Slot);
        }
        for (int32 I=0;I<D.Count;++I)
        {
            const float Top=First+Row*I;
            const bool Hot=D.Selected==I, Off=D.Bypassed(I);
            const auto Accent=Off ? Gold : Hot ? Mint : Ice;
            if (Hot) {Box(X,Top,Width,Row-2,Panel);Box(X,Top,3,Row-2,Mint);}
            Label(D.Name(I),X+13,Top+3,202,24,Hot ? Mint : Paper);
            Label((Off ? FString(TEXT("off  ")) : FString())+D.Value(I),X+224,Top+4,114,22,Accent,true);
            const float Len=(Width-26)*D.Fraction(I);
            Box(X+13,Top+35,Width-26,5,Track);
            Box(X+13,Top+35,Len,5,Accent);
            Box(X+9+Len,Top+30,8,15,Accent);
        }
        Button(D.Bypassed(D.Selected) ? TEXT("Q   Restore this dial") : TEXT("Q   Compare with stock"),X,690,Width,52,D.Bypassed(D.Selected));
        Label(TEXT("Arrows select and tune    /    Drag a bar"),X+8,754,Width-16,22,Paper);
        Label(TEXT("Shift + 8, 9 or 0    Save a setup"),X+8,782,Width-16,22,Paper);
        Label(TEXT("Backspace    Reset      H    Hide dials"),X+8,810,Width-16,22,Soft);
        Label(TEXT("Y    Add walls in first 10 s     Esc    Exit"),X+8,838,Width-16,22,Soft);
    }
    const int32 Next=L.NextWaveTick();
    const bool Warning=Next>0 && L.Practice.Warning>0 && Next-L.Tick<=L.Practice.Warning;
    const FString Gate=Next>0 ? FString::Printf(TEXT("Gate in %.1f s"),(Next-L.Tick)/30.) : FString(TEXT("Gate closed"));
    Box(TileX,26,654,47,Ink);
    Label(FString::Printf(TEXT("%05.1f s    /    Wave %d    /    %d guards    /    %d logs safe"),L.Tick/30.,L.Wave,L.FriendlyAlive(),L.ReturnedTimber()),TileX+13,35,441,28,Paper);
    Label(Gate,TileX+470,35,169,28,Warning ? Alert : Soft,true);
    Button(TEXT("Z   0.25x"),1062,26,117,47,P.bReduced);
    Button(TEXT("X   4x"),1187,26,117,47,P.bFast);
    Button(TEXT("R   Retry"),1312,26,125,47,false);
    Button(P.bFinished ? TEXT("Replay") : P.bRunning ? TEXT("Pause") : TEXT("Play"),1445,26,128,47,!P.bRunning);
    if (!P.bCompact)
    {
        Box(TileX,81,654,48,Ink);
        Label(D.Hint(D.Selected),TileX+13,90,625,27,Mint);
        Box(1062,81,511,48,Ink);
        Label(FString::Printf(TEXT("Drone redirects   %d      /      Walls   %d + %d"),L.Practice.Retargets,L.CoverHP[0],L.CoverHP[1]),
            1074,90,487,27,Paper);
    }
    if (P.NoteTime>0.f || !P.bRunning || Warning)
    {
        const FString Tip=P.bFinished ? P.Previous : P.NoteTime>0.f ? P.Message :
            !P.bRunning ? TEXT("SPACE   Play      /      1 - 7   Setups      /      H   Show or hide dials") :
            FString::Printf(TEXT("WAVE %d    /    Stronghold opens in %.1f s"),L.Wave+1,(Next-L.Tick)/30.);
        Box(589,670,809,56,Ink);
        Label(Tip,599,681,789,33,Warning ? Gold : Mint,true);
    }
    for (int32 I=0;I<8;++I)
        Button(FString::Printf(TEXT("F%d  %s"),I+1,Views[I]),TileX+147.f*I,747,141,43,P.View==I);
    for (int32 I=0;I<2;++I)
    {
        const float Left=TileX+389.f*I;
        const auto& Craft=L.Lift(I);
        const auto Color=Craft.bTransportLost ? Alert : I ? Gold : Ice;
        const bool Ready=L.CanRecall(I);
        Box(Left,StripY,379,73,Ready ? Panel : Ink);
        Box(Left,StripY,4,73,Color);
        Label(FString::Printf(TEXT("%s   /   %d logs   /   Hull %d"),I ? TEXT("N   KESTREL") : TEXT("J   BLUE"),
            L.StowedLoads(I)*4,Craft.TransportHP),Left+15,StripY+6,350,27,Color);
        FString State;
        if (Craft.bTransportLost) State=TEXT("Dropship lost");
        else if (L.LiftRecovered(I)) State=FString::Printf(TEXT("In orbit   /   %.2f s"),L.LiftEnd(I)/30.);
        else if (L.RecallQueued(I)) State=TEXT("Order held for pickup");
        else if (Ready) State=FString::Printf(TEXT("Recall now    %.1f s"),L.WindowLeft(I)/30.);
        else if (L.PickupState(I)==FAquilaLanding::EPickup::Airborne)
            State=FString::Printf(TEXT("Airborne    %.1f s"),(L.LiftEnd(I)-L.Tick)/30.);
        else if (L.PickupState(I)!=FAquilaLanding::EPickup::Working) State=L.PickupMessage(I);
        else State=FString::Printf(TEXT("Load in %.1f s"),L.LoadIn(I)/30.);
        Label(State,Left+15,StripY+38,349,25,Ready ? Mint : Paper);
    }
    Box(TileX+778,StripY,396,73,Ink);
    Label(D.bAuto ? TEXT("P    Auto recall    /    ON") : TEXT("P    Auto recall    /    OFF"),1192,StripY+6,363,27,D.bAuto ? Mint : Gold);
    const FString Advice=D.bAuto ? TEXT("Blue after one load. Kestrel after two.") : TEXT("Call Blue with J. Call Kestrel with N.");
    Label(L.RecallLead().IsSet() ? L.RecallForecast() : Advice,1192,StripY+38,360,24,Paper);
    if (P.bRunning && !P.Previous.IsEmpty() && !P.bCompact)
    {
        Box(TileX,136,654,35,Ink);
        Label(P.Previous,TileX+13,139,626,26,Soft);
    }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaPracticeWalk.inl"
#endif
#endif
