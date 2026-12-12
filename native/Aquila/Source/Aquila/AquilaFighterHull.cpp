#include "AquilaFighterHull.h"
#include "AquilaHullLayout.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "PhysicsEngine/BodySetup.h"

FAquilaFighterHull::FAquilaFighterHull(bool bGlacier)
{
    const FString Ship=bGlacier ? TEXT("Glacier") : TEXT("Delta");
    if (FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/Foundation/CarrierRig/%s/%sFighter/StaticMeshes/FighterHull"),*Ship,*Ship)))
    {
        auto* Hull=AquilaHulls::LoadRigPart(bGlacier,TEXT("FighterHull"),TEXT("Fighter"));
        if (Hull && Hull->GetBodySetup())
        {
            Hull->GetBodySetup()->CreatePhysicsMeshes();
            StudioSurface=Hull->GetBodySetup()->TriMeshGeometries;
        }
    }
    // Metres from the center of the craft. Shoulder and tip give each wing a thin outer edge.
    struct FRib { double X, Shoulder, Tip, Top, Bottom; };
    const FRib Ribs[] = {
        {-17.,3.8,6.8,2.,2.}, {-14.,5.8,bGlacier ? 13. : 18.,3.1,2.5},
        {-6.,6.,bGlacier ? 15. : 17.,4.9,3.1}, {4.,4.8,bGlacier ? 9. : 12.,5.5,3.},
        {13.,2.8,5.,3.4,2.}, {bGlacier ? 24. : 21.,.5,1.1,.7,.6}
    };
    constexpr int32 RingSize=10;
    FVector Rings[UE_ARRAY_COUNT(Ribs)][RingSize];
    for (int32 I=0; I<UE_ARRAY_COUNT(Ribs); ++I)
    {
        const auto& R=Ribs[I];
        const double Y[]={0.,R.Shoulder,R.Tip,R.Tip,R.Shoulder,0.,-R.Shoulder,-R.Tip,-R.Tip,-R.Shoulder};
        const double Z[]={R.Top,R.Top*.36,.38,-.23,-R.Bottom*.44,-R.Bottom,-R.Bottom*.44,-.23,.38,R.Top*.36};
        for (int32 J=0; J<RingSize; ++J) Rings[I][J]={R.X,Y[J],Z[J]};
    }
    for (int32 J=0; J<RingSize; ++J)
    {
        const int32 K=(J+1)%RingSize;
        const int32 Piece=(J>=1 && J<=3) ? 1 : (J>=6 && J<=8) ? 2 : 0;
        int32 I=0;
        Faces.Add({{Ribs[I].X,0.,0.},Rings[I][J],Rings[I][K],Piece});
        for (; I+1<UE_ARRAY_COUNT(Ribs); ++I)
        {
            Faces.Add({Rings[I][J],Rings[I+1][J],Rings[I+1][K],Piece});
            Faces.Add({Rings[I][J],Rings[I+1][K],Rings[I][K],Piece});
        }
        Faces.Add({{Ribs[I].X,0.,0.},Rings[I][K],Rings[I][J],Piece});
    }
}

const FAquilaFighterHull& FAquilaFighterHull::ForShip(bool bGlacier)
{
    static const FAquilaFighterHull Shapes[]={FAquilaFighterHull(false),FAquilaFighterHull(true)};
    return Shapes[int32(bGlacier)];
}

double FAquilaFighterHull::Entry(const FVector& From,const FVector& To) const
{
    const FVector Travel=To-From;
    const double LengthSquared=Travel.SizeSquared();
    if (LengthSquared<UE_SMALL_NUMBER) return 2.;
    double First=2.;
    if (!StudioSurface.IsEmpty())
    {
        const FVector Direction=Travel.GetSafeNormal();
        const double Length=Travel.Size()*100.;
        for (const auto& Mesh : StudioSurface)
        {
            double Offset=0.;
            while (Offset<Length)
            {
                Chaos::FReal HitTime=0.;
                Chaos::FVec3 Point,Normal;
                int32 Face;
                if (!Mesh->Raycast(From*100.+Direction*Offset,Direction,Length-Offset,0.,HitTime,Point,Normal,Face)) break;
                Offset+=HitTime;
                if (FVector::DotProduct(Mesh->GetFaceNormal(Face),Direction)<0.)
                { First=FMath::Min(First,Offset/Length); break; }
                Offset+=.01;
            }
        }
        return First;
    }
    for (const auto& F : Faces)
    {
        if (FVector::DotProduct(Travel,FVector::CrossProduct(F.B-F.A,F.C-F.A))>=0.) continue;
        FVector Point,Normal;
        if (FMath::SegmentTriangleIntersection(From,To,F.A,F.B,F.C,Point,Normal))
            First=FMath::Min(First,FVector::DotProduct(Point-From,Travel)/LengthSquared);
    }
    return First;
}
