#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaTurretSupply.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaFeedContinuityTest,"Aquila.Combat.TurretFeedContinuity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaFeedContinuityTest::RunTest(const FString&)
{
    FAquilaTurretSupply S;
    S.UseRound(0);
    S.Advance(.3);
    const auto Partial=S;
    S.bFeed=false;
    S.Advance(12.);
    TestTrue(TEXT("Interrupting an active delivery preserves its reserve, round and exact progress"),
        S.Destination==0 && S.Reserve==11 && S.Progress==Partial.Progress && !S.Loaded[0]);
    TestEqual(TEXT("A working barrel can finish its previously loaded round"),S.AvailableBarrel(0),1);
    S.UseRound(1);
    TestEqual(TEXT("Two empty barrels produce no shot"),S.AvailableBarrel(1),INDEX_NONE);
    S.BarrelWorks[0]=false;
    S.bFeed=true;
    S.Advance(.4);
    TestTrue(TEXT("Delivery after a barrel failure reaches its working twin exactly once"),
        S.Loaded[1] && !S.Loaded[0] && S.Delivered==1 && S.Reserve==11 && S.Destination==INDEX_NONE);
    S.bPower=false;
    TestEqual(TEXT("No power prevents a loaded barrel from firing"),S.AvailableBarrel(1),INDEX_NONE);
    S.SpillLocalRounds();
    S.SpillLocalRounds();
    TestTrue(TEXT("A repeated spill removes only rounds still at the gun"),S.Spilled==1 && S.Reserve==11);
    S.bPower=true;
    S.Advance(50.);
    TestTrue(TEXT("A broken loader cannot draw more rounds"),!S.Loaded[1] && S.Destination==INDEX_NONE && S.Reserve==11);
    return true;
}

#if PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaGunRig.h"
#include "AquilaTurretTrial.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

