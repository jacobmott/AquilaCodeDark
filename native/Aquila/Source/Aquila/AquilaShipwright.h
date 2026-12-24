#pragma once

#include "CoreMinimal.h"

class AAquilaOrbitStage;

// Yard positions are in metres. +X away from the viewer, +Y right, +Z up.
namespace AquilaShipwright
{
    void Builder(AAquilaOrbitStage& Stage,FVector At,FQuat View,double Height,double Time,bool Speaking);
    constexpr double HarvesterLength=5.5;
    constexpr double TenderLength=20.;
    constexpr double SlipDepth=1250.;
    constexpr double SlipOffset=195.;
    // Open moorings beyond the observation deck, in station metres.
    struct FSlip
    {
        FVector Center;
        FQuat Heading;
        double Length;
    };
    FSlip Slip(int32 Tier,FVector Station,FQuat View);
    void BuildHull(AAquilaOrbitStage& Stage,const FSlip& Berth,int32 Tier,double Time,double Completion);
    void ServiceDeck(AAquilaOrbitStage& Stage,FVector At,FQuat View,double Time,double Completion,bool Selected);
    // Only the picker uses small models. Outside, a metre is a metre.
    void Model(AAquilaOrbitStage& Stage,int32 Tier,FVector At,FQuat Turn,double Length);
    void MachineEscort(AAquilaOrbitStage& Stage,FVector At,FQuat Axis,double Phase);
    void Apron(AAquilaOrbitStage& Stage,FVector Floor,FQuat Heading);
}
