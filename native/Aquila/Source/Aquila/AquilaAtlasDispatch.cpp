#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaOrbitStage.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

bool AAquilaFlightPawn::OnDispatchDeck() const
{
    return Lobby && !Lobby->IsHidden() && Game() && Game()->Session()==EAquilaSession::Menu &&
        !bCharting && !InWalkingRoom() && !ReplayRoom;
}

void AAquilaFlightPawn::DispatchDeck(float Seconds)
{
    auto* PC=Cast<APlayerController>(GetController());
    auto* G=Game();
    if (!PC || bTouchLayout || !G || G->Session()!=EAquilaSession::Menu || bCharting ||
        InWalkingRoom() || ReplayRoom || G->HangarTrial || G->InShop())
    {
        if (Lobby && !Lobby->IsHidden())
        {
            Lobby->bCoreOpen=false;
            Lobby->bWorkshop=false;
            Lobby->ResetInspection();
            Lobby->SurveyRay=FVector::ZeroVector;
            Lobby->SetActorHiddenInGame(true);
            Lobby->Tools->SetActorHiddenInGame(true);
        }
        return;
    }
    if (!Lobby)
    {
        Lobby=GetWorld()->SpawnActor<AAquilaAtlas>(FVector(0.,0.,1950000.),FRotator::ZeroRotator);
        if (!Lobby) return;
        Lobby->Mode=G;
        Lobby->Boot();
    }
    PC->bShowMouseCursor=true;
    Lobby->SetActorHiddenInGame(false);
    Lobby->Time+=Seconds;
    Lobby->UpdatePresses();
    if (bHistoryOpen) DrawHistoryDeck();
    else if (Lobby->bWorkshop) Lobby->DrawWorkshop();
    else if (Lobby->bCoreOpen) Lobby->DrawCore();
    else Lobby->DrawDispatch();
    Lobby->PrepareChart();
    if (FApp::IsUnattended() || !Lobby->ChartReady()) return;
    if (PC->WasInputKeyJustPressed(EKeys::Escape))
    {
        if (Lobby->DismissInspection()) return;
        if (Lobby->bCoreOpen) Dispatch(AAquilaAtlas::CoreBack);
        else if (bHistoryOpen) BackHistory();
        return;
    }
    int32 W=0,H=0;
    float X=0,Y=0;
    PC->GetViewportSize(W,H);
    Lobby->Focus=INDEX_NONE;
    Lobby->SurveyRay=FVector::ZeroVector;
    if (!W || !H || !PC->GetMousePosition(X,Y)) return;
    const double Fit=FMath::Min(W/1600.,H/900.);
    const double U=(X-.5*W)/Fit,V=(Y-.5*H)/Fit;
    if (FMath::Abs(U)>=800. || FMath::Abs(V)>=450.) return;
    const FVector Ray=(Lobby->Aim(800.+U,450.+V)-Lobby->Eye).GetSafeNormal();
    Lobby->SurveyRay=Ray;
    Lobby->Focus=Lobby->Hit(Ray);
    if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) && !Lobby->InspectClick(Ray))
    {
        if (bHistoryOpen) SelectHistory(Lobby->Focus);
        else Dispatch(Lobby->Focus);
    }
}

void AAquilaFlightPawn::Dispatch(int32 Key)
{
    using A=AAquilaAtlas;
    if (!OnDispatchDeck() || !Lobby->Nodes.ContainsByPredicate([Key](const auto& N){return N.Key==Key;})) return;
    Lobby->ResetInspection();
    Lobby->SurveyRay=FVector::ZeroVector;
    Lobby->Focus=INDEX_NONE;
    if (Lobby->bCoreOpen)
    {
        AAquilaGameMode* Mode=Game();
        auto& Hold=Mode->Cargo;
        if (Lobby->bWorkshop)
        {
            if (Key==A::CoreBack) Lobby->bWorkshop=false;
            else if (!Mode->bCargoFault && Key==A::CutMagazine && Hold.CanMake(FAquilaCargo::MagazineJob))
                Mode->bCargoFault=!Hold.StartWork(FAquilaCargo::MagazineJob);
            else if (!Mode->bCargoFault && Key==A::ArmFighter &&
                (Hold.LoadState()==FAquilaCargo::Armed || (Hold.LoadState()==FAquilaCargo::Parked && Hold.Job==INDEX_NONE)))
                Mode->bCargoFault=!Hold.ToggleEscort();
            return;
        }
        if (Key==A::CoreBack) Lobby->bCoreOpen=false;
        else if (Key==A::Workshop) Lobby->bWorkshop=true;
        else if (Key==A::CargoHatch) EnterTreasureRoom();
        else if ((Key==A::ScoutPress || Key==A::FreightPress) && !Mode->bCargoFault)
        {
            const int32 Slot=Key==A::ScoutPress ? FAquilaCargo::Scout : FAquilaCargo::Hauler;
            if (Lobby->Assembling[Slot]>=0.) return;
            if (Hold.NeedsReplacement(Slot))
            {
                if (Hold.CanMake(Slot)) Mode->bCargoFault=!Hold.StartWork(Slot);
            }
            else if (Hold.CrewBusy()) return;
            else if (!Hold.HasRobot(Slot)) Lobby->Assembling[Slot]=Lobby->Time;
            else if (Slot==FAquilaCargo::Scout)
            {
                if (Lobby->Assembling[FAquilaCargo::Hauler]<0. && Hold.Order()==INDEX_NONE && Hold.Job==INDEX_NONE)
                    Mode->TravelToBoarding(true,true);
            }
            else if (Mode->Cargo.Job==INDEX_NONE)
                Mode->bCargoFault=!Mode->Cargo.Dispatch(0);
        }
        return;
    }
    switch (Key)
    {
        case A::ShipCore:
            Game()->LoadCargo();
            Lobby->bCoreOpen=true;
            break;
        case A::Expedition: EnterAtlas(true); break;
        case A::Match: Game()->PlayMatch(); ResetSessionView(); break;
        case A::Simulator: Game()->StartDuel(FAquilaDuelLoadout::Carriers(),true); ResetSessionView(); break;
        case A::Arena: OpenArena(); break;
        case A::Map: EnterAtlas(); break;
        case A::Treasure: EnterTreasureRoom(); break;
        case A::Memory: EnterMemoryRoom(); break;
        case A::HistoryBook: OpenShipHistory(); break;
        case A::Boarding: Game()->TravelToBoarding(true); break;
        case A::ResumeDelta: case A::ResumeGlacier: ContinueDuel(Key==A::ResumeGlacier); break;
        case A::ShopDelta: case A::ShopGlacier: ContinueDuel(Key==A::ShopGlacier,true); break;
    }
}

