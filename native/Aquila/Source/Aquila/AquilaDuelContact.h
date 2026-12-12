#pragma once

#include "AquilaSimulation.h"

namespace AquilaDuelContact
{
    struct FSurface
    {
        FVector Point = FVector::ZeroVector;
        FVector Normal = FVector::ZeroVector;
        int32 Barrel = INDEX_NONE;
        double Fraction = 2.;
        EAquilaReceiverContact Receiver = EAquilaReceiverContact::None;
    };

    // Positions here are in the target ship's displayed frame. Only the firing path converts to world metres.
    bool HasCarrierSurfaces(const FAquilaCampaign& Campaign,bool bGlacier);
    bool NearTwin(const FAquilaCampaign& Campaign,bool bGlacier,const FVector& Start,const FVector& Direction);
    bool AimAtTwin(const FAquilaCampaign& Campaign,bool bGlacier,FVector& ShipPoint);
    bool ShieldEntry(bool bGlacier, const FVector& Start, const FVector& End, FSurface& Hit);
    bool Sweep(const FAquilaCampaign& Campaign,bool bGlacier,const FVector& Start,const FVector& End,FSurface& Hit,int32 EmittingMount=INDEX_NONE);
    // All positions and the fully raised head are in the firing carrier's displayed frame.
    bool ClearDeparture(const FAquilaCampaign& Campaign,bool bGlacier,const FAquilaTurret& Gun,int32 Barrel,
        const FTransform& Head,const FVector& Muzzle,const FVector& Destination);
}
