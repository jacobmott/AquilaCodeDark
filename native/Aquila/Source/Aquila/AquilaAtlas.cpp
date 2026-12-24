#include "AquilaAtlas.h"
#include "AquilaTune.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaOrbitStage.h"
#include "AquilaRefitTrial.h"
#include "Camera/CameraTypes.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AAquilaAtlas::AAquilaAtlas()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Celestial sphere"));
    RootComponent->SetMobility(EComponentMobility::Movable);
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glass(
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent"));
    Projector=Glass.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Labels(
        TEXT("/Engine/EngineMaterials/UnlitText.UnlitText"));
    PickupInk=Labels.Object;
}

void AAquilaFlightPawn::EnterAtlas(bool bExtraction)
{
    auto* PC=Cast<APlayerController>(GetController());
    if (bCharting || InWalkingRoom() || ReplayRoom || !PC || !Game() || Game()->Session()!=EAquilaSession::Menu) return;
    if (!Atlas)
    {
        Atlas=GetWorld()->SpawnActor<AAquilaAtlas>(FVector(0,0,1550000),FRotator::ZeroRotator);
        if (!Atlas) return;
        Atlas->Host=this;
        Atlas->Mode=Game();
        Atlas->Boot();
    }
    bCharting=true;
    Atlas->ResetInspection();
    Atlas->SetActorHiddenInGame(false);
    Atlas->bTurning=false;
    Atlas->bConfirm=false;
    Atlas->Message.Reset();
    Game()->LoadCargo();
    if (Atlas->bCampaign!=bExtraction)
    {
        Atlas->Plane=AAquilaAtlas::Universe;
        Atlas->bDirty=true;
        Atlas->Frame();
    }
    Atlas->bCampaign=bExtraction;
    Atlas->bPortFault=false;
    if (bExtraction) Atlas->OpenCampaign();
    Game()->ListHistory();
    Atlas->Pending=Game()->Cargo.NextSite(Game()->History);
    PC->bShowMouseCursor=true;
    FInputModeGameAndUI Input;
    Input.SetHideCursorDuringCapture(false);
    Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Input);
    if (Atlas->Plane<=AAquilaAtlas::Galaxy && Atlas->Eye.Equals(FVector(-2800.,0.,0.))) Atlas->Approach=1.f;
    Atlas->Draw();
}

void AAquilaFlightPawn::LeaveAtlas()
{
    if (!bCharting) return;
    Atlas->EndVisit();
    Atlas->CloseChannel();
    Atlas->Trial.Reset();
    if (Atlas->Plane==AAquilaAtlas::Orbit)
    {
        Atlas->Withdraw();
        Atlas->Plane=AAquilaAtlas::System;
        Atlas->bDirty=true;
        Atlas->Frame();
    }
    if (Atlas->bCampaign)
    {
        Atlas->SaveRun();
        Atlas->Kestrel={};
        if (Atlas->Stage) Atlas->Stage->SetActorHiddenInGame(true);
    }
    if (Atlas->Tools) Atlas->Tools->SetActorHiddenInGame(true);
    Atlas->SurveyRay=FVector::ZeroVector;
    Atlas->ResetInspection();
    Atlas->SetActorHiddenInGame(true);
    bCharting=false;
    Game()->History.Reset();
    ResetSessionView();
}

void AAquilaAtlas::EndPlay(const EEndPlayReason::Type Reason)
{
    EndVisit();
    CloseChannel();
    if (IsValid(Host) && Host->bCharting && bCampaign) SaveRun();
    if (IsValid(Tools)) Tools->Destroy();
    if (IsValid(Stage)) Stage->Destroy();
    Super::EndPlay(Reason);
}

void AAquilaAtlas::CameraView(FMinimalViewInfo& View) const
{
    View.Location=GetActorLocation()+Eye;
    View.Rotation=Look;
    View.FOV=Kestrel.Step!=FAquilaKestrelDeck::Closed ? 59.f : Call==ECall::Closed ? 74.f : 51.f;
    View.AspectRatio=16.f/9.f;
    View.bConstrainAspectRatio=true;
    View.PerspectiveNearClipPlane=bGround ? .06f : Plane==Berth ? .22f : 2.f;
    View.PostProcessBlendWeight=1.f;
    auto& Post=View.PostProcessSettings;
    Post.bOverride_AutoExposureMethod=true;
    Post.AutoExposureMethod=AEM_Manual;
    Post.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    Post.AutoExposureApplyPhysicalCameraExposure=false;
    Post.bOverride_AutoExposureBias=true;
    Post.AutoExposureBias=0.f;
    Post.bOverride_BloomIntensity=true;
    Post.BloomIntensity=.64f;
    Post.bOverride_MotionBlurAmount=true;
    Post.MotionBlurAmount=0.f;
}

