#include "AquilaFlightPawn.h"
#include "AquilaAtlas.h"
#include "AquilaGameMode.h"
#include "AquilaHullLayout.h"
#include "AquilaInspection.h"
#include "AquilaMemoryRoom.h"
#include "AquilaOrbitStage.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"

namespace AquilaArchive
{
    constexpr int32 Capacity=5;
    enum ESocket { Leave=701, NewerShelf=702, OlderShelf=703, First=710, Projector=720 };

    FString Identity(const FAquilaBattleRecord& Record,int32 Side)
    {
        const TCHAR* ClassName=Record.bArena ? (Side ? TEXT("Glacier fighter") : TEXT("Delta fighter")) :
            (Side ? TEXT("Glacier Tongue") : TEXT("Delta Tree"));
        return FString::Printf(TEXT("%s %s"),ClassName,*Record.Ship[Side].ToString(EGuidFormats::Digits).Left(8));
    }

    FString Entry(const FAquilaBattleRecord& Record,int32 Side,int32 Count,bool Detail)
    {
        const bool Lost=(Record.Lost & (1<<Side))!=0;
        if (Detail)
            return FString::Printf(TEXT("%s\n%s UTC\nAgainst %s\n%.1f seconds\nWatch in Movie Night"),
                Lost ? TEXT("Final battle") : Record.Lost ? TEXT("Victory") : TEXT("Draw"),
                *Record.Date.ToString(TEXT("%Y-%m-%d %H:%M:%S")),*Identity(Record,1-Side),Record.Ticks/120.);
        return FString::Printf(TEXT("%s\n%s · %d %s\nLast fought %s\nSee battles"),
            *Identity(Record,Side),Lost ? TEXT("Destroyed") : TEXT("Survived"),Count,
            Count==1 ? TEXT("battle") : TEXT("battles"),*Record.Date.ToString(TEXT("%Y-%m-%d")));
    }
}

void AAquilaFlightPawn::OpenShipHistory()
{
    if (ReplayRoom) { ReturnToMemoryRoom(); return; }
    auto* G=Game();
    if (!G) return;
    if (G->InReplay())
    {
        if (!G->ReturnToMenu()) return;
        ResetSessionView();
    }
    else
    {
        if (G->Session()!=EAquilaSession::Menu) return;
        HistoryPage=HistoryShelf=0;
        HistoryShip.Invalidate();
    }
    G->ListHistory();
    bHistoryOpen=true;
    ShowHistoryPage();
}

void AAquilaFlightPawn::WatchHistory(int32 Index)
{
    auto* G=Game();
    if (!G) return;
    if (Index==INDEX_NONE && G->InReplay())
    {
        Index=G->CurrentReplay();
        if (!G->ReturnToMenu()) return;
    }
    if (!G->PlayHistory(Index)) return;
    ResetSessionView();
    ToggleMovieNight();
}

void AAquilaFlightPawn::ShowHistoryPage()
{
    // The archive arrives newest first. Group by persistent hull, never by model.
    // Build this index on a collection change only, not while hovering or paging.
    HistoryRows.Reset();
    const auto& Battles=Game()->History;
    TMap<FGuid,int32> Seen;
    for (int32 I=0; I<Battles.Num(); ++I)
        for (int32 S=0; S<2; ++S)
        {
            const auto& Id=Battles[I].Ship[S];
            if (HistoryShip.IsValid())
            {
                if (Id!=HistoryShip) continue;
            }
            else
            {
                if (const auto* Found=Seen.Find(Id)) { ++HistoryRows[*Found].Count; continue; }
                Seen.Add(Id,HistoryRows.Num());
            }
            HistoryRows.Add(FHistoryRow{I,S,1});
        }
    HistoryPage=FMath::Clamp(HistoryPage,0,FMath::Max(0,HistoryRows.Num()-1)/AquilaArchive::Capacity);
    if (Lobby)
    {
        Lobby->ResetInspection();
        Lobby->SurveyRay=FVector::ZeroVector;
        Lobby->Focus=INDEX_NONE;
    }
}

void AAquilaFlightPawn::BackHistory()
{
    if (!bHistoryOpen) return;
    if (HistoryShip.IsValid())
    {
        HistoryShip.Invalidate();
        HistoryPage=HistoryShelf;
        ShowHistoryPage();
        return;
    }
    bHistoryOpen=false;
    HistoryRows.Reset();
    if (Lobby)
    {
        Lobby->ResetInspection();
        Lobby->SurveyRay=FVector::ZeroVector;
        Lobby->Focus=INDEX_NONE;
    }
}

