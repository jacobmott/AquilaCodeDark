#pragma once

#include "CoreMinimal.h"
#include "AquilaTune.h"

// Metres and seconds. One clock drives the hull, boarding deck, people and sound.
// The bow meets the same level apron for both towns.
namespace AquilaFerry
{
constexpr double Period=42.;
constexpr double BeamX=69., BerthY=-74., FloorZ=1.5;
constexpr double Alongside=10., Open=12.8, Close=25.4, Depart=28.;
inline double Travel(double T)
{
    return 1.-FMath::SmoothStep(1.,Alongside,T)+FMath::SmoothStep(Depart,Period,T);
}
inline double Ramp(double T)
{
    return FMath::SmoothStep(Alongside+.4,Open,T)-FMath::SmoothStep(Close,Depart-.5,T);
}
inline FVector Hull(double T,bool Still)
{
    const double D=Travel(T);
    const double Bob=Still ? 0. : .105*FMath::Sin(2.32*T)*FMath::SmoothStep(0.,.16,D*(1.-D));
    return {BeamX,BerthY-90.*D,Bob};
}
// Predict along the actual eased route. Keep the horizon level as the boat bobs.
inline FVector CameraLead(double T)
{
    const double Seconds=AquilaTune::Get(AquilaTune::MoveFerryLead)/1000.;
    const double Ahead=90.*(Travel(T)-Travel(T+Seconds));
    return FVector(0.,Ahead,0.);
}
inline double Passage(double T,int32 Person)
{
    // Short acceleration and braking at each end keep the stride steady on the ramp.
    const double Time=FMath::Clamp(T-Open-.3-.44*Person,0.,9.);
    return Time<1. ? Time*Time/16. : Time>8. ? 1.-FMath::Square(9.-Time)/16. : (Time-.5)/8.;
}
inline FVector Passenger(double T,int32 Person,bool First,bool Still)
{
    const bool Small=Person%2!=0;
    const double Side=Person<2 ? -1. : 1.;
    const FVector Start=Hull(T,Still)+FVector(Side*(Small ? 1.32 : 2.71),Small ? 3.7 : 2.4,FloorZ);
    const FVector Home(BeamX+Side*(Small ? 1.44 : 2.51),-57.72+(Small ? .41 : 0.),FloorZ);
    return First ? FMath::Lerp(Start,Home,Passage(T,Person)) : Home;
}
inline double Sound(double T)
{
    auto Horn=[T](double Start,double Note,double Span)
    {
        const double U=T-Start;
        if (U<0. || U>Span) return 0.;
        const double A=UE_DOUBLE_TWO_PI*Note*U;
        return FMath::SmoothStep(0.,.14,U)*(1.-FMath::SmoothStep(Span-.27,Span,U))*
            (.16*FMath::Sin(A)+.075*FMath::Sin(1.502*A)+.026*FMath::Sin(2.01*A));
    };
    auto Impact=[T](double Start)
    {
        const double U=T-Start;
        return U<0. || U>1. ? 0. : .25*FMath::Exp(-7.*U)*FMath::Sin(UE_DOUBLE_TWO_PI*U*(129.-38.*U));
    };
    return Horn(.08,659.,.56)+Horn(.56,988.,.52)+Horn(1.48,146.83,1.62)+Horn(3.45,110.,1.08)+
        Impact(Alongside)+Impact(Open)+Impact(Close)+Impact(Depart-.5)+Horn(27.5,146.83,1.52);
}
}