void AAquilaAtlas::Frame()
{
    Trial.Reset();
    EndVisit();
    bGround=false;
    CloseChannel();
    ResetInspection();
    Eye=(Plane==Orbit || Plane==Raid || Plane==Berth) ? FVector(-2450.,0.,1050.) : FVector(-2800.,0.,0.);
    Look=(-Eye).Rotation();
    bAutoFrame=true;
    Approach=0.f;
    TurningTime=0.f;
    SurveyRay=FVector::ZeroVector;
    Focus=INDEX_NONE;
    Warp=0.f;
    if (Plane==Berth) VisitDeck(ApproachView,true);
}

FVector AAquilaAtlas::Aim(double X,double Y,double Depth) const
{
    const double K=FMath::Tan(FMath::DegreesToRadians(37.))/800.;
    return Eye+Look.RotateVector(FVector(Depth,(X-800.)*Depth*K,(450.-Y)*Depth*K));
}

int32 AAquilaAtlas::Hit(FVector Ray) const
{
    const FVector Local=Look.UnrotateVector(Ray);
    if (Local.X<=0.) return INDEX_NONE;
    double Depth=MAX_dbl;
    int32 Control=INDEX_NONE;
    if (Plane==Berth && !Trial)
    {
        // World-space spheres, including when looking back from behind the station.
        // Choose the first physical intersection, independent of camera roll or range.
        if (Course>0.f || Warp>0.f) return INDEX_NONE;
        if (Deck==Construction && !bPortFault && !Mode->bCargoFault)
        {
            // Intersect the nearest physical object, including from a side aisle.
            // Long hulls share the berth's heading. Deck fittings are upright.
            const bool Outside=HullPass>=0.;
            const FQuat Basis=Outside ? SampleHeading : YardHeading();
            for (const auto& Target : Nodes)
            {
                const double Radius=Target.HalfWidth;
                const FVector Radii(Radius,Outside && Target.Key==Consult ? Radius*.46 : Radius,Target.HalfHeight);
                const FVector From=Basis.UnrotateVector(Eye-Target.Center)/Radii;
                const FVector Dir=Basis.UnrotateVector(Ray)/Radii;
                const double Along=-From.Dot(Dir);
                const double Disc=Along*Along-Dir.SizeSquared()*(From.SizeSquared()-1.);
                if (Disc<0. || Along<=0.) continue;
                const double T=FMath::Max(0.,(Along-FMath::Sqrt(Disc))/Dir.SizeSquared());
                if (T<Depth) { Depth=T; Control=Target.Key; }
            }
            return Control;
        }
        for (const auto& N : Nodes)
        {
            const FVector Delta=N.Center-Eye;
            const double Along=Delta.Dot(Ray);
            const double Square=N.HalfWidth*N.HalfWidth-(Delta-Ray*Along).SizeSquared();
            if (Square<0. || Along<0.) continue;
            const double Near=Along-FMath::Sqrt(Square);
            if (Near<Depth) { Depth=Near; Control=N.Key; }
        }
        return Control;
    }
    for (const auto& N : Nodes)
    {
        const FVector D=Look.UnrotateVector(N.Center-Eye);
        const FVector Offset=D-Local*(D.X/Local.X);
        if (D.X>0. && D.X<Depth && FMath::Abs(Offset.Y)<N.HalfWidth && FMath::Abs(Offset.Z)<N.HalfHeight)
        {
            Control=N.Key;
            Depth=D.X;
        }
    }
    if (Trial || Control!=INDEX_NONE || Local.X<.5) return Control;
    int32 Key=INDEX_NONE;
    double Best=1.;
    for (const auto& M : Marks)
    {
        const FVector Delta=M.Center-Eye;
        const double Along=Delta.Dot(Ray);
        if (Along<20.) continue;
        const double Radius=FMath::Max(M.Radius,Along*.011);
        const double Score=(Delta-Ray*Along).SizeSquared()/(Radius*Radius);
        if (Score<Best) { Key=M.Key; Best=Score; }
    }
    return Key;
}

