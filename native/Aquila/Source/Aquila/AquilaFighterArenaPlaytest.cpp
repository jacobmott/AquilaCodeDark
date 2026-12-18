#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaCrewArt.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Invoke the same session actions as the menu and spectator panel. Let the live
// game clock run the entire fight. No input events, posing or staged damage.
class FAquilaArenaPlaytest : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& Game;
    AAquilaFlightPawn& Pawn;
    FString Dir;
    int32 Stage=0, Wait=0, Checks=0;
    double HeldAt=0.;
    bool Framed=true, Volley=false, Burst=false, Offline=false, Breakup=false;
    bool Vertical=false, Scar=false;
    bool OfflineCamera=false;
    int32 TrackedFrames=0, AimFrames=0, FreeFrames=0;
    bool SeenOrbit=false, SeenPass=false, SeenTurret=false;
    double MarkerError=0.;

    void CheckTracking()
    {
        auto* PC=Pawn.GetWorld()->GetFirstPlayerController();
        int32 W,H;
        PC->GetViewportSize(W,H);
        const int32 Side=Pawn.ArenaView;
        const auto& A=Game.Arena.GetValue();
        const auto Choices=A.SpectatorTargets(Side,Pawn.ArenaSlot);
        if (Pawn.ArenaTarget==INDEX_NONE)
        {
            ++FreeFrames;
            Test.TestTrue(TEXT("No lock between contacts"),Pawn.ArenaMarker.IsZero() && Choices.IsEmpty());
            return;
        }
        FVector2D Point;
        const auto* Other=Pawn.EscortModels[(1-Side)*FAquilaCarrierStores::MaxFighters+Pawn.ArenaTarget].Get();
        const bool InView=PC->ProjectWorldLocationToScreen(Other->GetComponentLocation(),Point);
        const FVector2D Marker(Pawn.ArenaMarker.X*W,Pawn.ArenaMarker.Y*H);
        MarkerError=FMath::Max(MarkerError,(Point-Marker).Size());
        Test.TestTrue(TEXT("Marker follows the selected fighter in the rendered view"),
            InView && Choices.Contains(Pawn.ArenaTarget) && Pawn.ArenaMarker.Z>0. &&
            Point.X>0. && Point.X<W && Point.Y>H*.14 && Point.Y<H*.86 && MarkerError<2.);
        if (Pawn.ArenaLens==EAquilaArenaLens::Turret)
        {
            ++AimFrames;
            Test.TestTrue(TEXT("Only the current mount can supply its camera contact"),
                A.Mounts[Side][Pawn.ArenaSlot].TrackedFighter==Pawn.ArenaTarget &&
                (Point-FVector2D(W*.5,H*.5)).Size()<2.);
        }
        else
        {
            ++TrackedFrames;
            FVector2D Subject;
            Test.TestTrue(TEXT("Third person keeps the selected ship in the frame"),
                PC->ProjectWorldLocationToScreen(Pawn.EscortModels[Side*FAquilaCarrierStores::MaxFighters]->GetComponentLocation(),Subject) &&
                Subject.X>0. && Subject.X<W && Subject.Y>H*.14 && Subject.Y<H*.86);
        }
    }

    FTransform LocalCamera()
    {
        const auto& POV=Pawn.GetWorld()->GetFirstPlayerController()->PlayerCameraManager->GetCameraCacheView();
        const auto& Pose=Pawn.EscortModels[Pawn.ArenaView*FAquilaCarrierStores::MaxFighters]->GetComponentTransform();
        Test.TestTrue(TEXT("Onboard near plane belongs to the selected view"),POV.PerspectiveNearClipPlane>0.f &&
            POV.PerspectiveNearClipPlane<Pose.GetScale3D().X*.25);
        return FTransform(Pose.InverseTransformRotation(POV.Rotation.Quaternion()),Pose.InverseTransformPosition(POV.Location));
    }

    void CheckPilot()
    {
        const auto Local=LocalCamera();
        Test.TestTrue(TEXT("Look around the occupied seat without moving the pilot"),
            Local.GetLocation().Equals(AquilaCrewArt::Helmet(Pawn.ArenaView==1),.002) &&
            Local.GetRotation().Equals(Pawn.ArenaLook.Quaternion(),.001) &&
            Pawn.EscortIntact[Pawn.ArenaView*FAquilaCarrierStores::MaxFighters]->GetChildComponent(0)->IsVisible());
    }

    void CheckTurret()
    {
        const auto Local=LocalCamera();
        const auto& M=Game.Arena->Mounts[Pawn.ArenaView][Pawn.ArenaSlot];
        const FVector Center=M.Base+FVector::UpVector*(Pawn.ArenaSlot==2 ? -.85 : .85);
        Test.TestTrue(TEXT("Camera stays by the selected turret and faces along its moving barrel"),
            FVector::Distance(Local.GetLocation(),Center)<5.9 &&
            (Local.GetRotation().GetAxisX() | (Center+M.Aim*12.-Local.GetLocation()).GetSafeNormal())>.999);
    }

    void Frame(const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),true,false);
        Wait=3;
    }

