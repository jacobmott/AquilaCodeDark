#include "AquilaKestrel.h"
#include "AquilaAtlas.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"
#include "GameFramework/PlayerController.h"

namespace AquilaTimberDeck
{
    using K=FAquilaKestrelDeck;
    const FVector Dock(-3.31,0.,1.89);
    const FVector Lander(.8,3.9,0.), Harvester(-1.14,-3.49,0.);
    const FVector Cradles[]={{-4.49,2.89,.85},{-4.49,5.63,.85}};
    const FVector Roof(1.46,3.9,3.29);
    const FVector HomeKey(-4.93,0.,.34);
    const FVector Routes[]={{0.,-4.18,1.86},{0.,4.18,1.86}};
    FAquilaAtlasWorld DestinationFor(int32 Site) { return AquilaAtlas::Describe(0,Site==1 ? 5 : 4,Site==1 ? 2 : 3); }
    double Ease(double X,double A,double B) { return FMath::SmoothStep(A,B,X); }
    FVector Raider(int32 Side,double T)
    {
        const double S=Side ? 1. : -1.;
        const double U=Ease(T,3.05,6.45);
        const FVector Impact=Side ? FVector(-.44,3.12,2.81) : FVector(1.22,-4.18,2.18);
        return FMath::Lerp(FVector(6.,S*8.,4.62),Impact,U)+FVector(-.2,-S*.72,1.25)*FMath::Sin(U*UE_DOUBLE_PI);
    }
}

void AAquilaAtlas::DrawKestrelRaider(FVector P,FQuat Turn,double Size)
{
    using namespace AquilaOrbitArt;
    auto Wing=[&](int32 Mat,FVector Offset,FVector Extent)
    {
        Stage->Shape(Mat,P+Turn.RotateVector(Offset*Size),Extent*Size,Turn);
    };
    Wing(Dark,{0,0,0},{1.38,.57,.44});
    Wing(Scarlet,{.4,0.,.19},{.45,.41,.25});
    for (double S : {-1.,1.})
    {
        Wing(Slate,{-.21,.52*S,0.},{.76,.78,.18});
        Wing(Scarlet,{-.47,.81*S,.06},{.39,.13,.31});
        Wing(Amber,{-.735,.32*S,.074},{.34,.18,.12});
    }
}

// Rehearse the threat that gets through. The lever stays live even for a risky departure.
void AAquilaAtlas::DrawExposedSide()
{
    const auto& D=Kestrel;
    using namespace AquilaOrbitArt;
    if (!D.Ready() || D.Step!=FAquilaKestrelDeck::Fitting || (D.Hover>=2 && D.Hover!=6)) return;
    const bool Still=AquilaInspection::ReducedMotion();
    if (!Still && D.GuardTime<3.31 && D.Hover!=6) return;
    const bool AtShip=D.Job==0;
    const bool Plated=AtShip && D.Gear==0;
    const double S=AtShip ? 1. : -1.;
    const FVector Target=AtShip ? FVector(-1.21,5.63,3.13) : FVector(-2.46,-4.68,2.22);
    const FVector From(-1.59,S*7.46,6.11);
    const FVector Axis=(Target-From).GetSafeNormal();
    const FVector Cross=FVector::CrossProduct(Axis,FVector::ForwardVector).GetSafeNormal();
    const double Size=AtShip && D.Site ? 1.36 : 1.;
    DrawKestrelRaider(From,Axis.ToOrientationQuat(),Size);
    const FVector End=Target-Axis*(Plated ? .58 : .08);
    const FVector PathStart=From+Axis*(Size*.83);
    const double Phase=Still ? .5 : FMath::Frac(D.Clock*1.45);
    for (int32 I=0;I<3;++I)
    {
        const FVector Tip=FMath::Lerp(PathStart,End,(I+.42+.52*Phase)/3.);
        for (double Sign : {-1.,1.})
            Stage->Segment(Amber,Tip,Tip-.19*Axis+Sign*.18*Cross,.07);
    }
    if (Plated)
    {
        // Echo the shield flash from the field, directly over the armored shoulder.
        auto Arc=[&](double A){return End+.84*Cross*FMath::Sin(A)+.58*Axis*(1.-FMath::Cos(A));};
        for (int32 I=0;I<12;++I)
            Stage->Segment(Mint,Arc(-1.4+I*.233),Arc(-1.4+(I+1)*.233),.103);
    }
    else if (AtShip && D.Site==0)
    {
        Stage->Segment(Amber,End-.36*Cross,End+.36*Cross,.105);
    }
    else
    {
        for (double Sign : {-1.,1.})
        {
            const FVector Slash(0.,.28,Sign*.32);
            Stage->Segment(Scarlet,End-Slash,End+Slash,.112);
        }
    }
}

