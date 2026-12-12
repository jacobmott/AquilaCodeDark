#include "AquilaBoardingBay.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
constexpr double SectionMetres=64.;
constexpr double HullClearanceMetres=5.;

const TArray<FVector2D>& SectionNormals()
{
    static const TArray<FVector2D> Directions=[]
    {
        TArray<FVector2D> Result;
        for (int32 I=0; I<16; ++I)
        {
            const double A=I*UE_TWO_PI/16.;
            Result.Emplace(FMath::Cos(A),FMath::Sin(A));
        }
        return Result;
    }();
    return Directions;
}
}

void AAquilaBoardingBay::BuildCameraSections()
{
    // The folded, open sheets in the rendered ships cannot define a solid by winding.
    // Start with closed cross sections of every triangle in the original full model.
    CameraSections.Reset();
    const bool Delta=bDeltaTree,Glacier=!bDeltaTree;
#define CARRIER_SECTION(Ship,Index,...) if (Ship) CameraSections.Add(Index,FAquilaCameraSection{{__VA_ARGS__}});
#include "AquilaCarrierCameraSections.inl"
#undef CARRIER_SECTION
    const FTransform& Mesh=ExteriorMesh->GetComponentTransform();
    const auto& Normals=SectionNormals();
    auto IncludeBox=[&](const FBox& Box)
    {
        for (int32 S=FMath::FloorToInt(Box.Min.X/SectionMetres); S<=FMath::FloorToInt(Box.Max.X/SectionMetres); ++S)
        {
            auto* Slice=CameraSections.Find(S);
            if (!Slice)
            {
                FAquilaCameraSection Empty;
                for (double& D : Empty.Limits) D=-TNumericLimits<double>::Max();
                Slice=&CameraSections.Add(S,Empty);
            }
            for (int32 N=0; N<Normals.Num(); ++N)
            {
                const auto& V=Normals[N];
                const double Support=V.X*(V.X>0. ? Box.Max.Y : Box.Min.Y)+V.Y*(V.Y>0. ? Box.Max.Z : Box.Min.Z);
                Slice->Limits[N]=FMath::Max(Slice->Limits[N],Support);
            }
        }
    };
    for (const USceneComponent* Child : ExteriorMesh->GetAttachChildren())
    {
        const auto* Gun=Cast<UStaticMeshComponent>(Child);
        if (!Gun || !Gun->ComponentHasTag(TEXT("FittedTurret"))) continue;
        const FBox Bounds=Gun->GetStaticMesh()->GetBoundingBox().TransformBy(Gun->GetRelativeTransform());
        IncludeBox(FBox(Bounds.Min/100.,Bounds.Max/100.));
    }
    for (const auto& Entry : Batches)
    {
        const auto* Parent=Entry.Key.Key;
        const int32 Finish=Entry.Key.Value/6;
        // Only the main ship contributes. A returning shuttle or the star field cannot grow its hull.
        if (Finish==Star || Finish==Exhaust || Parent==ShuttleFrame || Parent->IsAttachedTo(ShuttleFrame)
            || Parent==SurveyBuoy || Parent->IsAttachedTo(SurveyBuoy)
            || StoredShips.ContainsByPredicate([&](const auto& Craft){return Parent==Craft || Parent->IsAttachedTo(Craft);})) continue;
        const auto* Parts=Entry.Value;
        const FBox Source=Parts->GetStaticMesh()->GetBoundingBox();
        for (int32 I=0; I<Parts->GetInstanceCount(); ++I)
        {
            FTransform Instance;
            Parts->GetInstanceTransform(I,Instance,true);
            FBox Box(ForceInit);
            for (int32 C=0; C<8; ++C)
            {
                const FVector Corner(C&1 ? Source.Max.X : Source.Min.X,C&2 ? Source.Max.Y : Source.Min.Y,C&4 ? Source.Max.Z : Source.Min.Z);
                Box+=Mesh.InverseTransformPosition(Instance.TransformPosition(Corner))/100.;
            }
            IncludeBox(Box);
        }
    }
}

double AAquilaBoardingBay::CarrierEnvelopeTravel(const FVector& Start,const FVector& End,FVector* Normal) const
{
    if (!ExteriorMesh || CameraSections.IsEmpty()) return 1.;
    const auto& Mesh=ExteriorMesh->GetComponentTransform();
    const FVector A=Mesh.InverseTransformPosition(Start)/100.,B=Mesh.InverseTransformPosition(End)/100.;
    const double Pad=HullClearanceMetres/Mesh.GetScale3D().GetAbsMin();
    const auto& Normals=SectionNormals();
    double First=1.;
    // Intersect the entire eye movement with each expanded convex solid, including its end caps.
    for (const auto& Entry : CameraSections)
    {
        const double Left=Entry.Key*SectionMetres-Pad, Right=(Entry.Key+1)*SectionMetres+Pad;
        if (FMath::Max(A.X,B.X)<Left || FMath::Min(A.X,B.X)>Right) continue;
        double Enter=0.,Exit=First;
        FVector NearNormal=FVector::ZeroVector;
        const auto Clip=[&](double From,double To,const FVector& Face)
        {
            if (From>0. && To>0.) return false;
            if (From>0. || To>0.)
            {
                const double T=From/(From-To);
                if (From>0. && T>Enter) { Enter=T; NearNormal=Face; }
                else if (To>0.) Exit=FMath::Min(Exit,T);
            }
            return Enter<=Exit;
        };
        if (!Clip(Left-A.X,Left-B.X,-FVector::ForwardVector) || !Clip(A.X-Right,B.X-Right,FVector::ForwardVector)) continue;
        bool Inside=true;
        for (int32 N=0; N<Normals.Num() && Inside; ++N)
        {
            const FVector Face(0.,Normals[N].X,Normals[N].Y);
            const double Limit=Entry.Value.Limits[N]+Pad;
            Inside=Clip(FVector::DotProduct(A,Face)-Limit,FVector::DotProduct(B,Face)-Limit,Face);
        }
        if (Inside && Enter<First)
        {
            First=Enter;
            if (Normal) *Normal=Mesh.TransformVectorNoScale(NearNormal/Mesh.GetScale3D()).GetSafeNormal();
            if (First==0.) break;
        }
    }
    return First;
}
