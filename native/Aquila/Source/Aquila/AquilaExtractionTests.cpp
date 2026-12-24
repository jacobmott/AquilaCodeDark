#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaAtlas.h"
#include "AquilaWood.h"
#include "AquilaExchange.h"
#include "AquilaFerry.h"
#include "AquilaRefitTrial.h"
#include "Audio.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"
#include "AquilaTreasureRoom.h"
#include "AquilaBoarding.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "AquilaFlightPawn.h"
#include "AquilaTuneController.h"
#include "AquilaGameMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Direct game orders and projected rays against the real holograms. No input injection.
class FAquilaRaidWalk : public IAutomationLatentCommand
{
    using A=AAquilaAtlas;
    FAutomationTestBase& Test;
    AAquilaGameMode& Mode;
    AAquilaFlightPawn& Pawn;
    FString Dir;
    int32 Phase=0, Wait=18, Frames=0, Boxes=0, OldStock=0;
    int32 ModuleStep=0, PierStep=0;
    bool GateCaptured=false;
    int32 MapStep=0,Picked=INDEX_NONE,SystemPick=INDEX_NONE;
    bool Fail(const TCHAR* Why)
    {
        Test.AddError(FString::Printf(TEXT("Extraction phase %d: %s"),Phase,Why));
        return true;
    }
    bool ReadSeal(A& R,int32 Key)
    {
        R.SurveyRay=FVector::ZeroVector;
        R.Focus=Key;
        R.Draw();
        if (R.TextCount) return false;
        for (int32 I=0;I<R.Inlays.Num();++I)
        {
            const auto T=R.Inlays[I];
            if (T.Key!=Key) continue;
            const FVector Ray=(T.Center-R.Eye).GetSafeNormal();
            const FVector Local=R.Look.UnrotateVector(Ray);
            if (Local.X<=0. || FMath::Abs(Local.Y)>.753*Local.X || FMath::Abs(Local.Z)>.423*Local.X ||
                R.FindInlay(Ray)!=I) continue;
            R.SurveyRay=Ray;
            R.Draw();
            return R.Reading==I && R.TextCount>0;
        }
        return false;
    }
    bool DispatchRay(int32 Key)
    {
        if (!Pawn.OnDispatchDeck()) return false;
        const auto& Lobby=*Pawn.Lobby;
        for (const auto& N : Lobby.Nodes) if (N.Key==Key)
        {
            const FVector Ray=(N.Center-Lobby.Eye).GetSafeNormal();
            if (Lobby.Hit(Ray)!=Key || Lobby.FindInlay(Ray)!=INDEX_NONE) return false;
            Pawn.Dispatch(Key);
            return true;
        }
        return false;
    }
    bool Order(int32 Key)
    {
        auto& R=*Pawn.Atlas;
        R.SurveyRay=FVector::ZeroVector;
        if (R.Call!=A::ECall::Closed)
        {
            if (Key!=A::EndCall && Key!=A::ProposeSplit && Key!=A::ProposeDesign &&
                Key!=A::ProposeRescue && Key!=A::ProposeDepot && Key!=A::ProposeRebuild &&
                Key!=A::ProposeVisit && Key!=A::SignSplit) return false;
            R.Choose(Key);
            R.Draw();
            return true;
        }
        for (const auto& N : R.Nodes) if (N.Key==Key)
        {
            const FVector Ray=(N.Center-R.Eye).GetSafeNormal();
            if (R.Plane==A::Berth)
            {
                const FVector Local=R.Look.UnrotateVector(Ray);
                if (Local.X<=0. || FMath::Abs(Local.Y)>.753*Local.X || FMath::Abs(Local.Z)>.423*Local.X ||
                    R.Hit(Ray)!=Key)
                {
                    UE_LOG(LogTemp,Display,TEXT("Port ray | camera %d | key %d | actual %d | %s"),R.Deck,Key,R.Hit(Ray),*Local.ToString());
                    continue;
                }
            }
            else if (R.Hit(Ray)!=Key) return false;
            R.Choose(Key);
            if (Pawn.bCharting) R.Draw();
            return true;
        }
        return false;
    }
    bool BuildCutter()
    {
        auto& R=*Pawn.Atlas;
        if (!Order(A::Catalog) || !Order(A::Consult) || !Order(A::PlaceOrder)) return false;
        const double Ready=R.Yard.Bases.FindChecked(R.Region).ReadyAt;
        if (!Ready) return false;
        R.ReviewClock=double(Ready);
        R.Draw();
        const bool Done=Order(A::Handover);
        R.ReviewClock=0.;
        return Done;
    }
    bool BuilderPreview()
    {
        if (Mode.bCargoFault || ++Frames>700) return Fail(TEXT("Builder preview timeout or save fault"));
        if (Wait>0) { --Wait; return false; }
        if (Phase==0)
        {
            if (!Mode.LoadCargo() || InVault() || !DispatchRay(A::Expedition)) return Fail(TEXT("Fresh shipyard"));
            ++Phase;
            return false;
        }
        auto* R=Pawn.Atlas.Get();
        if (!R || R->bPortFault) return Fail(TEXT("Yard chart"));
        if (!R->ChartReady()) return false;
        R->Focus=INDEX_NONE;
        switch (Phase++)
        {
        case 1:
            if (!R->Yard.Found(0)) return Fail(TEXT("New port"));
            R->DockAt(0,0,0);
            R->VisitDeck(A::Construction,true);
            R->ReviewClock=double(FDateTime::UtcNow().ToUnixTimestamp());
            R->Draw();
            break;
        case 2:
            if (!Order(A::Catalog+1)) return Fail(TEXT("Display corvette"));
            break;
        case 3:
            if (!Order(A::EndPass) || !Order(A::Catalog+2)) return Fail(TEXT("Display frigate"));
            break;
        case 4:
            if (!Order(A::EndPass) || !Order(A::Catalog+3)) return Fail(TEXT("Display battleship"));
            Wait=4;
            return false;
        case 5: break;
        case 6:
            if (R->HullPass<0.) return Fail(TEXT("Display outside inspection"));
            R->InspectHull(4.f);
            R->Draw();
            break;
        case 7:
            R->InspectHull(8.f);
            R->Draw();
            if (R->HullPass>=0. || !Order(A::Catalog+4) || !Order(A::Consult)) return Fail(TEXT("Machine bay"));
            break;
        default:
            UE_LOG(LogTemp,Display,TEXT("Builder preview verified"));
            return true;
        }
        FilmFrame();
        Wait=4;
        return false;
    }
    bool ViewPort(int32 Index)
    {
        auto& R=*Pawn.Atlas;
        if (R.Plane!=A::Berth) return false;
        if (R.Course>0.f) { R.FlyDock(2.4f); R.Draw(); }
        if (R.Deck!=A::ApproachView && Index!=R.Deck)
        {
            if (!Order(A::ExitDeck)) return false;
            R.FlyDock(2.4f);
            R.Draw();
        }
        if (R.Course>0.f) { R.FlyDock(2.4f); R.Draw(); }
        if (Index!=R.Deck)
        {
            if (!Order(A::Visit+Index)) return false;
            R.FlyDock(2.4f);
            R.Draw();
        }
        return R.Deck==Index && (Index==A::Construction ? R.TextCount>=10 : R.TextCount==0) && !R.PlateCount;
    }
    bool Station()
    {
        auto& R=*Pawn.Atlas;
        if (!ViewPort(A::Pier) || R.Course || R.Deck!=A::Pier || !R.Eye.Equals(FVector(-877.,-109.,14.15),.01)) return false;
        const FVector E0=R.Eye;
        R.VisitDeck(A::ApproachView);
        R.Draw();
        const auto Centre=AquilaDockArt::Centre();
        const auto Shift=FMath::RadiansToDegrees(FMath::Acos((Centre-E0).GetSafeNormal().Dot((Centre-R.Eye).GetSafeNormal())));
        if (Shift>.02 || AquilaDockArt::HullLength(0)!=226. || AquilaDockArt::HullLength(3)!=1280. ||
            !Order(A::Visit+A::Outfitting) || !ViewPort(A::Concourse)) return false;
        UE_LOG(LogTemp,Display,TEXT("Station | eye level and arrival | planet bearing %.5f degrees | wheel 1152 | cutter 226"),Shift);
        for (int32 I=A::Outfitting; I<=A::Navigation; ++I)
        {
            const auto* Part=R.Nodes.FindByPredicate([I](const auto& N){return N.Key==A::Visit+I;});
            if (!Part || R.Hit((Part->Center-R.Eye).GetSafeNormal())!=Part->Key) return false;
        }
        if (!Order(A::Visit+A::Industry)) return false;
        R.FlyDock(.52f);
        if (R.Course<=0.f || !R.Nodes.Num() || R.Hit(R.Look.Vector())!=INDEX_NONE) return false;
        R.FlyDock(1.7f);
        R.Draw();
        const auto* Part=R.Nodes.FindByPredicate([](const auto& N){return N.Key==A::Tank;});
        if (!Part || R.PlateCount || R.TextCount) return false;
        const FVector P=Part->Center;
        const FVector Old=R.Eye;
        const FRotator Gaze=R.Look;
        const FVector OldRay=(P-Old).GetSafeNormal();
        R.bAutoFrame=false;
        R.Eye+=FVector(0.,220.,83.);
        R.Draw();
        if (!R.Nodes.ContainsByPredicate([&](const auto& N){return N.Key==A::Tank && N.Center.Equals(P);}) ||
            R.Hit(OldRay)==A::Tank || R.Hit((P-R.Eye).GetSafeNormal())!=A::Tank) return false;
        R.Look=(R.Eye-P).Rotation();
        if (R.Hit((P-R.Eye).GetSafeNormal())!=INDEX_NONE) return false;
        R.Eye={-1440.,515.,319.};
        const FVector Dish(-676.,411.,40.);
        R.Look=(Dish-R.Eye).Rotation();
        R.Draw();
        if (R.Hit(R.Look.Vector())!=A::Visit+A::Logistics) return false;
        R.Eye=Old;
        R.Look=Gaze;
        R.bAutoFrame=true;
        R.Draw();
        if (!ViewPort(A::Logistics) || !ViewPort(A::Navigation) || !ViewPort(A::Construction)) return false;
        UE_LOG(LogTemp,Display,TEXT("Station | physical targets | no panels | moved eye | blocked reverse ray | nine cameras"));
        if (!ViewPort(A::Outfitting)) return false;
        for (int32 I=0; I<5; ++I)
        {
            if (!Order(A::Unpack+I) || !Order(A::Pack+I)) return false;
        }
        UE_LOG(LogTemp,Display,TEXT("Station | five loading grips | free flight to freight | original fit restored"));
        return true;
    }
    int32 InVault() const
    {
        int32 Count=0;
        for (int32 N : Mode.Cargo.Boxes) Count+=N;
        return Count;
    }
    bool CheckDepth(A& Map)
    {
        // Measure real parallax, then fly through the instruments and look back.
        const FVector Home=Map.Eye;
        const auto* Pin=Map.Nodes.FindByPredicate([](const auto& N){return N.Key==A::Trait;});
        if (!Pin || Map.Marks.IsEmpty()) return false;
        const FVector Near=Pin->Center;
        FVector Far(0);
        int32 Behind=0, Distant=0;
        for (const auto& Star : Map.Marks)
        {
            if (Star.Center.X<Home.X) ++Behind;
            if (Star.Center.X-Home.X>50000.) { ++Distant; Far=Star.Center; }
        }
        if (Behind<10 || Distant<100 || Near.X-Home.X<250. || Far.X-Near.X<40000.) return false;
        auto Offset=[&](FVector P){return 180.*1061.2/(P.X-Home.X);};
        const double CloseShift=Offset(Near), FarShift=Offset(Far);
        Map.Eye.Y+=180.;
        Map.Draw();
        if (CloseShift<85. || FarShift>4. || !Map.Nodes.ContainsByPredicate([&](const auto& N){
            return N.Key==A::Trait && N.Center.Equals(Near);})) return false;
        Map.Eye=Home+FVector(5900.,0.,0.);
        Map.Draw();
        if (!Map.Nodes.IsEmpty()) return false;
        Map.Look=(Near-Map.Eye).Rotation();
        Map.Draw();
        if (Map.Hit((Near-Map.Eye).GetSafeNormal())!=A::Trait) return false;
        Map.Frame();
        Map.Draw();
        UE_LOG(LogTemp,Display,TEXT("Spatial chart | %d marks | %d behind | %d far | near %.1f px | far %.2f px | return ray"),
            Map.Marks.Num(),Behind,Distant,CloseShift,FarShift);
        return true;
    }
    void Capture(const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),true,false);
        Wait=6;
    }
