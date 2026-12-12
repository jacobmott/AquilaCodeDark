#include "AquilaGameMode.h"
#include "AquilaFlightPawn.h"
#include "AquilaBoarding.h"
#include "Components/SkyLightComponent.h"
#include "Engine/TextureCube.h"
#include "Kismet/GameplayStatics.h"
#include "AquilaSave.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

AAquilaGameMode::AAquilaGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = AAquilaFlightPawn::StaticClass();
}

void AAquilaGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
    SaveDirectory = FPaths::ProjectSavedDir() / TEXT("Campaign");
    FString TestDirectory;
    const TCHAR* Args = FCommandLine::Get();
    const bool bHasDirectory = FParse::Value(Args, TEXT("AquilaSaveDir="), TestDirectory);
    if (bHasDirectory) SaveDirectory = TestDirectory;
    FString Mode, Demo;
    FParse::Value(Args, TEXT("AquilaMode="), Mode);
    const FString TravelMode = UGameplayStatics::ParseOption(Options, TEXT("AquilaView"));
    if (!TravelMode.IsEmpty()) Mode = TravelMode;
    const bool bDesktop = PLATFORM_WINDOWS && !FParse::Param(Args, TEXT("AquilaTouchUI"));
    if (bDesktop && Mode.Equals(TEXT("Boarding"), ESearchCase::IgnoreCase))
    {
        ActiveSession = EAquilaSession::Boarding;
        Campaign.Loadout = FAquilaDuelLoadout::Carriers();
        DefaultPawnClass = AAquilaBoardingWalker::StaticClass();
        HUDClass = AAquilaBoardingHUD::StaticClass();
    }
    else if (bDesktop && Mode.Equals(TEXT("Simulator"), ESearchCase::IgnoreCase))
    {
        const bool bSetup=FParse::Param(Args,TEXT("AquilaDuelSetup"));
        FString Watched;
        const bool bFixed=bSetup || FParse::Value(Args,TEXT("AquilaWatchTurretDuel="),Watched) || FParse::Param(Args,TEXT("AquilaPreviewShield"));
        StartDuel(FAquilaDuelLoadout::Carriers(),!bFixed);
        bFittingOpen = bSetup;
        bPauseOnShieldHit = FParse::Param(Args, TEXT("AquilaPreviewShield"));
    }
    else if (!bDesktop || Mode.Equals(TEXT("Match"), ESearchCase::IgnoreCase)
        || (Mode.IsEmpty() && (bHasDirectory || FParse::Value(Args, TEXT("AquilaDemo="), Demo))))
        PlayMatch();
}

void AAquilaGameMode::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Reflection=LoadObject<UTextureCube>(nullptr,TEXT("/Game/Foundation/Ships/T_SpaceReflection.T_SpaceReflection")))
    {
        auto* Sky=NewObject<USkyLightComponent>(this);
        AddInstanceComponent(Sky);
        Sky->SetMobility(EComponentMobility::Movable);
        Sky->SourceType=SLS_SpecifiedCubemap;
        Sky->Cubemap=Reflection;
        Sky->CubemapResolution=64;
        Sky->bLowerHemisphereIsBlack=false;
        Sky->SetCastShadows(false);
        Sky->SetIntensity(1.f);
        Sky->RegisterComponent();
    }
    BackgroundHandle = FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this, &AAquilaGameMode::Background);
    ForegroundHandle = FCoreDelegates::ApplicationHasEnteredForegroundDelegate.AddUObject(this, &AAquilaGameMode::Foreground);
    DeactivateHandle = FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this, &AAquilaGameMode::Background);
}

void AAquilaGameMode::PlayMatch()
{
    if (ActiveSession != EAquilaSession::Menu) return;
    Campaign = FAquilaCampaign();
    const bool Restored=FAquilaSave::LoadJournal(SaveDirectory, Campaign, SaveStatus, bWritable);
    if (!Restored && bWritable) Campaign.Loadout=FAquilaDuelLoadout::Carriers();
    for (auto& Mind : ShipMinds) Mind=FAquilaShipMind{};
    ActiveSession = EAquilaSession::Match;
    SinceSave = 0;
    bPaused = false;
    UE_LOG(LogTemp, Display, TEXT("Aquila native campaign started. Sequence %d, %s"), Campaign.Sequence, *SaveStatus);
}

void AAquilaGameMode::TravelToBoarding(bool bEnter)
{
    if ((bEnter && ActiveSession != EAquilaSession::Menu) || (!bEnter && ActiveSession != EAquilaSession::Boarding)) return;
    UGameplayStatics::OpenLevel(this, TEXT("/Engine/Maps/Entry"), true, bEnter ? TEXT("AquilaView=Boarding") : TEXT("AquilaView=Menu"));
}