bool AAquilaAtlas::PlotCourse(FVector Ray)
{
    if (bVisiting || Call!=ECall::Closed) return false;
    if ((Plane!=Orbit && Plane!=Raid) || bPortFault || Mode->bCargoFault || FMath::Abs(Ray.Z)<.0001) return false;
    const double T=-Eye.Z/Ray.Z;
    if (T<0.) return false;
    auto& B=Plane==Raid ? Yard.Battle : Visited.FindChecked(Current).Battle;
    if (B.bAway || B.EscapeLeft>0.f) return false;
    if (B.Armed() && FVector::DistSquared(Eye+Ray*T,B.SafePoint())<=142.*142.)
    {
        Choose(EvadeMines);
        return true;
    }
    if (B.Assisting() && FVector::DistSquared(Eye+Ray*T,B.Lifeboat())<=142.*142.)
    {
        Choose(ApproachPod);
        return true;
    }
    if (B.Tracking() && FVector::DistSquared(Eye+Ray*T,B.SignalPoint())<=157.*157.)
    {
        Choose(TrackSignal);
        return true;
    }
    B.Navigate(Eye+Ray*T);
    return true;
}

bool AAquilaAtlas::ReadRecallInput(APlayerController& PC)
{
    const auto& B=Yard.Battle;
    const auto& L=B.Landing;
    if (Plane!=Raid || bVisiting || !L.Defended() || L.Practice.bActive) return false;
    const bool Blue=PC.WasInputKeyJustPressed(EKeys::J);
    const bool Gold=L.Fleet() && PC.WasInputKeyJustPressed(EKeys::N);
    if (!Blue && !Gold) return false;
    if (!Yard.bActive || bPortFault || Mode->bCargoFault || B.bLost || B.bExtracted ||
        B.bAway || B.EscapeLeft>0.f || B.Incoming() || B.Armed()) return true;

    const int32 EarlyTicks=FMath::RoundToInt(AquilaTune::Get(AquilaTune::GroundBuffer)*.03f);
    for (int32 Side=0;Side<2;++Side)
    {
        if (!(Side ? Gold : Blue) || !L.LiftExposed(Side) || L.Lift(Side).bRecalled) continue;
        if (L.CanRecall(Side))
        {
            HeldRecall[Side]=0;
            RecallDropship(Side);
            if (bPortFault) break;
            continue;
        }
        // A full forest hold or the last drill run departs automatically.
        const int32 NextLoad=L.StowedLoads(Side)+1;
        const bool IsMine=L.DefendedMine();
        if (NextLoad>=(IsMine ? L.MaxMineTrips : L.Lift(Side).TimberLoads) ||
            (IsMine && NextLoad>L.MineTrips())) continue;
        const int32 Pickup=IsMine ? L.MineStow+(NextLoad-1)*L.MineCycle : L.StowTick+(NextLoad-1)*L.LoggingCycle;
        if (Pickup>L.Tick && Pickup-L.Tick<=EarlyTicks) HeldRecall[Side]=Pickup;
    }
    return true;
}

