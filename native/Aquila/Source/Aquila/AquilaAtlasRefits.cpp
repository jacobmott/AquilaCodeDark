#include "AquilaAtlas.h"
#include "AquilaGameMode.h"
#include "AquilaOrbitStage.h"
#include "AquilaRefitTrial.h"
#include "GameFramework/PlayerController.h"

void AAquilaAtlas::RefitOrder(int32 Key)
{
    if (Key==LeaveTrial && Trial)
    {
        Trial.Reset();
        VisitDeck(Outfitting,true);
        return;
    }
    const auto* Base=Yard.Bases.Find(Region);
    if (!bCampaign || Plane!=Berth || Yard.bActive || bPortFault || Mode->bCargoFault ||
        !Base || Base->Fit.Tier || Base->Berths[0].IsEmpty()) return;
    if (!Trial)
    {
        if (Key!=OpenTrial || Warp>0.f) return;
        Trial=MakeShared<FAquilaRefitTrial>();
        Trial->Serial=Base->Berths[0][0];
        Trial->Start(EAquilaCutterKit::Stock);
        Course=TurningTime=0.f;
        bTurning=false;
        Focus=INDEX_NONE;
        SurveyRay=FVector::ZeroVector;
        Eye={-1630.,-36.,1320.};
        Look=(FVector(0.,60.,-90.)-Eye).Rotation();
        return;
    }
    auto& Run=*Trial;
    if (Key>=TryStock && Key<=TryIce) Run.Start(EAquilaCutterKit(Key-TryStock));
    else if (Key==ChangeTactic)
    {
        Run.bGuard=!Run.bGuard;
        Run.Start(Run.Battle.Kit);
    }
    else if (Key==QuoteKit || Key==BuyKit)
    {
        if (!Run.Done() || !Base->CanFit(Run.Battle.Kit,AquilaAtlas::Describe(Region).Tech) ||
            Run.Serial!=Base->Berths[0][0] || Base->Retrofitted.Contains(Run.Serial) ||
            Base->Stock<AquilaShipyard::KitPrice) return;
        if (Key==QuoteKit) { Run.bQuote=!Run.bQuote; return; }
        if (!Run.bQuote) return;
        Run.bQuote=false;
        Yard.RefitCutter(Region,Run.Serial,Run.Battle.Kit);
        bPortFault=Yard.bFault;
        if (bPortFault) { Trial.Reset(); VisitDeck(Outfitting,true); }
    }
}

void AAquilaAtlas::RefitInput(APlayerController& PC)
{
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::SpaceBar,EKeys::Enter,EKeys::Y,EKeys::Escape};
    static_assert(UE_ARRAY_COUNT(Keys)==LeaveTrial-TryStock+1);
    for (int32 I=0;I<int32(UE_ARRAY_COUNT(Keys));++I)
        if (PC.WasInputKeyJustPressed(Keys[I])) { Choose(TryStock+I); return; }
    if (PC.WasInputKeyJustPressed(EKeys::T)) { Choose(LeaveTrial); return; }
    Focus=INDEX_NONE;
    int32 W=0,H=0;
    float X=0.f,Y=0.f;
    PC.GetViewportSize(W,H);
    if (W<=0 || H<=0 || !PC.GetMousePosition(X,Y)) return;
    const double Scale=FMath::Min(W/1600.,H/900.);
    const FVector Ray=(Aim(800.+(X-.5*W)/Scale,450.+(Y-.5*H)/Scale)-Eye).GetSafeNormal();
    Focus=Hit(Ray);
    if (Focus!=INDEX_NONE && PC.WasInputKeyJustPressed(EKeys::LeftMouseButton)) Choose(Focus);
}