void AAquilaAtlas::OpenKestrel()
{
    using namespace AquilaTimberDeck;
    if (!bCampaign || Plane!=Berth || !Yard.Bases.Contains(Region) || bPortFault || Mode->bCargoFault ||
        Yard.bActive || Yard.DeliveryId.IsValid() || !Stage || Warp>0.f || Trial) return;
    ResetInspection();
    SurveyRay=FVector::ZeroVector;
    Focus=INDEX_NONE;
    Course=TurningTime=0.f;
    HullPass=-1.;
    QuotedTier=INDEX_NONE;
    Kestrel={};
    Kestrel.Step=K::Routes;
    SinceCheckpoint=0.f;
    const auto& Run=Yard.TimberRun;
    if (Run.Active())
    {
        Kestrel.Step=K::Flying;
        Kestrel.Gear=Run.Gear;
        Kestrel.Site=Run.Site;
        Kestrel.Job=Run.Job;
        Kestrel.Fit[Run.Gear]=Kestrel.Expand[Run.Gear]=1.;
        Kestrel.Elapsed=Run.Seconds;
    }
    AdvanceKestrel(0.);
}

void AAquilaAtlas::KestrelOrder(int32 Slot)
{
    using namespace AquilaTimberDeck;
    auto& D=Kestrel;
    if (D.Step==K::Closed || D.Step==K::Flying || bPortFault || Mode->bCargoFault || Yard.TimberRun.Active()) return;
    D.Hover=D.Pressed=INDEX_NONE;
    D.Pull=0.;
    if (Slot==7)
    {
        const bool Leave=D.Step!=K::Fitting;
        D={};
        if (Leave) VisitDeck(ApproachView,true);
        else D.Step=K::Routes;
    }
    else if (D.Step==K::Routes && (Slot==0 || Slot==1))
    {
        D={}; D.Site=Slot; D.Step=K::Fitting;
    }
    else if (D.Step==K::Recovered && Slot==6)
    {
        D={}; D.Step=K::Routes;
    }
    else if (D.Step==K::Fitting)
    {
        if (Slot==3) D.Held=!D.Held;
        else if (Slot>=0 && Slot<=2)
        {
            D.Job=Slot==2 ? INDEX_NONE : Slot;
            D.From=D.Drone;
            D.GuardTime=0.;
            D.Held=false;
        }
        else if (!D.Held && (Slot==4 || Slot==5)) D.Gear=Slot-4;
        else if (Slot==6 && D.Ready())
        {
            if (!Yard.DispatchTimber(Region,Star,Planet,D.Site,D.Gear,D.Job))
            {
                bPortFault=true;
                return;
            }
            D.Step=K::Flying;
            D.Yaw=0.; D.Pitch=27.;
            D.GuardTime=4.;
            D.Fit[D.Gear]=D.Expand[D.Gear]=1.;
            D.Fit[1-D.Gear]=D.Expand[1-D.Gear]=0.;
            SinceCheckpoint=0.f;
        }
    }
    if (D.Step!=K::Closed) AdvanceKestrel(0.);
}

// Intersect the actual miniatures. When carrying a guard, only the two recipients and home accept it.
int32 AAquilaAtlas::PickKestrel(FVector Ray) const
{
    using namespace AquilaTimberDeck;
    const auto& D=Kestrel;
    double Near=MAX_dbl;
    int32 Result=INDEX_NONE;
    auto Pick=[&](int32 Slot,FVector Center,FVector Radius)
    {
        const FVector O=(Eye-Center)/Radius,V=Ray/Radius;
        const double Along=-O.Dot(V),Det=Along*Along-V.SizeSquared()*(O.SizeSquared()-1.);
        if (Det<0. || Along<0.) return;
        const double T=(Along-FMath::Sqrt(Det))/V.SizeSquared();
        if (T<Near) { Near=T; Result=Slot; }
    };
    if (D.Step==K::Routes)
    {
        for (int32 I=0;I<2;++I) Pick(I,AquilaTimberDeck::Routes[I],FVector(2.36));
        Pick(7,AquilaTimberDeck::HomeKey,{.86,1.65,.56});
    }
    if (D.Step==K::Recovered)
    {
        Pick(6,{-4.85,-2.,.7},{.85,1.83,.64});
        Pick(7,{-4.85,2.,.7},{.85,1.83,.64});
    }
    if (D.Step!=K::Fitting) return Result;
    if (!D.Held)
    {
        Pick(3,D.Drone,{.88,1.56,.89});
        if (Result==3) return 3;
        if (D.Ready()) Pick(6,{-4.52,-3.94,.69},{1.15,1.76,1.08});
        Pick(7,{-2.66,-7.26,1.21},{1.,1.,1.18});
        for (int32 I=0;I<2;++I) Pick(I+4,Cradles[I],{1.32,1.35,1.09});
        Pick(8,Roof,{.84,1.31,.67});
    }
    Pick(2,{-3.56,0.,.23},{1.72,1.43,.56});
    Pick(0,Harvester+FVector(0,0,1.34),{1.86,2.53,1.64});
    Pick(1,Lander+FVector(0,0,1.52),{2.55,3.51,2.05});
    Pick(1,{-1.9,3.9,.25},{1.52,1.38,.49});
    return Result;
}

