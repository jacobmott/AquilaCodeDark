#include "AquilaEnergyVisuals.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

UMaterialInterface* AquilaEnergy::Material()
{
    const TCHAR* Package=TEXT("/Game/Foundation/M_CarrierEnergy");
    if (!FPackageName::DoesPackageExist(Package)) return nullptr;
    return LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_CarrierEnergy.M_CarrierEnergy"));
}

FLinearColor AquilaEnergy::Tint(EAquilaWeapon Weapon)
{
    return Weapon==EAquilaWeapon::PlasmaCaster ? FLinearColor(.84f,.19f,1.f) : FLinearColor(.13f,1.f,.56f);
}

void AquilaEnergy::Style(UStaticMeshComponent& Part,EAquilaWeapon Weapon,bool bBolt,bool bGlacier)
{
    const FLinearColor Color=Tint(Weapon);
    Part.SetCustomPrimitiveDataVector4f(0,FVector4f(Color.R,Color.G,Color.B,1.f));
    Part.SetCustomPrimitiveDataFloat(4,(Weapon==EAquilaWeapon::PulseRepeater ? 2.f : 0.f)+(bBolt ? 1.f : 0.f));
    Part.SetCustomPrimitiveDataFloat(6,bGlacier ? 1.f : 0.f);
}

double AquilaEnergy::FlashSeconds(EAquilaWeapon Weapon)
{
    return Weapon==EAquilaWeapon::PlasmaCaster ? .32 : .125;
}

FVector AquilaEnergy::Emitter(EAquilaWeapon Weapon,const FVector& Mouth,int32 Port)
{
    if (Weapon==EAquilaWeapon::PlasmaCaster) return Mouth;
    // Exact centers of the three emitter faces in the authored repeater head.
    const double Angle=UE_TWO_PI*Port/3.;
    return Mouth+FVector(-1.,13.*FMath::Sin(Angle),13.*FMath::Cos(Angle));
}

FTransform AquilaEnergy::MuzzlePose(EAquilaWeapon Weapon,const FVector& Mouth,const FVector& Port,double Phase)
{
    if (Weapon==EAquilaWeapon::PlasmaCaster)
    {
        const double Diameter=25.+32.*FMath::Sqrt(Phase);
        return FTransform(FQuat::Identity,Mouth+FVector(4.+5.*Phase,0,0),
            FVector(17.-7.*Phase,Diameter,Diameter)/100.);
    }
    const FVector Start=Port;
    const FVector Axis=(Mouth+FVector(46.,0,0)-Start).GetSafeNormal();
    const double Length=46.-34.*Phase, Width=8.2-4.8*Phase;
    return FTransform(Axis.ToOrientationQuat(),Start+Axis*(Length*.5),FVector(Length,Width,Width)/100.);
}

FTransform AquilaEnergy::BoltPose(EAquilaWeapon Weapon,const FVector& Tip,const FVector& Direction,
    double ViewDistance,double Travel,double Age)
{
    const bool Globe=Weapon==EAquilaWeapon::PlasmaCaster;
    const double Width=Globe ? FMath::Clamp(ViewDistance*.0085,5.0,37.0) : FMath::Clamp(ViewDistance*.0023,1.25,11.);
    const double Reach=Globe ? Width*1.22 : FMath::Clamp(ViewDistance*.019,15.,91.);
    const double Length=FMath::Min(Reach,Travel);
    const FQuat Facing=Direction.ToOrientationQuat();
    const FQuat Spin=Globe ? FQuat(FVector::ForwardVector,Age*4.6) : FQuat::Identity;
    return FTransform(Facing*Spin,Tip-Direction*(Length*.5),FVector(Length,Width,Width)/100.);
}