void AAquilaAtlas::DrawTrial()
{
    using namespace AquilaOrbitArt;
    const auto& Run=*Trial;
    const auto& B=Run.Battle;
    const auto& Base=Yard.Bases.FindChecked(Region);
    const auto Site=AquilaAtlas::Describe(Region);
    const int32 Selected=int32(B.Kit);
    const bool Installed=Base.Retrofitted.Contains(Run.Serial);
    const bool Done=Run.Done();
    Stage->Render(B,B.World,Run.Tick/30.f,0);

    // The simulator has a fixed pilot seat. Markings, switches and hit areas share
    // one plane on the metal fascia, independent of viewport size and letterboxing.
    const FQuat FrameFace=Look.Quaternion()*FRotator(0.,180.,0.).Quaternion();
    constexpr double Depth=142.;
    const double Pixel=Depth*FMath::Tan(FMath::DegreesToRadians(37.))/800.;
    auto Block=[&](int32 Coat,double X,double Y,double W,double H,double Z=0.,double D=3.)
    {
        Metal(Coat,Aim(X,Y,Depth+(Z+D*.5)*Pixel),FVector(D,W,H)*Pixel,FrameFace);
    };
    const FColor Paper(222,241,255),Gold(255,203,112),Cold(119,229,255),Green(129,255,201);
    auto Ink=[&](double X,double Y,const FString& Text,double Size,FColor Tint)
    {
        WriteAt(Aim(X,Y,Depth-Pixel*3.),FrameFace,Text,Pixel*Size,Tint);
    };
    auto Keycap=[&](int32 Key,double X,double Y,double W,double H,int32 Hue)
    {
        const bool Hover=Key==Focus;
        Block(Steel,X,Y,W,H,2.,7.);
        Block(Hover ? Blue : Slate,X,Y,W-6.,H-5.);
        Block(Hue,X,Y-H*.5+4.,W-14.,Hover ? 5. : 2.,-1.);
        Nodes.Add({Key,Aim(X,Y,Depth),Pixel*W*.5,Pixel*H*.5,{}});
    };
    auto Bar=[&](double X,double Y,const TCHAR* Name,float Remaining,int32 Hue)
    {
        Ink(X,Y,FString::Printf(TEXT("%s   %d"),Name,FMath::RoundToInt(Remaining)),21.,Paper);
        for (int32 N=0;N<20;++N)
            Block(N*5<Remaining ? Hue : Dark,X+(N-9.5)*10.,Y+21.,7.5,6.,-1.);
    };

    // Recessed upper rail. The shutters empty as the jump counts down.
    Block(Steel,800.,31.,1660.,91.,5.,17.);
    Block(Dark,800.,30.,1640.,85.,1.);
    for (double X:{562.,818.,1080.,1340.})
    {
        Block(Slate,X,32.,8.,68.);
        for (double Y:{10.,55.}) Block(Steel,X,Y,4.,5.,-1.);
    }
    Keycap(LeaveTrial,105.,36.,180.,50.,Ice);
    Ink(105.,36.,TEXT("ESC   /   DOCK"),19.,Cold);
    Ink(381.,25.,TEXT("CUTTER   /   PRACTICE"),22.,Gold);
    Ink(381.,51.,TEXT("WRECK RECOVERY     +     FREE"),16.,Paper);
    Bar(687.,26.,TEXT("HULL"),B.Hull,Mint);
    Bar(949.,26.,TEXT("SHIELD"),B.Shield,Ice);
    Bar(1211.,26.,TEXT("SHUTTLE"),B.ShuttleHull,Mint);
    const FString Phase=Done ? B.bLost ? TEXT("LOST") : TEXT("HOME") :
        FString::Printf(TEXT("%s   %.1f s"),B.EscapeLeft>0.f ? TEXT("JUMP") : TEXT("RESCUE"),
            B.EscapeLeft>0.f ? B.EscapeLeft : (Run.JumpTick-Run.Tick)/30.);
    Ink(1453.,36.,Phase,23.,Gold);

    // Three banks retain results for the same tactic. Switching tactics recalls
    // another bank so a stationary run never masquerades as an intercept.
    Block(Steel,800.,812.,1650.,205.,7.,20.);
    Block(Dark,800.,814.,1640.,200.,3.);
    // A physical progress strip fills up to the amber jump detent.
    for (int32 I=0;I<52;++I)
    {
        const double X=54.+I*29.25;
        const bool Full=Run.Tick*4>=(I+1)*30;
        Block(Full ? (I<36 ? Ice : Mint) : Slate,X,715.,25.,4.,-1.);
    }
    Block(Amber,1092.,716.,4.,10.,-2.);
    for (double X:{22.,1578.})
        for (int32 J=0;J<11;++J) Block(Steel,X,728.+J*15.,20.,6.);
    const TCHAR* Names[]={TEXT("STOCK"),TEXT("SILK DRIVE"),TEXT("ICE SHIELD")};
    const TCHAR* Tips[]={TEXT("Standard cutter"),TEXT("85% faster flight"),TEXT("Hold to shield tug")};
    const int32 Colors[]={White,Amber,Mint};
    const TCHAR* Load=Done ? (B.bExtracted && Run.DockTick ? TEXT("CRATE SAVED") : TEXT("NO CARGO")) :
        Run.DockTick ? TEXT("CRATE ABOARD") : B.Recovery==FAquilaOrbitBattle::ERecovery::Inbound ?
        TEXT("RETURNING") : B.bShuttle ? TEXT("OUTBOUND") : TEXT("DISPATCH");
    Ink(272.,742.,FString::Printf(TEXT("%s    /    %s"),Names[Selected],Load),23.,Run.DockTick && !B.bLost ? Green : Gold);
    if (!Run.bQuote) Ink(731.,742.,Run.bGuard ? TEXT("Holding position   /   Jump at 9 s") :
        TEXT("Intercepting   /   Jump at 9 s"),20.,Cold);
    for (int32 I=0;I<3;++I)
    {
        const int32 X=179+I*282;
        const auto& Score=Run.Results[int32(Run.bGuard)][I];
        Keycap(TryStock+I,X,820.,269.,111.,I==Selected ? Colors[I] : Steel);
        Ink(X,791.,FString::Printf(TEXT("%d     %s"),I+1,Names[I]),23.,I==Selected ? Gold : Paper);
        if (I==Selected && !Done)
        {
            Ink(X,826.,Tips[I],19.,Cold);
            Ink(X,854.,TEXT("RUNNING"),16.,Green);
        }
        else if (Score.bComplete)
        {
            Ink(X,824.,FString::Printf(TEXT("%d saved    Damage %d"),int32(Score.bSaved),Score.Damage),20.,Score.bSaved ? Green : Gold);
            const FString Detail=Run.bGuard ? FString::Printf(TEXT("Shield %d    Tug %d"),Score.Shield,Score.Shuttle) :
                FString::Printf(TEXT("Fire %.2fs    Dock %.2fs"),Score.ShotTick/30.,Score.DockTick/30.);
            Ink(X,852.,Detail,18.,Paper);
        }
        else
        {
            Ink(X,826.,Tips[I],19.,Cold);
            Ink(X,854.,TEXT("TRY"),16.,Paper);
        }
    }
    Keycap(ChangeTactic,1017.,820.,250.,111.,Blue);
    Ink(1017.,792.,TEXT("SPACE   /   TACTIC"),19.,Paper);
    Ink(1017.,833.,Run.bGuard ? TEXT("Try intercept") : TEXT("Try holding"),23.,Cold);

    Ink(1354.,743.,FString::Printf(TEXT("%s    /    %d supplies"),*Site.Resource,Base.Stock),21.,Paper);
    const int32 Price=AquilaShipyard::KitPrice;
    if (Run.bQuote)
    {
        // Confirmation occupies a different target from the quote switch.
        Keycap(QuoteKit,1357.,820.,400.,111.,Steel);
        Keycap(BuyKit,738.,740.,339.,39.,Amber);
        Ink(1357.,803.,TEXT("Enter   /   Cancel"),21.,Paper);
        Ink(1357.,842.,FString::Printf(TEXT("%d supplies left after fitting"),Base.Stock-Price),19.,Cold);
        Ink(738.,742.,FString::Printf(TEXT("Y   /   Pay %d supplies"),Price),22.,Gold);
    }
    else
    {
        const bool Here=Base.CanFit(B.Kit,Site.Tech);
        const bool HasSilk=Base.CanFit(EAquilaCutterKit::Silk,Site.Tech);
        const bool HasIce=Base.CanFit(EAquilaCutterKit::Ice,Site.Tech);
        const bool CanBuy=Here && Done && !Installed && Base.Stock>=Price;
        if (CanBuy) Keycap(QuoteKit,1357.,820.,400.,111.,Amber);
        else Block(Slate,1357.,820.,400.,109.);
        const TCHAR* Available=Installed ? Names[int32(Base.Kit(Run.Serial))] : Here ? Names[Selected] :
            HasSilk && HasIce ? TEXT("BOTH KITS") : HasSilk ? Names[1] : HasIce ? Names[2] : TEXT("PRACTICE");
        Ink(1357.,792.,FString::Printf(TEXT("CUTTER %d   /   %s"),Run.Serial,Available),20.,Gold);
        const FString Label=Installed ? TEXT("Installed") : !HasSilk && !HasIce ? TEXT("Trade for plans at Salt Reach") :
            Base.Stock<Price ? FString::Printf(TEXT("Need %d supplies"),Price) :
            CanBuy ? FString::Printf(TEXT("Enter   /   Fit for %d supplies"),Price) :
            Here ? TEXT("Finish trial to fit") : HasSilk && HasIce ? TEXT("Try 2 or 3 to fit here") :
            HasSilk ? TEXT("Try 2 to fit here") : TEXT("Try 3 to fit here");
        Ink(1357.,827.,Label,22.,Installed ? Green : Paper);
        Ink(1357.,854.,HasSilk || HasIce ? TEXT("Lost with this hull") : TEXT("Both refit trials free"),17.,Cold);
    }
}
