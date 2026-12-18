#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaGunRig.h"
#include "AquilaBoarding.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Exercise spectator actions directly in a live simulator. No key, click or mouse events.
class FAquilaCarrierViewPlaytest : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& Game;
    AAquilaFlightPawn& Pawn;
    FString Dir;
    int32 Stage=0, Side=0, Wait=0, Ticks=0, Orbits=0, Mounts=0, Fighters=0;
    double Worst=0., Until=0., Held=0.;
    void Frame(const TCHAR* Name)
    {
        const FString File=(Side ? FString(TEXT("glacier")) : FString(TEXT("delta")))+Name+TEXT(".png");
        FScreenshotRequest::RequestScreenshot(Dir/File,true,false);
        Wait=4;
    }
    void Measure()
    {
        auto* PC=Pawn.GetWorld()->GetFirstPlayerController();
        int32 W,H;
        PC->GetViewportSize(W,H);
        const auto& View=PC->PlayerCameraManager->GetCameraCacheView();
        auto* Other=Side ? Pawn.ShipRoot.Get() : Pawn.EnemyRoot.Get();
        if (Pawn.CarrierContact>0)
        {
            Other=Pawn.EscortModels[(1-Side)*FAquilaCarrierStores::MaxFighters+Pawn.CarrierContact-1].Get();
            ++Fighters;
        }
        FVector2D UV=FVector2D::ZeroVector;
        const bool Visible=Other && PC->ProjectWorldLocationToScreen(Other->GetComponentLocation(),UV);
        const FVector2D Mark(Pawn.CarrierMarker.X*W,Pawn.CarrierMarker.Y*H);
        if (Visible) Worst=FMath::Max(Worst,(UV-Mark).Size());
        Test.TestTrue(TEXT("Selected target and marker coincide in the player view"),Visible && Pawn.CarrierMarker.Z>0. &&
            UV.X>0 && UV.X<W && UV.Y>0 && UV.Y<H && (UV-Mark).Size()<2.);
        if (Pawn.CarrierMount==INDEX_NONE)
        {
            ++Orbits;
            FVector2D Hull=FVector2D::ZeroVector;
            Test.TestTrue(TEXT("Observer sees the followed ship"),PC->ProjectWorldLocationToScreen(
                (Side ? Pawn.EnemyRoot : Pawn.ShipRoot)->GetComponentLocation(),Hull) &&
                Hull.X>0 && Hull.X<W && Hull.Y>H*.12 && Hull.Y<H*.83 && Pawn.CompactCarrierStatus());
        }
        else
        {
            ++Mounts;
            bool Checked=false;
            for (const auto& Weak : Pawn.MountedRigs[Side])
            {
                auto* Rig=Weak.Get();
                if (!Rig || Rig->Gun.Mount!=Pawn.CarrierMount) continue;
                const auto& Head=Rig->Head->GetComponentTransform();
                const FVector Local=Head.InverseTransformPosition(View.Location);
                const FBox Housing=Rig->Head->GetStaticMesh()->GetBoundingBox();
                for (int32 K=0; K<8; ++K)
                {
                    const FVector Corner(K&1 ? Housing.Max.X : Housing.Min.X,K&2 ? Housing.Max.Y : Housing.Min.Y,
                        K&4 ? Housing.Max.Z : Housing.Min.Z);
                    Test.TestTrue(TEXT("No cut through the selected housing"),
                        ((Head.TransformPosition(Corner)-View.Location)|View.Rotation.Vector())>View.PerspectiveNearClipPlane);
                }
                FVector2D OnDeck=FVector2D::ZeroVector;
                Test.TestTrue(TEXT("Selected head stays inside the frame and above the status bar"),
                    PC->ProjectWorldLocationToScreen(Head.GetLocation(),OnDeck) &&
                    OnDeck.X>.05*W && OnDeck.X<.95*W && OnDeck.Y>.10*H && OnDeck.Y<.91*H &&
                    ((Head.GetLocation()-View.Location)|View.Rotation.Vector())>View.PerspectiveNearClipPlane);
                Test.TestTrue(TEXT("The camera rides above and behind the visible moving head"),
                    Rig->Head->IsVisible() && Local.X<0. && Local.Size()<280. &&
                    (View.Rotation.Vector()|Head.GetUnitAxis(EAxis::X))>.97 && View.PerspectiveNearClipPlane>0.);
                Checked=true;
                break;
            }
            Test.TestTrue(TEXT("The selected turret exists in the scene"),Checked);
        }
    }
