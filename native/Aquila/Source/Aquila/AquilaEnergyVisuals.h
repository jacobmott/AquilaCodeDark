#pragma once

#include "AquilaWeapons.h"

class UMaterialInterface;
class UStaticMeshComponent;

namespace AquilaEnergy
{
    UMaterialInterface* Material();
    FLinearColor Tint(EAquilaWeapon Weapon);
    void Style(UStaticMeshComponent& Part,EAquilaWeapon Weapon,bool bBolt,bool bGlacier);
    double FlashSeconds(EAquilaWeapon Weapon);
    FVector Emitter(EAquilaWeapon Weapon,const FVector& Mouth,int32 Port);
    FTransform MuzzlePose(EAquilaWeapon Weapon,const FVector& Mouth,const FVector& Port,double Phase);
    FTransform BoltPose(EAquilaWeapon Weapon,const FVector& Tip,const FVector& Direction,
        double ViewDistance,double Travel,double Age);
}
