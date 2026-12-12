#include "AquilaPropulsion.h"
#include "AquilaHullLayout.h"

namespace
{
TArray<FAquilaEnginePort> BuildPorts(bool bGlacier)
{
    TArray<FAquilaEnginePort> Ports;
    auto Main = [&](double X, double Y, double Z, double Radius) {
        Ports.Add({{X,Y,Z}, FVector::ForwardVector, Radius*Radius, Radius});
    };
    // Centers of the final stern cores (Delta) and the seven outer housing faces (Glacier).
    if (bGlacier)
    {
        Main(-677.,97.4,92.3,15.); Main(-677.,-46.4,92.3,15.);
        Main(-674.6,127.2,26.6,25.); Main(-679.8,25.5,27.9,30.); Main(-674.6,-76.2,26.6,25.);
        Main(-677.,86.3,-38.4,17.); Main(-677.,-35.3,-38.4,17.);
    }
    else
        for (double Z : {145.1,64.3,-16.4})
            for (double Y : {-78.3,61.6}) Main(-669.7,Y,Z,19.);

    // Bow brakes and the four transverse jets sit on the outermost triangle at each hull station.
    const int32 Stern = Ports.Num();
    Ports.Add({bGlacier ? FVector(556.,-38.5,6.) : FVector(447.,-72.35,6.), -FVector::ForwardVector,1.,10.});
    Ports.Add({bGlacier ? FVector(548.5,89.5,6.) : FVector(592.5,55.65,6.), -FVector::ForwardVector,1.,10.});
    // Trim axial banks about the hull datum. An individual lost outlet still produces an unbalanced moment.
    auto Trim = [&](int32 Start, int32 End, double Total) {
        double Left = 0, Right = 0, Sum = 0;
        for (int32 I=Start; I<End; ++I)
        {
            const double Moment=Ports[I].Mount.Y*Ports[I].Acceleration;
            Left+=FMath::Max(-Moment,0.); Right+=FMath::Max(Moment,0.);
        }
        for (int32 I=Start; I<End; ++I)
        {
            if (Ports[I].Mount.Y>0) Ports[I].Acceleration*=Left/Right;
            Sum+=Ports[I].Acceleration;
        }
        for (int32 I=Start; I<End; ++I) Ports[I].Acceleration*=Total/Sum;
    };
    Trim(0,Stern,bGlacier ? 245. : 275.);
    Trim(Stern,Ports.Num(),bGlacier ? 170. : 185.);
    auto Beam = [&](double X, double PortY, double StarboardY) {
        Ports.Add({{X,PortY,0},FVector::RightVector,180.,9.});
        Ports.Add({{X,StarboardY,0},-FVector::RightVector,180.,9.});
    };
    Beam(-352.,bGlacier ? -215.7 : -194.7,bGlacier ? 212.6 : 187.6);
    Beam( 352.,bGlacier ? -90.9 : -174.0,bGlacier ? 154.8 : 172.6);
    check(Ports.Num()<=FAquilaDrive::MaxPorts);
    return Ports;
}
}

TConstArrayView<FAquilaEnginePort> FAquilaDrive::Ports(bool bGlacier)
{
    static const auto Delta=BuildPorts(false), Glacier=BuildPorts(true);
    return bGlacier ? Glacier : Delta;
}

void FAquilaDrive::Step(bool bGlacier, const FAquilaHelmDemand& Demand, double Dt, FVector& Position, double& Yaw)
{
    const auto Layout=Ports(bGlacier);
    FVector LocalAcceleration=FVector::ZeroVector;
    double Moment=0;
    for (int32 I=0; I<Layout.Num(); ++I)
    {
        const auto& Port=Layout[I];
        const double Lever=FVector::CrossProduct(Port.Mount,Port.Direction).Z/AquilaHulls::DuelScale;
        const double Request=Port.Direction.X!=0 ? Port.Direction.X*Demand.Ahead :
            Port.Direction.Y*Demand.Sideways + FMath::Sign(Lever)*Demand.Turn;
        Output[I]=bPowered && !(DisabledPorts & (1u<<I)) ? FMath::Clamp(Request,0.,1.) : 0.;
        const double Delivered=Output[I]*Port.Acceleration;
        LocalAcceleration+=Port.Direction*Delivered;
        Moment+=Lever*Delivered;
    }
    // Planar rigid body. Inertia per unit mass uses the displayed length and beam converted to simulation metres.
    const double Inertia=(FMath::Square(AquilaHulls::KeelLength)+FMath::Square(bGlacier ? 446. : 552.))/
        (12.*FMath::Square(AquilaHulls::DuelScale));
    const double DeltaRate=Moment/Inertia*Dt;
    const double DeltaYaw=(YawRate+.5*DeltaRate)*Dt;
    const FRotator MidFacing(0,FMath::RadiansToDegrees(Yaw+.5*DeltaYaw),0);
    const FVector DeltaV=MidFacing.RotateVector(LocalAcceleration)*Dt;
    Position+=(Velocity+.5*DeltaV)*Dt;
    Velocity+=DeltaV;
    Yaw=FMath::UnwindRadians(Yaw+DeltaYaw);
    YawRate+=DeltaRate;
}

FAquilaCarrierFlight::FAquilaCarrierFlight(FVector Delta, FVector Glacier)
{
    // Both enter with the same inertial drift. All subsequent changes come from installed ports.
    const FVector Across=FVector::CrossProduct(FVector::UpVector,(Glacier-Delta).GetSafeNormal2D());
    for (auto& Drive : Drives) Drive.Velocity=Across*160.;
}
