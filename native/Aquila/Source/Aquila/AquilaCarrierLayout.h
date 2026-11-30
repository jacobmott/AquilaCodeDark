#pragma once

#include "CoreMinimal.h"

namespace AquilaCarrier
{
enum class EShip { Delta, Glacier };
struct FStation
{
    EShip Ship;
    double X, Outboard, Inboard, OuterRoof, InnerRoof;
};
inline constexpr FStation Stations[] = {
#define CARRIER_STATION(Ship, X, Out, In, Low, High) {EShip::Ship, X, Out, In, Low, High},
#include "AquilaCarrierStations.inl"
#undef CARRIER_STATION
};

inline TConstArrayView<FStation> Profile(bool bDelta)
{
    int32 Split=0;
    while (Split<UE_ARRAY_COUNT(Stations) && Stations[Split].Ship==EShip::Delta) ++Split;
    const auto All=MakeArrayView(Stations);
    return bDelta ? All.Left(Split) : All.RightChop(Split);
}

inline FStation Section(TConstArrayView<FStation> Rows,double X)
{
    for (int32 I=1; I<Rows.Num(); ++I)
    {
        const auto& A=Rows[I-1];
        const auto& B=Rows[I];
        if (X>B.X) continue;
        const double T=FMath::Clamp((X-A.X)/(B.X-A.X),0.,1.);
        return {A.Ship,X,FMath::Lerp(A.Outboard,B.Outboard,T),FMath::Lerp(A.Inboard,B.Inboard,T),
                FMath::Lerp(A.OuterRoof,B.OuterRoof,T),FMath::Lerp(A.InnerRoof,B.InnerRoof,T)};
    }
    return Rows.Last();
}
}