void AAquilaAtlas::ReadInput(APlayerController& PC,float Seconds)
{
    if (Kestrel.Step!=FAquilaKestrelDeck::Closed) { KestrelInput(PC); return; }
    if (Trial) { RefitInput(PC); return; }
    if (Plane==Berth && PC.WasInputKeyJustPressed(EKeys::K))
    {
        if (!DismissInspection()) Choose(TimberDeck);
        return;
    }
    if (Plane==Berth && PC.WasInputKeyJustPressed(EKeys::T))
    {
        if (!DismissInspection()) Choose(OpenTrial);
        return;
    }
    if (bGround) { GroundInput(PC,Seconds); return; }
    if (Call!=ECall::Closed) { ContactInput(PC); return; }
    if (Plane==Raid && (Yard.Battle.Assisting() || Yard.Battle.Armed() || Yard.Battle.Tracking()) &&
        PC.WasInputKeyJustPressed(EKeys::B))
    {
        const bool Inspecting=DismissInspection();
        if (Yard.Battle.Armed()) Choose(EvadeMines);
        else if (Yard.Battle.Tracking()) Choose(TrackSignal);
        else if (!Inspecting) Choose(ApproachPod);
        return;
    }
    if (bCampaign && (Plane==Raid || (Plane<=Galaxy && ChartReady())) &&
        PC.WasInputKeyJustPressed(EKeys::R))
    {
        if (!DismissInspection()) Choose(WreckSignal);
        return;
    }
    if (Plane==Raid && PC.WasInputKeyJustPressed(EKeys::H))
    {
        if (!DismissInspection()) Choose(HailMine);
        return;
    }
    if (ReadRecallInput(PC)) return;
    if (Plane==Raid && PC.WasInputKeyJustPressed(EKeys::G))
    {
        if (!DismissInspection()) Choose(SendGuards);
        return;
    }
    if (PC.WasInputKeyJustPressed(EKeys::Escape))
    {
        if (DismissInspection()) return;
        SurveyRay=FVector::ZeroVector;
        if (bConfirm) bConfirm=false;
        else if (Plane==Universe || Plane==Raid) Host->LeaveAtlas();
        else if (Plane==Berth && HullPass>=0.) { HullPass=1.; InspectHull(0.f); }
        else if (Plane==Berth && Deck==Construction && QuotedTier!=INDEX_NONE) Choose(DismissQuote);
        else if (Plane==Berth && Deck!=ApproachView) VisitDeck(Deck==Muster ? Outfitting : ApproachView);
        else if (Plane==Berth) ReturnToMap(System);
        else Choose(Bread+Plane-1);
        return;
    }
    SurveyRay=FVector::ZeroVector;
    if (Plane==Berth && DockInput(PC)) return;
    if (Plane<=System && !ChartReady())
    {
        // Menu and Escape remain available even if the graphics device stalls.
        float MX=0.f,MY=0.f;
        int32 Width=0,Height=0;
        PC.GetViewportSize(Width,Height);
        if (PC.WasInputKeyJustPressed(EKeys::LeftMouseButton) && Width>0 && Height>0 && PC.GetMousePosition(MX,MY))
        {
            const double Fit=FMath::Min(Width/1600.,Height/900.);
            const FVector AimAt=Aim(800.+(MX-Width*.5)/Fit,450.+(MY-Height*.5)/Fit);
            if (Hit((AimAt-Eye).GetSafeNormal())==Menu) Choose(Menu);
        }
        return;
    }
    if (PC.WasInputKeyJustPressed(EKeys::Home) || (Plane<=Galaxy && PC.WasInputKeyJustPressed(EKeys::MiddleMouseButton)))
    {
        Frame();
        return;
    }
    float X=0.f,Y=0.f;
    int32 W=0,H=0;
    PC.GetViewportSize(W,H);
    const bool Mouse=PC.GetMousePosition(X,Y) && W>0 && H>0;
    const bool Drag=Mouse && PC.IsInputKeyDown(EKeys::RightMouseButton);
    if (Drag && bTurning)
    {
        Look.Yaw+=(X-LastMouse.X)*.17;
        Look.Pitch=FMath::Clamp(Look.Pitch+(LastMouse.Y-Y)*.17,-89.,89.);
    }
    bTurning=Drag;
    LastMouse=FVector2D(X,Y);
    auto Axis=[&](FKey Positive,FKey Negative){return int32(PC.IsInputKeyDown(Positive))-int32(PC.IsInputKeyDown(Negative));};
    const double Distance=(Eye-FVector(-2800.,0.,0.)).Size();
    const bool OnFoot=Plane==Berth && (Deck==Pier || Deck==Muster || (Deck==Construction && HullPass<0.));
    const double Cruise=Plane<=Galaxy ? FMath::Clamp(950.+.97*Distance,950.,19400.) : Plane==Berth ? (OnFoot ? 4.5 : 243.) : 770.;
    const double Speed=Seconds*(PC.IsInputKeyDown(EKeys::LeftShift) ? (Plane<=Galaxy ? 4.*Cruise : Plane==Berth ? 850. : 1950.) : Cruise);
    const FVector Move(Axis(EKeys::W,EKeys::S),Axis(EKeys::D,EKeys::A),Axis(EKeys::E,EKeys::Q));
    if (Drag || !Move.IsNearlyZero())
    {
        bAutoFrame=false;
        if (Plane==Berth) Course=0.f;
        Approach=TurningTime=0.f;
    }
    if (Plane<=System && !Drag)
    {
        const int32 Step=int32(PC.WasInputKeyJustPressed(EKeys::Right))-int32(PC.WasInputKeyJustPressed(EKeys::Left));
        if (Step) { Choose(Step>0 ? Later : Earlier); return; }
        if (PC.WasInputKeyJustPressed(EKeys::Enter) && Plane<System && Results.IsValidIndex(ResultIndex))
        {
            Choose(WarpTo);
            return;
        }
    }
    Eye+=Look.RotateVector(Move.GetClampedToMaxSize(1.))*Speed;
    Focus=INDEX_NONE;
    if (Mouse && !Drag)
    {
        const double Scale=FMath::Min(W/1600.,H/900.);
        const double U=(X-.5*W)/Scale,V=(Y-.5*H)/Scale;
        if (FMath::Abs(U)<800. && FMath::Abs(V)<450.)
        {
            const FVector Ray=(Aim(U+800.,V+450.)-Eye).GetSafeNormal();
            const int32 Scroll=int32(PC.WasInputKeyJustPressed(EKeys::MouseScrollUp))-int32(PC.WasInputKeyJustPressed(EKeys::MouseScrollDown));
            if (Scroll) { bAutoFrame=false; Approach=TurningTime=0.f; if (Plane==Berth) Course=0.f; }
            Eye+=Ray*(Scroll*(Plane<=Galaxy ? Cruise*.21 : Plane==Berth ? (OnFoot ? .85 : 39.) : 185.));
            SurveyRay=Ray;
            Focus=Hit(Ray);
            // The seal is for inspection. Reading it cannot spend stock or issue orders.
            if (PC.WasInputKeyJustPressed(EKeys::LeftMouseButton) && !InspectClick(Ray) && Focus!=ReadOnly)
            {
                if (Focus!=INDEX_NONE) Choose(Focus);
                else PlotCourse(Ray);
            }
        }
    }
    Eye=Eye.GetClampedToMaxSize(Plane<=Galaxy ? 286000. : 8200.);
}