public:
    FAquilaCarrierViewPlaytest(FAutomationTestBase& T,AAquilaGameMode& G,AAquilaFlightPawn& P,const FString& Folder)
        : Test(T),Game(G),Pawn(P),Dir(Folder) {}
    virtual bool Update() override
    {
        if (++Ticks>2400) { Test.AddError(TEXT("Carrier camera timeout")); return true; }
        if (Wait>0) { --Wait; return false; }
        auto& C=Game.Campaign;
        switch(Stage)
        {
        case 0:
            if (Game.Session()==EAquilaSession::Menu)
            {
                Game.StartDuel(FAquilaDuelLoadout::Carriers(),true);
                Pawn.ResetSessionView();
            }
            ++Stage;
            break;
        case 1:
            if (C.BattleTime<2.5) return false;
            Pawn.WatchCarrier(Side);
            Pawn.ToggleCarrierTracking();
            Until=C.BattleTime+1.25;
            ++Stage;
            break;
        case 2:
            Measure();
            if (C.BattleTime<Until) return false;
            Frame(TEXT("Orbit"));
            ++Stage;
            break;
        case 3:
        {
            const double Before=Pawn.OrbitDistance;
            Pawn.ZoomObserver(1.f);
            Test.TestTrue(TEXT("Zoom holds lock"),Pawn.OrbitDistance<Before && Pawn.CarrierContact==0);
            Pawn.ZoomObserver(-1.f);
            Pawn.DragDesktopCamera({15.,4.},EKeys::RightMouseButton);
            Test.TestTrue(TEXT("Orbit drag releases target"),Pawn.CarrierContact==INDEX_NONE);
            Pawn.CycleCarrierMount(1);
            const int32 First=Pawn.CarrierMount;
            TSet<int32> Seats;
            for (int32 I=0; I<AquilaHulls::GunCount; ++I)
            {
                if (Pawn.CarrierGun()) Seats.Add(Pawn.CarrierMount);
                Pawn.CycleCarrierMount(1);
            }
            Test.TestTrue(TEXT("All fitted turrets available once before wrap"),Seats.Num()==60 && First==Pawn.CarrierMount);
            Pawn.CycleCarrierMount(-1);
            Pawn.CycleCarrierMount(1);
            Test.TestEqual(TEXT("Previous and next return to starting turret"),Pawn.CarrierMount,First);
            Pawn.ToggleCarrierTracking();
            Until=C.BattleTime+1.4;
            Test.AddInfo(FString::Printf(TEXT("Carrier seats | side %d | mounts %d | first %d"),Side,Seats.Num(),First));
            ++Stage;
            break;
        }
        case 4:
            Measure();
            if (C.BattleTime<Until) return false;
            Frame(TEXT("Turret"));
            ++Stage;
            break;
        case 5:
            Game.bPaused=true;
            Held=C.BattleTime;
            Pawn.WatchCarrierBridge();
            Wait=7;
            ++Stage;
            break;
        case 6:
            Test.TestTrue(TEXT("Visit the chosen bridge at the same instant"),Pawn.DuelVisitor &&
                Pawn.bOnGlacier==bool(Side) && C.BattleTime==Held && !Pawn.CarrierCamerasAvailable());
            Frame(TEXT("Bridge"));
            ++Stage;
            break;
        case 7:
            Pawn.LeaveDuelBridge();
            Wait=3;
            ++Stage;
            break;
        case 8:
            Test.TestTrue(TEXT("Return to same mount while paused"),!Pawn.DuelVisitor && C.BattleTime==Held &&
                Pawn.CarrierSide()==Side && Pawn.CarrierMount!=INDEX_NONE && Pawn.CarrierContact==0);
            Measure();
            Game.bPaused=false;
            Pawn.ClearCarrierLens();
            if (!Side) { Side=1; Stage=1; }
            else { Pawn.ToggleCarrierTracking(); ++Stage; }
            break;
        case 9:
            if (Pawn.FindCarrierTarget(0)<=0) return false;
            Pawn.NextCarrierTarget();
            Until=C.BattleTime+1.5;
            ++Stage;
            break;
        case 10:
            Measure();
            if (C.BattleTime<Until) return false;
            Frame(TEXT("Fighter"));
            ++Stage;
            break;
        case 11:
            Pawn.WatchCarrier(0);
            Side=0;
            if (Pawn.FindCarrierTarget(0)<=0) return false;
            Test.TestTrue(TEXT("Switching ships retains tracking"),Pawn.CarrierContact==0);
            Pawn.NextCarrierTarget();
            Until=C.BattleTime+1.5;
            ++Stage;
            break;
        case 12:
            Measure();
            if (C.BattleTime<Until) return false;
            Frame(TEXT("Fighter"));
            ++Stage;
            break;
        case 13:
        {
            Test.TestTrue(TEXT("Tracked both opposing flights"),Fighters>50);
            const int32 OldContact=Pawn.CarrierContact;
            Pawn.NextCarrierTarget();
            Test.TestTrue(TEXT("Cycle to a distinct live contact"),Pawn.CarrierContact!=OldContact &&
                Pawn.CarrierContactLive(Pawn.CarrierContact));
            Pawn.bCarrierDetails=true;
            Test.TestFalse(TEXT("Access full duel controls while following"),Pawn.CompactCarrierStatus());
            Pawn.bCarrierDetails=false;
            if (OldContact>0)
            {
                Pawn.CarrierContact=OldContact;
                C.DuelStats->Flight->Stores[1].Fighters[OldContact-1].Leg=EAquilaEscortLeg::Berthed;
                Pawn.UpdateCamera();
                Test.TestEqual(TEXT("Lost fighter falls back to opposing hull"),Pawn.CarrierContact,0);
            }
            Pawn.WatchCarrier(INDEX_NONE);
            Test.TestFalse(TEXT("Overview restores full simulator controls"),Pawn.CompactCarrierStatus());
            Test.TestTrue(TEXT("Overview clears mount and tracking"),Pawn.CarrierSide()==INDEX_NONE &&
                Pawn.CarrierContact==INDEX_NONE && Pawn.CarrierMount==INDEX_NONE && Pawn.CarrierNear<0.f);
            // Exercise losses after the real captures. Discard this isolated encounter immediately afterwards.
            Pawn.WatchCarrier(1);
            Pawn.CycleCarrierMount(1);
            Pawn.ToggleCarrierTracking();
            const int32 Item=C.Loadout.Sentinel.Rack->At(Pawn.CarrierMount);
            if (Item==INDEX_NONE) { Test.AddError(TEXT("Expected a fitted turret")); return true; }
            C.Guns[1].BrokenBarrels[Item]=3;
            Pawn.UpdateCamera();
            Pawn.ToggleCarrierTracking();
            Test.TestTrue(TEXT("A disabled mount drops and refuses tracking"),!Pawn.CarrierGunOnline() && Pawn.CarrierContact==INDEX_NONE);
            C.Loadout.Sentinel.Rack->Stock[Item].Mount=INDEX_NONE;
            Pawn.UpdateCamera();
            Test.TestTrue(TEXT("Removing the selected fitting restores orbit"),Pawn.CarrierMount==INDEX_NONE && Pawn.CarrierNear<0.f);
            Pawn.ReplayDuel();
            Test.TestTrue(TEXT("Replay clears spectator state"),Pawn.CarrierSide()==INDEX_NONE && !Pawn.bHideCarrierHud);
            Test.AddInfo(FString::Printf(TEXT("Carrier cameras | orbit %d | turret %d | fighters %d | max error %.4f px"),
                Orbits,Mounts,Fighters,Worst));
            return true;
        }
        }
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaCarrierCameraTest,"Aquila.Windows.CarrierCameras",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaCarrierCameraTest::RunTest(const FString&)
{
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    FString Dir,Saves,Wing;
    const TCHAR* Args=FCommandLine::Get();
    if (!TestTrue(TEXT("Isolated rendered simulator or menu"),Game && Pawn &&
        (Game->Session()==EAquilaSession::Menu || Game->Session()==EAquilaSession::Simulator) &&
        FParse::Param(Args,TEXT("AgentMode")) && FParse::Param(Args,TEXT("RenderOffscreen")) &&
        FParse::Value(Args,TEXT("AquilaSaveDir="),Saves) && !FPaths::IsRelative(Saves) &&
        FParse::Value(Args,TEXT("AquilaDuelDir="),Wing) && !FPaths::IsRelative(Wing) &&
        FParse::Value(Args,TEXT("AquilaArenaFrames="),Dir) && !FPaths::IsRelative(Dir))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaCarrierViewPlaytest(*this,*Game,*Pawn,Dir));
    return true;
}
#endif
