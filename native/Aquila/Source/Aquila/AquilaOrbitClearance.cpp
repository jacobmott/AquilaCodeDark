#include "AquilaBoardingBay.h"
#include "AquilaCarrierLayout.h"
#include "Chaos/TriangleMeshImplicitObject.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "PhysicsEngine/BodySetup.h"

namespace
{
constexpr double EyeRadius=82.; // Covers the near plane with room for arc approximation.
constexpr double ContactGap=2.;

bool InsideHangarAir(bool Delta,double X,double Depth,double Z)
{
    if (Z<0. || Depth<0.) return false;
    if (Depth<=58. && FMath::Abs(X)<=42. && Z<=(Depth<36. ? 40. : 32.)) return true;
    if (Depth>=58. && Depth<=82. && FMath::Abs(X)<=73. && Z<=32.) return true;

    const auto Rows=AquilaCarrier::Profile(Delta);
    if (X<Rows[0].X || X>Rows.Last().X) return false;
    for (int32 I=1; I<Rows.Num(); ++I)
    {
        const auto& A=Rows[I-1];
        const auto& B=Rows[I];
        if (X>B.X) continue;
        const double T=(X-A.X)/(B.X-A.X);
        const double Out=FMath::Lerp(A.Outboard,B.Outboard,T), In=FMath::Lerp(A.Inboard,B.Inboard,T);
        if (Depth<Out || Depth>In) return false;
        // Same two roof triangles as the flight deck liner, split from A-outboard to B-inboard.
        const double Diagonal=FMath::Lerp(A.Outboard,B.Inboard,T);
        const double Ridge=FMath::Lerp(A.OuterRoof,B.InnerRoof,T);
        const double Roof=Depth<Diagonal ?
            FMath::Lerp(FMath::Lerp(A.OuterRoof,B.OuterRoof,T),Ridge,(Depth-Out)/(Diagonal-Out)) :
            (In>Diagonal ? FMath::Lerp(Ridge,FMath::Lerp(A.InnerRoof,B.InnerRoof,T),(Depth-Diagonal)/(In-Diagonal)) : Ridge);
        return Z<=Roof;
    }
    return false;
}

// Count oriented crossings on both sides of the eye. Overlapping shells add, open gaps cancel.
// A half-open triangle edge counts shared seams once, including directly over a mesh vertex.
FIntPoint ShellCrossings(const UBodySetup& Body,const FBox& Bounds,const FVector& P,int32 Axis)
{
    const int32 U=(Axis+1)%3, V=(Axis+2)%3;
    FVector Low=P,High=P;
    Low[Axis]=Bounds.Min[Axis]-1.;
    High[Axis]=Bounds.Max[Axis]+1.;
    const Chaos::FAABB3 Column(Low-FVector(.01),High+FVector(.01));
    int32 Below=0, Above=0;
    for (const auto& Mesh : Body.TriMeshGeometries)
    {
        Mesh->VisitTriangles(Column,Chaos::FRigidTransform3::Identity,
            [&](const Chaos::FTriangle& Face,int32,int32,int32,int32)
        {
            const FVector& A=Face[0];
            const FVector& B=Face[1];
            const FVector& C=Face[2];
            const FVector N=FVector::CrossProduct(B-A,C-A);
            if (FMath::Abs(N[Axis])<1.e-9) return;
            const int32 Sign=N[Axis]>0. ? 1 : -1;
            for (int32 I=0; I<3; ++I)
            {
                const FVector& From=Face[I];
                const FVector& To=Face[(I+1)%3];
                const double DX=Sign*(To[U]-From[U]), DY=Sign*(To[V]-From[V]);
                const double Side=DX*(P[V]-From[V])-DY*(P[U]-From[U]);
                if (Side<0. || (Side==0. && (DY<0. || (DY==0. && DX<=0.)))) return;
            }
            const double Delta=FVector::DotProduct(N,A-P)/N[Axis];
            (Delta>0. ? Above : Below)+=Sign;
        });
    }
    return FIntPoint(Below,Above);
}

bool EnclosedOnAxis(const UBodySetup& Body,const FBox& Bounds,const FVector& P,int32 Axis)
{
    const FIntPoint Count=ShellCrossings(Body,Bounds,P,Axis);
    return (Count.X<0 && Count.Y>0) || (Count.X>0 && Count.Y<0);
}
}

bool AAquilaBoardingBay::InCameraHangar(const FVector& Point) const
{
    const FVector Local=GetActorTransform().InverseTransformPosition(Point)/100.;
    return InsideHangarAir(bDeltaTree,Local.X,HangarDoorY()-Local.Y,Local.Z);
}

