#include "AquilaHullLayout.h"
#include "Algo/Find.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Misc/PackageName.h"

UStaticMesh* AquilaHulls::LegacyMesh(bool bGlacier)
{
    return LoadObject<UStaticMesh>(nullptr,bGlacier
        ? TEXT("/Game/Foundation/SM_GlacierBoardingHull.SM_GlacierBoardingHull")
        : TEXT("/Game/Foundation/SM_DeltaBoardingHull.SM_DeltaBoardingHull"));
}

FString AquilaHulls::ReviewedPath(bool bGlacier)
{
    const TCHAR* Ship=bGlacier ? TEXT("Glacier") : TEXT("Delta");
    return FString::Printf(TEXT("/Game/Foundation/BoardingReview/%s/SM_%sReview/StaticMeshes/SM_%sReview.SM_%sReview"),
        Ship,Ship,Ship,Ship);
}

UStaticMesh* AquilaHulls::LoadRigPart(bool bGlacier,const FString& Part,const TCHAR* Kit)
{
    const TCHAR* Ship=bGlacier ? TEXT("Glacier") : TEXT("Delta");
    return LoadObject<UStaticMesh>(nullptr,*FString::Printf(
        TEXT("/Game/Foundation/CarrierRig/%s/%s%s/StaticMeshes/%s.%s"),Ship,Ship,Kit,*Part,*Part));
}

UStaticMesh* AquilaHulls::LoadMesh(bool bGlacier)
{
    const FString Path=ReviewedPath(bGlacier);
    if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)))
    {
        auto* Hull=LoadObject<UStaticMesh>(nullptr,*Path);
        if (Hull && Hull->FindSocket(TEXT("CarrierBridge"))) return Hull;
    }
    return LegacyMesh(bGlacier);
}

UMaterialInterface* AquilaHulls::Surface(bool bGlacier, FName Slot)
{
    // The interior and loose fittings still use the named swatches from the original material library.
    auto* Mesh=LegacyMesh(bGlacier);
    check(Mesh);
    const int32 Index=Mesh->GetMaterialIndex(Slot);
    checkf(Index!=INDEX_NONE,TEXT("Missing %s finish on %s"),*Slot.ToString(),*Mesh->GetName());
    return Mesh->GetMaterial(Index);
}

UStaticMesh* AquilaHulls::LoadShieldMesh(bool bGlacier)
{
    if (!Layout(bGlacier).bRetractable) return LoadMesh(bGlacier);
    // Use the uncut plating so an open gun hatch does not leave a hole in the field.
    const TCHAR* Ship = bGlacier ? TEXT("Glacier") : TEXT("Delta");
    auto* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(
        TEXT("/Game/Foundation/CarrierRig/%s/%sShield/StaticMeshes/%sShield.%sShield"), Ship, Ship, Ship, Ship));
    checkf(Mesh, TEXT("Missing continuous shield surface for %s"), Ship);
    return Mesh;
}

