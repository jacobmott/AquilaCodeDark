#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"

void AAquilaFlightPawn::RenderEngines()
{
    const auto* Mode=Game();
    const auto& C=Mode->Campaign;
    const bool bFlying=C.DuelStats && C.DuelStats->Flight && !Mode->bFittingOpen;
    if (!bFlying && EnginePlumes.IsEmpty()) return;
    if (EnginePlumes.IsEmpty())
    {
        auto* Gas=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_EnginePlume.M_EnginePlume"));
        if (!ensure(Gas)) return;
        for (int32 Side=0; Side<2; ++Side)
        {
            auto* Anchor=Side ? EnemyRoot.Get() : ShipRoot.Get();
            for (const auto& Port : FAquilaDrive::Ports(Side!=0))
            {
                const auto Exhaust=-Port.Direction;
                const auto Rotation=FRotationMatrix::MakeFromZ(Exhaust).ToQuat();
                if (Port.Direction.X<=0.)
                {
                    auto* Collar=Shape(Anchor,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),Port.Mount,FVector(2.5*Port.Radius,2.5*Port.Radius,5.),0);
                    auto* Mouth=Shape(Anchor,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),Port.Mount+3.*Exhaust,FVector(1.85*Port.Radius,1.85*Port.Radius,2.),1);
                    for (auto* Part : {Collar,Mouth})
                    {
                        Part->SetRelativeRotation(Rotation);
                        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                        ManeuverPorts.Add(Part);
                    }
                }
                auto* Plume=Shape(Anchor,TEXT("/Engine/BasicShapes/Sphere.Sphere"),Port.Mount,FVector(1.),2);
                Plume->SetRelativeRotation(Rotation);
                Plume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Plume->SetMaterial(0,Gas);
                EnginePlumes.Add(Plume);
            }
        }
    }
    for (const auto& Part : ManeuverPorts) Part->SetVisibility(bFlying);
    int32 Index=0;
    for (int32 Side=0; Side<2; ++Side)
    {
        const auto Layout=FAquilaDrive::Ports(Side!=0);
        for (int32 I=0; I<Layout.Num(); ++I)
        {
            auto* Plume=EnginePlumes[Index++].Get();
            const double Throttle=bFlying ? C.DuelStats->Flight->Drives[Side].Output[I] : 0.;
            Plume->SetVisibility(Throttle>0.);
            if (Throttle<=0.) continue;
            const auto& Port=Layout[I];
            const double Length=Port.Radius*(Port.Direction.X>0. ? 13. : 10.)*(.26+.74*Throttle);
            const double Width=Port.Radius*3.8;
            // The gas begins at local z=-.76 inside the sphere, exactly at the outlet.
            Plume->SetRelativeLocation(Port.Mount-Port.Direction*(Length*.38));
            Plume->SetRelativeScale3D(FVector(Width,Width,Length)/100.);
            Plume->SetCustomPrimitiveDataVector4f(0,FVector4f(Throttle,float(Side),FMath::Fmod(C.BattleTime*7.+I,2.*UE_DOUBLE_PI),0));
        }
    }
}
