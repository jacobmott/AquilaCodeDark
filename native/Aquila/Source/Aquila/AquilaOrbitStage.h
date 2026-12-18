#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AquilaOrbitStage.generated.h"

struct FAquilaAtlasWorld;
struct FAquilaOrbitBattle;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// Tactical scale. Ships, salvage and shuttles use the site's local centimetres.
// This view never advances the simulation or owns a drop.
UCLASS()
class AAquilaOrbitStage : public AActor
{
    GENERATED_BODY()
public:
    AAquilaOrbitStage();
    void Render(const FAquilaOrbitBattle& Battle,const FAquilaAtlasWorld& World,float Seconds);

private:
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Craft;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Models;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Effects;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Planet;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Air;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Weather;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Ocean;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Haze;
    int32 Used=0;

    UStaticMeshComponent* Part(UStaticMesh* Asset);
    void Place(int32 Index,const FTransform& Pose);
    void SetupStage();
};
