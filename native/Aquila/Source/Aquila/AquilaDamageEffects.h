#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;
class USceneComponent;
class UMaterialInterface;

namespace AquilaDamageEffects
{
    constexpr double VentSeconds=5.65;
    constexpr double CoolingSeconds=6.4;
    UStaticMeshComponent* CreateVent(USceneComponent* Anchor,const FVector& Source,const FVector& Direction,
        double Length,double Width,float Seed,bool bElectrical);
    void ShowVent(UStaticMeshComponent* Vent,double Age);
    void CreatePowerArcs(UStaticMeshComponent* Head,UMaterialInterface* Glow,TArray<TObjectPtr<UStaticMeshComponent>>& Arcs);
    void ShowPowerDamage(UStaticMeshComponent* Head,UStaticMeshComponent* Cell,TObjectPtr<UStaticMeshComponent>& Vent,
        const TArray<TObjectPtr<UStaticMeshComponent>>& Arcs,double Age);
}