static AquilaHulls::FLayout ReadLayout(bool bGlacier)
{
    using namespace AquilaHulls;
    auto* Mesh=LoadMesh(bGlacier);
    checkf(Mesh,TEXT("Prepare both boarding hulls before running Aquila."));
    const FBox Bounds=Mesh->GetBoundingBox();
    const double Scale=KeelLength/Bounds.GetSize().X;
    FLayout Result;
    Result.bReviewed=Mesh->FindSocket(TEXT("CarrierBridge"))!=nullptr;
    Result.bArticulated=Mesh->FindSocket(TEXT("FlushSeat01"))!=nullptr;
    Result.bRetractable=Result.bArticulated && Mesh->FindSocket(TEXT("RetractingHatches"))!=nullptr;
    const TCHAR* Ship=bGlacier ? TEXT("Glacier") : TEXT("Delta");
    Result.bSlidingBarrels=Result.bArticulated && FPackageName::DoesPackageExist(FString::Printf(
        TEXT("/Game/Foundation/CarrierRig/%s/%sVolley/StaticMeshes/MuzzleFlash"),Ship,Ship));
    Result.bSlidingEmitters=Result.bArticulated && FPackageName::DoesPackageExist(FString::Printf(
        TEXT("/Game/Foundation/CarrierRig/%s/%sEmitters/StaticMeshes/PulseSlide"),Ship,Ship)) &&
        FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/Foundation/CarrierRig/%s/%sEmitters/StaticMeshes/PlasmaSlide"),Ship,Ship));
    for (const auto& Model : AquilaWeapons::Models)
    {
        const int32 Family=int32(Model.Weapon);
        const bool Twin=Model.Weapon==EAquilaWeapon::TwinTurrets;
        if (!(Family<2 ? Result.bSlidingBarrels : Result.bSlidingEmitters)) continue;
        const auto& Study=StudyKits[Family];
        const FString Kit=FString::Printf(TEXT("/Game/Foundation/CarrierRig/%s/%s%s/StaticMeshes/"),Ship,Ship,Study.Folder);
        const FString Name=TEXT("Head")+FString(Model.Asset).RightChop(3);
        if (!FPackageName::DoesPackageExist(Kit+Name) || !FPackageName::DoesPackageExist(Kit+Study.Ring) ||
            !FPackageName::DoesPackageExist(Kit+Study.Slide)) continue;
        if (Twin && (!FPackageName::DoesPackageExist(Kit+TEXT("BurstBarrelA")) ||
            !FPackageName::DoesPackageExist(Kit+TEXT("DamagedReceiver")))) continue;
        const auto* Head=LoadObject<UStaticMesh>(nullptr,*(Kit+Name+TEXT(".")+Name));
        const FString Deck=FString::Printf(TEXT("/Game/Foundation/CarrierRig/%s/%sStudyDeck/StaticMeshes/DeckSaddle"),Ship,Ship);
        if (!FPackageName::DoesPackageExist(Deck) || !FPackageName::DoesPackageExist(Deck+TEXT("1")) ||
            !FPackageName::DoesPackageExist(Deck+TEXT("2"))) continue;
        const FString Covers=FString::Printf(TEXT("/Game/Foundation/CarrierRig/%s/%sStudyDeck/StaticMeshes/DeckCover"),Ship,Ship);
        if (!FPackageName::DoesPackageExist(Covers) || !FPackageName::DoesPackageExist(Covers+TEXT("1")) ||
            !FPackageName::DoesPackageExist(Covers+TEXT("2"))) continue;
        const auto* Ring=LoadObject<UStaticMesh>(nullptr,*(Kit+Study.Ring+TEXT(".")+Study.Ring));
        const auto* Slide=LoadObject<UStaticMesh>(nullptr,*(Kit+Study.Slide+TEXT(".")+Study.Slide));
        const auto* Left=Head ? Head->FindSocket(TEXT("TipB")) : nullptr;
        const auto* Right=Head && Twin ? Head->FindSocket(TEXT("TipA")) : Left;
        if (!Left || !Right || !Ring || !Slide) continue;
        if (Model.Weapon==EAquilaWeapon::PulseRepeater && !(Head->FindSocket(TEXT("Port1")) &&
            Head->FindSocket(TEXT("Port2")) && Head->FindSocket(TEXT("Port3")))) continue;
        Result.bStudyGun[Family]=true;
        Result.StudyMuzzles[Family][0]=Left->RelativeLocation;
        Result.StudyMuzzles[Family][1]=Right->RelativeLocation;
        Result.StudyHinges[Family]=-1.6-Ring->GetBoundingBox().Min.Z;
        FBox Bounds3D=Head->GetBoundingBox()+Slide->GetBoundingBox();
        if (Twin)
        {
            const auto* Other=LoadObject<UStaticMesh>(nullptr,*(Kit+TEXT("BurstBarrelA.BurstBarrelA")));
            if (Other) Bounds3D+=Other->GetBoundingBox();
        }
        Result.StudyMovingBounds[Family]=FBox2D(FVector2D(Bounds3D.Min.X,Bounds3D.Min.Z),
            FVector2D(Bounds3D.Max.X,Bounds3D.Max.Z));
    }
    if (Result.bReviewed)
    {
        Result.GunScale=.40;
        Result.SeatInset=.85;
    }
    FVector Pivot=Bounds.GetCenter();
    // Aim at the inhabited body. The survey mast extends far above the main deck.
    Pivot.Z=Bounds.Min.Z+Bounds.GetSize().Z*(bGlacier ? .42 : .29);
    Result.MeshToShip=FTransform(FQuat::Identity,-Pivot*Scale,FVector(Scale));
    auto Socket=[&](FName Name)
    {
        const auto* S=Mesh->FindSocket(Name);
        checkf(S,TEXT("Missing %s on %s. Run native Prepare before packaging."),*Name.ToString(),*Mesh->GetName());
        return FTransform(S->RelativeRotation,Result.MeshToShip.TransformPosition(S->RelativeLocation));
    };
    Result.NumGuns=Mesh->FindSocket(GunSocket(GunCount-1)) ? GunCount : LegacyGunCount;
    for (int32 I=0; I<Result.NumGuns; ++I)
    {
        const FName Name=GunSocket(I);
        Result.Guns[I]=Socket(Name);
        if (Result.bArticulated)
        {
            const auto* Mark=Mesh->FindSocket(FName(*FString::Printf(TEXT("FlushSeat%02d"),I+1)));
            checkf(Mark,TEXT("Missing flush mount size on %s"),*Name.ToString());
            Result.UpperScale[I]=Mark->RelativeScale.X;
            Result.DeckFinish[I]=FCString::Atoi(*Mark->Tag);
        }
        if (Result.NumGuns == GunCount)
        {
            const FString& Tag=Mesh->FindSocket(Name)->Tag;
            const auto* Model=Algo::FindByPredicate(AquilaWeapons::Models,[&](const auto& M){ return Tag==M.Asset; });
            checkf(Model,TEXT("Unknown carrier fitting %s on %s"),*Tag,*Name.ToString());
            if (Model) Result.DefaultWeapon[I]=Model->Weapon;
        }
    }
    Result.Armor=Socket(TEXT("Armor"));
    if (const auto* Dock=Mesh->FindSocket(TEXT("BoardingDock")))
    {
        Result.bHasHangarGate=true;
        Result.HangarGate=FTransform(Dock->RelativeRotation,Dock->RelativeLocation,Dock->RelativeScale)*Result.MeshToShip;
    }
    Result.Shield=Socket(TEXT("Shield"));
    Result.Reserve=Socket(TEXT("Reserve"));
    Result.BridgeAnchor=Socket(Result.bReviewed ? TEXT("CarrierBridge") : bGlacier ? TEXT("CommandBridge") : TEXT("BoardingDock"));
    return Result;
}

const AquilaHulls::FLayout& AquilaHulls::Layout(bool bGlacier)
{
    // Only numeric transforms survive here. Saved mount indices require no asset or world references.
    static const FLayout Ships[]={ReadLayout(false),ReadLayout(true)};
    return Ships[int32(bGlacier)];
}