void AAquilaGameMode::StartDuel(FAquilaDuelLoadout Loadout, bool bFly)
{
    if (ActiveSession == EAquilaSession::Match) return;
    ActiveSession = EAquilaSession::Simulator;
    bPauseOnShieldHit = false;
    PhasePaths.Reset();
    Campaign = FAquilaCampaign();
    bFittingOpen = false;
    Campaign.BeginDuel(Loadout, true);
    for (auto& Mind : ShipMinds) Mind=FAquilaShipMind{};
    if (bFly)
    {
        Campaign.DuelStats->Flight.Emplace(Campaign.ShipPosition,Campaign.EnemyPosition);
        bFastDuel=false;
    }
    bPaused = false;
    UE_LOG(LogTemp, Display, TEXT("Aquila simulator duel started."));
}

bool AAquilaGameMode::ReturnToMenu()
{
    if (ActiveSession == EAquilaSession::Match && bWritable && !Save()) return false;
    ActiveSession = EAquilaSession::Menu;
    PhasePaths.Reset();
    bFittingOpen = false;
    Campaign = FAquilaCampaign();
    SaveStatus.Reset();
    bPaused = false;
    return true;
}

void AAquilaGameMode::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (bPaused || bFittingOpen || ActiveSession == EAquilaSession::Menu || ActiveSession == EAquilaSession::Boarding) return;
    PhasePaths.Reset();
    if (ActiveSession == EAquilaSession::Simulator)
    {
        const int32 Steps = bFastDuel ? 8 : 1;
        for (int32 I = 0; I < Steps; ++I)
        {
            // A ship can be disabled while its last burst is still in flight.
            const bool bStalemate = Campaign.bArmorBlocked && Campaign.bEnemyArmorBlocked;
            if (!Campaign.DuelStats->Flight && (bStalemate || Campaign.Expedition != EAquilaExpedition::Battle) && Campaign.Rounds.IsEmpty() && Campaign.Impacts.IsEmpty() &&
                Campaign.DuelStats->ScreenShots.IsEmpty() && Campaign.DuelStats->Flashes.IsEmpty())
            {
                Campaign.StowBatteries(Seconds*(Steps-I));
                Campaign.AdvanceWrecks(Seconds*(Steps-I));
                break;
            }
            Campaign.Advance(Seconds, &PhasePaths);
            if (bPauseOnShieldHit && Campaign.Impacts.ContainsByPredicate([](const FAquilaImpact& Hit) { return Hit.bShield; }))
            {
                bPauseOnShieldHit = false;
                bPaused = true;
                UE_LOG(LogTemp, Display, TEXT("Aquila shield preview paused at first contact: %.2f s"), Campaign.BattleTime);
                break;
            }
        }
    }
    else
    {
        if (!bWritable) return;
        const EAquilaExpedition PreviousStage = Campaign.Expedition;
        Campaign.Advance(Seconds, &PhasePaths);
        SinceSave += Seconds;
        if (SinceSave >= 30 || Campaign.Expedition != PreviousStage) Save();
    }
    ShipMinds[0].Observe(Campaign,false,Seconds);
    if (ActiveSession==EAquilaSession::Simulator) ShipMinds[1].Observe(Campaign,true,Seconds);
}

bool AAquilaGameMode::Save()
{
    if (ActiveSession != EAquilaSession::Match || !bWritable || SaveDirectory.IsEmpty()) return false;
    const bool bSaved = FAquilaSave::Commit(SaveDirectory, Campaign, SaveStatus);
    if (bSaved) SinceSave = 0;
    UE_LOG(LogTemp, Display, TEXT("Aquila save: %s; revision %d"), *SaveStatus, Campaign.Sequence);
    return bSaved;
}

void AAquilaGameMode::Background() { bPaused = true; Save(); }
void AAquilaGameMode::Foreground() { bPaused = true; }

void AAquilaGameMode::Command(int32 Id)
{
    if (ActiveSession == EAquilaSession::Menu || bFittingOpen) return;
    if (Id == 8) { bPaused = !bPaused; Save(); return; }
    if (ActiveSession != EAquilaSession::Match) return;
    if (Id == 9) { Save(); return; }
    if (!bWritable) return;
    if (Id == 0) Campaign.Order = EAquilaOrder::Hold;
    if (Id == 1) Campaign.Order = EAquilaOrder::Approach;
    if (Id == 2) Campaign.Order = EAquilaOrder::CombatRange;
    if (Id == 3) Campaign.Order = EAquilaOrder::Withdraw;
    if (Id == 4) Campaign.StartPractice();
    if (Id == 5) Campaign.bHoldFire = !Campaign.bHoldFire;
    if (Id == 6) Campaign.SetPiercing(!Campaign.Loadout.Resolute.bPiercing);
    if (Id == 11) Campaign.ExpeditionAction();
    if (Id == 12) Campaign.UpgradePortTurret();
    Save();
}

void AAquilaGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
    Save();
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.Remove(BackgroundHandle);
    FCoreDelegates::ApplicationHasEnteredForegroundDelegate.Remove(ForegroundHandle);
    FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(DeactivateHandle);
    Super::EndPlay(Reason);
}
