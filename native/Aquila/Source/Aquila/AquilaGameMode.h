#pragma once
#include "GameFramework/GameModeBase.h"
#include "AquilaSimulation.h"
#include "AquilaShipMind.h"
#include "AquilaHangarTrial.h"
#include "AquilaDuelWing.h"
#include "AquilaGameMode.generated.h"

enum class EAquilaSession : uint8 { Menu, Match, Simulator, Boarding };

UCLASS()
class AAquilaGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AAquilaGameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool Save();
    void PlayMatch();
    void TravelToBoarding(bool bEnter);
    void StartDuel(FAquilaDuelLoadout Loadout = FAquilaDuelLoadout::Carriers(), bool bFly=false);
    bool NextDuel(TOptional<bool> ResumeGlacier={},bool Visit=false);
    bool InShop() const { return Servicing && Servicing->bShop; }
    bool OrderReplacement(bool Turret=false);
    bool DepartShop();
    FAquilaShopStock Supply;
    TOptional<FAquilaDuelWing> Servicing;
    bool HasSavedWing[2]={};
    FString WingError;
    bool ReturnToMenu();
    EAquilaSession Session() const { return ActiveSession; }
    void Background();
    void Foreground();
    void Command(int32 CommandId);
    FAquilaCampaign Campaign;
    TOptional<FAquilaHangarTrial> HangarTrial;
    FAquilaShipMind ShipMinds[2];
    FAquilaPhasePaths PhasePaths;
    bool bFittingOpen = false;
    FString SaveStatus;
    bool bPaused = false;
    bool bWritable = true;
    bool bFastDuel = true;
private:
    bool SaveShop(double Step=0.,bool Flush=true);
    EAquilaSession ActiveSession = EAquilaSession::Menu;
    bool bPauseOnShieldHit = false;
    FString SaveDirectory;
    FString WingDirectory;
    double SinceSave = 0;
    FDelegateHandle BackgroundHandle, ForegroundHandle, DeactivateHandle;
};
