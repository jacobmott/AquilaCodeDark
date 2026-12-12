#include "AquilaFlightPawn.h"
#include "AquilaSimulation.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"

namespace
{
struct FWreckPart
{
    const TCHAR* Name;
    FVector Drift;  // Local display units per second, measured against a 1360-unit carrier.
    FVector Spin;   // Axis times degrees per second.
    double BurnSeconds;
};
const FWreckPart Sections[]={
    {TEXT("PortDrive"),{-39.,-31.,-8.},{2.5,-4.3,3.1},37.},
    {TEXT("StarboardDrive"),{-34.,36.,12.},{-3.3,2.6,-3.8},48.},
    {TEXT("AftHull"),{-21.,9.,7.},{1.1,-2.5,1.3},41.},
    {TEXT("Keel"),{-3.,-14.,-28.},{-2.1,2.8,.8},30.},
    {TEXT("Bridge"),{5.,13.,33.},{2.8,-1.9,-2.2},35.},
    {TEXT("Foredeck"),{25.,-13.,9.},{-1.7,2.4,2.5},39.},
    {TEXT("Prow"),{48.,11.,-13.},{-3.9,3.1,-2.7},27.}
};
constexpr int32 WreckSectionCount=UE_ARRAY_COUNT(Sections);
}

void AAquilaFlightPawn::BuildCarrierWrecks(UMaterialInterface* FireMaterial)
{
    static_assert(UE_ARRAY_COUNT(WreckMeshes)==2*WreckSectionCount);
    WreckFire=Instances(FireMaterial,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    WreckFire->SetNumCustomDataFloats(3);
    for (int32 Side=0;Side<2;++Side)
    {
        if (!AquilaHulls::Layout(Side!=0).bReviewed) continue;
        for (int32 Part=0;Part<WreckSectionCount;++Part)
        {
            auto* Asset=AquilaHulls::LoadRigPart(Side!=0,Sections[Part].Name,TEXT("Wreck"));
            if (!Asset) continue;
            auto* Mesh=NewObject<UStaticMeshComponent>(this);
            Mesh->SetupAttachment(RootComponent);
            Mesh->SetStaticMesh(Asset);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetGenerateOverlapEvents(false);
            Mesh->SetCastShadow(false);
            Mesh->SetVisibility(false);
            Mesh->RegisterComponent();
            const int32 Index=Side*WreckSectionCount+Part;
            WreckMeshes[Index]=Mesh;
            for (int32 Vent=0;Vent<2;++Vent)
            {
                const auto* Socket=Asset->FindSocket(Vent ? TEXT("Tear2") : TEXT("Tear1"));
                checkf(Socket,TEXT("Missing torn edge on %s"),*Asset->GetName());
                WreckVents[Index][Vent]=Socket->RelativeLocation;
            }
        }
    }
}

void AAquilaFlightPawn::RenderCarrierWrecks(const FAquilaCampaign& C,const FVector& Origin,bool bShow)
{
    if (!WreckFire) return;
    WreckFire->ClearInstances();
    for (int32 Side=0;Side<2;++Side)
    {
        const auto& Hull=AquilaHulls::Layout(Side!=0).MeshToShip;
        const auto& Wreck=C.Wrecks[Side];
        for (int32 Part=0;Part<WreckSectionCount;++Part)
        {
            const int32 Index=Side*WreckSectionCount+Part;
            auto* Mesh=WreckMeshes[Index].Get();
            if (!Mesh) continue;
            const bool Visible=bShow && Wreck.IsSet();
            if (Visible!=Mesh->IsVisible()) Mesh->SetVisibility(Visible);
            if (!Visible) continue;
            const auto& S=Sections[Part];
            const double Age=Wreck->Age;
            const FQuat Heading(FVector::UpVector,FMath::DegreesToRadians(Wreck->Yaw));
            const FVector Center=(Wreck->Origin-Origin+Wreck->Velocity*Age)*ExteriorScale;
            const FVector Pivot=Hull.TransformPosition(Mesh->GetStaticMesh()->GetBounds().Origin);
            const FVector Drift=S.Drift+FVector::CrossProduct(FVector::UpVector*Wreck->YawRate,Pivot);
            const FVector Position=Center+Heading.RotateVector(Pivot+Drift*Age);
            const FQuat Spin(S.Spin.GetSafeNormal(),FMath::DegreesToRadians(S.Spin.Size()*Age));
            const FQuat Turn(FVector::UpVector,Wreck->YawRate*Age);
            const FQuat Facing=Turn*Heading*Spin;
            const FTransform Pose=Hull*FTransform(Facing,Position-Facing.RotateVector(Pivot));
            Mesh->SetRelativeTransform(Pose);
            // Match refitted exterior armor; all other UVs and materials come from the original hull.
            const FName ArmorSlot=Side ? TEXT("WreckSlot012") : TEXT("WreckSlot017");
            const int32 Slot=Mesh->GetMaterialIndex(ArmorSlot);
            auto* Armor=ArmorFinish(Side!=0,C.Loadout.ForShip(Side!=0).Armor);
            if (Slot!=INDEX_NONE && Mesh->GetMaterial(Slot)!=Armor) Mesh->SetMaterial(Slot,Armor);
            for (int32 Vent=0;Vent<2;++Vent)
            {
                const FVector Anchor=Hull.TransformPosition(WreckVents[Index][Vent]);
                const FVector LocalNormal=(Anchor-Pivot).GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
                const FVector Normal=Facing.RotateVector(LocalNormal);
                const FVector Mouth=Pose.TransformPosition(WreckVents[Index][Vent]);
                const double Life=S.BurnSeconds-(Vent ? 8. : 0.);
                const double Heat=1.-FMath::SmoothStep(.23*Life,Life,Age);
                if (Heat>0.)
                {
                    const double Flutter=1.+.12*FMath::Sin(Age*4.7+Index)+.08*FMath::Sin(Age*9.8+Vent*2.);
                    const double Size=(Vent ? 57. : 89.)*Flutter*Heat;
                    const FQuat Face=FRotationMatrix::MakeFromZ(Normal).ToQuat();
                    const int32 Id=WreckFire->AddInstance(FTransform(Face,Mouth+Normal*Size*.20,
                        FVector(Size*.85,Size,Size*1.35)/100.));
                    const float Data[]={float(.24+.1*FMath::Sin(Age*5.+Part+Vent)+.28*(1.-Heat)),
                        float(EAquilaBurst::Hull),float(Index*5+Vent+1)};
                    WreckFire->SetCustomData(Id,MakeArrayView(Data));
                    for (int32 K=0;K<3;++K)
                    {
                        const double T=FMath::Fmod(Age+.21*K,1.25);
                        const FVector Ray=(Normal+Facing.GetRightVector()*(.23*K-.27)).GetSafeNormal();
                        const double Span=(1.-T/1.25)*Heat;
                        HotFragments->AddInstance(FTransform(Ray.Rotation(),Mouth+Ray*T*80.,
                            FVector(8.,2.5,2.5)*Span/100.));
                    }
                }
                // Small scraps fly off once, from their original tear, independently of the tumbling section.
                const double ChipLife=15.+Part*1.9+Vent*3.7;
                if (Age>=ChipLife || !HullChips[Side]) continue;
                const auto Bounds=HullChips[Side]->GetStaticMesh()->GetBounds();
                const FVector Eject=S.Drift+LocalNormal*(31.+8.*Vent)+FVector::CrossProduct(FVector::UpVector*Wreck->YawRate,Anchor);
                const FVector Chip=Center+Heading.RotateVector(Anchor+Eject*Age);
                const FQuat Roll=Heading*FQuat(LocalNormal,Age*(.75+.13*Part)+Vent);
                const double Scale=(9.+2.*Vent)/FMath::Max(1.,Bounds.SphereRadius)*(1.-FMath::SmoothStep(ChipLife*.65,ChipLife,Age));
                HullChips[Side]->AddInstance(FTransform(Roll,Chip-Roll.RotateVector(Bounds.Origin)*Scale,FVector(Scale)));
            }
        }
    }
}