void AAquilaAtlas::KestrelInput(APlayerController& PC)
{
    using namespace AquilaTimberDeck;
    auto& D=Kestrel;
    auto Key=[&](FKey Button){return PC.WasInputKeyJustPressed(Button);};
    if (Key(EKeys::Escape))
    {
        if (bPortFault || D.Step==K::Flying) Host->LeaveAtlas();
        else if (D.Held) { D.Held=false; D.Pressed=INDEX_NONE; D.From=D.Drone; D.GuardTime=0.; }
        else KestrelOrder(7);
        return;
    }
    if (bPortFault) return;
    float X=0.f,Y=0.f;
    int32 W=0,H=0;
    PC.GetViewportSize(W,H);
    const bool Mouse=PC.GetMousePosition(X,Y) && W>0 && H>0;
    const FVector2D Here(X,Y);
    const double Ratio=FMath::Max(.01,FMath::Min(W/1600.,H/900.));
    const FVector2D View=(Here-FVector2D(W*.5,H*.5))/Ratio;
    const double Focal=800./FMath::Tan(FMath::DegreesToRadians(29.5));
    const FVector Ray=Look.RotateVector(FVector(Focal,View.X,-View.Y).GetSafeNormal());
    const bool Pointing=Mouse && FMath::Abs(View.X)<800. && FMath::Abs(View.Y)<450.;
    D.Hover=Pointing ? PickKestrel(Ray) : INDEX_NONE;
    const bool Press=Pointing && Key(EKeys::LeftMouseButton);
    if (Press) { D.Pressed=D.Hover; D.PressAt=Here; }
    const bool Rotate=Mouse && !D.Held && (PC.IsInputKeyDown(EKeys::RightMouseButton) ||
        (D.Pressed<0 && PC.IsInputKeyDown(EKeys::LeftMouseButton)));
    if (Rotate && D.Orbiting)
    {
        D.Yaw=FMath::Clamp(D.Yaw+(X-D.Previous.X)*.17,-50.,50.);
        D.Pitch=FMath::Clamp(D.Pitch+(Y-D.Previous.Y)*.15,15.,51.);
    }
    D.Previous=Here; D.Orbiting=Rotate;
    if (Key(EKeys::Home)) { D.Yaw=0.; D.Pitch=27.; }
    if (D.Step==K::Flying) return;
    if (D.Step!=K::Recovered)
    {
        if (Key(EKeys::One)) { KestrelOrder(0); return; }
        if (Key(EKeys::Two)) { KestrelOrder(1); return; }
        if (D.Step==K::Fitting && (Key(EKeys::A) || Key(EKeys::C))) { KestrelOrder(Key(EKeys::A)?4:5); return; }
    }
    if (Key(EKeys::Enter) && D.Pressed<0 && !D.Held) { KestrelOrder(6); return; }
    const double Drag=FVector2D::Distance(Here,D.PressAt)/Ratio;
    if (D.Pressed==3 && Drag>6.) D.Held=true;
    if (D.Held && Pointing && Ray.Z<-.01)
        D.Drone=(Eye+Ray*((2.5-Eye.Z)/Ray.Z)).BoundToBox({-4.5,-8.,2.5},{4.5,8.,2.5});
    if (D.Pressed==6) D.Pull=FMath::Clamp((Y-D.PressAt.Y)/(90.*Ratio),0.,1.);
    if (PC.WasInputKeyJustReleased(EKeys::LeftMouseButton))
    {
        const int32 Down=D.Pressed;
        D.Pressed=INDEX_NONE;
        if (Down==6 && D.Pull>=.65 && Pointing) KestrelOrder(6);
        else if (Down==3 && Drag<7.) KestrelOrder(3);
        else if (D.Held && D.Hover>=0 && D.Hover<=2) KestrelOrder(D.Hover);
        else if (Down>=0 && Down==D.Hover && Drag<7.) KestrelOrder(Down);
        else if (D.Held) { D.Held=false; D.From=D.Drone; D.GuardTime=0.; }
        D.Pull=0.;
    }
    if (!PC.IsInputKeyDown(EKeys::LeftMouseButton)) { D.Pressed=INDEX_NONE; D.Pull=0.; }
}