void AAquilaFlightPawn::SelectHistory(int32 Key)
{
    using namespace AquilaArchive;
    if (!bHistoryOpen || !Lobby || !Game() || Game()->Session()!=EAquilaSession::Menu) return;
    if (Key==Leave) { BackHistory(); return; }
    if (Key==NewerShelf || Key==OlderShelf)
    {
        const int32 Page=HistoryPage+(Key==NewerShelf ? -1 : 1);
        if (!HistoryRows.IsValidIndex(Page*Capacity)) return;
        HistoryPage=Page;
        Lobby->ResetInspection();
        Lobby->SurveyRay=FVector::ZeroVector;
        Lobby->Focus=INDEX_NONE;
        return;
    }
    if (Key<First || Key>=First+Capacity) return;
    const int32 Row=HistoryPage*Capacity+Key-First;
    if (!HistoryRows.IsValidIndex(Row)) return;
    const auto& Pick=HistoryRows[Row];
    const auto& Battles=Game()->History;
    if (!Battles.IsValidIndex(Pick.Index)) return;
    const auto& Id=Battles[Pick.Index].Ship[Pick.Side];
    if (HistoryShip.IsValid())
    {
        if (Id==HistoryShip) WatchHistory(Pick.Index);
        return;
    }
    HistoryShip=Id;
    HistoryShelf=HistoryPage;
    HistoryPage=0;
    ShowHistoryPage();
}