class FAquilaTurretTrialFrames : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaFlightPawn* Pawn;
    AAquilaTurretTrial* Station=nullptr;
    AAquilaGameMode* Game;
    FString Folder,Pending;
    int32 Take=0,Frame=0,FiredAtContact[2]={},StoppedShots=0,ArcFrames=0,DarkFrames=0;
    int32 WireCapture=INDEX_NONE;
    double RequestedAt=0,WarmUntil=0,OriginalTime=0;
    bool bMeasuredHit=false,bLastDeck=false,bPreparingControls=false,bControlsCaptured=false;
    const TCHAR* Names[9]={TEXT("feed"),TEXT("shield"),TEXT("armor"),TEXT("breach"),TEXT("barrel"),TEXT("power"),TEXT("spill"),TEXT("ignition"),TEXT("exchange")};
    void Stop()
    {
        Pawn->CloseTurretTrial();
        Pawn->SetActorTickEnabled(true);
        Test.TestTrue(TEXT("Back to fitting restores the original simulator and viewport"),
            Game->Session()==EAquilaSession::Simulator && Game->bFittingOpen && !Pawn->TrialStation &&
            Pawn->GetWorld()->GetFirstPlayerController()->GetViewTarget()==Pawn && Game->Campaign.BattleTime==OriginalTime);
    }
    void Start()
    {
        Station->Restart(EAquilaTrialCase(Take));
        Station->InspectGun(Take!=0);
        Station->SetCutaway(Take!=8);
        Station->bTour=false;
        Station->bPaused=false;
        Frame=0; bMeasuredHit=false; StoppedShots=0; ArcFrames=DarkFrames=0;
        WarmUntil=FPlatformTime::Seconds()+(Take==0 ? 1.4 : .15);
    }
    void Measure()
    {
        const auto& S=Station->Range.TrialSupply.GetValue();
        const bool Arc=Station->Arcs.ContainsByPredicate([](const auto& Part){return Part->GetVisibleFlag();});
        if (S.bPower)
            Test.TestTrue(TEXT("A live power unit has neither damage arcs nor electrical smoke"),
                !Arc && !(Station->PowerVent && Station->PowerVent->GetVisibleFlag()));
        else
        {
            if (Arc) ++ArcFrames;
            else ++DarkFrames;
            if (Station->Range.BattleTime-Station->HitTime<4.)
                Test.TestTrue(TEXT("A breached and failed power unit vents from inside the opening"),Station->PowerVent && Station->PowerVent->GetVisibleFlag());
        }
        const int32 Sum=S.Reserve+int32(S.Loaded[0])+int32(S.Loaded[1])+int32(S.Destination!=INDEX_NONE)+S.Spilled+S.Fired[0]+S.Fired[1];
        if (Sum!=(Take==0 ? 13 : 14)) Test.AddError(TEXT("Magazine conservation failed"));
        if (Station->HitTime>=0 && !bMeasuredHit)
        {
            FiredAtContact[0]=S.Fired[0]; FiredAtContact[1]=S.Fired[1]; bMeasuredHit=true;
        }
        if (Take==0 && Frame==54) StoppedShots=S.Fired[0]+S.Fired[1];
        if (Take==0 && Frame==98)
            Test.TestTrue(TEXT("The interrupted gun fired its loaded rounds, then stayed silent with reserve aboard"),
                StoppedShots==2 && S.Fired[0]+S.Fired[1]==StoppedShots && !S.bFeed && S.Reserve>0);
    }
    void CheckCase()
    {
        const auto& S=Station->Range.TrialSupply.GetValue();
        if (!S.bPower)
        {
            Test.TestTrue(TEXT("The exposed terminal sparks intermittently"),ArcFrames>0 && DarkFrames>0);
            Test.AddInfo(FString::Printf(TEXT("Electrical damage %s | arc frames %d | dark intervals sampled %d"),Names[Take],ArcFrames,DarkFrames));
        }
        if (Take==8)
        {
            const auto& Stats=Station->Range.DuelStats.GetValue();
            Test.TestTrue(TEXT("Both real batteries scored hits during the exchange"),Stats.Shots[0].Hits>0 && Stats.Shots[1].Hits>0);
            Test.TestTrue(TEXT("One working barrel returned fire between two incoming hits"),
                Station->ExchangeStage==2 && S.Fired[1]>Station->SurvivingShotsAtFirst && !S.BarrelWorks[0]);
            Test.TestTrue(TEXT("The second contact opened this ship's fitted receiver and stopped its gun"),
                Station->Contact==EAquilaTrialContact::Loader && Station->bBreached && !S.bPower && S.Spilled>0 &&
                Station->Rig->Head->GetStaticMesh()==Station->OpenShell);
            Test.AddInfo(FString::Printf(TEXT("Live turret exchange: hull hits %d / %d; returned shots %d; spilled rounds %d"),
                Stats.Shots[0].Hits,Stats.Shots[1].Hits,S.Fired[1]-Station->SurvivingShotsAtFirst,S.Spilled));
            return;
        }
        const EAquilaTrialContact Expected[]={EAquilaTrialContact::None,EAquilaTrialContact::Shield,EAquilaTrialContact::Armor,
            EAquilaTrialContact::Empty,EAquilaTrialContact::BarrelA,EAquilaTrialContact::Power,EAquilaTrialContact::Loader,EAquilaTrialContact::Loader};
        Test.TestTrue(FString::Printf(TEXT("%s resolves the actual protected layer or posed piece"),Names[Take]),Station->Contact==Expected[Take]);
        if (!Take)
            Test.TestTrue(TEXT("Automatic feed resumes and launches more real rounds"),
                S.bFeed && S.Delivered>=3 && S.Fired[0]+S.Fired[1]>StoppedShots && Station->Range.DuelStats->Shots[0].Hits>0);
        if (Take==1 || Take==2)
            Test.TestTrue(TEXT("A shield or armor stop leaves the closed shell and both barrels working"),
                !Station->bBreached && Station->Rig->Head->GetStaticMesh()==Station->ClosedShell && S.Fired[0]>0 && S.Fired[1]>0);
        if (Take==3)
            Test.TestTrue(TEXT("A genuine open receiver can expose two working barrels"),
                Station->OpenShell && Station->OpenShell!=Station->ClosedShell && Station->Rig->Head->GetStaticMesh()==Station->OpenShell &&
                S.bPower && S.bLoader && S.Fired[0]>FiredAtContact[0] && S.Fired[1]>FiredAtContact[1]);
        if (Take==4)
            Test.TestTrue(TEXT("Only the surviving barrel launches shots after contact"),
                !S.BarrelWorks[0] && S.BarrelWorks[1] && S.Fired[0]==FiredAtContact[0] && S.Fired[1]>FiredAtContact[1] &&
                Station->Rig->Barrels[0]->GetStaticMesh()->GetName()==TEXT("StumpB") &&
                Station->Rig->Barrels[1]->GetStaticMesh()->GetName()==TEXT("BurstBarrelA"));
        if (Take==5 || Take==7)
            Test.TestTrue(TEXT("The broken power state suppresses both actual firing events"),
                !S.bPower && S.Fired[0]==FiredAtContact[0] && S.Fired[1]==FiredAtContact[1]);
        if (Take>=6)
            Test.TestTrue(TEXT("Only local ammunition is lost and the magazine retains its store"),
                S.Spilled==2 && S.Reserve==12 && !S.bLoader && S.BarrelWorks[0]==(Take==6));
        Test.AddInfo(FString::Printf(TEXT("Trial %s | contact %d | reserve %d | delivered %d | shots %d %d | spilled %d | target hits %d"),
            Names[Take],int32(Station->Contact),S.Reserve,S.Delivered,S.Fired[0],S.Fired[1],S.Spilled,Station->Range.DuelStats->Shots[0].Hits));
    }
