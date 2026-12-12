#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS

#include "AquilaFlightPawn.h"
#include "AquilaDuelContact.h"
#include "AquilaGameMode.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaShieldFitTest, "Aquila.Combat.FittedShieldGeometry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAquilaShieldFitTest::RunTest(const FString&)
{
    for (bool Glacier : {false, true})
    {
        AquilaDuelContact::FSurface Entry, Exit, Miss;
        const FVector Above(0,0,1000), Below(0,0,-1000);
        if (!TestTrue(TEXT("A ray across the midship deck enters the authored field"),
            AquilaDuelContact::ShieldEntry(Glacier,Above,Below,Entry))) return false;
        TestTrue(TEXT("The entry lies on the ray and faces it"), Entry.Point.Equals(FMath::Lerp(Above,Below,Entry.Fraction),.1) && Entry.Normal.Z>0.);
        TestFalse(TEXT("Leaving this face creates no passage"), AquilaDuelContact::ShieldEntry(Glacier,Entry.Point-Entry.Normal*.05,Entry.Point+Entry.Normal*.05,Exit));
        TestFalse(TEXT("A ray above the hull misses"), AquilaDuelContact::ShieldEntry(Glacier,Above,Above+FVector(2000,0,0),Miss));
    }
    return true;
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaCarrierShieldViewsTest, "Aquila.Input.CarrierShieldViews",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaCarrierShieldViewsTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    FString Mode, Folder;
    if (FParse::Param(FCommandLine::Get(),TEXT("AquilaCheckCarrierShields")) &&
        FParse::Value(FCommandLine::Get(),TEXT("AquilaSaveDir="),Folder) && FParse::Value(FCommandLine::Get(),TEXT("AquilaMode="),Mode))
    {
        Names.Add(Mode); Commands.Add(Mode);
    }
}
bool FAquilaCarrierShieldViewsTest::RunTest(const FString& Mode)
{
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    if (!TestTrue(TEXT("Isolated carrier view"), Pawn && Game && FParse::Param(FCommandLine::Get(),TEXT("unattended")))) return false;
    const bool Match=Mode.Equals(TEXT("Match"),ESearchCase::IgnoreCase);
    if (!TestTrue(TEXT("Requested player mode opened"), Game->Session()==(Match ? EAquilaSession::Match : EAquilaSession::Simulator))) return false;
    if (!Match) Game->bFittingOpen=true;
    for (int32 Side=0;Side<2;++Side)
    {
        if (!Match) { Pawn->bFitEnemy=Side!=0; Pawn->SelectedPart=Pawn->ShieldPart; }
        Pawn->RenderCampaign(0);
        auto* Root=Pawn->HullShieldRoots[Side].Get();
        auto* Skin=Root && Root->GetNumChildrenComponents()==1 ? Cast<UStaticMeshComponent>(Root->GetChildComponent(0)) : nullptr;
        TestTrue(TEXT("Carrier field uses its own hull and follows the visible powered ship"), Skin &&
            Skin->GetStaticMesh()==AquilaHulls::LoadShieldMesh(Side!=0) &&
            Skin->GetRelativeTransform().Equals(AquilaHulls::Layout(Side!=0).MeshToShip,.001) &&
            Root->GetRelativeScale3D().Equals(FVector(AquilaHulls::ShieldScale),.001) &&
            Root->IsVisible()==(Side ? Pawn->EnemyRoot : Pawn->ShipRoot)->IsVisible());
    }
    if (!Match)
    {
        Pawn->SelectedPart=6;
        Pawn->HoveredWeapon=EAquilaWeapon::KineticCannon;
        Pawn->RenderCampaign(0);
        const auto* Preview=Pawn->PreviewShield.Get();
        const FTransform Expected=AquilaHulls::Layout(true).MeshToShip *
            FTransform(FQuat::Identity,FVector::ZeroVector,FVector(AquilaHulls::ShieldScale));
        TestTrue(TEXT("The ammunition display also uses its target's continuous hull shield"), Preview && Preview->IsVisible() &&
            Preview->GetStaticMesh()==AquilaHulls::LoadShieldMesh(true) && Preview->GetRelativeTransform().Equals(Expected,.001));
    }
    return true;
}