void AAquilaAtlas::AdvanceKestrel(double Seconds)
{
    using namespace AquilaTimberDeck;
    auto& D=Kestrel;
    if (bPortFault) return;
    const bool Still=AquilaInspection::ReducedMotion();
    D.Clock+=Seconds;
    if (D.Step==K::Fitting)
    {
        if (!D.Held) D.GuardTime+=Seconds;
        for (int32 I=0;I<2;++I)
        {
            const bool Equipped=I==D.Gear;
            D.Fit[I]=Still ? double(Equipped) : FMath::Clamp(D.Fit[I]+(Equipped?1.:-1.)*Seconds/.60,0.,1.);
            const bool Extend=Equipped && D.Fit[I]>.91;
            D.Expand[I]=Still ? double(Extend) : FMath::Clamp(D.Expand[I]+(Extend?1.3:-2.8)*Seconds,0.,1.);
        }
        if (!D.Held)
        {
            const double U=Still ? 1. : Ease(D.GuardTime,0.,1.24);
            const FVector Pad=D.Job==1 ? FVector(-2.12,1.64,3.49) : D.Job==0 ? FVector(-1.4,-1.95,3.16) : Dock;
            D.Drone=FMath::Lerp(D.From,Pad,U);
            if (!Still) D.Drone.Z+=FMath::Sin(UE_DOUBLE_PI*U)+.08*FMath::Sin(2.6*D.Clock);
        }
    }
    if (D.Step==K::Flying)
    {
        auto& Run=Yard.TimberRun;
        Run.Seconds=FMath::Min(Run.Seconds+Seconds,FAquilaKestrelRun::Duration);
        D.Elapsed=Run.Seconds;
        SinceCheckpoint+=float(Seconds);
        if (SinceCheckpoint>=3.f && Run.Seconds<FAquilaKestrelRun::Duration) SaveRun();
        if (Run.Seconds>=FAquilaKestrelRun::Duration)
        {
            // Keep the same sealed ID until the cargo journal acknowledges it, even across a crash.
            SaveRun();
            if (bPortFault) return;
            if (Run.Logs())
            {
                int32 Crates[FAquilaCargo::Tiers]={};
                const int32 Band=DestinationFor(Run.Site).Danger;
                Crates[Band]=1;
                if (Mode->bCargoFault || !Mode->Cargo.Deposit(Crates,Run.Receipt,0,Run.Logs(),0,Band))
                {
                    Mode->bCargoFault=bPortFault=true;
                    return;
                }
            }
            if (!Yard.CloseTimber()) { bPortFault=true; return; }
            D.Step=K::Recovered;
            D.Yaw=0.; D.Pitch=27.;
            D.Pressed=D.Hover=INDEX_NONE;
        }
    }
    D.Afield=D.Step==K::Flying || D.Step==K::Recovered;
    if (D.Afield) PoseKestrel();
    const double CameraPan=D.Afield && !Still ? FMath::Sin(UE_DOUBLE_PI*D.Elapsed/16.) : 0.;
    const double Lift=D.Afield && !D.Wreck ? Ease(D.Elapsed,13.,16.) : 0.;
    const FVector Center(0.,0.,1.32+Lift*.83);
    Look=FRotator(-D.Pitch,D.Yaw+8.*CameraPan,0.);
    // Leave room for the near edge of the instrument when looking down or across the deck.
    const double OrbitRoom=FMath::Abs(D.Yaw)*.134+FMath::Max(0.,D.Pitch-27.)*.206;
    Eye=Center-Look.Vector()*(21.83+OrbitRoom+FMath::Abs(CameraPan)*1.80+Lift*2.42);
}