void AAquilaAtlas::DrawDispatch()
{
    using namespace AquilaOrbitArt;
    namespace D=AquilaDockArt;
    Nodes.Reset();
    PrepareTools();
    TextCount=0;
    Eye={-1220.,24.*FMath::Sin(.39*Time),270.+13.*FMath::Cos(Time*.5)};
    Look=(FVector(0,0,64)-Eye).Rotation();
    Tools->DrawHorizon(Eye,AquilaAtlas::Describe(0,0,0));
    // The ship's dispatch deck. Two curved banks meet at the expedition gate.
    auto Post=[&](int32 Key,int32 Kind,FVector P,double R,const FString& Tip,bool Lit=false)
    {
        const FQuat Face=(FVector(-1220.,0.,270.)-P).ToOrientationQuat();
        const FVector Base=P-Face.GetForwardVector()*(R*.3)-FVector(0.,0.,R*.7);
        Tools->Segment(Steel,Base,{Base.X,Base.Y,-400.},R*.52);
        Tools->Segment(Slate,Base+FVector(0.,0.,-R*.23),{Base.X+320.,Base.Y,-400.},R*.33);
        Metal(Dark,Base,{R*.6,R*1.12,R*.31},Face);
        Instrument(Key,P,R,Kind,Tip,Lit,Face);
    };
    Post(Expedition,D::Gate,{0.,0.,60.},181.,TEXT("PvE Extraction\nFit your hull. Direct your robots. Extract to keep your cargo."),true);
    Post(Map,D::Spiral,{-160.,-311.,122.},106.,TEXT("Star Atlas\nHunt ships and salvage wrecks"));
    Post(Treasure,D::Vault,{-160.,311.,122.},106.,TEXT("Treasure Room\nOpen cargo and sort supplies"));
    Post(Arena,D::Fighter,{-315.,-503.,65.},84.,TEXT("Fighter Arena\nLink to two robot pilots. Delta against Glacier."));
    Post(Memory,D::Orrery,{-315.,503.,65.},84.,TEXT("Memory Room\nWatch a battle from the ship"));
    Post(Match,D::Hull0+2,{-532.,-336.,-9.},67.,TEXT("Play Match"));
    Post(Simulator,D::Hull0+3,{-490.,-144.,-51.},69.,TEXT("Combat Simulator\nTwo AI cores command rival battleships."));
    Post(HistoryBook,D::Dish,{-532.,336.,-9.},67.,TEXT("Ship History\nFind a battle or replay"));
    Post(Boarding,D::SurveyRobot,{-490.,144.,-51.},69.,TEXT("Deck robot\nP eyes or orbit   N switch ship\nM take over or resume\nWASD drive   Esc return"));
    CoreStand();
    if (!Mode->WingError.IsEmpty() && !Mode->HasSavedWing[0] && !Mode->HasSavedWing[1])
        Post(INDEX_NONE,D::Wrench,{95.,532.,338.},65.,Mode->WingError);
    for (int32 I=0; I<2; ++I)
    {
        const double Sign=I ? 1. : -1.;
        if (Mode->HasSavedWing[I])
        {
            const FString Name=I ? TEXT("Glacier Tongue") : TEXT("Delta Tree");
            Post(ResumeDelta+I,D::Fighter,{176.,Sign*348.,366.},68.,TEXT("Resume ")+Name+TEXT("\n")+Mode->WingError);
            Post(ShopDelta+I,D::Wrench,{95.,Sign*532.,338.},65.,Name+TEXT(" machine shop\n")+Mode->WingError);
        }
        for (int32 J=0;J<5;++J)
        {
            const FVector P(-125.-J*107.,Sign*(782.-J*39.),0.);
            Metal(Dark,P,{92.,87.,835.});
            Metal(Alloy,P+FVector(-47.,0.,297.),{13.,81.,140.});
            Metal(Ice,P+FVector(-55.,0.,330.),{6.,44.,16.});
        }
        Tools->Segment(Steel,{-775.,Sign*401.,-95.},{-65.,Sign*723.,-36.},49.);
        Tools->Segment(Ice,{-775.,Sign*401.,-69.},{-65.,Sign*723.,-10.},4.);
    }
    Metal(Slate,{-215.,0.,-421.},{1650.,2220.,95.});
    for (int32 I=-7; I<=7; ++I)
        Metal(Steel,{-315.,I*104.,-358.},{1340.,91.,34.});
    ShowReading();
    Tools->FinishFrame();
    for (int32 I=TextCount;I<Words.Num();++I) Words[I]->SetVisibility(false);
}
