#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaFighterHull.h"
#include "AquilaGameMode.h"
#include "Audio.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

class FAquilaDeployablesPlaytest : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& Game;
    AAquilaFlightPawn& Pawn;
    FString Dir,Image;
    int32 Step=0,PhotoFrames=0,Calls=0;
    bool Glacier=false;
    double Deadline=0.,AudioAt=0.,Duration=0.;
    float Volume=1.f;

    void Start(int32 WingSize=2)
    {
        auto Fit=FAquilaDuelLoadout::Carriers();
        Fit.Resolute.FighterBerths=Fit.Sentinel.FighterBerths=WingSize;
        Game.StartDuel(Fit,true);
        Pawn.ResetSessionView();
        Pawn.FrameCarrierFlight(EAquilaCameraTarget::Free);
    }
    void Photo(const TCHAR* Name)
    {
        if (Dir.IsEmpty()) return;
        Image=Dir/Name;
        PhotoFrames=2;
    }
    bool Finish()
    {
        Pawn.IntercomAudioProbe=nullptr;
        FApp::SetVolumeMultiplier(Volume);
        return true;
    }
    void Face(FVector Point,FVector Out,double Radius)
    {
        const FRotator View=(-Out).Rotation();
        Pawn.OrbitPitch=-View.Pitch; Pawn.OrbitYaw=View.Yaw; Pawn.OrbitDistance=Radius;
        Pawn.FrameFreeView(Point);
    }
    bool ShowStore()
    {
        Start();
        auto& C=Game.Campaign;
        const auto& Flight=C.DuelStats->Flight.GetValue();
        const auto& Store=Flight.Stores[0];
        const auto& Armor=Flight.Protection[0];
        for (int32 T=0;T<5400;++T)
        {
            C.Advance(1./30.);
            if (Step==0 && Store.Fighters[0].Leg==EAquilaEscortLeg::OnStation) break;
            if (Step==1 && Store.DecoysUsed && C.BattleTime>Store.DecoyUntil-5.8 && C.BattleTime<Store.DecoyUntil &&
                Store.LastDecoyHit<Store.DecoyUntil-7.) break;
            if (Step==2 && Armor.PlatesUsed && C.BattleTime-Armor.LastPlateAt>1.2 &&
                Armor.ReserveLeft[int32(Armor.LastPlateSide)-1]>0.) break;
        }
        Game.bPaused=true;
        Pawn.RenderCampaign(0.);
        if (Step==0)
        {
            if (!Test.TestTrue(TEXT("Launched fighter has its own visible flying model"),
                Store.Fighters[0].Leg==EAquilaEscortLeg::OnStation && Pawn.EscortModels.IsValidIndex(0) &&
                Pawn.EscortModels[0] && Pawn.EscortModels[0]->IsVisible())) return false;
            Pawn.WatchEscort(false);
            Photo(TEXT("fighter.png"));
        }
        else if (Step==1)
        {
            if (!Test.TestTrue(TEXT("Active echo is visible while the seeker flies toward it"),
                Pawn.EchoLights && Pawn.EchoLights->GetInstanceCount()>0 && Pawn.SeekerLights->GetInstanceCount()>0)) return false;
            Face(Store.DecoyPosition,FVector(0,-1,.45),1050.);
            Photo(TEXT("echo.png"));
        }
        else
        {
            if (!Test.TestTrue(TEXT("A deployed reserve covers the damaged carrier with three visible panels"),
                Pawn.ReservePanels[0] && Pawn.ReservePanels[0]->GetInstanceCount()>=3 && Armor.PlatesUsed>0)) return false;
            const int32 Index=int32(Armor.LastPlateSide)-1;
            FVector Normal;
            const FVector Point=Pawn.HullContact(0,Armor.ReserveContact[Index]*Pawn.ExteriorScale,Armor.ReserveDirection[Index],Normal,false,true);
            const auto Facing=C.HullFacing(false);
            Face(C.ShipPosition+Facing.RotateVector(Point)/Pawn.ExteriorScale,Facing.RotateVector(Normal)+FVector::UpVector*.3,240.);
            Photo(TEXT("plate.png"));
        }
        Pawn.UpdateCamera();
        Pawn.RenderCampaign(0.f);
        // The inspection frame holds the actual plate at that hit and lets foreground impact effects finish.
        if (Step==2) Pawn.RenderCombatVisuals(C,Pawn.ObserverOrigin,2.5f);
        Pawn.GetWorld()->GetFirstPlayerController()->PlayerCameraManager->UpdateCamera(0.f);
        Test.AddInfo(FString::Printf(TEXT("Carrier rendered store | %d | %.2f seconds"),Step,C.BattleTime));
        ++Step;
        return true;
    }
    bool ShowWing()
    {
        const bool Side=(Step%2)!=0, WantWreck=Step>=2;
        // Stock fighters can spend the engagement on opposite carriers. Full wings also cross live fighter fire.
        const int32 WingSize=FAquilaCarrierStores::MaxFighters;
        Start(WingSize);
        auto& C=Game.Campaign;
        const auto& Store=C.DuelStats->Flight->Stores[int32(Side)];
        int32 Berth=INDEX_NONE;
        for (int32 T=0; T<140*60 && Berth==INDEX_NONE; ++T)
        {
            C.Advance(1./60.);
            for (int32 I=0; I<C.Loadout.ForShip(Side).EmbarkedFighters(); ++I)
            {
                const auto& F=Store.Fighters[I];
                if (WantWreck ? F.Leg==EAquilaEscortLeg::Destroyed && F.WreckAge>=4.2 :
                    F.Flying() && C.BattleTime-F.LastShieldHit>=.10 && C.BattleTime-F.LastShieldHit<.20) { Berth=I; break; }
            }
        }
        if (!Test.TestTrue(TEXT("Actual wing contact reached the requested view"),Berth!=INDEX_NONE)) return false;
        const auto& F=Store.Fighters[Berth];
        Game.bPaused=true;
        Pawn.WatchEscort(Side,Berth);
        FVector Out=F.Attitude.RotateVector(WantWreck ? FVector(.5,.8,.7) : F.ShieldContact.GetSafeNormal());
        Out.Z=FMath::Max(.7,Out.Z);
        const FRotator Look=(-Out).Rotation();
        Pawn.OrbitYaw=Look.Yaw; Pawn.OrbitPitch=-Look.Pitch;
        Pawn.OrbitDistance=FAquilaCarrierStores::FighterMetre(Side)*Pawn.ExteriorScale*(WantWreck ? 90. : 68.);
        Pawn.PreviousEscortEye.Reset();
        Pawn.UpdateCamera(); Pawn.RenderCampaign(0.);
        Pawn.GetWorld()->GetFirstPlayerController()->PlayerCameraManager->UpdateCamera(0.);
        const int32 Slot=int32(Side)*Store.MaxFighters+Berth;
        const auto* Hull=Pawn.EscortIntact[Slot].Get();
        const TCHAR* Parts[]={TEXT("FighterBody"),TEXT("FighterStarboard"),TEXT("FighterPort")};
        Test.TestTrue(TEXT("The fitted Studio fighter supplies the visible hull and its collision triangles"),
            Hull && Hull->GetStaticMesh() && Hull->GetStaticMesh()->GetName()==TEXT("FighterHull") &&
            Hull->IsVisible()==!WantWreck && !FAquilaFighterHull::ForShip(Side).StudioSurface.IsEmpty());
        for (int32 I=0; I<3; ++I)
        {
            const auto* Part=Cast<UStaticMeshComponent>(Pawn.EscortPieces[3*Slot+I]);
            Test.TestTrue(TEXT("Each painted wreck part appears only after destruction"),
                Part && Part->GetStaticMesh() && Part->GetStaticMesh()->GetName()==Parts[I] &&
                Part->DoesSocketExist(TEXT("WreckHeat")) && Part->IsVisible()==WantWreck);
        }
        const bool Separated=Pawn.EscortPieces[3*Slot+1]->GetRelativeLocation().Y >
            Pawn.EscortPieces[3*Slot+2]->GetRelativeLocation().Y+8.;
        Test.TestTrue(TEXT("Shot view shows the live field or the separated fighter parts"),
            WantWreck ? Separated && !Pawn.EscortShields[Slot]->IsVisible() :
            Pawn.EscortShields[Slot]->IsVisible() && Pawn.EscortImpacts->GetInstanceCount()>0);
        Photo(WantWreck ? (Side ? TEXT("glacier-wreck.png") : TEXT("delta-wreck.png")) :
            (Side ? TEXT("glacier-field.png") : TEXT("delta-field.png")));
        Test.AddInfo(FString::Printf(TEXT("Wing camera | side %d | berth %d | wreck %d | seconds %.2f | fitted %d"),Side,Berth+1,WantWreck,C.BattleTime,WingSize));
        ++Step;
        return true;
    }
    bool ShowSwarm()
    {
        if (Step==0)
        {
            Start();
            auto& C=Game.Campaign;
            const auto& Wing=C.DuelStats->Flight->Stores[0];
            for (int32 I=0; I<65*30 && (Wing.Fighters[1].Leg!=EAquilaEscortLeg::OnStation || Wing.GunCarrierHits<6); ++I)
                C.Advance(1./30.);
            if (!Test.TestTrue(TEXT("Two armed Delta fighters reached Glacier together"),
                Wing.Fighters[0].Leg==EAquilaEscortLeg::OnStation && Wing.Fighters[1].Leg==EAquilaEscortLeg::OnStation)) return false;
            Game.bPaused=true;
        }
        auto& C=Game.Campaign;
        C.Advance(1./18.);
        const auto& F=C.DuelStats->Flight->Stores[0].Fighters[0];
        if (Step<108)
            Face(C.EnemyPosition,C.HullFacing(true).RotateVector(FVector(.16,-.65,1.)),1580.);
        else if (Step==108)
        {
            Pawn.WatchEscort(false);
            const FRotator View=(C.EnemyPosition-F.Position).Rotation();
            Pawn.OrbitYaw=View.Yaw; Pawn.OrbitPitch=-View.Pitch-7.;
            Pawn.OrbitDistance=FAquilaCarrierStores::FighterMetre(false)*Pawn.ExteriorScale*96.;
            Pawn.PreviousEscortEye.Reset();
        }
        Pawn.UpdateCamera(); Pawn.RenderCampaign(0.f);
        Pawn.GetWorld()->GetFirstPlayerController()->PlayerCameraManager->UpdateCamera(0.f);
        Photo(*FString::Printf(TEXT("swarm-%03d.png"),Step++));
        return true;
    }
    void BeginFinal()
    {
        Start();
        auto& C=Game.Campaign;
        Pawn.bRadioGlacier=!Glacier;
        Pawn.TuneIntercom();
        C.EditDuelShip(Glacier,[](FAquilaShipLoadout& Ship){Ship.bShield=false; Ship.Armor=EAquilaArmor::BareHull;});
        (Glacier ? C.EnemyHull : C.Hull)=.01;
        const FVector Direction=C.HullFacing(Glacier).RotateVector(FVector::RightVector);
        auto& Last=C.Rounds.AddDefaulted_GetRef();
        Last.bEnemy=!Glacier; Last.Ammo=EAquilaAmmo::Phase; Last.DamageScale=100.;
        Last.Position=(Glacier ? C.EnemyPosition : C.ShipPosition)+Direction*4000.;
        Last.Velocity=-Direction*480000.;
        AudioAt=Duration=0.; Calls=0;
    }