void AAquilaAtlas::PoseKestrel()
{
    using namespace AquilaTimberDeck;
    auto& D=Kestrel;
    const double T=D.Elapsed;
    // The result remains visible after its journal record has been retired.
    FAquilaKestrelRun Plan;
    Plan.Gear=D.Gear; Plan.Site=D.Site; Plan.Job=D.Job; Plan.Seconds=T;
    D.Load=Plan.Aboard();
    D.Wreck=Plan.Lost() && T>=6.45;
    const double Lift=D.Wreck ? 0. : Ease(T,13.12,16.);
    D.ShipOffset={1.24*Lift,0.,3.65*Lift+4.8*(1.-Ease(T,0.,1.19))};
    const double Out=Ease(T,1.41,4.76)-(D.Job==0 && !D.Wreck ? Ease(T,8.38,11.62) : 0.);
    D.LoggerOffset={2.34*Out,-.74*Out,0.};
    const FVector Post=D.Job ? FVector(-2.12,1.64,3.49)+D.ShipOffset :
        FVector(-1.4,-1.95,3.16)+D.LoggerOffset;
    const double Attack=Ease(T,3.44,4.8)-Ease(T,5.44,6.8);
    D.Drone=Post+FVector(1.4,D.Job?.8:-.5,1.23)*Attack;
    if (T>12.4 && !D.Wreck)
        D.Drone=FMath::Lerp(D.Drone,FVector(-.4,1.3,3.6)+D.ShipOffset,Ease(T,12.4,14.));
    D.Aim=Attack>.02 ? (Raider(D.Job,FMath::Min(T,5.25))-D.Drone).GetSafeNormal() : FVector::ZeroVector;
}

void AAquilaAtlas::DrawKestrel()
{
    if (!Stage) return;
    const auto World=AquilaTimberDeck::DestinationFor(Kestrel.Site);
    Stage->StartFrame(World,Time,Eye);
    Stage->DrawHorizon(Eye,World);
    if (Kestrel.Step==FAquilaKestrelDeck::Routes) DrawKestrelRoutes();
    else
    {
        if (Kestrel.Afield) DrawKestrelField();
        DrawKestrelTable();
        DrawExposedSide();
    }
    DrawKestrelBrief();
    Stage->FinishFrame();
}

#include "AquilaKestrelArt.inl"

// World lettering lives on the instrument, always in metres like the yard art.
void AAquilaAtlas::DrawKestrelRoutes()
{
    using namespace AquilaOrbitArt;
    const bool Still=AquilaInspection::ReducedMotion();
    const FQuat Facing=FRotator(34.,180.,0.).Quaternion();
    for (int32 I=0;I<2;++I)
    {
        const bool Lit=Kestrel.Hover==I;
        const auto World=AquilaTimberDeck::DestinationFor(I);
        const auto P=AquilaTimberDeck::Routes[I]+FVector(0.,0.,Lit?.17:0.);
        const auto Tone=I ? FLinearColor(.33f,.14f,.68f) : FLinearColor(.02f,.28f,.46f);
        Gem(P,2.05,Tone,1.f,true);
        for (int32 J=0;J<38;++J)
        {
            const double A=J*2.4+(Still ? 0. : .14*Kestrel.Clock);
            const double Z=FMath::Sin(J*.83),R=FMath::Sqrt(1.-Z*Z);
            const FVector Axis(R*FMath::Cos(A),R*FMath::Sin(A),Z);
            Stage->Shape(FMath::Abs(Z)>.9 ? Pearl : I ? Sapwood : Leaf,P+1.924*Axis,{.33,.47+.12*(J%3),.47},Axis.ToOrientationQuat());
        }
        for (int32 J=0;J<48;++J)
        {
            auto RingAt=[&](double V) { return P+FVector(2.64*FMath::Cos(V),2.64*FMath::Sin(V),.69*FMath::Sin(V+.4)); };
            Stage->Segment(Lit ? Mint : I ? Amber : Ice,RingAt(J*UE_TWO_PI/48.),RingAt((J+1)*UE_TWO_PI/48.),Lit?.067:.033);
        }
        const FVector Label(-2.37,P.Y,.39);
        Stage->Shape(Steel,Label,{.43,6.83,1.82},Facing);
        Stage->Shape(Dark,Label+.17*Facing.GetForwardVector(),{.154,6.53,1.58},Facing);
        const FString Name=FString::Printf(TEXT("%d   %s   /   %s"),I+1,I?TEXT("IODOTH"):TEXT("VERIM"),*World.Name.ToUpper());
        WriteAt(Label+Facing.RotateVector({.264,0.,.32}),Facing,Name,.51,FColor(236,249,255),true);
        WriteAt(Label+Facing.RotateVector({.263,0.,-.33}),Facing,I ? TEXT("DANGER 2   HEAVY BOMBER") : TEXT("DANGER 1   LIGHT BOMBER"),
            .399,I ? FColor(255,192,107) : FColor(122,253,235),true);
    }
}

