#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "Audio.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

class FAquilaBreakupFrames : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaFlightPawn& Pawn;
    AAquilaGameMode& Game;
    APlayerController& Player;
    FString Dir,Pending;
    int32 Side=0,Frame=0,PeakVents=0,Breakups=0,Calls=0;
    uint64 LastImpact=0,FatalID=0,LateID=0;
    double Deadline=0.,FatalAt=-1.,BlastAt=-1.,VoiceAt=-1.,VoiceDuration=0.;
    float Volume=1.f;
    bool Continuous=true,LateHit=false,SawDebris=false;
    bool LongFilm=false,IntactHandoff=true;
    double FirstSpan=0.,LastSpan=0.;

    int32 VisibleParts(int32 Which) const
    {
        int32 Shown=0;
        for (int32 I=Which*7;I<Which*7+7;++I)
            if (Pawn.WreckMeshes[I] && Pawn.WreckMeshes[I]->IsVisible()) ++Shown;
        return Shown;
    }

    void Capture(const FString& Name)
    {
        if (Dir.IsEmpty()) return;
        Pending=Dir/Name;
        FScreenshotRequest::RequestScreenshot(Pending,!LongFilm,false);
    }

    // Only the capture camera pulls back. Gameplay keeps the observer's own placement.
    void FrameFilm()
    {
        const auto& C=Game.Campaign;
        const auto& W=C.Wrecks[Side];
        const double Age=W ? W->Age : 0.;
        const FVector Center=W ? W->Origin+W->Velocity*Age : (Side ? C.EnemyPosition : C.ShipPosition);
        Pawn.OrbitDistance=1660.+Age*135.;
        Pawn.FrameFreeView(Center+FVector::UpVector*(24./AquilaHulls::DuelScale));
    }

    void InspectWreck()
    {
        const auto& C=Game.Campaign;
        const auto& W=C.Wrecks[Side];
        IntactHandoff &= VisibleParts(1-Side)==0 && VisibleParts(Side)==(W ? 7 : 0);
        if (!W) return;
        auto* Bow=Pawn.WreckMeshes[Side*7+6].Get();
        auto* Aft=Pawn.WreckMeshes[Side*7].Get();
        if (!Bow || !Aft) return;
        LastSpan=FVector::Dist(Bow->Bounds.Origin,Aft->Bounds.Origin);
        if (FirstSpan==0.)
        {
            FirstSpan=LastSpan;
            const auto Ship=(Side ? Pawn.EnemyRoot : Pawn.ShipRoot)->GetComponentTransform();
            for (int32 I=Side*7;I<Side*7+7;++I)
            {
                auto* Mesh=Pawn.WreckMeshes[I].Get();
                if (!Mesh) continue;
                const FVector Local=AquilaHulls::Layout(Side!=0).MeshToShip.TransformPosition(Mesh->GetStaticMesh()->GetBounds().Origin);
                IntactHandoff &= FVector::Dist(Ship.TransformPosition(Local),Mesh->Bounds.Origin)<10.;
                IntactHandoff &= Mesh->DoesSocketExist(TEXT("Tear1")) && Mesh->DoesSocketExist(TEXT("Tear2"));
            }
        }
        if (W->Age<14.) IntactHandoff &= Pawn.WreckFire->GetInstanceCount()==14;
    }

    void Later(double Age)
    {
        auto& C=Game.Campaign;
        if (!C.Wrecks[Side]) return;
        while (C.Wrecks[Side]->Age<Age) Game.Tick(.25f);
        FrameFilm();
        Pawn.UpdateCamera(); Pawn.RenderCampaign(0); Player.PlayerCameraManager->UpdateCamera(0);
        const int32 Flames=Pawn.WreckFire->GetInstanceCount();
        Test.TestTrue(TEXT("Hull sections continue drifting as their individual fires die down"),
            VisibleParts(Side)==7 && (Age<50. ? Flames>0 && Flames<14 : Flames==0));
        Capture(FString::Printf(TEXT("%s-%s.png"),Side ? TEXT("glacier") : TEXT("delta"),Age<50. ? TEXT("cooling") : TEXT("cold")));
    }

    void Fire(EAquilaAmmo Ammo,uint64& ID)
    {
        auto& C=Game.Campaign;
        const FVector Local=Ammo==EAquilaAmmo::Phase ? FVector(530.,0.,550.) : FVector(-530.,0.,350.);
        const auto Facing=C.HullFacing(Side!=0);
        auto& Shell=C.Rounds.AddDefaulted_GetRef();
        Shell.Position=(Side ? C.EnemyPosition : C.ShipPosition)+Facing.RotateVector(Local)/AquilaHulls::DuelScale;
        Shell.Velocity=Facing.RotateVector({0.,0.,-8500.});
        Shell.bEnemy=!bool(Side); Shell.Ammo=Ammo;
        Shell.Id=++C.DuelStats->NextRoundId; ID=Shell.Id;
    }
    void Setup()
    {
        Game.StartDuel(FAquilaDuelLoadout::Carriers(),true);
        Pawn.ResetSessionView();
        Pawn.RenderCampaign(0);
        Test.TestTrue(TEXT("Starting the next duel clears both wrecks"),VisibleParts(0)+VisibleParts(1)==0);
        auto& C=Game.Campaign;
        for (auto& D : C.DuelStats->Flight->Drives) {D.bPowered=false; D.Velocity=FVector::ZeroVector; D.YawRate=0.;}
        for (auto& G : C.Guns) for (double& T : G.Clock) T=500.;
        // Set up the last hit of a fight after the bow protection is spent.
        auto& Armor=C.DuelStats->Flight->Protection[Side];
        Armor.PlateWear[int32(EAquilaHullSide::Bow)-1]=95.;
        Armor.BeltWear=140.;
        (Side ? C.EnemyHull : C.Hull)=.005;
        Pawn.bRadioGlacier=Side==0;
        Pawn.TuneIntercom();
        const FVector Ship=Side ? C.EnemyPosition : C.ShipPosition;
        Pawn.OrbitDistance=1560.; Pawn.OrbitPitch=23.; Pawn.OrbitYaw=C.HullFacing(Side!=0).Yaw+84.;
        Pawn.FrameFreeView(Ship-FVector::UpVector*195./AquilaHulls::DuelScale);
        Pawn.bObserverPlaced=true;
        Player.PlayerCameraManager->SetGameCameraCutThisFrame();
        PeakVents=Breakups=Calls=0; FatalAt=BlastAt=VoiceAt=-1.; LastImpact=LateID=0; VoiceDuration=0.;
        Continuous=true; LateHit=SawDebris=false;
        IntactHandoff=true; FirstSpan=LastSpan=0.;
        Fire(EAquilaAmmo::Phase,FatalID);
        Pawn.IntercomAudioProbe=[this](bool Glacier,const FString&,const AquilaShipSpeech::FClip& Clip)
        {
            if (!Game.Campaign.CoreFailing(Side!=0)) return;
            ++Calls; VoiceAt=Game.Campaign.BattleTime; VoiceDuration=Clip.Duration();
            Test.TestTrue(TEXT("The dying core speaks while its hull vents"),Glacier==(Side!=0) && Clip.Channels==2 &&
                Clip.SampleRate==44100 && Pawn.ShipSpeaker && Pawn.ShipSpeaker->IsPlaying());
            if (Dir.IsEmpty()) return;
            TArray<uint8> Wav;
            SerializeWaveFile(Wav,Clip.PCM.GetData(),Clip.PCM.Num(),Clip.Channels,Clip.SampleRate);
            Test.TestTrue(TEXT("Saved the game voice for this sequence"),FFileHelper::SaveArrayToFile(Wav,*(Dir/(Side ? TEXT("glacier.wav") : TEXT("delta.wav")))));
        };
    }
    bool Finish()
    {
        Pawn.IntercomAudioProbe=nullptr;
        Game.SetActorTickEnabled(true); Pawn.SetActorTickEnabled(true);
        FApp::SetVolumeMultiplier(Volume);
        return true;
    }
