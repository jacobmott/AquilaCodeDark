#pragma once

#include "CoreMinimal.h"
#include "AquilaInspection.h"
#include "AquilaTune.h"

// Fraction of a swept camera arm. Zoom and heading stay under direct control.
struct FAquilaCameraClearance
{
    double Fraction=1.;
    double LastTime=-1.;

    double Resolve(double Limit,double Now)
    {
        const double Elapsed=Now-LastTime;
        // Retract immediately on contact. Ease back into free space only.
        // Camera queries can run more than once in the same world frame.
        if (Limit<=Fraction || LastTime<0. || Elapsed<0. || Elapsed>.5 || AquilaInspection::ReducedMotion())
            Fraction=Limit;
        else
        {
            const double Rate=AquilaTune::Get(AquilaTune::MoveCameraRecovery);
            Fraction=Limit-(Limit-Fraction)*FMath::Exp(-Rate*Elapsed);
            if (Limit-Fraction<.0001) Fraction=Limit;
        }
        LastTime=Now;
        return Fraction;
    }
};