// Drive the packaged duel at a known wall-clock cadence. Optional frames come from its real viewport.
class FAquilaCombatFeedbackFrames : public IAutomationLatentCommand
{
    enum class EShot { Fitting, Quiet, Shield, Hull, SentinelLoss, Armor, ResoluteLoss, Done };
    FAutomationTestBase& Test;
    AAquilaGameMode* Game;
    AAquilaFlightPawn* Pawn;
    FString Directory, WaitingPath;
    double RequestedAt = 0;
    EShot Shot = EShot::Fitting;
    int32 Frame = 0, SeekSteps = 0;
    bool bFound = false;
    void Duel(bool bPiercing)
    {
        FAquilaDuelLoadout Loadout;
        Loadout.Resolute.bPiercing = bPiercing;
        Game->StartDuel(Loadout);
        Game->bFastDuel = true;
        Pawn->ResetSessionView();
        Pawn->Tick(0);
    }

    void Step()
    {
        constexpr float Elapsed = 1.f / 48;
        Game->Tick(Elapsed);
        Pawn->Tick(Elapsed);
    }

    const FAquilaVisualBurst* Current() const
    {
        return Pawn->Bursts.FindByPredicate([this](const FAquilaVisualBurst& Burst)
        {
            if (Burst.Age != 0) return false;
            if (Shot == EShot::ResoluteLoss) return !Burst.bEnemy && Burst.Kind == EAquilaBurst::Destruction;
            if (!Burst.bEnemy) return false;
            switch (Shot)
            {
            case EShot::Shield: return Burst.Kind == EAquilaBurst::Shield;
            case EShot::Hull: return Burst.Kind == EAquilaBurst::Hull && Game->Campaign.EnemyHull > 0 && !Pawn->HullShieldRoots[1]->IsVisible();
            case EShot::Armor: return Burst.Kind == EAquilaBurst::Armor;
            case EShot::SentinelLoss: return Burst.Kind == EAquilaBurst::Destruction;
            default: return false;
            }
        });
    }

    bool Finish()
    {
        Game->SetActorTickEnabled(true);
        Pawn->SetActorTickEnabled(true);
        return true;
    }