public:
    FAquilaDeployablesPlaytest(FAutomationTestBase& T,AAquilaGameMode& G,AAquilaFlightPawn& P,FString Path)
        : Test(T),Game(G),Pawn(P),Dir(MoveTemp(Path)) {}
    bool Update() override
    {
        auto& C=Game.Campaign;
        if (Deadline==0.)
        {
            Deadline=FPlatformTime::Seconds()+(FParse::Param(FCommandLine::Get(),TEXT("AquilaSwarmFrames")) ? 210. : 100.);
            Volume=FApp::GetVolumeMultiplier();
            FApp::SetVolumeMultiplier(0.f);
            Pawn.IntercomAudioProbe=[this](bool Speaker,const FString& Line,const AquilaShipSpeech::FClip& Clip) {
                if (Step!=4 || Game.ShipMinds[int32(Glacier)].Feeling!=EAquilaShipFeeling::Dying) return;
                const FString Expected=Glacier ? TEXT("Stay on this channel with me.") : TEXT("Captain, can you still hear me?");
                Test.TestTrue(TEXT("The dying carrier broke in on the opposite channel using its own cast voice"),
                    Speaker==Glacier && Pawn.bRadioGlacier!=Glacier && Expected==Line && Clip.SampleRate==44100 && Clip.Channels==2 &&
                    Pawn.ShipSpeaker && Pawn.ShipSpeaker->IsPlaying() && Clip.Duration()>1.);
                ++Calls; AudioAt=Game.Campaign.BattleTime; Duration=Clip.Duration();
                if (!Dir.IsEmpty())
                {
                    TArray<uint8> Wave;
                    SerializeWaveFile(Wave,Clip.PCM.GetData(),Clip.PCM.Num(),Clip.Channels,Clip.SampleRate);
                    Test.TestTrue(TEXT("Final transmission recording saved"),FFileHelper::SaveArrayToFile(Wave,*(Dir/(Glacier?TEXT("glacier.wav"):TEXT("delta.wav")))));
                }
                Photo(Glacier ? TEXT("glacier-final.png") : TEXT("delta-final.png"));
            };
        }
        if (FPlatformTime::Seconds()>Deadline) {Test.AddError(FString::Printf(TEXT("Carrier playtest timed out in step %d"),Step)); return Finish();}
        if (!Image.IsEmpty())
        {
            if (PhotoFrames>0)
            {
                const bool Clean=FParse::Param(FCommandLine::Get(),TEXT("AquilaFighterFrames")) || FParse::Param(FCommandLine::Get(),TEXT("AquilaSwarmFrames"));
                if (--PhotoFrames==0) FScreenshotRequest::RequestScreenshot(Image,!Clean,false);
                return false;
            }
            if (IFileManager::Get().FileSize(*Image)<=0) return false;
            Image.Reset();
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaSwarmFrames")))
        {
            if (Step>=180 || !ShowSwarm()) return Finish();
            return false;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaFighterFrames")))
        {
            if (Step>=4 || !ShowWing()) return Finish();
            return false;
        }
        if (Step<3) {if (!ShowStore()) return Finish(); return false;}
        if (Step==3) {BeginFinal(); Step=4; return false;}
        const auto& Store=C.DuelStats->Flight->Stores[int32(Glacier)];
        if (!Store.bDetonated) return false;
        const bool Complete=Calls==1 && AudioAt>0. && AudioAt+Duration<Store.BreakupAt && !C.HullPresent(Glacier) &&
            Game.ShipMinds[int32(Glacier)].Feeling==EAquilaShipFeeling::Silent;
        Test.TestTrue(TEXT("One complete final transmission precedes the explosion and silence"),Complete);
        Test.AddInfo(FString::Printf(TEXT("Carrier final | %s | call %.2f | voice %.2f | breakup %.2f | calls %d"),
            Glacier ? TEXT("Glacier") : TEXT("Delta"),AudioAt,Duration,Store.BreakupAt,Calls));
        if (Glacier) return Finish();
        Glacier=true; Step=3; return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaDeployablesTest,"Aquila.Input.CarrierDeployables",
 EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaDeployablesTest::RunTest(const FString&)
{
    UGameViewportClient* V=GEngine->GameViewport;
    auto* W=V ? V->GetWorld() : nullptr;
    auto* PC=W ? W->GetFirstPlayerController() : nullptr;
    auto* P=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* G=W ? W->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    if (!TestTrue(TEXT("Running rendered carrier simulator with audio"),P && G && G->Session()==EAquilaSession::Simulator &&
        !FParse::Param(FCommandLine::Get(),TEXT("nosound")))) return false;
    FString Dir;
    if (FParse::Value(FCommandLine::Get(),TEXT("AquilaEnduranceFrames="),Dir)) IFileManager::Get().MakeDirectory(*Dir,true);
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaDeployablesPlaytest(*this,*G,*P,Dir));
    return true;
}
#endif