void AAquilaAtlas::DrawKestrelBrief()
{
    using namespace AquilaOrbitArt;
    using K=FAquilaKestrelDeck;
    const auto& D=Kestrel;
    const auto DeckKey=[&](int32 Slot,FVector P,const TCHAR* Legend)
    {
        const FQuat Tilt=FRotator(35.,180.,0.).Quaternion();
        const FVector Normal=Tilt.GetForwardVector();
        const bool Lit=D.Hover==Slot;
        const double Travel=D.Pressed==Slot && Lit ? .04 : Lit ? .22 : .14;
        Stage->Shape(Steel,P-.16*Normal,{.5,3.18,1.04},Tilt);
        Stage->Shape(Lit ? Amber : Ice,P+Travel*Normal,{.21,2.99,.88},Tilt);
        Stage->Shape(Dark,P+(Travel+.056)*Normal,{.19,2.82,.75},Tilt);
        for (double Side : {-1.,1.})
            Stage->Shape(Slate,P+FVector(0.,1.59*Side,.0),{.71,.18,1.08},Tilt);
        WriteAt(P+(Travel+.178)*Normal,Tilt,Legend,.47,FColor::White,true);
    };
    FString Name,Tip;
    if (bPortFault)
    {
        Name=TEXT("SAVE BLOCKED");
        Tip=TEXT("Esc   /   Reopen Extraction to recover the last safe order");
    }
    else if (D.Step==K::Routes)
    {
        Name=TEXT("DROPSHIP KESTREL    /    TIMBER CONTRACT");
        Tip=TEXT("Choose a world   1 or 2     /     Guard the logger or the ship     /     Esc   Base");
        DeckKey(7,AquilaTimberDeck::HomeKey,TEXT("BASE"));
    }
    else if (D.Step==K::Fitting)
    {
        const TCHAR* Post=D.Job<0 ? TEXT("Pick a guard post") : D.Job ? TEXT("Guard Kestrel") : TEXT("Escort logger");
        const TCHAR* Part=D.Gear<0 ? TEXT("Pick a fitting") : D.Gear ? TEXT("Rack   5 logs") : TEXT("Armor   3 logs");
        Name=FString::Printf(TEXT("%s   /   %s   /   %s"),D.Site ? TEXT("Thalsir 3") : TEXT("Kedom 4"),Post,Part);
        if (D.Held || D.Hover==3 || D.Hover==2)
            Tip=TEXT("1   Follow logger     2   Hold ramp     /     Tap a vehicle or return to GUARD");
        else if (D.Hover==4 || D.Hover==5 || D.Hover==8)
            Tip=TEXT("One mount     A   Stop one hit, 3 logs     C   No armor, 5 logs");
        else if (D.Hover==7) Tip=TEXT("Open chart and clear both choices");
        else if (D.Ready() && D.Site && D.Gear && !D.Job)
            Tip=D.Hover==6 ? TEXT("Heavy bomber can destroy ship and cargo   /   Launch locks orders") :
                TEXT("Heavy bomber can destroy ship and cargo   /   A   Armor     2   Guard ship");
        else if (D.Ready() && D.Hover==6)
            Tip=D.Job ? TEXT("Logger exposed   /   2 logs only   /   Pull to lock orders") :
                D.Gear ? TEXT("Light hit to hull   /   5 logs   /   Pull to lock orders") :
                TEXT("Armor stops the bomber   /   3 logs   /   Pull to lock orders");
        else if (D.Job>=0 && D.GuardTime>=1.03 && D.GuardTime<3.31 && !AquilaInspection::ReducedMotion())
            Tip=TEXT("Practice fire   /   One guard can stop one raider");
        else if (D.Ready())
        {
            if (D.Job) Tip=TEXT("Logger exposed   /   2 logs at the ramp     Enter   Lock and launch");
            else Tip=D.Gear ? TEXT("Light bomber   /   Hull can take one hit     Enter   Lock and launch") :
                TEXT("Armor stops one hit     /     Enter   Lock and launch");
        }
        else Tip=D.Job<0 ? TEXT("1   Logger    2   Kestrel      /      A   Armor    C   Cargo      /      Esc   Chart") :
            TEXT("Fit Kestrel     A   One hit, 3 logs      C   No armor, 5 logs");
    }
    else if (D.Step==K::Recovered)
    {
        Name=D.Wreck ? TEXT("KESTREL LOST   /   NO TIMBER RECOVERED") :
            FString::Printf(TEXT("%d LOGS SAFE    /    SEALED IN THE TREASURE ROOM"),D.Load);
        Tip=TEXT("Enter   New run      /      Esc   Return to base");
        DeckKey(6,{-4.85,-2.,.7},TEXT("REFIT"));
        DeckKey(7,{-4.85,2.,.7},TEXT("BASE"));
    }
    else
    {
        const double T=D.Elapsed;
        Name=FString::Printf(TEXT("%s    /    %s    /    %d LOGS ABOARD"),D.Site ? TEXT("THALSIR 3") : TEXT("KEDOM 4"),
            D.Job ? TEXT("RAMP GUARD") : TEXT("LOGGER ESCORT"),D.Load);
        if (T<2.83) Tip=TEXT("Orders locked   /   First cut at the ramp   /   Drag to orbit");
        else if (T<5.25) Tip=TEXT("Two raiders inbound    /    One intercept");
        else if (T<6.45) Tip=D.Job ? TEXT("Bomber stopped    /    Logger exposed") : TEXT("Logger clear    /    Bomber closing on Kestrel");
        else if (D.Wreck) Tip=TEXT("Hull breached    /    Cargo lost");
        else if (T>=13.1) Tip=TEXT("Lifting    /    Cargo at risk until orbit");
        else if (D.Job) Tip=TEXT("Logger disabled    /    Departing with the first cut");
        else if (T>=11.2) Tip=TEXT("Loading the final cut");
        else Tip=D.Gear ? TEXT("Kestrel hit    /    Hull holding") : TEXT("Armor stopped the hit    /    Logger returning");
    }
    // Two lines on the bevel leave the models free of labels. The lettering follows the deck.
    const FVector RailAt(-6.14,0.,-.51);
    const FQuat Face=FRotator(34.,180.,0.).Quaternion();
    Stage->Shape(Steel,RailAt,{.43,14.32,1.31},Face);
    Stage->Shape(Dark,RailAt+.18*Face.GetForwardVector(),{.18,14.10,1.17},Face);
    WriteAt(RailAt+Face.RotateVector({.29,0.,.233}),Face,Name,.395,FColor(215,248,253),true);
    WriteAt(RailAt+Face.RotateVector({.29,0.,-.242}),Face,Tip,.334,FColor(255,213,135),true);
}