void AAquilaAtlas::Travel(int32 Key)
{
    ResetInspection();
    Approach=TurningTime=0.f;
    if (Key>=Point && Plane<=Galaxy) Selection[Plane]=Key;
    Start=Eye;
    Initial=Look;
    Destination=Eye+Look.Vector()*1500.;
    if (Key>=Point && Marks.IsValidIndex(Key-Point)) Destination=Marks[Key-Point].Center;
    if (Key==Explore) Destination=Marks[Planet].Center;
    PendingKey=Key;
    SurveyRay=FVector::ZeroVector;
    Focus=INDEX_NONE;
    Warp=1.f;
}

void AAquilaAtlas::Arrive(int32 Key)
{
    if (bCampaign && Key==Launch) AtStage(Raid);
    else if (Key==Explore || Key==Resume) EnterOrbit(Key==Resume);
    else if (Plane==Universe)
    {
        if (Region!=Key-Point) { Sector=0; Selection[Galaxy]=INDEX_NONE; }
        Region=Key-Point;
        Plane=Galaxy;
    }
    else if (Plane==Galaxy) { Star=Sector*AquilaAtlas::Stars+Key-Point; Planet=INDEX_NONE; Plane=System; }
    Frame();
    if (Plane==Galaxy) Approach=1.f;
    bDirty=true;
}

void AAquilaAtlas::Withdraw()
{
    auto& Site=Visited.FindChecked(Current);
    auto& Battle=Site.Battle;
    if (!Battle.bAway) Battle.Retreat();
    Site.Departed=GetWorld()->GetTimeSeconds();
    Stores.FindOrAdd(Region)={Battle.Ore,Battle.bUpgraded};
    if (Stage) Stage->SetActorHiddenInGame(true);
}

void AAquilaAtlas::EnterOrbit(bool bResume)
{
    if (!bResume) Current=(int64(Region)*AquilaAtlas::Stars*AquilaAtlas::Sectors+Star)*AquilaAtlas::Planets+Planet;
    auto& Site=Visited.FindOrAdd(Current);
    auto& B=Site.Battle;
    if (B.World.Name.IsEmpty()) B.Begin(AquilaAtlas::Describe(Region,Star,Planet));
    else
    {
        Region=B.World.Galaxy;
        Star=B.World.System;
        Sector=Star/AquilaAtlas::Stars;
        Planet=B.World.Planet;
        // Only age the contested interval. No unattended cold-site simulations.
        const double Gone=FMath::Clamp(double(GetWorld()->GetTimeSeconds())-Site.Departed,0.,180.);
        for (int32 I=0;I<int32(Gone*10.);++I) B.Tick(.1f);
    }
    const auto& Local=Stores.FindOrAdd(Region);
    B.Ore=Local.Ore;
    B.bUpgraded=Local.Equipped;
    Plane=Orbit;
    if (!Stage) Stage=GetWorld()->SpawnActor<AAquilaOrbitStage>(GetActorLocation(),FRotator::ZeroRotator);
    if (Stage) Stage->SetActorHiddenInGame(false);
}

