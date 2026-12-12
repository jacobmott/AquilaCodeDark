#include "AquilaDamageEffects.h"
#include "AquilaTurretSupply.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

UStaticMeshComponent* AquilaDamageEffects::CreateVent(USceneComponent* Anchor,const FVector& Source,const FVector& Direction,
    double Length,double Width,float Seed,bool bElectrical)
{
    if (!FPackageName::DoesPackageExist(TEXT("/Game/Foundation/M_DamageVent"))) return nullptr;
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_DamageVent.M_DamageVent"));
    auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (!Material || !Sphere) return nullptr;
    auto* Vent=NewObject<UStaticMeshComponent>(Anchor->GetOwner());
    Vent->SetupAttachment(Anchor);
    Vent->SetMobility(EComponentMobility::Movable);
    Vent->SetStaticMesh(Sphere);
    Vent->SetMaterial(0,Material);
    Vent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Vent->SetGenerateOverlapEvents(false);
    Vent->SetCastShadow(false);
    const FVector Axis=Direction.GetSafeNormal();
    Vent->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromZ(Axis).ToQuat(),Source+Axis*(Length*.42),
        FVector(Width,Width,Length)/100.));
    Vent->SetCustomPrimitiveDataVector4f(0,FVector4f(0,Seed,bElectrical ? 1.f : 0.f,0));
    Vent->SetVisibility(false);
    Vent->RegisterComponent();
    return Vent;
}

void AquilaDamageEffects::ShowVent(UStaticMeshComponent* Vent,double Age)
{
    if (!Vent) return;
    const bool Visible=Age>=0. && Age<VentSeconds;
    if (Visible) Vent->SetCustomPrimitiveDataFloat(0,float(Age));
    if (Visible!=Vent->GetVisibleFlag()) Vent->SetVisibility(Visible);
}

void AquilaDamageEffects::CreatePowerArcs(UStaticMeshComponent* Head,UMaterialInterface* Glow,TArray<TObjectPtr<UStaticMeshComponent>>& Arcs)
{
    auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    for (int32 I=0;I<6;++I)
    {
        auto* Segment=NewObject<UStaticMeshComponent>(Head->GetOwner());
        Segment->SetupAttachment(Head);
        Segment->SetMobility(EComponentMobility::Movable);
        Segment->SetStaticMesh(Cylinder);
        Segment->SetMaterial(0,Glow);
        Segment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Segment->SetGenerateOverlapEvents(false);
        Segment->SetCastShadow(false);
        Segment->SetVisibility(false);
        Segment->RegisterComponent();
        Arcs.Add(Segment);
    }
}

void AquilaDamageEffects::ShowPowerDamage(UStaticMeshComponent* Head, UStaticMeshComponent* Cell,
    TObjectPtr<UStaticMeshComponent>& PowerVent, const TArray<TObjectPtr<UStaticMeshComponent>>& Arcs, double Age)
{
    const FVector Terminal=Cell->GetRelativeTransform().TransformPosition(FVector(-22,18,49));
    if (!PowerVent && Age>=0. && Age<AquilaDamageEffects::VentSeconds)
        PowerVent=AquilaDamageEffects::CreateVent(Head,Terminal,FVector(-.18,.12,1),28.,16.,7.3f,true);
    AquilaDamageEffects::ShowVent(PowerVent,Age);

    // Irregular discharges between the exposed terminal and housing. Stay dark between pulses.
    constexpr double Starts[]={.06,.34,.60,1.07,1.74,2.53,3.42,4.18};
    constexpr double Lengths[]={.19,.09,.12,.16,.10,.13,.09,.07};
    int32 PulseIndex=INDEX_NONE;
    for (int32 I=0;I<UE_ARRAY_COUNT(Starts);++I)
        if (Age>=Starts[I] && Age<Starts[I]+Lengths[I]) { PulseIndex=I; break; }
    for (const auto& Segment:Arcs)
        if (Segment->GetVisibleFlag()!=(PulseIndex!=INDEX_NONE)) Segment->SetVisibility(PulseIndex!=INDEX_NONE);
    if (PulseIndex==INDEX_NONE) return;
    const double Flick=FMath::FloorToDouble((Age-Starts[PulseIndex])*22.)+PulseIndex*2.4;
    const FVector Edge(AquilaReceiver::PowerAt.X-3.,15.4,Head->GetStaticMesh()->GetBoundingBox().Max.Z*.71);
    const FVector Knot=FMath::Lerp(Terminal,Edge,.49)+FVector(-1.4,1.2,1.);
    const FVector Path[]={Terminal,FMath::Lerp(Terminal,Knot,.52)+FVector(1.5,FMath::Sin(Flick)*1.9,.4),
        Knot,FMath::Lerp(Knot,Edge,.56)+FVector(FMath::Cos(Flick)*1.5,-1.4,1.2),Edge,
        Knot+FVector(-3.1,1.4,2.3),Knot+FVector(-4.6,3.8,3.2)};
    constexpr int32 Ends[][2]={{0,1},{1,2},{2,3},{3,4},{2,5},{5,6}};
    for (int32 I=0;I<Arcs.Num();++I)
    {
        const FVector A=Path[Ends[I][0]], B=Path[Ends[I][1]], D=B-A;
        const double Width=I<4 ? .67 : .41;
        Arcs[I]->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromZ(D).ToQuat(),(A+B)*.5,
            FVector(Width,Width,D.Size()+.18)/100.));
    }
}