public:
    FAquilaTurretTrialFrames(FAutomationTestBase& InTest,AAquilaFlightPawn* P,AAquilaGameMode* G,FString Dir)
        : Test(InTest),Pawn(P),Game(G),Folder(MoveTemp(Dir)) {}
    virtual bool Update() override
    {
        if (!Station)
        {
            if (!Pawn->TrialStation) Pawn->OpenTurretTrial();
            Station=Pawn->TrialStation;
            if (!Test.TestNotNull(TEXT("Fitting opens the native turret trial"),Station)) return true;
            OriginalTime=Game->Campaign.BattleTime;
            Pawn->SetActorTickEnabled(false);
            Test.TestTrue(TEXT("The selected carrier's fitted gun, two barrels and cutaway are loaded"),
                Station->Rig && Station->Rig->Barrels.Num()==2 && Station->OpenShell && Station->Stores.Num()==12);
            const TCHAR* Ship=FParse::Param(FCommandLine::Get(),TEXT("AquilaGlacierTurretTrial")) ? TEXT("Glacier") : TEXT("Delta");
            const FString ShipKit=FString::Printf(TEXT("/CarrierRig/%s/"),Ship);
            Test.TestTrue(TEXT("The trial contains the requested carrier's real fitted twin"),
                Station->Rig && Station->Rig->Head && Station->Rig->Head->GetStaticMesh()->GetPathName().Contains(ShipKit));
            Start();
            return false;
        }
        if (!Pending.IsEmpty() && (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0))
        {
            if (FPlatformTime::Seconds()-RequestedAt<12.) return false;
            Test.AddError(TEXT("Timed out saving the packaged viewport.")); Stop(); return true;
        }
        Pending.Reset();
        if (Take==5 && WireCapture>=0 && WireCapture<3)
        {
            // Freeze simulation and camera for three captures; change only the named effect.
            Station->RenderStation();
            APlayerCameraManager* Camera=Pawn->GetWorld()->GetFirstPlayerController()->PlayerCameraManager;
            Camera->SetGameCameraCutThisFrame();
            Camera->UpdateCamera(0.f);
            if (WireCapture==1)
                for (const auto& Arc : Station->Arcs) Arc->SetVisibility(false);
            if (WireCapture==2) Station->PowerVent->SetVisibility(false);
            const TCHAR* WireNames[]={TEXT("wire-on.png"),TEXT("wire-arc-off.png"),TEXT("wire-smoke-off.png")};
            Pending=Folder/WireNames[WireCapture++];
            RequestedAt=FPlatformTime::Seconds();
            FScreenshotRequest::RequestScreenshot(Pending,false,false);
            return false;
        }
        if (bControlsCaptured) { Stop(); return true; }
        if (bLastDeck && !bPreparingControls)
        {
            Station->Restart(EAquilaTrialCase::Supply);
            Station->SetCutaway(true);
            Pawn->GetWorld()->GetFirstPlayerController()->PlayerCameraManager->UpdateCamera(0.f);
            WarmUntil=FPlatformTime::Seconds()+.4;
            bPreparingControls=true;
            return false;
        }
        if (FPlatformTime::Seconds()<WarmUntil) return false;
        if (bPreparingControls)
        {
            Pending=Folder/TEXT("cutaway-controls.png");
            RequestedAt=FPlatformTime::Seconds();
            FScreenshotRequest::RequestScreenshot(Pending,true,false);
            bControlsCaptured=true;
            return false;
        }
        const int32 Count=Take==8 ? 240 : Take==0 ? 167 : 112;
        if (Frame==Count)
        {
            CheckCase();
            if (++Take<9) { Start(); return false; }
            Station->InspectGun(false);
            Station->SetCutaway(false);
            Test.TestTrue(TEXT("Carrier deck uses the real hull and hides the magazine section"),
                Station->Hull->GetVisibleFlag() && !Station->Section->GetVisibleFlag());
            const auto& Covers=Station->Hull->GetAttachChildren();
            Test.TestTrue(TEXT("The other 59 mounts keep their closed deck covers"),
                Covers.Num()==59 && !Covers.ContainsByPredicate([](const auto& C){ return !C->GetVisibleFlag(); }));
            Pending=Folder/TEXT("carrier-deck.png");
            bLastDeck=true;
        }
        else
        {
            Station->Advance(1./24.);
            Measure();
            if (Take==5 && WireCapture==INDEX_NONE && !Station->Arcs.IsEmpty() && Station->Arcs[0]->GetVisibleFlag() &&
                Station->Range.BattleTime-Station->HitTime>.85)
            {
                WireCapture=0;
                Test.AddInfo(FString::Printf(TEXT("Power arc detail | movie frame %d | age %.4f"),Frame,Station->Range.BattleTime-Station->HitTime));
            }
            Pending=Folder/FString::Printf(TEXT("%s-%03d.png"),Names[Take],Frame++);
        }
        Pawn->GetWorld()->GetFirstPlayerController()->PlayerCameraManager->UpdateCamera(0.f);
        RequestedAt=FPlatformTime::Seconds();
        FScreenshotRequest::RequestScreenshot(Pending,false,false);
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaTurretTrialViewportTest,"Aquila.Input.TurretDamageTrial",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaTurretTrialViewportTest::RunTest(const FString&)
{
    FString Folder;
    if (!FParse::Value(FCommandLine::Get(),TEXT("AquilaTrialFrames="),Folder)) return true;
    auto* World=GEngine->GameViewport->GetWorld();
    auto* Pawn=Cast<AAquilaFlightPawn>(World->GetFirstPlayerController()->GetPawn());
    auto* Game=World->GetAuthGameMode<AAquilaGameMode>();
    if (!TestNotNull(TEXT("Simulator observer"),Pawn) || !TestTrue(TEXT("Isolated simulator"),Game && Game->Session()==EAquilaSession::Simulator)) return false;
    IFileManager::Get().MakeDirectory(*Folder,true);
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaTurretTrialFrames(*this,Pawn,Game,Folder));
    return true;
}
#endif
#endif