bool AAquilaBoardingBay::InsideCarrierBody(const FVector& Eye,const FVector& Focus) const
{
    if (!ExteriorMesh || !ExteriorMesh->Bounds.GetBox().IsInsideOrOn(Eye)) return false;
    if (InCameraHangar(Eye)) return !InCameraHangar(Focus);
    const FVector P=ExteriorMesh->GetComponentTransform().InverseTransformPosition(Eye);
    // Open plating and the cut port can cancel a pressure hull crossing in the combined render mesh.
    // The uncut authored body has its own winding, including Glacier's recessed port and exterior gaps.
    if (CameraPressureHull && CameraPressureHull->GetBoundingBox().IsInsideOrOn(P))
    {
        if (const auto* Core=CameraPressureHull->GetBodySetup())
            if (ShellCrossings(*Core,CameraPressureHull->GetBoundingBox(),P,2).Y!=0) return true;
    }
    const auto* Body=ExteriorMesh->GetBodySetup();
    const FBox Bounds=ExteriorMesh->GetStaticMesh()->GetBoundingBox();
    if (!Body || !Bounds.IsInsideOrOn(P)) return false;
    // A second direction disambiguates open plating at the port and real openings between fittings.
    const bool Vertical=EnclosedOnAxis(*Body,Bounds,P,2);
    const bool Across=EnclosedOnAxis(*Body,Bounds,P,1);
    return Vertical==Across ? Vertical : EnclosedOnAxis(*Body,Bounds,P,0);
}

bool AAquilaBoardingBay::OrbitEyeBlocked(const FVector& Eye,const FVector& Focus,bool ExteriorEye) const
{
    if ((ExteriorEye || !InCameraHangar(Focus)) && CarrierEnvelopeTravel(Eye,Eye)==0.) return true;
    const auto Probe=FCollisionShape::MakeSphere(EyeRadius);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(ShuttleOrbitEye),false,GetOwner());
    return GetWorld()->OverlapBlockingTestByChannel(Eye,FQuat::Identity,ECC_Camera,Probe,Query) || InsideCarrierBody(Eye,Focus);
}

double AAquilaBoardingBay::OrbitTravel(const FVector& Start,const FVector& End,const FVector& Focus,FVector* Normal) const
{
    const double Length=FVector::Distance(Start,End);
    if (Length<UE_SMALL_NUMBER) return 1.;
    const auto Probe=FCollisionShape::MakeSphere(EyeRadius);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(ShuttleEyeTravel),false,GetOwner());
    FHitResult Hit;
    GetWorld()->SweepSingleByChannel(Hit,Start,End,FQuat::Identity,ECC_Camera,Probe,Query);
    FVector ShellNormal;
    const double Shell=CarrierEnvelopeTravel(Start,End,&ShellNormal);
    const double Contact=Hit.bBlockingHit ? FMath::Min(Shell,double(Hit.Time)) : Shell;
    double Fraction=Contact<1. ? FMath::Max(0.,Contact-ContactGap/Length) : 1.;
    if (Normal) *Normal=Contact==1. ? FVector::ZeroVector : Contact==Shell ? ShellNormal : Hit.Normal;
    // The authored hangar is also off limits from outside, including its empty, open doorway.
    if (OrbitEyeBlocked(FMath::Lerp(Start,End,Fraction),Focus,true))
    {
        double Clear=0.,Blocked=Fraction;
        while ((Blocked-Clear)*Length>.25)
        {
            const double Mid=(Clear+Blocked)*.5;
            if (OrbitEyeBlocked(FMath::Lerp(Start,End,Mid),Focus,true)) Blocked=Mid; else Clear=Mid;
        }
        Fraction=FMath::Max(0.,Clear-ContactGap/Length);
    }
    return Fraction;
}

FRotator AAquilaBoardingBay::TurnOutsideOrbit(const FVector& Focus,const FRotator& Look,double Radius,double Yaw,double Pitch) const
{
    const auto At=[&](double T) { return FRotator(Look.Pitch+T*Pitch,Look.Yaw+T*Yaw,Look.Roll).GetNormalized(); };
    const auto Eye=[&](double T) { return Focus-At(T).Vector()*Radius; };
    // At most one centimetre between the true arc and its swept chord, even at three kilometres.
    const double Degrees=FMath::Min(3.,FMath::RadiansToDegrees(FMath::Sqrt(8./FMath::Max(1.,Radius))));
    const int32 Steps=FMath::Max(1,FMath::CeilToInt((FMath::Abs(Yaw)+FMath::Abs(Pitch))/Degrees));
    FVector Start=Eye(0.);
    for (int32 I=1; I<=Steps; ++I)
    {
        const double T=double(I)/Steps;
        const FVector End=Eye(T);
        if (OrbitTravel(Start,End,Focus)<1.)
        {
            double Clear=double(I-1)/Steps,Blocked=T;
            // Keep the last clear angle on this radius, with no stored rotation beyond contact.
            for (int32 N=0; N<12; ++N)
            {
                const double Mid=(Clear+Blocked)*.5;
                if (OrbitTravel(Start,Eye(Mid),Focus)<1.) Blocked=Mid; else Clear=Mid;
            }
            const double Prior=double(I-1)/Steps;
            const double Backoff=ContactGap/(FMath::Max(1.,FVector::Dist(Start,End))*Steps);
            return At(FMath::Max(Prior,Clear-Backoff));
        }
        Start=End;
    }
    return At(1.);
}