void AAquilaFlightPawn::DrawHistoryDeck()
{
    using namespace AquilaArchive;
    using namespace AquilaOrbitArt;
    auto& A=*Lobby;
    A.Nodes.Reset();
    A.TextCount=0;
    A.PrepareTools();
    auto& Stage=*A.Tools;
    const double Phase=AquilaInspection::ReducedMotion() ? 0. : double(A.Time);
    const FVector Viewpoint(-1420.,0.,460.);
    A.Eye=Viewpoint+FVector(0.,32.*FMath::Sin(.39*Phase),12.*FMath::Cos(.45*Phase));
    A.Look=(FVector(0.,0.,90.)-A.Eye).Rotation();
    Stage.DrawHorizon(A.Eye,AquilaAtlas::Describe(0,0,0));

    const auto& Battles=Game()->History;
    const bool Detail=HistoryShip.IsValid();
    const int32 Start=HistoryPage*Capacity;
    const int32 N=FMath::Clamp(HistoryRows.Num()-Start,0,Capacity);
    const int32 Pages=FMath::Max(1,FMath::DivideAndRoundUp(HistoryRows.Num(),Capacity));
    const int32 Hover=(A.PinIndex==INDEX_NONE ? A.Focus : A.PinKey)-First;
    const int32 Preview=Start+(!Detail && Hover>=0 && Hover<N ? Hover : 0);
    const FHistoryRow* Subject=HistoryRows.IsValidIndex(Preview) ? &HistoryRows[Preview] : nullptr;
    const auto* Battle=Subject && Battles.IsValidIndex(Subject->Index) ? &Battles[Subject->Index] : nullptr;
    const FVector Up=FVector::UpVector;
    auto Bar=[&](int32 Material,FVector From,FVector To,double Width){ Stage.Segment(Material,From,To,Width); };
    auto Arc=[&](FVector At,FQuat Rim,double Radius,int32 Color,double Gauge,int32 Segments)
    {
        FVector Last=At+Rim.GetRightVector()*Radius;
        for (int32 I=1; I<=Segments; ++I)
        {
            const double Angle=I*UE_TWO_PI/Segments;
            const FVector P=At+Rim.RotateVector(FVector(0.,FMath::Cos(Angle),FMath::Sin(Angle))*Radius);
            Bar(Color,Last,P,Gauge);
            Last=P;
        }
    };
    auto Miniature=[&](bool Fighter,int32 Side,FVector At,FQuat Facing,double R,double Bank)
    {
        const int32 Model=(Fighter ? DeltaFighter : Delta)+Side;
        const UStaticMesh* Asset=Stage.Craft[Model].Get();
        const FQuat Turn=Facing*FRotator(9.,-68.+Bank,34.).Quaternion();
        if (!Asset) { Stage.DrawHull(Fighter ? 1 : 3,At,Turn,1.6*R,Side==0); return; }
        const FBox Box=Asset->GetBoundingBox();
        const double Size=R/FMath::Max(1.,Box.GetExtent().Size());
        const FQuat Pose=Fighter ? Turn : Turn*AquilaHulls::Layout(Side!=0).MeshToShip.GetRotation();
        const FTransform Display(Pose,At-Pose.RotateVector(Box.GetCenter()*Size),FVector(Size));
        Stage.Place(Model,Display);
        if (Fighter) Stage.Place(DeltaPilot+Side,Display);
    };

    // An armillary suspended between two bearings. Focus on a hull to enlarge
    // it here. Once inside its log, the smaller projectors show its opponents.
    const FVector Hub(325.,0.,398.);
    const FQuat Face=(Viewpoint-Hub).ToOrientationQuat();
    const FVector Front=Face.GetForwardVector();
    const FVector Right=-Face.GetRightVector();
    for (double Sign : {-1.,1.})
    {
        const FVector Axle=Hub+Right*(Sign*275.);
        const FVector Joint=Axle+FVector(180.,Sign*350.,-45.);
        Bar(Alloy,Axle,Joint,34.);
        Bar(Slate,Joint,Joint+FVector(-400.,Sign*230.,-657.),80.);
        Bar(Ice,Joint-FVector(52.,0.,0.),Joint+FVector(-452.,Sign*230.,-657.),8.);
        A.Metal(Dark,Axle,{74.,47.,109.},Face);
        A.Metal(Lamp,Axle+Front*39.,{8.,25.,55.},Face);
    }
    Arc(Hub,Face,265.,Steel,20.,48);
    Arc(Hub+Front*9.,Face,251.,Detail ? Lamp : Ice,5.,48);
    const FQuat RingAxis=Face*FRotator(0.,38.+12.*FMath::Sin(Phase*.5),32.).Quaternion();
    const FVector Rear=Hub-Front*115.;
    Arc(Rear,RingAxis,239.,Alloy,6.,40);
    const FQuat Hand=RingAxis*FQuat(FVector::ForwardVector,.63*Phase);
    A.Metal(Amber,Rear+Hand.GetRightVector()*239.,FVector(21.),Hand);
    if (Battle)
        Miniature(Battle->bArena,Subject->Side,Hub+Front*54.,Face,207.,25.*FMath::Sin(Phase*.47));
    else Stage.Prop(AquilaDockArt::Dish,Hub,172.,0.,false);

    FString Summary=Battle ? Identity(*Battle,Subject->Side) : FString(TEXT("No battles yet"));
    if (Battle)
    {
        Summary+=FString::Printf(TEXT("\n%d %s · %d / %d\nNewest first\n%s"),HistoryRows.Num(),
            Detail ? (HistoryRows.Num()==1 ? TEXT("battle") : TEXT("battles")) :
                (HistoryRows.Num()==1 ? TEXT("ship") : TEXT("ships")),HistoryPage+1,Pages,
            Detail ? TEXT("Choose an opponent to replay") : TEXT("Choose a ship to see its log"));
    }
    else Summary+=TEXT("\nFinish a fighter battle or an unedited moving carrier duel.");
    const int32 Errors=Game()->UnreadableBattles;
    if (Errors) Summary+=FString::Printf(TEXT("\n%d damaged or incompatible records kept on disk"),Errors);
    const FVector Lock=Hub-Up*258.+Front*34.;
    A.Metal(Dark,Lock,{57.,132.,104.},Face);
    A.Metal(Steel,Lock+Front*30.,{12.,116.,94.},Face);
    A.Etch(Projector,Lock+Front*37.,Face,81.,Summary);
    A.Nodes.Add({Projector,Hub,234.,235.,Summary});
    if (A.bInvite && A.ChartReady())
    {
        A.LightIndex=0;
        A.LightStart=A.Time;
        A.bInvite=false;
    }

    // A curved brass track carries five independent projectors, newest at left.
    // Empty docks stay dark. Each active mount has a bolted information socket.
    FVector LastFoot=FVector::ZeroVector;
    for (int32 I=0; I<Capacity; ++I)
    {
        const int32 J=I-2;
        const FVector At=J==0 ? FVector(-148.,0.,-61.) : FMath::Abs(J)==1 ?
            FVector(-222.,332.*J,20.) : FVector(-394.,287.*J,144.);
        const FVector Foot=At-Up*123.;
        // Keep partial shelves balanced, leaving the central socket free for even counts.
        const int32 Position=J+N/2-((N%2)==0 && J>0 ? 1 : 0);
        const bool Occupied=FMath::Abs(J)<=N/2 && (J!=0 || N%2!=0);
        const int32 Key=First+Position;
        const auto* Row=Occupied ? &HistoryRows[Start+Position] : nullptr;
        const bool Active=Row && Battles.IsValidIndex(Row->Index);
        const bool Lit=Active && Hover==Position;
        const FQuat Mount=(Viewpoint-At).ToOrientationQuat();
        const FVector Out=Mount.GetForwardVector();
        const FVector Sideways=Mount.GetRightVector();
        const FVector Vertical=Mount.GetUpVector();

        if (I)
        {
            Bar(Steel,LastFoot,Foot,42.);
            Bar(Lamp,LastFoot+Up*22.,Foot+Up*22.,5.);
        }
        LastFoot=Foot;
        Bar(Slate,Foot,Foot-Up*405.,77.);
        if (!Active)
        {
            A.Metal(Dark,Foot,{130.,153.,41.});
            A.Metal(Steel,Foot+Up*23.,{96.,97.,12.});
            A.Metal(Slate,Foot+Up*30.,{65.,69.,6.});
            continue;
        }
        const auto& R=Battles[Row->Index];
        const bool Lost=(R.Lost & (1<<Row->Side))!=0;
        const int32 Tint=Lost ? Scarlet : Detail && !R.Lost ? Amber : Mint;
        const FString Tip=Entry(R,Row->Side,Row->Count,Detail);
        A.Nodes.Add({Key,At,124.,126.,Tip});
        const FVector Socket=At+Out*42.-Vertical*97.;
        Bar(Dark,Foot,Socket,74.);
        A.Metal(Slate,Socket,{52.,190.,81.},Mount);
        A.Metal(Steel,Socket+Out*25.,{11.,180.,72.},Mount);
        A.Etch(Key,Socket+Out*31.,Mount,64.,Tip);
        const FVector Badge=Socket+Out*34.+Sideways*61.;
        // A broken cross, a bar or a chevron keeps the outcome legible without colour.
        if (Lost)
            for (double Sign : {-1.,1.})
            {
                const FVector Slash=Sideways*12.+Vertical*(14.*Sign);
                Bar(Tint,Badge-Slash,Badge+Slash,8.);
            }
        else if (Detail && !R.Lost) Bar(Tint,Badge-Sideways*17.,Badge+Sideways*17.,9.);
        else
            for (double Sign : {-1.,1.})
                Bar(Tint,Badge+Vertical*11.,Badge+Sideways*(Sign*16.)-Vertical*9.,8.);
        const FVector Cue=Socket+Out*34.-Sideways*59.;
        if (Detail)
            for (double Sign : {-1.,1.})
                Bar(Pearl,Cue+Sideways*12.+Vertical*(Sign*16.),Cue-Sideways*13.,7.);
        else
            for (int32 T=0; T<FMath::Min(Row->Count,5); ++T)
                A.Metal(Lamp,Cue+Sideways*(16.-8.*T),{6.,5.,23.},Mount);
        Arc(At-Out*52.,Mount,113.,Dark,12.,24);
        Arc(At-Out*45.,Mount,110.,Lit ? Pearl : Tint,4.,24);
        Miniature(R.bArena,Detail ? 1-Row->Side : Row->Side,At,Mount,Lit ? 117. : 103.,10.*FMath::Sin(.9*Phase+I));
    }

    // A separate rail near the visitor holds the return lever and shelf drives.
    for (int32 J=-1; J<=1; ++J)
    {
        const FVector At(-720.,J*224.,7.);
        if ((J==-1 && HistoryPage==0) || (J==1 && HistoryPage+1==Pages)) continue;
        Bar(Steel,At,At-Up*331.,56.);
        const int32 Key=J<0 ? NewerShelf : J>0 ? OlderShelf : Leave;
        const FString Tip=J<0 ? TEXT("Newer entries") : J>0 ? TEXT("Older entries") :
            Detail ? TEXT("All ships") : TEXT("Dispatch deck");
        const FQuat Mount=(Viewpoint-At).ToOrientationQuat();
        if (!J) A.Instrument(Key,At,53.,AquilaDockArt::Return,Tip,false,Mount);
        else
        {
            A.Nodes.Add({Key,At,54.,53.,Tip});
            const FVector Out=Mount.GetForwardVector();
            const FVector Across=Mount.GetRightVector();
            const FVector Above=Mount.GetUpVector();
            A.Metal(Dark,At,{31.,92.,89.},Mount);
            for (double Sign : {-1.,1.})
                Bar(A.Focus==Key ? Amber : Pearl,At+Out*21.+Above*(14.+Sign*17.)+Across*(13.*J),
                    At+Out*21.+Above*14.-Across*(18.*J),8.);
            A.Etch(Key,At+Out*18.-Above*22.,Mount,33.,Tip);
        }
    }
    // The lower structural braces have no pointer targets, so the generic
    // control overlap test cannot see them. Extend this shelf's reader to the
    // near instrument plane at the same apparent size. Restore dispatch optics.
    {
        TGuardValue<double> ShelfLens(A.LensPixel,FMath::Tan(FMath::DegreesToRadians(37.))/800.);
        A.ShowReading();
    }
    Stage.FinishFrame();
    for (int32 I=A.TextCount; I<A.Words.Num(); ++I) A.Words[I]->SetVisibility(false);
}