public:
    FAquilaArenaPlaytest(FAutomationTestBase& InTest,AAquilaGameMode& G,AAquilaFlightPawn& P,const FString& Folder)
        : Test(InTest),Game(G),Pawn(P),Dir(Folder) {}

    virtual bool Update() override
    {
        if (++Checks>16000) { Test.AddError(TEXT("Arena did not settle")); return true; }
        if (Wait>0) { --Wait; return false; }
        if (Stage==0)
        {
            if (Game.Session()==EAquilaSession::Menu) Frame(TEXT("menu"));
            else if (Game.Arena)
            {
                if (Game.Arena->Time<1.4) return false;
                Test.TestTrue(TEXT("Direct launch runs the arena"),Game.Arena->Time>0.);
                Frame(TEXT("direct"));
            }
            else Frame(TEXT("carrier"));
            ++Stage;
            return false;
        }
        if (Stage==1)
        {
            Pawn.OpenArena();
            ++Stage;
            return false;
        }
        if (Stage==17)
        {
            Test.TestTrue(TEXT("Menu restored with no stray fighters"),Game.Session()==EAquilaSession::Menu &&
                !Game.Arena && !Game.ArenaDraft && Pawn.ArenaPods->GetInstanceCount()==0 &&
                Pawn.ShipRoot->IsVisible() && !Pawn.EscortModels[0]->IsVisible() &&
                !Pawn.EscortModels[FAquilaCarrierStores::MaxFighters]->IsVisible());
            Game.StartDuel(FAquilaDuelLoadout::Carriers(),true);
            Pawn.ResetSessionView();
            ++Stage;
            return false;
        }
        if (Stage==18)
        {
            Test.TestTrue(TEXT("Carrier duel still starts with both ships"),Game.Session()==EAquilaSession::Simulator &&
                Game.Campaign.DuelStats && Game.Campaign.DuelStats->Flight && Game.Campaign.BattleTime>0. &&
                Pawn.ShipRoot->IsVisible() && Pawn.EnemyRoot->IsVisible());
            return true;
        }
        if (!Game.Arena || Game.Session()!=EAquilaSession::FighterArena || Game.Campaign.DuelStats ||
            Game.Campaign.bBattle || Game.Servicing || Pawn.ShipRoot->IsVisible() || Pawn.EnemyRoot->IsVisible())
        {
            Test.AddError(TEXT("Fighters must fly alone"));
            return true;
        }
        const auto& A=Game.Arena.GetValue();
        if ((Stage==5 || Stage==7) && Pawn.ArenaView!=INDEX_NONE && Pawn.ArenaLens==EAquilaArenaLens::Orbit)
        {
            auto* PC=Pawn.GetWorld()->GetFirstPlayerController();
            int32 Width,Height;
            PC->GetViewportSize(Width,Height);
            const auto& Pose=Pawn.EscortModels[Pawn.ArenaView*FAquilaCarrierStores::MaxFighters]->GetComponentTransform();
            for (const FVector Point : {FVector(20.,0.,-3.),FVector(-25.,0.,1.)})
            {
                FVector2D Screen;
                Test.TestTrue(TEXT("Follow view keeps nose and engine glow clear of controls"),
                    PC->ProjectWorldLocationToScreen(Pose.TransformPosition(Point),Screen) &&
                    Screen.X>0. && Screen.X<Width && Screen.Y>Height*.13 && Screen.Y<Height*.88);
            }
        }
        if (Pawn.ArenaView==INDEX_NONE && Stage<8)
        {
            auto* PC=Pawn.GetWorld()->GetFirstPlayerController();
            int32 Width,Height;
            PC->GetViewportSize(Width,Height);
            for (int32 Index : {0,FAquilaCarrierStores::MaxFighters})
            {
                FVector2D Screen;
                Framed &= PC->ProjectWorldLocationToScreen(Pawn.EscortModels[Index]->GetComponentLocation(),Screen) &&
                    Screen.X>0. && Screen.X<Width && Screen.Y>Height*.12 && Screen.Y<Height*.88;
            }
        }
        switch (Stage)
        {
        case 2:
            if (A.Time<.35) break;
            Test.TestTrue(TEXT("Two upper turrets per fighter and no path dots by default"),
                Pawn.ArenaPods->GetInstanceCount()==4 && !Pawn.bArenaPaths);
            for (int32 Index : {0,FAquilaCarrierStores::MaxFighters})
                Test.TestTrue(TEXT("Visible fighter, seated pilot and active shield"),Pawn.EscortIntact[Index] &&
                    Pawn.EscortIntact[Index]->IsVisible() && Pawn.EscortIntact[Index]->GetLastRenderTimeOnScreen()>0.f &&
                    Pawn.EscortIntact[Index]->GetNumChildrenComponents()>0 &&
                    Pawn.EscortIntact[Index]->GetChildComponent(0)->IsVisible() && Pawn.EscortShields[Index]->IsVisible());
            Frame(TEXT("exchange"));
            ++Stage;
            break;
        case 3:
            if (!Volley && !A.PulseTrails.IsEmpty())
            {
                Volley=true;
                Frame(TEXT("turrets"));
                break;
            }
            if (!Burst && Volley && Pawn.EscortImpacts->GetInstanceCount()>0)
            {
                Burst=true;
                Frame(TEXT("shield"));
                break;
            }
            if (A.Time<2.44) break;
            Frame(TEXT("pass"));
            ++Stage;
            break;
        case 4:
            Pawn.WatchArena(0);
            Game.Command(8);
            HeldAt=A.Time;
            Wait=5;
            ++Stage;
            break;
        case 5:
            Test.TestTrue(TEXT("Pause holds all simulation time"),A.Time==HeldAt);
            Game.Command(8);
            Game.bSlowArena=true;
            Frame(TEXT("delta"));
            ++Stage;
            break;
        case 6:
            Test.TestTrue(TEXT("Quarter speed advances at the selected rate"),A.Time>HeldAt && A.Time-HeldAt<.08);
            Game.bSlowArena=false;
            Pawn.WatchArena(1);
            Frame(TEXT("glacier"));
            ++Stage;
            break;
        case 7:
            if (Pawn.ArenaLens==EAquilaArenaLens::Turret && !OfflineCamera)
            {
                CheckTurret();
                Test.TestFalse(TEXT("Camera remains with the failed fitting"),A.Mounts[Pawn.ArenaView][Pawn.ArenaSlot].Online());
                Pawn.ToggleArenaTracking();
                Test.TestFalse(TEXT("No lock on a disabled mount"),Pawn.bArenaTracking);
                OfflineCamera=true;
                Frame(TEXT("disabledView"));
                break;
            }
            if (!Vertical && FMath::Abs(A.Pilot(0).Position.Z-A.Pilot(1).Position.Z)>A.Unit*230.)
            {
                Vertical=true;
                Frame(TEXT("vertical"));
                break;
            }
            if (!Scar && Pawn.ArenaView!=INDEX_NONE && Pawn.ArenaScorch->GetInstanceCount()>0)
            {
                const auto& Sites=A.Scars[Pawn.ArenaView];
                if (!Sites.IsEmpty() && A.Time-Sites[0].At>2.0)
                {
                    Test.TestTrue(TEXT("Cold breach remains after the impact cloud fades"),
                        Pawn.ArenaEmbers->GetInstanceCount()>0 && A.Pilot(Pawn.ArenaView).Flying());
                    Scar=true;
                    Frame(TEXT("scar"));
                    break;
                }
            }
            Pawn.WatchArena(INDEX_NONE);
            if (!Offline && A.FinishedAt<0.)
            {
                for (const auto& Row : A.Mounts)
                    for (const auto& M : Row)
                        if (!M.Online() && A.Time-M.DisabledAt>.08) Offline=true;
                if (Offline)
                {
                    Frame(TEXT("offline"));
                    for (int32 Side=0; Side<2; ++Side)
                        for (int32 Slot=0; Slot<FAquilaArenaFit::Slots; ++Slot)
                            if (!A.Mounts[Side][Slot].Online())
                            {
                                Pawn.WatchArena(Side);
                                Pawn.SelectArenaLens(EAquilaArenaLens::Turret,Slot);
                                return false;
                            }
                    break;
                }
            }
            if (!Breakup && Pawn.EscortFlares->GetInstanceCount()>0 &&
                FMath::Max(A.Pilot(0).WreckAge,A.Pilot(1).WreckAge)>.24)
            {
                Breakup=true;
                Frame(TEXT("breakup"));
                break;
            }
            if (!Scar && A.FinishedAt<0.)
            {
                for (int32 Side=0; Side<2; ++Side)
                    if (A.Scars[Side].Num()>=3 && A.Pilot(Side).Flying() && A.Time-A.Scars[Side][0].At>5.)
                    {
                        Pawn.WatchArena(Side);
                        Test.AddInfo(FString::Printf(TEXT("Scars | side %d | count %d | %.3f s | first %.3f s"),
                            Side,A.Scars[Side].Num(),A.Time,A.Scars[Side][0].At));
                        Wait=2;
                        break;
                    }
            }
            if (A.FinishedAt<0. || A.Time<A.FinishedAt+1.) break;
            Test.TestTrue(TEXT("Vertical crossing and lingering damage observed"),Vertical && Scar);
            Test.TestTrue(TEXT("Pulse streaks, shield impacts, disabled fitting and breakup rendered"),Volley && Burst && Offline && OfflineCamera && Breakup);
            Test.TestTrue(TEXT("Overview keeps both fighters framed through the fight"),Framed);
            Test.TestTrue(TEXT("Live ammunition settled the fight"),A.FinishedAt<A.Limit && A.Rounds.IsEmpty() &&
                A.Wings[0].GunFighterHits && A.Wings[1].GunFighterHits && (!A.Pilot(0).Flying() || !A.Pilot(1).Flying()));
            Test.AddInfo(FString::Printf(TEXT("Arena finished | %s | %.3f s | checks %d"),*A.Result(),A.FinishedAt,Checks));
            Frame(TEXT("result"));
            ++Stage;
            break;
        case 8:
            Pawn.OpenArena(Game.Arena->bSwap);
            Test.TestTrue(TEXT("Replay resets both fighters"),Game.Arena->Time==0. && !Game.Arena->bSwap &&
                Game.Arena->Scars[0].IsEmpty() && Game.Arena->Scars[1].IsEmpty() &&
                Game.Arena->PulseTrails.IsEmpty() && Game.Arena->Pilot(0).Impacts.IsEmpty() &&
                Game.Arena->Pilot(1).Impacts.IsEmpty() &&
                Game.Arena->Pilot(0).Hull==FAquilaFighter::FullHull && Game.Arena->Pilot(1).Hull==FAquilaFighter::FullHull &&
                Game.Arena->Pilot(0).ShotsLeft==FAquilaFighter::Magazine && Game.Arena->Pilot(1).ShotsLeft==FAquilaFighter::Magazine);
            for (const auto& Row : Game.Arena->Mounts)
                for (const auto& M : Row) Test.TestTrue(TEXT("Replay restores the mounts"),M.Online());
            Pawn.WatchArena(0);
            Stage=19;
            break;
        case 19:
            if (A.PulseShots(0)<2 && A.Time<2.) break;
            Test.TestTrue(TEXT("Opening pair flash together"),A.Time-A.Mounts[0][0].Last<.2 && A.Time-A.Mounts[0][1].Last<.2);
            Test.TestTrue(TEXT("Both wing flares visible with the belly slot empty"),Pawn.ArenaFlashes.Num()==6 &&
                Pawn.ArenaScorch->GetInstanceCount()==0 && Pawn.ArenaEmbers->GetInstanceCount()==0 &&
                Pawn.ArenaFlashes[0]->IsVisible() && Pawn.ArenaFlashes[1]->IsVisible() && !Pawn.ArenaFlashes[2]->IsVisible());
            Frame(TEXT("wings"));
            ++Stage;
            break;
        case 20:
            Game.Command(8);
            HeldAt=A.Time;
            Pawn.SelectArenaLens(EAquilaArenaLens::Turret,0);
            Stage=30;
            Wait=2;
            break;
        case 30:
            CheckTurret();
            Test.TestTrue(TEXT("Live shot visible from the wing camera"),Pawn.ArenaFlashes[0]->IsVisible());
            Frame(TEXT("wingView"));
            ++Stage;
            break;
        case 31:
            Pawn.ToggleArenaTracking();
            Wait=3;
            Stage=48;
            break;
        case 48:
            CheckTracking();
            Test.TestTrue(TEXT("Paused wing camera centers its own target during the opening shot"),
                Pawn.ArenaTarget==0 && Pawn.ArenaSlot==0 && A.Time==HeldAt);
            Frame(TEXT("trackTurret"));
            Stage=49;
            break;
        case 49:
            Pawn.SelectArenaLens(EAquilaArenaLens::Pilot);
            Wait=3;
            Stage=32;
            break;
        case 32:
            CheckPilot();
            Pawn.ToggleArenaTracking();
            Test.TestFalse(TEXT("The seat has independent look only"),Pawn.bArenaTracking);
            Frame(TEXT("deltaPilot"));
            ++Stage;
            break;
        case 33:
            Pawn.WatchArena(1);
            Wait=3;
            ++Stage;
            break;
        case 34:
            CheckPilot();
            Frame(TEXT("glacierPilot"));
            ++Stage;
            break;
        case 35:
            Pawn.DragArenaCamera(FVector2D(210.,75.),FKey());
            Wait=3;
            ++Stage;
            break;
        case 36:
            CheckPilot();
            Test.TestTrue(TEXT("Independent seated look"),Pawn.ArenaLook.Yaw>60. && Pawn.ArenaLook.Pitch<-20.);
            Frame(TEXT("glance"));
            ++Stage;
            break;
        case 37:
            Pawn.SelectArenaLens(EAquilaArenaLens::Turret,1);
            Wait=2;
            ++Stage;
            break;
        case 38:
            CheckTurret();
            Frame(TEXT("rearView"));
            ++Stage;
            break;
        case 39:
            Pawn.SelectArenaLens(EAquilaArenaLens::Orbit);
            Pawn.ZoomArenaCamera(-60.f);
            Test.TestTrue(TEXT("Orbit can pull back to three kilometres"),Pawn.ArenaRadius==3000.);
            Pawn.ZoomArenaCamera(60.f);
            Test.TestTrue(TEXT("Orbit stops outside the hull"),Pawn.ArenaRadius==36.);
            Pawn.ZoomArenaCamera(-4.f);
            Pawn.DragArenaCamera(FVector2D(-310.,15.),FKey());
            Wait=3;
            ++Stage;
            break;
        case 40:
        {
            const auto& POV=Pawn.GetWorld()->GetFirstPlayerController()->PlayerCameraManager->GetCameraCacheView();
            const auto& Pose=Pawn.EscortModels[FAquilaCarrierStores::MaxFighters]->GetComponentTransform();
            const FVector Center=Pose.TransformPosition(FVector(-3.,0.,0.));
            Test.TestTrue(TEXT("Orbit, switching aircraft and looking around leave the simulation paused"),
                A.Time==HeldAt && Pawn.ArenaLook.Yaw<-90. && POV.PerspectiveNearClipPlane<0.f &&
                FMath::IsNearlyEqual(FVector::Distance(POV.Location,Center),Pawn.ArenaRadius*Pose.GetScale3D().X,.05) &&
                (POV.Rotation.Vector() | (Center-POV.Location).GetSafeNormal())>.999);
            Frame(TEXT("orbit"));
            ++Stage;
            break;
        }
        case 41:
            Pawn.ToggleArenaTracking();
            Pawn.ZoomArenaCamera(-1.f);
            Test.TestTrue(TEXT("Zoom keeps the lock during pause"),Pawn.bArenaTracking && Pawn.ArenaRadius>90. && A.Time==HeldAt);
            Pawn.DragArenaCamera(FVector2D(10.,0.),FKey());
            Test.TestTrue(TEXT("Orbit drag returns to manual look"),!Pawn.bArenaTracking && Pawn.ArenaTarget==INDEX_NONE);
            Pawn.SetArenaOrbit(false);
            Game.Command(8);
            Pawn.WatchArena(1);
            Stage=21;
            break;
        case 21:
            if (A.Time<1.04) break;
            Test.TestTrue(TEXT("Glacier shield contact in follow view"),A.Time-A.Pilot(1).LastShieldHit<.5 &&
                Pawn.EscortImpacts->GetInstanceCount()>0);
            Frame(TEXT("contact"));
            ++Stage;
            break;
        case 22:
            Pawn.WatchArena(0);
            Pawn.SelectArenaLens(EAquilaArenaLens::Orbit);
            Pawn.ToggleArenaTracking();
            Stage=44;
            break;
        case 44:
            CheckTracking();
            if (!SeenOrbit && A.Time>=1.5) { SeenOrbit=true; Frame(TEXT("trackOrbit")); break; }
            if (!SeenPass && A.Time>=2.57) { SeenPass=true; Frame(TEXT("trackPass")); break; }
            if (A.Time<6.) break;
            Pawn.SelectArenaLens(EAquilaArenaLens::Turret,0);
            ++Stage;
            break;
        case 45:
            CheckTracking();
            if (Pawn.ArenaTarget!=INDEX_NONE && A.Time-A.Mounts[0][0].Last<.12) SeenTurret=true;
            if (A.Time<12.) break;
            Pawn.WatchArena(1);
            Pawn.SelectArenaLens(EAquilaArenaLens::Orbit);
            ++Stage;
            break;
        case 46:
            CheckTracking();
            if (A.Time<15.7) break;
            Test.TestTrue(TEXT("Orbit, firing and loss of contact all observed"),
                SeenOrbit && SeenPass && SeenTurret && TrackedFrames>210 && AimFrames>5 && FreeFrames>0);
            Test.AddInfo(FString::Printf(TEXT("Tracking | orbit %d | turret %d | no contact %d | max error %.4f px"),
                TrackedFrames,AimFrames,FreeFrames,MarkerError));
            Frame(TEXT("trackGlacier"));
            ++Stage;
            break;
        case 47:
            Pawn.OpenArena(true);
            Test.TestFalse(TEXT("Swap clears observer tracking"),Pawn.bArenaTracking);
            Wait=30;
            Stage=9;
            break;
        case 9:
            if (A.Time<.5) break;
            Test.TestTrue(TEXT("Fresh opposing starts"),A.bSwap && A.Time>0. && A.Pilot(0).Position.X>0.);
            Game.ArenaDraft=A.Loadout;
            HeldAt=A.Time;
            Wait=4;
            ++Stage;
            break;
        case 10:
            Test.TestTrue(TEXT("Equipment pauses the exact fight"),Game.ArenaDraft && A.Time==HeldAt);
            Game.ArenaDraft.Reset();
            ++Stage;
            break;
        case 11:
            Test.TestTrue(TEXT("Cancel resumes the same fight"),A.Time>HeldAt && A.bSwap);
            Game.ArenaDraft=A.Loadout;
            for (auto& Fit : Game.ArenaDraft->Side)
                Fit.Mount[2]=EAquilaArenaTurret::Echo;
            Game.ArenaDraft->Side[0].Armor=16;
            Game.ArenaDraft->Side[1].bShieldPlus=true;
            Wait=5;
            ++Stage;
            break;
        case 12:
            Frame(TEXT("equipment"));
            ++Stage;
            break;
        case 13:
            Pawn.OpenArena(true,true);
            Pawn.WatchArena(0);
            Pawn.SetArenaOrbit(true);
            ++Stage;
            break;
        case 14:
            // Check full charges before the new, faster opening shots arrive.
            if (A.Time<.35) break;
            Test.TestTrue(TEXT("Underneath view, six fittings and independent upgrades"),
                !Game.ArenaDraft && Pawn.ArenaPods->GetInstanceCount()==6 && A.Armor[0]==16. &&
                A.Armor[1]==8. && A.Pilot(1).Shield==18. && A.Pilot(0).Shield==12.);
            Frame(TEXT("belly"));
            ++Stage;
            break;
        case 15:
            Pawn.SelectArenaLens(EAquilaArenaLens::Turret,2);
            Wait=3;
            Stage=42;
            break;
        case 42:
            CheckTurret();
            Frame(TEXT("bellyView"));
            ++Stage;
            break;
        case 43:
            Pawn.OpenArena(false);
            Test.TestTrue(TEXT("Swap keeps the fitted pair"),
                Game.Arena->Loadout.Side[0].Mount[2]==EAquilaArenaTurret::Echo && Game.Arena->Pilot(1).Shield==18.);
            Game.ArenaDraft=FAquilaArenaLoadout::Original();
            Pawn.OpenArena(false,true);
            Wait=8;
            Stage=16;
            break;
        case 16:
            Test.TestTrue(TEXT("Fresh equipment clears the onboard camera"),Pawn.ArenaView==INDEX_NONE && Pawn.ArenaNear<0.f);
            Pawn.WatchArena(0);
            Pawn.SelectArenaLens(EAquilaArenaLens::Turret,0);
            Test.TestTrue(TEXT("Empty fitting has no camera"),Pawn.ArenaLens==EAquilaArenaLens::Orbit && !Pawn.HasArenaMount(0));
            Test.TestTrue(TEXT("Original pair clears all extra parts"),Pawn.ArenaPods->GetInstanceCount()==0 &&
                A.Armor[0]==0. && A.Armor[1]==0. && A.Loadout.Side[1].Shield()==12.);
            Game.ReturnToMenu();
            Pawn.ResetSessionView();
            ++Stage;
            break;
        }
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaArenaWindowsTest,"Aquila.Windows.FighterArena",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaArenaWindowsTest::RunTest(const FString&)
{
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    FString Dir, Saves;
    const TCHAR* Args=FCommandLine::Get();
    if (!TestTrue(TEXT("Isolated rendered arena, menu or simulator"),Game && Pawn &&
        (Game->Arena || Game->Session()==EAquilaSession::Menu || Game->Session()==EAquilaSession::Simulator) &&
        FParse::Param(Args,TEXT("RenderOffscreen")) && FParse::Value(Args,TEXT("AquilaSaveDir="),Saves) &&
        !FPaths::IsRelative(Saves) && FParse::Value(Args,TEXT("AquilaArenaFrames="),Dir) && !FPaths::IsRelative(Dir))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaArenaPlaytest(*this,*Game,*Pawn,Dir));
    return true;
}
#endif
