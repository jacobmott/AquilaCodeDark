#pragma once

#include "GameFramework/Actor.h"
#include "AquilaSimulation.h"
#include "AquilaTurretTrial.generated.h"

class UAquilaGunRig;
class UCameraComponent;
class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class SWidget;

enum class EAquilaTrialCase : uint8 { Supply, Shield, Armor, Breach, Barrel, Power, Spill, Ignition, Exchange, Count };
enum class EAquilaTrialContact : uint8 { None, Shield, Armor, Empty, BarrelA, BarrelB, Power, Loader };

// The fitting room owns this disposable cutaway. Its campaign and inventory never enter a match journal.
UCLASS()
class AAquilaTurretTrial : public AActor
{
    GENERATED_BODY()
public:
    AAquilaTurretTrial();
    virtual void BeginPlay() override;
    void Restart(EAquilaTrialCase Which);
    void Advance(double Seconds);
    void UpdateView(APlayerController& Player, float Seconds);
    TSharedRef<SWidget> Controls(FSimpleDelegate Leave);

    EAquilaTrialCase Case = EAquilaTrialCase::Supply;
    EAquilaTrialContact Contact = EAquilaTrialContact::None;
    FAquilaCampaign Range;
    bool bPaused = false;
    bool bTour = true;
    bool bCutaway = true;
    void SetReviewShip(bool Glacier) { bGlacier=Glacier; }
    void SetCutaway(bool Enabled);
    void InspectGun(bool Enabled);
    FString Status() const;
private:
    friend class FAquilaTurretTrialFrames;
    void BuildStation();
    void Step();
    void LaunchTestPulse();
    void PlaceProbe(const FVector& Mark);
    void ReadExchange();
    void Resolve(const FAquilaImpact& Impact);
    void RenderStation();
    void PositionCamera();
    void SwitchCase(int32 Offset);
    FVector TubePoint(double Fraction) const;
    UStaticMeshComponent* Part(USceneComponent* Parent, UStaticMesh* Mesh, UMaterialInterface* Material,
                               FVector Position, FVector Dimensions);
    UMaterialInterface* Finish(FLinearColor Color, float Glow = 0);

    FAquilaTurret Gun;
    UPROPERTY() TObjectPtr<UCameraComponent> Eye;
    UPROPERTY() TObjectPtr<UAquilaGunRig> Rig;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Hull;
    UPROPERTY() TObjectPtr<USceneComponent> Section;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cell;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PowerVent;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Arcs;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Tray;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LocalRounds[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Delivery;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FeedLight;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Pulse;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ImpactLight;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Tracers[2];
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Stores;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Fragments;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> LooseRounds;
    UPROPERTY() TObjectPtr<UStaticMesh> ClosedShell;
    UPROPERTY() TObjectPtr<UStaticMesh> OpenShell;
    UPROPERTY() TObjectPtr<UMaterialInterface> Dark;
    UPROPERTY() TObjectPtr<UMaterialInterface> Gold;
    UPROPERTY() TObjectPtr<UMaterialInterface> Aqua;
    UPROPERTY() TObjectPtr<UMaterialInterface> ShieldFlash;
    UPROPERTY() TObjectPtr<UMaterialInterface> Hot;
    UPROPERTY() TObjectPtr<UMaterialInterface> Metal;
    FVector TubeNodes[4];
    FVector ProbeStart, ProbeEnd, PulseSurface, ImpactAt;
    uint64 PulseId = 0, LastExchangeImpact = 0;
    int32 ExchangeStage = 0, SurvivingShotsAtFirst = 0;
    double LaunchTime = 0, HitTime = -1, Remainder = 0;
    double Yaw = -81, Pitch = 14, Distance = 335;
    bool bGlacier = false;
    bool bBreached = false, bAutomaticFeed = true, bGunView = false;
};