#include "AquilaExtractionTour.inl"
#include "AquilaLandingTour.inl"
#include "AquilaCrewTrial.inl"
#include "AquilaContactTour.inl"
#include "AquilaWreckTour.inl"
#include "AquilaRefitTour.inl"
public:
    FAquilaRaidWalk(FAutomationTestBase& T,AAquilaGameMode& G,AAquilaFlightPawn& P,FString Folder)
        : Test(T),Mode(G),Pawn(P),Dir(MoveTemp(Folder)) {}
    virtual bool Update() override
    {
        // A visible planet is not enough. Wait for the actual dispatch models and their inlays.
        if (Phase==0 && (!Pawn.OnDispatchDeck() || !Pawn.Lobby->ChartReady())) return false;
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaRefitReview"))) return ReviewRefit();
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaWreckReview"))) return ReviewWreck();
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaContactReview"))) return ReviewContact();
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaLandingReview"))) return ReviewGround();
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaBuilderPreview"))) return BuilderPreview();
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaExtractionTour"))) return Fly();
        if (Phase==2 && Pawn.Atlas && !Pawn.Atlas->ChartReady()) return false;
        if (++Frames>2600) return Fail(TEXT("Route timeout"));
        if (Wait>0) { --Wait; return false; }
        auto* R=Pawn.Atlas.Get();
        if (R && R->Warp>0.f) return false;
        if (Phase>=2 && (!R || R->bPortFault || Mode.bCargoFault)) return Fail(TEXT("Missing atlas or failed transaction"));
        if (Phase==0) { Capture(TEXT("menu")); ++Phase; return false; }
        if (Phase==1)
        {
            if (!Pawn.OnDispatchDeck() || (!GateCaptured && Pawn.Lobby->TextCount)) return Fail(TEXT("Empty dispatch view"));
            for (const auto& N : Pawn.Lobby->Nodes)
            {
                const FVector Ray=(N.Center-Pawn.Lobby->Eye).GetSafeNormal();
                if (Pawn.Lobby->Hit(Ray)!=N.Key || Pawn.Lobby->FindInlay(Ray)!=INDEX_NONE)
                    return Fail(TEXT("Dispatch ray"));
            }
            auto& Stand=*Pawn.Lobby;
            const auto* Gate=Stand.Inlays.FindByPredicate([](const auto& Item){return Item.Key==A::Expedition;});
            if (!Gate) return Fail(TEXT("Dispatch information socket missing"));
            Stand.SurveyRay=(Gate->Center-Stand.Eye).GetSafeNormal();
            Stand.DrawDispatch();
            if (!Stand.TextCount || Stand.Reading==INDEX_NONE || Stand.Inlays[Stand.Reading].Key!=A::Expedition)
                return Fail(TEXT("Gate surface"));
            if (!GateCaptured)
            {
                GateCaptured=true;
                Capture(TEXT("gate"));
                return false;
            }
            if (!Stand.InspectClick(Stand.SurveyRay)) return Fail(TEXT("Dispatch pin"));
            Stand.SurveyRay=FVector::ZeroVector;
            Stand.DrawDispatch();
            if (!Stand.TextCount || Stand.PinKey!=A::Expedition || !Stand.DismissInspection())
                return Fail(TEXT("Inspection should not launch the gate"));
            Stand.DrawDispatch();
            if (Stand.TextCount || !DispatchRay(A::Expedition)) return Fail(TEXT("Dispatch expedition"));
            UE_LOG(LogTemp,Display,TEXT("Inlay | dispatch gate verified"));
            ++Phase; Wait=20; return false;
        }
        auto& Y=R->Yard;
        auto& B=Y.Battle;
        // Walk the chart before taking the starter shortcut. Same campaign, no injected input.
        if (Phase==2 && MapStep<13)
        {
            if (R->Approach>0.f || R->TurningTime>0.f) return false;
            switch (MapStep++)
            {
            case 0:
                if (!CheckDepth(*R)) return Fail(TEXT("Galaxy chart depth"));
                if (R->Results.Num()!=2048 || !Order(A::Trait) || !Order(A::Trait) || !Order(A::Trait+1) ||
                    R->Results.Num()<2 || R->ResultIndex!=0) return Fail(TEXT("Find exact galaxy matches"));
                for (const auto& M : R->Marks)
                {
                    const auto Data=AquilaAtlas::Describe(M.Key-A::Point);
                    const bool Fits=Data.Traits[0]>=70 && Data.Traits[1]>=50;
                    if (R->Results.Contains(M.Key)!=Fits) return Fail(TEXT("Wrong galaxy shortlist"));
                }
                UE_LOG(LogTemp,Display,TEXT("Chart scan | %d galaxies"),R->Results.Num());
                if (!Order(A::Earlier) || R->ResultIndex!=R->Results.Num()-1 || !Order(A::Later) ||
                    R->ResultIndex || !Order(A::Later) || !Order(A::Locate)) return Fail(TEXT("Cycle chart results"));
                break;
            case 1:
                Picked=R->Results[R->ResultIndex];
                if (R->Look.Vector().Dot((R->Marks[Picked-A::Point].Center-R->Eye).GetSafeNormal())<.999)
                    return Fail(TEXT("Focus camera"));
                R->Choose(A::Home);
                R->Draw();
                if (!Order(A::Home)) return Fail(TEXT("Home pose"));
                Wait=5;
                break;
            case 2: Capture(TEXT("finder")); break;
            case 3:
                if (!Order(A::WarpTo)) return Fail(TEXT("Route from shortlist"));
                break;
            case 4:
                if (!CheckDepth(*R)) return Fail(TEXT("System chart depth"));
                if (R->Plane!=A::Galaxy || R->Region!=Picked-A::Point || !Order(A::Jump) || !Order(A::Trait+4) ||
                    R->Results.IsEmpty() || R->Risk!=5 || R->Sector!=32 ||
                    !R->TrafficHint(5).Contains(TEXT("14 ships"))) return Fail(TEXT("Wave lens"));
                for (const auto& M : R->Marks)
                    if (R->Results.Contains(M.Key)!=(AquilaAtlas::Risk(R->Region,R->Sector*AquilaAtlas::Stars+M.Key-A::Point)==5))
                        return Fail(TEXT("System shortlist"));
                SystemPick=R->Results[R->ResultIndex];
                UE_LOG(LogTemp,Display,TEXT("Chart scan | %d systems | %s"),R->Results.Num(),*R->TrafficHint(5));
                Wait=6;
                break;
            case 5: Capture(TEXT("systems")); break;
            case 6:
                if (!Order(A::WarpTo)) return Fail(TEXT("Jump to system"));
                break;
            case 7:
                if (R->Plane!=A::System || R->Star!=R->Sector*AquilaAtlas::Stars+SystemPick-A::Point || R->Marks.Num()!=6 ||
                    R->Worlds.Num()!=10 || R->Planet>=0) return Fail(TEXT("System address"));
                Capture(TEXT("survey"));
                break;
            case 8:
                for (int32 I=0;I<6;++I)
                {
                    const auto& M=R->Marks[I];
                    if (R->Hit((M.Center-R->Eye).GetSafeNormal())!=A::Point+I ||
                        !Order(A::Survey+I) || R->Planet!=I) return Fail(TEXT("Planet or survey ray"));
                }
                if (!Order(A::Later) || R->Planet!=0 || !Order(A::Earlier) || R->Planet!=5 ||
                    !Order(A::Survey+3)) return Fail(TEXT("Planet cycle"));
                Wait=6;
                break;
            case 9: Capture(TEXT("destination")); break;
            case 10:
                if (!Order(A::Explore) || R->Planet!=3 || R->Plane!=A::Berth || !ViewPort(A::Navigation) || !Order(A::Chart) ||
                    R->Risk!=5 || R->Sector!=32 || !R->Results.IsValidIndex(R->ResultIndex) ||
                    R->Results[R->ResultIndex]!=SystemPick || !Order(A::Reset) || R->Results.Num()!=1024 ||
                    !Order(A::Bread) || !R->Results.IsValidIndex(R->ResultIndex) ||
                    R->Results[R->ResultIndex]!=Picked || R->Filters[0]!=70 || R->Filters[1]!=50 ||
                    !Order(A::Reset)) return Fail(TEXT("Preserve selection on return"));
                for (int32 I=0;I<6;++I)
                    for (int32 J=0;J<3;++J)
                        if (!Order(A::Trait+I)) return Fail(TEXT("Strict limits"));
                if (!R->Results.IsEmpty() || Order(A::WarpTo)) return Fail(TEXT("Empty results must not warp"));
                Wait=24;
                break;
            case 11: Capture(TEXT("empty")); break;
            case 12:
                if (!Order(A::Reset) || R->Results.Num()!=2048 || R->Risk!=0 || !Y.Bases.IsEmpty())
                    return Fail(TEXT("Reset after empty search"));
                UE_LOG(LogTemp,Display,TEXT("Chart scan | verified filters, cycling, chart rays, return and no matches"));
                break;
            }
            return false;
        }
        switch (Phase)
        {
        case 2:
            if (!Pawn.bCharting || !Y.Bases.IsEmpty() || InVault() || !Order(A::LocalBase) ||
                R->Plane!=A::Berth || AquilaAtlas::Risk(R->Region,R->Star)!=1) return Fail(TEXT("Starter route"));
            Wait=30;
            break;
        case 3: Capture(TEXT("frontier")); break;
        case 4:
            if (Order(A::Launch) || !Order(A::FoundBase) || !Station() || !Order(A::Unpack+4) ||
                !Order(A::Pack+4) || Y.Bases[0].Fit.Capacity()!=10) return Fail(TEXT("Found and fit"));
            Wait=12;
            break;
        case 5: Capture(TEXT("port")); break;
        case 6:
            if (!Order(A::Launch) || Y.Bases[0].Stock!=8 || Y.Bases[0].Docked()) return Fail(TEXT("Launch debit"));
            break;
        case 7:
            if (!Y.bActive || B.Wave!=1 || R->Plane!=A::Raid || B.Threats()!=5) return Fail(TEXT("Opening group"));
            R->RunRaid(3.5f);
            R->Draw();
            Wait=7;
            break;
        case 8:
            if (R->TextCount || !ReadSeal(*R,A::Extract)) return Fail(TEXT("Bridge seal"));
            Capture(TEXT("combat"));
            break;
        case 9:
            R->SurveyRay=FVector::ZeroVector;
            for (int32 I=0;I<120 && Y.bActive && !B.BreakLeft;++I) R->RunRaid(.5f);
            R->Draw();
            if (!Y.bActive || B.BreakLeft<118.f || B.Threats() || InVault()) return Fail(TEXT("First wave and pending hold"));
            UE_LOG(LogTemp,Display,TEXT("Extraction | First clear | hull %.1f shield %.1f wing %.1f | %.2f seconds left"),B.Hull,B.Shield,B.WingHealth(),B.BreakLeft);
            Wait=7;
            break;
        case 10: Capture(TEXT("service")); break;
        case 11:
            if (!Order(A::Service) || !Order(A::Service+2) || !Order(A::Service+1) || B.WingHealth()<99.f ||
                B.BreakLeft>100.f || B.Landed<1 || !B.Ore || InVault()) return Fail(TEXT("Service, mining or exposed hold"));
            Boxes=B.Landed;
            if (!Order(A::Menu) || Pawn.bCharting) return Fail(TEXT("Suspend"));
            Pawn.EnterAtlas(true);
            if (!Y.bActive || Y.Serial!=1 || B.Landed!=Boxes || InVault() || !Order(A::StartWave) ||
                B.Wave!=2 || B.Threats()!=7) return Fail(TEXT("Resume and new wave"));
            R->RunRaid(2.f);
            R->Draw();
            Wait=7;
            break;
        case 12: Capture(TEXT("second")); break;
        case 13:
            Boxes=B.Landed;
            if (!B.Threats() || !Order(A::Extract) || B.EscapeLeft<3.f || InVault()) return Fail(TEXT("Jump request"));
            Wait=9;
            break;
        case 14: Capture(TEXT("jump")); break;
        case 15:
            if (!Order(A::Menu)) return Fail(TEXT("Suspend jump"));
            Pawn.EnterAtlas(true);
            if (!Y.bActive || B.EscapeLeft<=0.f || B.Landed!=Boxes || InVault()) return Fail(TEXT("Resume jump"));
            R->RunRaid(5.f);
            R->Draw();
            if (Y.bActive || Y.DeliveryId.IsValid() || Y.Bases[0].Trips!=1 || Y.Bases[0].Docked()!=1 ||
                R->Plane!=A::Berth || InVault()!=Boxes || Y.Bases[0].Secured!=Boxes) return Fail(TEXT("Delivery"));
            Wait=10;
            break;
        case 16:
            if (PierStep==0) { ++PierStep; Capture(TEXT("return")); return false; }
            if (PierStep==1)
            {
                if (!ViewPort(A::Pier)) return Fail(TEXT("Board pier"));
                ++PierStep;
                Wait=8;
                return false;
            }
            if (PierStep==2) { ++PierStep; Capture(TEXT("pier")); return false; }
            if (PierStep==3)
            {
                R->VisitDeck(A::Gantry);
                R->Draw();
                if (R->Deck!=A::Gantry || R->TextCount || R->PlateCount ||
                    R->Look.Vector().Dot((AquilaDockArt::Anchor(0)-R->Eye).GetSafeNormal())<.95)
                    return Fail(TEXT("Inspection camera"));
                ++PierStep;
                Wait=5;
                return false;
            }
            if (PierStep==4) { ++PierStep; Capture(TEXT("gantry")); return false; }
            R->VisitDeck(A::ApproachView,true);
            R->Draw();
            break;
        case 17:
            if (ModuleStep<4)
            {
                switch (ModuleStep++)
                {
                case 0:
                    if (!Mode.Cargo.Boxes[1] || Y.Bases[0].Recovered!=AquilaShipyard::Recycler ||
                        !ViewPort(A::Industry) || Order(A::FitRelay) || Order(A::CashSupply))
                        return Fail(TEXT("Recovered hardware"));
                    if (!ReadSeal(*R,A::FitRecycler) || !R->Inlays[R->Reading].Hint.Contains(TEXT("Install recycler")))
                        return Fail(TEXT("Read installation"));
                    Capture(TEXT("modules"));
                    break;
                case 1:
                    R->SurveyRay=FVector::ZeroVector;
                    R->Draw();
                    if (R->TextCount || Y.Bases[0].Installed || !ReadSeal(*R,A::FitRecycler))
                        return Fail(TEXT("Seal leave or stock mutation"));
                    {
                        const auto T=R->Inlays[R->Reading];
                        const auto Off=(T.Center+T.Face.GetRightVector()*(T.Width*.62)-R->Eye).GetSafeNormal();
                        if (R->FindInlay(Off)==R->Reading || R->FindInlay(-R->SurveyRay)!=INDEX_NONE)
                            return Fail(TEXT("Outside seal"));
                        const FVector At=R->SurveyRay;
                        const int32 Index=R->Reading;
                        R->SurveyRay=FVector::ZeroVector;
                        R->Draw();
                        R->SurveyRay=Off;
                        R->Draw();
                        if (R->ApproachMark!=Index || R->TextCount ||
                            R->LightIndex!=(AquilaInspection::ReducedMotion() ? INDEX_NONE : Index))
                            return Fail(TEXT("Approach lights only the nearest ring"));
                        const float Before=R->Time;
                        R->Time+=1.1f;
                        R->Draw();
                        if (R->LightIndex!=INDEX_NONE) return Fail(TEXT("Sweep repeated"));
                        R->Time=Before;
                        R->SurveyRay=At;
                        R->Draw();
                        if (!R->InspectClick(At)) return Fail(TEXT("Pin loose mill"));
                        R->SurveyRay=FVector::ZeroVector;
                        R->Draw();
                        if (R->Reading!=Index || R->PinKey!=A::FitRecycler || !R->TextCount || Y.Bases[0].Installed)
                            return Fail(TEXT("Pin lost on pointer exit"));
                        R->SurveyRay=At;
                        if (!R->InspectClick(At)) return Fail(TEXT("Unpin loose mill"));
                        R->Draw();
                        if (R->TextCount || R->PinIndex!=INDEX_NONE) return Fail(TEXT("Reopened on release"));
                        if (!R->InspectClick(At) || !R->InspectClick(Off) || R->PinIndex!=INDEX_NONE)
                            return Fail(TEXT("Outside click did not dismiss"));
                        if (!R->InspectClick(At)) return Fail(TEXT("Pin before travel"));
                        R->VisitDeck(A::Industry,true);
                        R->Draw();
                        if (R->PinIndex!=INDEX_NONE || R->TextCount || Y.Bases[0].Installed || InVault()!=Boxes)
                            return Fail(TEXT("Pin survived camera change or spent cargo"));
                        UE_LOG(LogTemp,Display,TEXT("Info ring | approach, quiet, pin, exit, second click, outside, camera, cargo | reduced %d"),
                            int32(AquilaInspection::ReducedMotion()));
                    }
                    UE_LOG(LogTemp,Display,TEXT("Inlay | dispatch objects, bridge, recycler face, outside edge, hover exit, no mutation"));
                    if (!Order(A::FitRecycler) || !Y.Bases[0].Installed)
                        return Fail(TEXT("Install recycler"));
                    if (!ViewPort(A::Navigation) || !Order(A::Menu))
                        return Fail(TEXT("Return to yard and exit"));
                    Pawn.EnterAtlas(true);
                    if (!Y.Bases[0].Installed || R->Deck!=A::ApproachView || !ViewPort(A::Industry))
                        return Fail(TEXT("Restore installed socket"));
                    Wait=8;
                    break;
                case 2:
                    if (!ReadSeal(*R,A::FitRecycler) || !R->Inlays[R->Reading].Hint.Contains(TEXT("Store recycler")))
                        return Fail(TEXT("Read fitted machine"));
                    Capture(TEXT("recycler")); break;
                case 3:
                    if (!Order(A::FitRecycler) || Y.Bases[0].Installed || !ViewPort(A::Navigation) || InVault()!=Boxes) return Fail(TEXT("Remove and retain hardware"));
                    UE_LOG(LogTemp,Display,TEXT("Modules | installed, restored and removed local recycler, crates intact"));
                    break;
                }
                return false;
            }
            if (!Order(A::Menu)) return Fail(TEXT("Exit after return"));
            Pawn.EnterAtlas(true);
            if (InVault()!=Boxes || Y.Bases[0].Trips!=1 || !ViewPort(A::Navigation) || !Order(A::Bread) || R->Plane!=A::Universe ||
                R->Marks.Num()!=2048) return Fail(TEXT("Return receipt"));
            R->Choose(A::Point+1);
            break;
        case 18:
            if (R->Plane!=A::Galaxy || R->Region!=1 || !Order(A::LocalBase) || !Order(A::FoundBase) ||
                !ViewPort(A::Logistics) || !Order(A::Freight) || Y.Days!=2 || Y.Bases[1].Stock!=9) return Fail(TEXT("Second base or freight"));
            if (Y.Bases[1].Recovered || Order(A::FitRelay) || !ViewPort(A::Industry) || Order(A::FitRecycler) ||
                !ViewPort(A::Logistics)) return Fail(TEXT("Foreign modules"));
            OldStock=Y.Bases[0].Stock;
            Wait=6;
            break;
        case 19: Capture(TEXT("freight")); break;
        case 20:
            if (!ViewPort(A::Construction) || !Order(A::Shift) || !Order(A::Shift) || Y.Days || Y.Bases[0].Stock!=OldStock+4 ||
                !ViewPort(A::Navigation) || !Order(A::Chart) || !Order(A::Trait+4)) return Fail(TEXT("Freight arrival or chart"));
            for (const auto& M : R->Marks)
                if (AquilaAtlas::Risk(1,M.Key-A::Point)==5) { R->Choose(M.Key); break; }
            break;
        case 21:
            if (R->Plane!=A::System || AquilaAtlas::Risk(1,R->Star)!=5) return Fail(TEXT("High danger system"));
            R->Choose(A::Point);
            R->Draw();
            if (!Order(A::Explore) || !ViewPort(A::Outfitting) || !Order(A::Launch)) return Fail(TEXT("Second deployment"));
            break;
        case 22:
            for (int32 I=0;I<200 && Y.bActive;++I) R->RunRaid(.5f);
            R->Draw();
            if (Y.bActive || Y.Bases[1].Docked() || Y.Bases[1].Losses!=1 || InVault()!=Boxes ||
                Y.Bases[0].Stock!=OldStock+4 || Y.Bases[0].Docked()!=1) return Fail(TEXT("Local loss"));
            Wait=9;
            break;
        case 23: Capture(TEXT("loss")); break;
        case 24:
            if (!ViewPort(A::Construction) || !Order(A::Shift) || !BuildCutter() || Y.Bases[1].Berths[0][0]!=2 ||
                !ViewPort(A::Navigation) || !Order(A::Menu)) return Fail(TEXT("Rebuild"));
            Pawn.EnterAtlas(true);
            if (Y.Bases.Num()!=2 || Y.Bases[1].Docked()!=1 || Y.Bases[1].Losses!=1 || InVault()!=Boxes ||
                !ViewPort(A::Navigation) || !Order(A::Menu)) return Fail(TEXT("Reload after loss"));
            UE_LOG(LogTemp,Display,TEXT("Extraction | verified two ports, two waves, jump restart, %d boxes, freight, loss and rebuild"),Boxes);
            return true;
        }
        ++Phase;
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaExtractionTest,"Aquila.Windows.Extraction",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaExtractionTest::RunTest(const FString&)
{
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    const TCHAR* Args=FCommandLine::Get();
    FString Dir,Saves,Wing;
    if (!TestTrue(TEXT("Isolated extraction test"),Game && Pawn && Game->Session()==EAquilaSession::Menu &&
        FParse::Param(Args,TEXT("AgentMode")) && FParse::Param(Args,TEXT("RenderOffscreen")) &&
        FParse::Param(Args,TEXT("AquilaHistoryTest")) &&
        FParse::Value(Args,TEXT("AquilaSaveDir="),Saves) && !FPaths::IsRelative(Saves) &&
        FParse::Value(Args,TEXT("AquilaDuelDir="),Wing) && !FPaths::IsRelative(Wing) &&
        FParse::Value(Args,TEXT("AquilaArenaFrames="),Dir) && !FPaths::IsRelative(Dir) &&
        FPaths::GetCleanFilename(Wing)==TEXT("NextDuel") && FPaths::GetCleanFilename(Saves)==TEXT("Campaign") &&
        FPaths::GetCleanFilename(Dir)==TEXT("frames") && FPaths::GetPath(Wing)==FPaths::GetPath(Saves) &&
        FPaths::GetPath(Dir)==FPaths::GetPath(Wing))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaRaidWalk(*this,*Game,*Pawn,Dir));
    return true;
}
#endif