void AAquilaAtlas::DrawKestrelField()
{
    using namespace AquilaTimberDeck;
    using namespace AquilaOrbitArt;
    const auto& D=Kestrel;
    const double T=D.Elapsed;
    const bool Still=AquilaInspection::ReducedMotion();
    const FVector Rig=Harvester+D.LoggerOffset;
    auto Part=[&](int32 Mat,FVector P,FVector Size,FQuat Q=FQuat::Identity){Stage->Shape(Mat,P,Size,Q);};
    // A split shoreline, the felling lane and the landing pad are all inside the tactical model.
    // Stop the lake behind the front bevel (X = -5.77). Nothing may cover the second line.
    Part(Canopy,{8.40,0.,-1.57},{28.2,57.,2.66});
    Part(Pine,{.17,-.48,-.36},{11.88,18.84,.67});
    Part(Slate,{.8,3.9,-.09},{7.4,7.58,.18});
    for (int32 I=0;I<28;++I)
    {
        const double A=I*UE_TWO_PI/28.;
        Part(I%4 ? Steel : Amber,Lander+FVector(3.57*FMath::Cos(A),3.57*FMath::Sin(A),.01),
            {.16,.43,.032},FRotator(0.,360.*I/28.,0.).Quaternion());
    }
    for (int32 I=0;I<29;++I)
    {
        const double S=I%2 ? 1. : -1.;
        const FVector P(5.4+I%5*1.86,S*(3.1+I%8)*1.42,-.24);
        Part(I%3 ? Ice : Alloy,P,{.075,.51+.43*FMath::Cos(I*2.1),.053});
    }
    auto Fir=[&](FVector Root,double Height,double Lean)
    {
        const FQuat Q=FRotator(0.,0.,Lean).Quaternion();
        auto Trunk=[&](double H){return Root+Q.RotateVector(FVector(0.,0.,H*Height));};
        Stage->Segment(Bark,Root,Trunk(.88),Height*.086);
        for (int32 J=0;J<4;++J)
        {
            const double Width=Height*(.397-.076*J);
            const FQuat Turn=Q*FRotator(0.,32.*J+17.,0.).Quaternion();
            Part(J<2 ? Pine : Leaf,Trunk(.43+.151*J),{Width,Width,Height*.241},Turn);
        }
    };
    for (int32 I=0;I<35;++I)
    {
        const int32 Row=I/9;
        const FVector P(3.7+Row*1.54+.4*FMath::Cos(I*9.),-10.32+1.33*(I%9)+.57*(Row%2),-.25);
        Fir(P,1.8+.47*Row+.84*FMath::Sin(I*7.2)+.46*D.Site,0.);
    }
    for (int32 I=0;I<6;++I) Fir({-3.6+1.32*I,-8.72-.25*FMath::Sin(2.*I),-.09},1.43+.28*I,0.);
    const FVector TreeRoot(1.33,-7.39,.03);
    const bool Cutting=!D.Job && !D.Wreck;
    if (!Cutting || T<8.04) Fir(TreeRoot,3.85,Cutting ? -72.*Ease(T,7.,8.04) : 0.);
    if (Cutting && T>=8.04)
    {
        Part(Bark,TreeRoot+FVector(0.,0.,.238),{.46,.46,.5});
        for (int32 I=0;I<(D.Gear?3:1);++I)
        {
            if (D.Load>=I+3) continue;
            const double U=Ease(T,8.04,8.83);
            const FVector Bed=Rig+FVector((I-1)*.44,.83,1.67);
            const FVector Seat=I ? FVector(1.46,3.9+(I==1?-1.89:1.89),3.582) : FVector(-1.45,3.9,1.532);
            const double Slide=Ease(T,11.14+.37*I,12.+.375*I);
            FVector P=FMath::Lerp(FMath::Lerp(TreeRoot+FVector(0.,I*1.02,.39),Bed,U),Seat,Slide);
            P.Z+=1.66*FMath::Sin(UE_DOUBLE_PI*U)+2.15*FMath::Sin(UE_DOUBLE_PI*Slide);
            Part(Bark,P,{.35,1.51,.35});
            for (double S : {-1.,1.}) Part(Sapwood,P+FVector(0.,S*.76,0.),{.29,.032,.29});
        }
    }

    for (int32 I=0;I<2;++I)
    {
        const bool Stopped=I==D.Job;
        const double At=Stopped ? 5.25 : 6.45;
        const FVector P=Raider(I,FMath::Min(T,At));
        if (T>=2.83 && T<At)
        {
            const FQuat Turn=(Raider(I,6.45)-P).ToOrientationQuat();
            const double Size=(D.Site && I ? 1.36 : 1.)*Ease(T,2.83,3.13);
            DrawKestrelRaider(P,Turn,Size);
            if (Stopped && T>=4.88) Stage->Segment(Mint,D.Drone,P,.096);
        }
        const double Age=T-At;
        if (Age>=0. && Age<.84)
        {
            const bool Shielded=I && !D.Job && !D.Gear;
            const FVector Impact=Shielded ? Lander+FVector(0.,0.,1.79) : P;
            if (Shielded)
            {
                for (int32 J=0;J<32;++J)
                {
                    auto Arc=[&](double A){return Impact+FVector(-2.62,3.54*FMath::Cos(A),2.41*FMath::Sin(A));};
                    Stage->Segment(Mint,Arc(J*UE_TWO_PI/32.),Arc((J+1)*UE_TWO_PI/32.),.115*(1.-Age));
                }
            }
            for (int32 J=0;J<16;++J)
            {
                const FVector Axis(FMath::Sin(J*1.3),FMath::Cos(J*2.4),FMath::Sin(J*2.4));
                Part(Stopped || Shielded ? Mint : J%2 ? Scarlet : Amber,Impact+Axis*(.2+Age*(Still?.35:2.89)),
                    FVector(.32,.12,.12)*(1.-Age),Axis.ToOrientationQuat());
            }
        }
    }
    if (D.Wreck)
    {
        for (int32 I=0;I<9;++I)
            Part(I%3 ? Slate : Steel,Lander+FVector(1.46*FMath::Sin(I*2.),2.4*FMath::Cos(3.*I),.42),{1.86,.97,.77},
                FRotator(I*7.,I*81.,I*21.).Quaternion());
    }
    if (T>=6.45 && (D.Job || D.Gear))
    {
        const FVector Point=D.Job ? Rig+FVector(0.,-.5,2.38) :
            Lander+D.ShipOffset+FVector(0.,2.2,D.Wreck?.69:2.45);
        for (int32 I=0;I<7;++I)
        {
            const double V=FMath::Frac(I/7.+(Still ? 0. : (T-6.45)*.81));
            Part(V<.24 ? Amber : Slate,Point+FVector(.24*FMath::Sin(2.*I),.34*V,2.16*V),
                FVector(.29+.29*V),FRotator(0.,I*77.,I*53.).Quaternion());
        }
    }
}