    void CheckMeshCopies(int32 Side)
    {
        const USceneComponent* Original = (Side ? Pawn->EnemyRoot : Pawn->ShipRoot).Get();
        const USceneComponent* Shell = Pawn->HullShieldRoots[Side];
        Test.TestTrue(TEXT("One uniform scale at the original ship pivot"),
            Shell->GetRelativeScale3D().Equals(FVector(1.08), 1.e-6) &&
            Shell->GetRelativeLocation().Equals(Original->GetRelativeLocation(), .001) &&
            Shell->GetRelativeRotation().Equals(Original->GetRelativeRotation(), .001));
        if (!Test.TestEqual(TEXT("The shield has one hull skin and no duplicate guns"), Shell->GetNumChildrenComponents(), 1)) return;
        const auto* Skin = Cast<UStaticMeshComponent>(Shell->GetChildComponent(0));
        const auto* Body = Pawn->HullBodies[Side].Get();
        if (!Test.TestTrue(TEXT("The skin uses this ship's exact hull and offset"), Skin &&
            Skin->GetStaticMesh() == (Pawn->ClosedShieldHulls[Side] ? Pawn->ClosedShieldHulls[Side]->GetStaticMesh() : Body->GetStaticMesh()) &&
            Skin->GetRelativeTransform().Equals(Body->GetRelativeTransform(), .001))) return;
        Test.TestEqual(TEXT("The shield cannot intercept selection or projectiles"), Skin->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
        for (int32 Slot = 0; Slot < Skin->GetNumMaterials(); ++Slot)
            Test.TestTrue(TEXT("Every hull section uses the shield material"), Skin->GetMaterial(Slot) == Pawn->HullShieldMaterials[Side]);
    }

    bool OnSurface(FVector Local,FVector Normal,bool bShield) const
    {
        if (bShield) Local/=1.08;
        const auto& Xf=Pawn->EnemyRoot->GetComponentTransform();
        const FVector Start=Xf.TransformPosition(Local+Normal*2.),End=Xf.TransformPosition(Local-Normal*2.);
        for (USceneComponent* Child : Pawn->EnemyRoot->GetAttachChildren())
        {
            auto* Mesh=(bShield && Child==Pawn->HullBodies[1] && Pawn->ClosedShieldHulls[1]) ?
                Pawn->ClosedShieldHulls[1].Get() : Cast<UStaticMeshComponent>(Child);
            FHitResult Hit;
            if (Mesh && (!bShield || Child==Pawn->HullBodies[1]) && Mesh->LineTraceComponent(Hit,Start,End,FCollisionQueryParams(NAME_None,true)) &&
                Xf.InverseTransformPosition(Hit.ImpactPoint).Equals(Local,.15)) return true;
        }
        return false;
    }

    void Capture(const FString& Name)
    {
        if (Directory.IsEmpty()) return;
        WaitingPath = Directory / Name;
        RequestedAt = FPlatformTime::Seconds();
        FScreenshotRequest::RequestScreenshot(WaitingPath, true, false);
    }

public:
    FAquilaCombatFeedbackFrames(FAutomationTestBase& InTest, AAquilaGameMode* InGame, AAquilaFlightPawn* InPawn, FString InDirectory)
        : Test(InTest), Game(InGame), Pawn(InPawn), Directory(MoveTemp(InDirectory))
    {
        Game->SetActorTickEnabled(false);
        Pawn->SetActorTickEnabled(false);
        Duel(true);
        Game->bFittingOpen = true;
    }

    bool Update() override
    {
        if (!WaitingPath.IsEmpty())
        {
            if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*WaitingPath) <= 0)
            {
                if (FPlatformTime::Seconds() - RequestedAt < 12) return false;
                Test.AddError(FString::Printf(TEXT("Viewport capture missing: %s"), *WaitingPath));
                return Finish();
            }
            WaitingPath.Reset();
        }
        const bool bLossStage = Shot == EShot::SentinelLoss || Shot == EShot::ResoluteLoss;
        const int32 Count = Shot <= EShot::Quiet ? 1 : (bLossStage ? 62 : 24);
        if (Frame == Count)
        {
            if (bLossStage)
                Test.TestFalse(TEXT("The explosion fades out once"), Pawn->Bursts.ContainsByPredicate(
                    [](const FAquilaVisualBurst& B) { return B.Kind == EAquilaBurst::Destruction; }));
            Shot = EShot(int32(Shot) + 1);
            if (Shot == EShot::Quiet) Game->bFittingOpen = false;
            if (Shot == EShot::Armor) Duel(false);
            Frame = SeekSteps = 0;
            bFound = false;
        }
        if (Shot == EShot::Done)
        {
            Duel(false);
            Test.TestTrue(TEXT("Replay clears contacts and restores both powered shells"),
                Pawn->Bursts.IsEmpty() && Pawn->ShipRoot->IsVisible() && Pawn->EnemyRoot->IsVisible() &&
                Pawn->HullShieldRoots[0]->IsVisible() && Pawn->HullShieldRoots[1]->IsVisible());
            auto Fit = Game->Campaign.Loadout;
            Fit.Resolute.bShield = false;
            Game->StartDuel(Fit);
            Pawn->Tick(0);
            Test.TestTrue(TEXT("An empty shield slot hides only its own field"),
                !Pawn->HullShieldRoots[0]->IsVisible() && Pawn->HullShieldRoots[1]->IsVisible());
            return Finish();
        }
        if (Shot == EShot::Fitting) bFound = true;
        if (!bFound && Shot == EShot::Quiet)
        {
            if (!Test.TestTrue(TEXT("Both shield renderers and combat effects are initialized"),
                Pawn->ImpactVolumes && Pawn->DestructionFlares &&
                Pawn->HullShieldRoots[0] && Pawn->HullShieldRoots[1])) return Finish();
            Test.TestTrue(TEXT("Both quiet ships show a fitted shell without an impact flare"), Pawn->Bursts.IsEmpty() &&
                Pawn->ImpactVolumes->GetInstanceCount() == 0 && Pawn->DestructionFlares->GetInstanceCount() == 0 &&
                Pawn->HullShieldRoots[0]->IsVisible() && Pawn->HullShieldRoots[1]->IsVisible());
            CheckMeshCopies(0);
            CheckMeshCopies(1);
            bFound = true;
        }
        if (!bFound)
        {
            // Skip unrecorded frames by advancing the same two actors that run in normal play.
            for (int32 I = 0; I < 30 && !bFound; ++I)
            {
                Step();
                if (++SeekSteps > 5400) { Test.AddError(TEXT("Expected combat effect did not appear.")); return Finish(); }
                const auto* B = Current();
                if (!B) continue;
                bFound = true;
                if (Shot == EShot::Shield)
                {
                    Test.TestTrue(TEXT("The shield strike lands on the continuous hull skin"), OnSurface(B->Point,B->Normal,true));
                }
                if (Shot == EShot::Hull || Shot == EShot::Armor)
                    Test.TestTrue(TEXT("Warm contact lies on a cooked surface"),OnSurface(B->Point,B->Normal,false));
                if (Shot == EShot::SentinelLoss || Shot == EShot::ResoluteLoss)
                {
                    const bool bEnemy = Shot == EShot::SentinelLoss;
                    Test.TestFalse(TEXT("The destroyed ship disappears at detonation"), (bEnemy ? Pawn->EnemyRoot : Pawn->ShipRoot)->IsVisible());
                    Test.TestFalse(TEXT("A wreck keeps no mesh shield"), Pawn->HullShieldRoots[int32(bEnemy)]->IsVisible());
                    Game->bPaused = true;
                    Pawn->RenderCampaign(0.5f);
                    Test.TestTrue(TEXT("Pause holds the new explosion at its starting frame"), Current() != nullptr);
                    Game->bPaused = false;
                }
                Test.AddInfo(FString::Printf(TEXT("Contact stage %d at %.2f simulated seconds."), int32(Shot), Game->Campaign.BattleTime));
            }
            if (!bFound) return false;
        }
        else if (Frame > 0)
        {
            Step();
            Step();
        }
        const bool bDeath = Shot == EShot::SentinelLoss || Shot == EShot::ResoluteLoss;
        if (bDeath && Frame == 24)
            Test.TestTrue(TEXT("The detonation is visible one real second into an 8x duel"), Pawn->Bursts.ContainsByPredicate(
                [](const FAquilaVisualBurst& B) { return B.Kind == EAquilaBurst::Destruction && FMath::IsNearlyEqual(B.Age, 1.f, 0.001f); }));
        const TCHAR* Names[] = {TEXT("fitting"), TEXT("quiet"), TEXT("shield"), TEXT("hull"), TEXT("sentinel"), TEXT("armor"), TEXT("resolute")};
        Capture(FString::Printf(TEXT("%s-%03d.png"), Names[int32(Shot)], Frame));
        ++Frame;
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaCombatFeedbackTest, "Aquila.Input.CombatFeedback",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaCombatFeedbackTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    FString Mode, Isolated;
    const TCHAR* Args = FCommandLine::Get();
    if (FParse::Param(Args, TEXT("AquilaDuelTest")) && FParse::Value(Args, TEXT("AquilaMode="), Mode) &&
        Mode.Equals(TEXT("Simulator"), ESearchCase::IgnoreCase) && FParse::Value(Args, TEXT("AquilaSaveDir="), Isolated))
    {
        Names.Add(TEXT("BothShips"));
        Commands.Add(TEXT("BothShips"));
    }
}
bool FAquilaCombatFeedbackTest::RunTest(const FString&)
{
    auto* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* Game = World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    auto* PC = World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn = PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    if (!TestTrue(TEXT("Packaged simulator viewport"), Game && Pawn && Game->Session() == EAquilaSession::Simulator)) return false;
    FString Directory;
    if (FParse::Value(FCommandLine::Get(), TEXT("AquilaFeedbackFrames="), Directory))
        IFileManager::Get().MakeDirectory(*Directory, true);
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaCombatFeedbackFrames(*this, Game, Pawn, Directory));
    return true;
}
#endif
