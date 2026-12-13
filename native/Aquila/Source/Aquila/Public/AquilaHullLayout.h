#pragma once

#include "CoreMinimal.h"
#include "AquilaWeapons.h"

class UStaticMesh;
class UMaterialInterface;

namespace AquilaHulls
{
    constexpr double KeelLength=1360.;
    constexpr double ShieldScale=1.08;
    constexpr double DuelScale=.1; // Displayed ship units per simulation metre.
    constexpr int32 LegacyGunCount=30;
    constexpr int32 GunCount=60;
    inline FName GunSocket(int32 Index) { return FName(*FString::Printf(TEXT("Gun%02d"),Index+1)); }
    struct FStudyKit { const TCHAR* Folder; const TCHAR* Ring; const TCHAR* Slide; };
    inline constexpr FStudyKit StudyKits[]={
        {TEXT("Study"), TEXT("DeckRing"), TEXT("BurstBarrelB")},
        {TEXT("KineticStudy"), TEXT("KineticCannonRing"), TEXT("KineticBarrel")},
        {TEXT("PlasmaStudy"), TEXT("PlasmaCasterRing"), TEXT("PlasmaSlide")},
        {TEXT("PulseStudy"), TEXT("PulseRepeaterRing"), TEXT("PulseSlide")}
    };

    struct FLayout
    {
        FTransform MeshToShip;
        FTransform Guns[GunCount];
        EAquilaWeapon DefaultWeapon[GunCount] = {};
        int32 NumGuns=LegacyGunCount;
        FTransform Armor, Shield, Reserve, BridgeAnchor;
        FTransform HangarGate;
        bool bHasHangarGate=false;
        double GunScale=.48, SeatInset=3.5;
        bool bReviewed=false;
        bool bArticulated=false;
        bool bRetractable=false;
        bool bSlidingBarrels=false;
        bool bSlidingEmitters=false;
        bool bStudyGun[4]={};
        FVector StudyMuzzles[4][2]={};
        double StudyHinges[4]={};
        FBox2D StudyMovingBounds[4];
        uint8 DeckFinish[GunCount] = {};
        double UpperScale[GunCount] = {};
    };
    UStaticMesh* LegacyMesh(bool bGlacier);
    AQUILA_API FString ReviewedPath(bool bGlacier);
    UStaticMesh* LoadMesh(bool bGlacier);
    UStaticMesh* LoadShieldMesh(bool bGlacier);
    UStaticMesh* LoadRigPart(bool bGlacier,const FString& Part,const TCHAR* Kit);
    UMaterialInterface* Surface(bool bGlacier, FName Slot);
    const FLayout& Layout(bool bGlacier);
}
