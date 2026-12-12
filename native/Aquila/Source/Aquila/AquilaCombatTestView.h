#pragma once
#include "AquilaSimulation.h"

// Put an unobstructed test target over the fitting when checking ammunition, cooldowns or interception.
namespace AquilaCombatTestView
{
    inline FVector AboveMount(const FAquilaCampaign& C,bool Side,int32 Mount,double Height)
    {
        const FRotator Facing(0,Side ? 180. : FMath::RadiansToDegrees(C.Heading),0);
        const FVector Center=Side ? C.EnemyPosition : C.ShipPosition;
        return Center+Facing.RotateVector(FAquilaTurret{Mount}.MountedPose(Side).GetLocation())/AquilaHulls::DuelScale+FVector::UpVector*Height;
    }
    inline void FaceOpenSky(FAquilaCampaign& C,bool Side,int32 Mount)
    {
        (Side ? C.ShipPosition : C.EnemyPosition)=AboveMount(C,Side,Mount,35000.);
        if (C.DuelStats)
        {
            C.DuelStats->Axis=(C.EnemyPosition-C.ShipPosition).GetSafeNormal();
            C.DuelStats->Sideways=FVector::CrossProduct(FVector::UpVector,C.DuelStats->Axis).GetSafeNormal();
        }
    }
}