void AAquilaAtlas::Choose(int32 Key)
{
    if (Kestrel.Step!=FAquilaKestrelDeck::Closed || Yard.TimberRun.Active()) return;
    if (Key==TimberDeck && bCampaign && Plane==Berth && !Trial) { OpenKestrel(); return; }
    if (bVisiting) return;
    ResetInspection();
    if (Trial || (bCampaign && Plane==Berth && Key==OpenTrial)) { RefitOrder(Key); return; }
    Message.Reset();
    if (Key!=Confirm && Key!=History) bConfirm=false;
    if (Key==Menu) { Host->LeaveAtlas(); return; }
    if (Key==Home) { Frame(); return; }
    if (bCampaign && CampaignOrder(Key)) return;
    if (Key==Resume && Current!=INDEX_NONE && Plane!=Orbit) { Travel(Key); return; }
    if (Key>=Bread && Key<=Bread+System && Key-Bread<Plane)
    {
        if (Plane==Orbit) Withdraw();
        Plane=Key-Bread;
        Frame();
        bDirty=true;
        return;
    }
    if (Plane<=System && (Key==Earlier || Key==Later))
    {
        StepResult(Key==Later ? 1 : -1);
        return;
    }
    if (Plane==System && Key>=Survey && Key<Survey+AquilaAtlas::Planets)
    {
        Planet=Key-Survey;
        return;
    }
    if (Plane<System && Key==Locate && Results.IsValidIndex(ResultIndex))
    {
        StepResult(0);
        return;
    }
    if (Plane<System && Key==WarpTo)
    {
        if (Results.IsValidIndex(ResultIndex)) Travel(Results[ResultIndex]);
        return;
    }
    if (Key==Reset && Plane<=Galaxy)
    {
        Selection[Plane]=INDEX_NONE;
        TurningTime=0.f;
        if (Plane==Galaxy) Risk=0;
        if (Plane==Universe) for (auto& Filter : Filters) Filter=0;
        for (const auto& N : Nodes) if (N.Key==Reset) BurstOrigin=N.Center;
        Flash=1.f;
        bDirty=true;
    }
    if (Plane<=Galaxy && Key>=Trait && Key<Trait+(Plane==Galaxy ? 5 : 6))
    {
        Selection[Plane]=INDEX_NONE;
        TurningTime=0.f;
        const int32 N=Key-Trait;
        if (Plane==Universe) Filters[N]=Filters[N]==0 ? 50 : Filters[N]==50 ? 70 : Filters[N]==70 ? 90 : 0;
        if (Plane==Galaxy) Risk=Risk==N+1 ? 0 : N+1;
        bDirty=true;
    }
    if (Plane==Galaxy && Key>=Previous && Key<=Jump)
    {
        const int32 Delta=Key==Previous ? -1 : Key==Next ? 1 : Key==JumpBack ? -32 : 32;
        Sector=(Sector+Delta+AquilaAtlas::Sectors)%AquilaAtlas::Sectors;
        Selection[Galaxy]=INDEX_NONE;
        Frame();
        bDirty=true;
    }
    if (Key>=Point && Marks.IsValidIndex(Key-Point))
    {
        if (Plane==System) Planet=Key-Point;
        else Travel(Key);
    }
    if (Plane==System && Planet>=0 && Key==Explore) Travel(Key);
    if (Plane!=Orbit) return;
    auto& B=Visited.FindChecked(Current).Battle;
    if (Mode->bCargoFault) return;
    switch (Key)
    {
        case Hunt: B.Hunt(); break;
        case Defend: B.Defend(); break;
        case Mine: B.Harvest(); break;
        case Collect: B.Salvage(); break;
        case Flee: if (B.bAway) B.Return(); else B.Retreat(); break;
        case Upgrade: B.Upgrade(); break;
        case History: bConfirm=true; break;
        case Confirm:
            if (bConfirm && Mode->History.IsValidIndex(Pending))
            {
                const auto& Fight=Mode->History[Pending];
                if (Mode->Cargo.ClaimSite(Fight.Id))
                {
                    for (uint8 Bit : {1,2}) if (Fight.Lost & Bit) B.SeedWreck(!Fight.bArena);
                    Pending=Mode->Cargo.NextSite(Mode->History);
                }
                else Message=TEXT("Claim failed. Reopen Atlas to refresh cargo.");
            }
            bConfirm=false;
            break;
        default: break;
    }
}