public:
    FAquilaBreakupFrames(FAutomationTestBase& T,AAquilaFlightPawn& P,AAquilaGameMode& G,APlayerController& PC,FString Folder)
        : Test(T),Pawn(P),Game(G),Player(PC),Dir(MoveTemp(Folder)) {}
    bool Update() override
    {
        if (Deadline==0.)
        {
            Volume=FApp::GetVolumeMultiplier(); FApp::SetVolumeMultiplier(0.f);
            LongFilm=FParse::Param(FCommandLine::Get(),TEXT("AquilaWreckFilm"));
            Game.SetActorTickEnabled(false); Pawn.SetActorTickEnabled(false);
            Deadline=FPlatformTime::Seconds()+240.;
        }
        if (FPlatformTime::Seconds()>Deadline){Test.AddError(TEXT("Rendered breakup sequence timed out"));return Finish();}
        if (!Pending.IsEmpty() && IFileManager::Get().FileSize(*Pending)<=0) return false;
        Pending.Reset();
        const int32 Length=LongFilm ? 240 : 108;
        if (Frame==Length)
        {
            Test.TestTrue(TEXT("The core vents every frame between the lethal impact and one final detonation"),
                FatalAt>0. && FMath::IsNearlyEqual(BlastAt-FatalAt,6.,.09) && Continuous && PeakVents==6 && Breakups==1);
            Test.TestTrue(TEXT("An inbound round still bursts on the failing hull; the cast call finishes before breakup"),
                LateHit && Calls==1 && VoiceAt+VoiceDuration<=BlastAt && SawDebris);
            Test.AddInfo(FString::Printf(TEXT("Carrier breakup | %s | fatal %.2f | voice %.2f duration %.2f | explosion %.2f | vents %d | late hit %d | debris %d"),
                Side ? TEXT("Glacier") : TEXT("Delta"),FatalAt,VoiceAt,VoiceDuration,BlastAt,PeakVents,LateHit,SawDebris));
            Test.TestTrue(TEXT("Seven original sections replace the intact hull with no gap and drift apart independently"),
                IntactHandoff && FirstSpan>0. && LastSpan-FirstSpan>(LongFilm ? 650. : 80.));
            Test.AddInfo(FString::Printf(TEXT("Carrier wreck | %s | meshes %d | burning vents %d | first span %.1f | last span %.1f"),
                Side ? TEXT("Glacier") : TEXT("Delta"),VisibleParts(Side),Pawn.WreckFire->GetInstanceCount(),FirstSpan,LastSpan));
            if (auto* Mesh=Pawn.WreckMeshes[Side*7].Get())
            {
                const auto Before=Mesh->GetComponentTransform();
                Game.bPaused=true; Game.Tick(.25f); Pawn.RenderCampaign(0); Game.bPaused=false;
                Test.TestTrue(TEXT("Pause holds each wreck in place"),Before.Equals(Mesh->GetComponentTransform(),.001));
            }
            if (LongFilm) { Later(34.); ++Frame; return false; }
        }
        if (LongFilm && Frame==Length+1) { Later(65.); ++Frame; return false; }
        if (Frame>=Length)
        {
            if (++Side==2) return Finish();
            Frame=0;
        }
        if (Frame==0) Setup();
        auto& C=Game.Campaign;
        if (FatalAt>0. && C.BattleTime-FatalAt>2.4 && !LateID) Fire(EAquilaAmmo::Standard,LateID);
        constexpr float Dt=1.f/12.f;
        Game.Tick(Dt);
        if (LongFilm) FrameFilm();
        Pawn.UpdateCamera(); Pawn.RenderCampaign(Dt); Pawn.UpdateIntercom(Dt);
        Player.PlayerCameraManager->UpdateCamera(Dt);
        InspectWreck();
        for (const auto& H:C.Impacts)
        {
            if (H.Serial<=LastImpact || H.bTargetEnemy!=(Side!=0)) continue;
            if (H.RoundId==FatalID && H.bHull) FatalAt=C.BattleTime;
            if (LateID && H.RoundId==LateID && H.bHull && H.SurfaceNormal.IsUnit()) LateHit=true;
            if (H.bDestroyed){++Breakups; BlastAt=C.BattleTime;}
        }
        LastImpact=C.LastImpactSerial;
        const int32 N=Pawn.CoreVents->GetInstanceCount();
        if (C.CoreFailing(Side!=0)) Continuous&=N>0 && (Side ? Pawn.EnemyRoot : Pawn.ShipRoot)->IsVisible();
        else Continuous&=N==0;
        PeakVents=FMath::Max(PeakVents,N);
        if (BlastAt>0. && Pawn.DestructionFlares->GetInstanceCount()>0 && Pawn.HotFragments->GetInstanceCount()>0 &&
            Pawn.ImpactVolumes->GetInstanceCount()>0) SawDebris=true;
        Capture(FString::Printf(TEXT("%s-%03d.png"),Side ? TEXT("glacier") : TEXT("delta"),Frame));
        ++Frame;
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaCarrierBreakupTest,"Aquila.Input.CarrierBreakup",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaCarrierBreakupTest::RunTest(const FString&)
{
    UGameViewportClient* V=GEngine->GameViewport;
    auto* W=V ? V->GetWorld() : nullptr;
    auto* PC=W ? W->GetFirstPlayerController() : nullptr;
    auto* P=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* G=W ? W->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    if (!TestTrue(TEXT("Isolated Windows carrier duel with audio"),P && G && G->Session()==EAquilaSession::Simulator &&
        !FParse::Param(FCommandLine::Get(),TEXT("nosound")))) return false;
    FString Dir;
    if (FParse::Value(FCommandLine::Get(),TEXT("AquilaEnduranceFrames="),Dir)) IFileManager::Get().MakeDirectory(*Dir,true);
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaBreakupFrames(*this,*P,*G,*PC,Dir));
    return true;
}
#endif
