#include "AquilaGameMode.h"
#include "AquilaFlightPawn.h"
#include "AquilaBoarding.h"
#include "AquilaPracticeHUD.h"
#include "AquilaTuneController.h"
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
    bScoutLink=TravelMode==TEXT("ScoutLink");
    bRobotSurvey=bScoutLink || TravelMode==TEXT("RobotSurvey");
    if (!TravelMode.IsEmpty()) Mode = bRobotSurvey ? FString(TEXT("Boarding")) : TravelMode;
    const bool bDesktop = PLATFORM_WINDOWS && !FParse::Param(Args, TEXT("AquilaTouchUI"));
#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
    if (bDesktop) PlayerControllerClass=AAquilaTuneController::StaticClass();
    if (bDesktop && Mode==TEXT("Menu") && bHasDirectory && FParse::Param(Args,TEXT("AquilaForestPractice")))
    {
        HUDClass=AAquilaPracticeHUD::StaticClass();
        return; // No personal archive, campaign or shipyard for this play window.
    }
#endif
    if (bDesktop)
    {
        WingDirectory=FPaths::ProjectSavedDir()/TEXT("Simulator/NextDuel");
        FString Override;
        if (FParse::Value(Args,TEXT("AquilaDuelDir="),Override))
        {
            FPaths::NormalizeDirectoryName(Override);
            WingDirectory=!FPaths::IsRelative(Override) && FPaths::CollapseRelativeDirectories(Override) &&
                FPaths::GetCleanFilename(Override)==TEXT("NextDuel") ? Override : FString();
        }
        if (!WingDirectory.IsEmpty())
            for (int32 Side=0; Side<2; ++Side)
                HasSavedWing[Side]=FAquilaDuelWing::Load(WingDirectory,Side!=0).IsSet();
        // A test gets no archive unless it asks for an isolated one.
        if (!WingDirectory.IsEmpty() && (!FParse::Param(Args,TEXT("AgentMode")) ||
            FParse::Param(Args,TEXT("AquilaHistoryTest"))))
            HistoryDirectory=FPaths::GetPath(WingDirectory)/TEXT("ShipHistory");
    }
    FString TrialSide;
    if (FParse::Value(Args,TEXT("AquilaHangarTrial="),TrialSide))
    {
        ActiveSession=EAquilaSession::Simulator;
        auto& Trial=HangarTrial.Emplace();
        if (!bDesktop || !Mode.Equals(TEXT("Simulator"),ESearchCase::IgnoreCase) || !bHasDirectory ||
            (TrialSide!=TEXT("Delta") && TrialSide!=TEXT("Glacier")))
            return Trial.Fail(TEXT("Hangar trial requires a carrier, simulator and isolated save directory."));
        Trial.Start(Campaign,TrialSide==TEXT("Glacier"),TestDirectory,FParse::Param(Args,TEXT("AquilaHangarReload")));
        return;
    }
    if (bDesktop && Mode.Equals(TEXT("FighterArena"), ESearchCase::IgnoreCase))
        StartFighterArena();
    else if (bDesktop && Mode.Equals(TEXT("Boarding"), ESearchCase::IgnoreCase))
    {
        ActiveSession = EAquilaSession::Boarding;
        Campaign.Loadout = FAquilaDuelLoadout::Carriers();
        DefaultPawnClass = AAquilaBoardingWalker::StaticClass();
        HUDClass = AAquilaBoardingHUD::StaticClass();
    }
    else if (bDesktop && Mode.Equals(TEXT("Simulator"), ESearchCase::IgnoreCase))
    {
        FString Resume;
        if (FParse::Value(Args,TEXT("AquilaResumeWing="),Resume))
        {
            if ((Resume!=TEXT("Delta") && Resume!=TEXT("Glacier")) ||
                !NextDuel(Resume==TEXT("Glacier"),FParse::Param(Args,TEXT("AquilaVisitShop"))))
            {
                WingError=TEXT("Could not resume this simulator wing.");
                UE_LOG(LogTemp,Warning,TEXT("Invalid or missing simulator wing checkpoint."));
            }
            return;
        }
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

void AAquilaGameMode::TravelToBoarding(bool bEnter,bool bLink)
{
    if ((bEnter && ActiveSession != EAquilaSession::Menu) || (!bEnter && ActiveSession != EAquilaSession::Boarding)) return;
    if (bEnter && Cargo.Job!=INDEX_NONE && (bCargoFault || !Cargo.Save())) return;
    const TCHAR* Target=bLink ? TEXT("AquilaView=ScoutLink") : TEXT("AquilaView=RobotSurvey");
    UGameplayStatics::OpenLevel(this, TEXT("/Engine/Maps/Entry"), true, bEnter ? Target : TEXT("AquilaView=Menu"));
}

void AAquilaGameMode::StartFighterArena(bool Swap,FAquilaArenaLoadout Loadout)
{
    if (InReplay() || (ActiveSession!=EAquilaSession::Menu && ActiveSession!=EAquilaSession::FighterArena)) return;
    ActiveSession=EAquilaSession::FighterArena;
    ArenaDraft.Reset();
    Arena.Emplace(Swap,Loadout);
    NewHistory(true);
    bPaused=bSlowArena=bArenaReady=false;
    UE_LOG(LogTemp,Display,TEXT("Fighter arena | %s start | equipment enabled | fighter effects | momentum | spectator cameras | tracking"),Swap ? TEXT("swapped") : TEXT("standard"));
}

void AAquilaGameMode::StartDuel(FAquilaDuelLoadout Loadout, bool bFly)
{
    if (InReplay() || ActiveSession == EAquilaSession::Match || Arena) return;
    Supply=FAquilaShopStock{};
    Servicing.Reset();
    WingError.Reset();
    ActiveSession = EAquilaSession::Simulator;
    bPauseOnShieldHit = false;
    PhasePaths.Reset();
    Campaign = FAquilaCampaign();
    bFittingOpen = false;
    Campaign.BeginDuel(Loadout, true);
    NewHistory(bFly);
    for (auto& Mind : ShipMinds) Mind=FAquilaShipMind{};
    if (bFly)
    {
        Campaign.DuelStats->Flight.Emplace(Campaign.ShipPosition,Campaign.EnemyPosition);
        bFastDuel=false;
    }
    bPaused = false;
    UE_LOG(LogTemp, Display, TEXT("Aquila simulator duel started."));
}

bool AAquilaGameMode::NextDuel(TOptional<bool> ResumeGlacier,bool Visit)
{
    if (InReplay() || Servicing || HangarTrial || bFittingOpen || WingDirectory.IsEmpty()) return false;
    if (ResumeGlacier.IsSet() ? ActiveSession!=EAquilaSession::Menu :
        ActiveSession!=EAquilaSession::Simulator || !FAquilaDuelWing::Recovered(Campaign)) return false;

    // Read back the actual checkpoint before replacing the finished duel. A failed save keeps the old view.
    auto Stock=Supply;
    if (!ResumeGlacier.IsSet()) Stock.Winner=Recording ? Recording->Ship[int32(Campaign.EnemyHull>0.)] : FGuid();
    auto Saved=ResumeGlacier.IsSet() ? FAquilaDuelWing::Load(WingDirectory,*ResumeGlacier)
        : FAquilaDuelWing::Save(WingDirectory,Campaign,Stock,Visit);
    if (!Saved || (Visit && !Saved->SetShop(WingDirectory,true)))
    {
        WingError=TEXT("Could not open the simulator wing save. Check the save folder.");
        return false;
    }
    HasSavedWing[int32(Saved->bGlacier)]=true;
    auto Fresh=FAquilaDuelLoadout::Carriers();
    Saved->Fit(Fresh);
    StartDuel(MoveTemp(Fresh),true);
    Servicing=MoveTemp(Saved);
    Supply=Servicing->Supply;
    if (Recording && Supply.Winner.IsValid()) Recording->Ship[int32(Servicing->bGlacier)]=Supply.Winner;
    Servicing->Service(Campaign,0.);
    UE_LOG(LogTemp,Display,TEXT("Next duel | %s | %s | berths=%d mask=%d"),Servicing->Carrier(),
        ResumeGlacier.IsSet() ? TEXT("reopened") : TEXT("saved"),Servicing->Slots.Num(),Servicing->Mask());
    return true;
}

bool AAquilaGameMode::OrderReplacement(bool Turret)
{
    if (!InShop() || !Servicing->CanOrder(Turret)) return false;
    if (!Servicing->Order(WingDirectory,Turret))
    {
        WingError=TEXT("Could not save order. Parts kept.");
        return false;
    }
    WingError.Reset();
    bPaused=false;
    Supply=Servicing->Supply;
    UE_LOG(LogTemp,Display,TEXT("Shop order | %s | duel=%d berth=%d parts=%d mount=%d"),
        Servicing->Carrier(),Supply.Duel,Servicing->Job+1,Supply.PartsMask,Servicing->MountJob+1);
    return true;
}

bool AAquilaGameMode::SaveShop(double Step,bool Flush)
{
    if (!InShop() || !Servicing->InProgress()) return true;
    if (!Servicing->AdvanceJob(WingDirectory,Step,Flush))
    {
        bPaused=true;
        WingError=TEXT("Save failed. Check the folder and resume.");
        return false;
    }
    WingError.Reset();
    if (!Servicing->InProgress())
    {
        if (Servicing->MountJob!=INDEX_NONE)
        {
            // Service is still at time zero. Use precisely the same inventory as a reload.
            const bool Side=Servicing->bGlacier;
            auto Fresh=FAquilaDuelLoadout::Carriers();
            Servicing->Fit(Fresh);
            Campaign.Loadout.ForShip(Side).Rack=MoveTemp(Fresh.ForShip(Side).Rack);
            Campaign.SelectDuelTwin(Side);
        }
        Servicing->Service(Campaign,0.);
        UE_LOG(LogTemp,Display,TEXT("Shop delivered | %s | berth=%d aboard=%d mount=%d"),
            Servicing->Carrier(),Servicing->Job+1,Servicing->Mask(),Servicing->MountJob+1);
    }
    return true;
}

bool AAquilaGameMode::DepartShop()
{
    if (!InShop() || Servicing->InProgress()) return false;
    if (!Servicing->SetShop(WingDirectory,false))
    {
        WingError=TEXT("Could not save departure. Try again.");
        return false;
    }
    WingError.Reset();
    bPaused=false;
    return true;
}

bool AAquilaGameMode::ReturnToMenu()
{
    if (!SaveShop()) return false;
    if (ActiveSession == EAquilaSession::Match && bWritable && !Save()) return false;
    ActiveSession = EAquilaSession::Menu;
    NewHistory(false);
    Arena.Reset();
    ArenaDraft.Reset();
    Servicing.Reset();
    WingError.Reset();
    PhasePaths.Reset();
    bFittingOpen = false;
    Campaign = FAquilaCampaign();
    SaveStatus.Reset();
    bPaused = false;
    return true;
}

FString AAquilaGameMode::ShipyardDirectory() const
{
    return HistoryDirectory.IsEmpty() ? FString() : FPaths::GetPath(HistoryDirectory)/TEXT("Shipyards");
}

bool AAquilaGameMode::LoadCargo()
{
    if ((Cargo.Job!=INDEX_NONE || Cargo.Order()!=INDEX_NONE) && !bCargoFault) return true;
    bCargoFault=HistoryDirectory.IsEmpty() || !Cargo.Load(FPaths::GetPath(HistoryDirectory)/TEXT("Cargo"));
    return !bCargoFault;
}

void AAquilaGameMode::Tick(float Seconds)
{
    Super::Tick(Seconds);
    // One real-time shuttle. Fast combat and spectator replays never accelerate it.
    if (!bCargoFault && Cargo.Job!=INDEX_NONE && !InReplay() && (!bPaused || ActiveSession==EAquilaSession::Menu))
        bCargoFault=!Cargo.Advance(Seconds);
    if (!bCargoFault && Cargo.Order()!=INDEX_NONE && !InReplay() && (!bPaused || ActiveSession==EAquilaSession::Menu))
        bCargoFault=!Cargo.AdvanceWork(Seconds);
    if (bPaused || bFittingOpen || ActiveSession == EAquilaSession::Menu || ActiveSession == EAquilaSession::Boarding) return;
    PhasePaths.Reset();
    if (ReplayFinished())
    {
        // Leave the breakup visible after the last verified hit. No further battle orders.
        if (Arena && Arena->FinishedAt>=0.) Arena->Advance(Seconds);
        else if (!Arena) Campaign.AdvanceWrecks(Seconds);
        return;
    }
    if (Arena)
    {
        if (bArenaReady && !ArenaDraft)
        {
            Arena->Advance(ReplayStep(bSlowArena ? Seconds*.25 : Seconds));
            CheckBattle();
        }
        return;
    }
    if (HangarTrial)
    {
        // Speed up open space, keep the approach, launch and between-battle service readable.
        auto& Trial=HangarTrial.GetValue();
        if (Trial.Stage==EAquilaHangarStage::Failed) return;
        const auto& Fighter=Trial.Wing(Campaign).Fighters[Trial.Survivor];
        const int32 Rate=Trial.InBay() || Fighter.Leg==EAquilaEscortLeg::Launching || Fighter.LandingAt>=0. ? 1 : 5;
        for (int32 I=0; I<Rate; ++I)
        {
            const auto Before=Trial.Stage;
            Trial.Advance(Campaign,Seconds,&PhasePaths);
            if (Trial.Stage!=Before) break;
        }
        return;
    }
    if (ActiveSession == EAquilaSession::Simulator)
    {
        if (Servicing)
        {
            if (InShop())
            {
                SaveShop(FMath::Min(double(Seconds),.25),false);
                return;
            }
            Servicing->Service(Campaign,FMath::Min(double(Seconds),.25));
            if (Servicing->Phase()==FAquilaDuelWing::EPhase::Depart) Servicing.Reset();
            return;
        }
        if (Recording && Campaign.BattleTime==0.)
        {
            Recording->Carriers=Campaign.Loadout;
            for (int32 S=0; S<2; ++S)
                for (int32 I=0; I<Campaign.Loadout.ForShip(S!=0).EmbarkedFighters(); ++I)
                    if (Campaign.DuelStats->Flight->Stores[S].Fighters[I].Leg==EAquilaEscortLeg::Vacant)
                        Recording->Vacant[S]|=1<<I;
        }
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
            Campaign.Advance(ReplayStep(Seconds), &PhasePaths);
            CheckBattle();
            if (ReplayFinished()) break;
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

void AAquilaGameMode::Background() { bPaused = true; SaveShop(); Save(); }
void AAquilaGameMode::Foreground() { bPaused = true; }

void AAquilaGameMode::Command(int32 Id)
{
    if (ActiveSession == EAquilaSession::Menu || bFittingOpen) return;
    if (Id == 8 && !ReplayFinished()) { bPaused = !bPaused; SaveShop(); Save(); return; }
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
    if ((Cargo.Job!=INDEX_NONE || Cargo.Order()!=INDEX_NONE) && !bCargoFault && !Cargo.Save())
        UE_LOG(LogTemp,Warning,TEXT("Cargo | Could not checkpoint the flight. Keeping the last saved position."));
    SaveShop();
    Save();
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.Remove(BackgroundHandle);
    FCoreDelegates::ApplicationHasEnteredForegroundDelegate.Remove(ForegroundHandle);
    FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(DeactivateHandle);
    Super::EndPlay(Reason);
}