void AAquilaAtlas::Simulate(float Seconds)
{
    auto& B=Visited.FindChecked(Current).Battle;
    if (!Mode->bCargoFault)
    {
        B.Tick(Seconds);
        for (int32 N : B.Delivered)
        {
            if (!N) continue;
            if (Mode->Cargo.Deposit(B.Delivered)) for (auto& Grade : B.Delivered) Grade=0;
            else Mode->bCargoFault=true;
            break;
        }
    }
    if (bAutoFrame) Follow(B,Seconds);
    if (Stage) Stage->Render(B,B.World,Time);
}

void AAquilaAtlas::Follow(const FAquilaOrbitBattle& Battle,float Seconds)
{
    // Keep the contest in the open space between the two banks of orders.
    // Flying or turning takes the camera back immediately. Home resumes framing.
    FBox Bounds(ForceInit);
    if (!Battle.bAway) Bounds+=Battle.Flagship;
    if (Battle.Armed()) { Bounds+=Battle.MineCenter(); Bounds+=Battle.SafePoint(); }
    if (Battle.bShuttle) Bounds+=Battle.Shuttle;
    if (Battle.Assisting()) Bounds+=Battle.Lifeboat();
    if (Battle.Tracking() || Battle.ClearedBay()) Bounds+=Battle.SignalPoint();
    if (Battle.Recovery!=FAquilaOrbitBattle::ERecovery::None) Bounds+=Battle.BeaconPosition();
    for (const auto& Ship : Battle.Ships) Bounds+=Ship.Position;
    for (const auto& Debris : Battle.Wrecks) Bounds+=Debris.Position;
    if (!Bounds.IsValid) Bounds+=FVector::ZeroVector;
    const FVector Span=Bounds.GetExtent();
    const double Range=FMath::Clamp(1400.+Span.Y*1.38+Span.X*.73,1640.,3390.);
    const FVector Goal=Bounds.GetCenter()-Look.Vector()*Range;
    Eye=FMath::Lerp(Eye,Goal,1.-FMath::Exp(-1.6*FMath::Min(double(Seconds),.12)));
}

void AAquilaAtlas::Advance(float Seconds)
{
    Time+=Seconds;
    if (Plane<=System) PrepareChart();
    if (Plane<=Galaxy) ChartFlight(Seconds);
    if (Plane==Berth && Warp<=0.f && !Trial && Kestrel.Step==FAquilaKestrelDeck::Closed) FlyDock(Seconds);
    Flash=FMath::Max(0.f,Flash-Seconds*1.45f);
    if (Warp>0.f)
    {
        Warp=FMath::Max(0.f,Warp-Seconds*(Plane<=Galaxy ? .922f : 1.52f));
        const double T=FMath::Square(1.-Warp);
        Eye=FMath::Lerp(Start,Destination,T*(Plane<=Galaxy ? .995 : .96));
        Look=FQuat::Slerp(Initial.Quaternion(),(Destination-Start).Rotation().Quaternion(),FMath::Min(1.,T*4.)).Rotator();
        if (Warp<=0.f) Arrive(PendingKey);
    }
    else if (!FApp::IsUnattended())
    {
        if (auto* PC=Cast<APlayerController>(Host->GetController())) ReadInput(*PC,Seconds);
        if (!Host->bCharting) return;
    }
    if (TurningTime>0.f)
    {
        TurningTime=FMath::Max(0.f,TurningTime-Seconds/.42f);
        const double T=FMath::SmoothStep(0.,1.,1.-TurningTime);
        Look=FQuat::Slerp(ScanFrom.Quaternion(),ScanTo.Quaternion(),T).Rotator();
    }
    if (Kestrel.Step!=FAquilaKestrelDeck::Closed) AdvanceKestrel(Seconds);
    if (Trial) Trial->Advance(Seconds);
    if (Call!=ECall::Closed) AdvanceExchange(Seconds);
    if (Plane==Orbit) Simulate(Seconds);
    else if (Plane==Raid) RunRaid(Seconds);
    Draw();
}