FVector AAquilaBoardingBay::ZoomOutsideOrbit(const FVector& Focus,const FVector& Eye,double Radius,const FVector& Retreat) const
{
    const FVector Offset=Eye-Focus,Outward=Offset.GetSafeNormal();
    const double StartRadius=Offset.Size();
    FVector Normal;
    const FVector Requested=Focus+Outward*Radius;
    const double Direct=OrbitTravel(Eye,Requested,Focus,&Normal);
    if (Direct==1. || Radius<=StartRadius) return FMath::Lerp(Eye,Requested,Direct);

    // Widen around the near face. Every candidate travels directly from the real eye,
    // so a single wheel notch cannot cross a wing, jump a wall, or strand the eye inside.
    FVector Back=FVector::VectorPlaneProject(Retreat,Outward).GetSafeNormal();
    const FVector Away=FVector::VectorPlaneProject(Normal,Outward).GetSafeNormal();
    if (Back.IsNearlyZero()) Back=Away;
    FVector Side;
    if (Back.IsNearlyZero()) Outward.FindBestAxisVectors(Back,Side);
    else Side=FVector::CrossProduct(Outward,Back).GetSafeNormal();

    // The last candidate leaves the old eye tangentially. The distance from the shuttle
    // increases along the complete segment, even when starting flush against a flat wall.
    const double Tangent=FMath::Acos(FMath::Clamp(StartRadius/Radius,0.,1.));
    const auto Candidate=[&](const FVector& Along,double Angle)
    {
        return Focus+Radius*(Outward*FMath::Cos(Angle)+Along*FMath::Sin(Angle));
    };
    for (int32 Ring=1; Ring<=12; ++Ring)
    {
        const double Angle=Tangent*Ring/12.;
        for (int32 I=0; I<9; ++I)
        {
            const double A=UE_TWO_PI*(I-1)/8.;
            const FVector Along=I==0 ? Away : Back*FMath::Cos(A)+Side*FMath::Sin(A);
            if (Along.IsNearlyZero() || OrbitTravel(Eye,Candidate(Along,Angle),Focus)<1.) continue;
            double Blocked=Tangent*(Ring-1)/12.,Clear=Angle;
            for (int32 J=0; J<8; ++J)
            {
                const double Mid=(Blocked+Clear)*.5;
                if (OrbitTravel(Eye,Candidate(Along,Mid),Focus)==1.) Clear=Mid; else Blocked=Mid;
            }
            return Candidate(Along,Clear);
        }
    }
    return FMath::Lerp(Eye,Requested,Direct);
}

double AAquilaBoardingBay::ClearOrbitRadius(const FVector& Focus,const FVector& Outward,double Requested,bool ExteriorEye) const
{
    constexpr double MaxRadius=300000.;
    const auto Blocked=[&](double Radius) { return OrbitEyeBlocked(Focus+Outward*Radius,Focus,ExteriorEye); };
    if (!Blocked(Requested)) return Requested;

    // Search beside the requested eye. Geometry halfway to the shuttle cannot shorten a clear orbit.
    double Previous=0., Stride=EyeRadius;
    while (Previous<MaxRadius)
    {
        const double Offset=FMath::Min(Previous+Stride,MaxRadius);
        TOptional<double> Best;
        for (const double Direction : {-1.,1.})
        {
            double Occupied=FMath::Clamp(Requested+Direction*Previous,0.,MaxRadius);
            double Clear=FMath::Clamp(Requested+Direction*Offset,0.,MaxRadius);
            if (Clear==Occupied || Blocked(Clear)) continue;
            while (FMath::Abs(Clear-Occupied)>.5)
            {
                const double Mid=(Occupied+Clear)*.5;
                if (Blocked(Mid)) Occupied=Mid; else Clear=Mid;
            }
            if (!Best.IsSet() || FMath::Abs(Clear-Requested)<FMath::Abs(Best.GetValue()-Requested)) Best=Clear;
        }
        if (Best.IsSet()) return Best.GetValue();
        Previous=Offset;
        Stride=FMath::Min(Stride*2.,800.);
    }
    // If the entire normal range is occupied, retain the chosen zoom and put the eye in open space.
    double Clear=MaxRadius;
    do { Clear+=MaxRadius; } while (Blocked(Clear));
    return Clear;
}
