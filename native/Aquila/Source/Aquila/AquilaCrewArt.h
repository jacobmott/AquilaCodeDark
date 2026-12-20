#pragma once

#include "CoreMinimal.h"
#include "AquilaHullLayout.h"
#include "Misc/PackageName.h"

// Visual replacements only. The original intact fighter still supplies physics and the shield.
namespace AquilaCrewArt
{
    // One cached robot per fighter, anchored at its camera eye.
    UStaticMesh* Operator(int32 Variant);

    inline bool Installed(bool Glacier)
    {
        const TCHAR* Ship=Glacier ? TEXT("Glacier") : TEXT("Delta");
        return FPackageName::DoesPackageExist(FString::Printf(
            TEXT("/Game/Foundation/CarrierRig/%s/%sCrew/StaticMeshes/FighterHull"),Ship,Ship));
    }

    // In local fighter metres. The exporter mirrors Y going from Blender to Unreal.
    inline FVector Optic(bool Glacier)
    {
        return Glacier ? FVector(.5,0.,4.2) : FVector(5.75,0.,4.8);
    }

    inline FVector Flash(bool Glacier,int32 Shot)
    {
        const double Side=Shot%2 ? 1. : -1.;
        return Glacier ? FVector(4.31,Side*7.75,-1.73) : FVector(7.54,Side*7.,-2.23);
    }
}
