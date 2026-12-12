#pragma once

#include "Components/StaticMeshComponent.h"
#include "AquilaSimulation.h"
#include "AquilaGunRig.generated.h"

struct FAquilaRigPose
{
    static constexpr double HingeHeight=28.;
    double Yaw, Pitch;
    static FAquilaRigPose Tracking(const FAquilaCampaign& Campaign,const FAquilaTurret& Gun,bool bGlacier,bool bAimAtPart=true);
    FTransform HeadToShip(const FAquilaTurret& Gun,bool bGlacier,double Travel) const;
    static FTransform HatchPose(double Travel);
    static FVector SlideOffset(EAquilaWeapon Weapon,double Age);
    static FTransform ShortenedBarrel(double RootX);
    FVector Muzzle(const FAquilaTurret& Gun,bool bGlacier,int32 Barrel) const;
};

UCLASS()
class UAquilaGunRig : public UStaticMeshComponent
{
    GENERATED_BODY()
public:
    static UAquilaGunRig* Create(AActor* Owner,USceneComponent* Parent,const FAquilaTurret& Item,
        bool bGlacier,const FTransform& Seat,bool bBoarding);
    static UStaticMeshComponent* ClosedHatch(AActor* Owner,USceneComponent* Parent,int32 Mount,
        bool bGlacier,const FTransform& Seat,bool bBoarding);
    void SetOperationalPose(const FAquilaRigPose& Pose,double Travel);
    void ShowShots(const FAquilaCampaign& Campaign,bool bEnemy,bool bLive);
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Barrels;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Flashes;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> MuzzleFire;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> EmitterSlide;
    void SetPose(const FAquilaRigPose& Pose);
    FAquilaRigPose DisplayPose(double Seconds) const;
    FBox TravelBounds() const
    {
        return FBox(FVector(-65,-65,-46),FVector(65,65,89));
    }
    virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

    FAquilaTurret Gun;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Hatch;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Well;
private:
    friend class FAquilaSpatialDuelFrames;
    bool bGlacierShip=false;
    bool bBoardingCollision=false;
    double LastTravel=-1.;
    bool bShotVisible=false;
    uint8 LastBroken=0;
    void UpdateFractures(const FAquilaCampaign& Campaign,bool bEnemy,bool bLive,uint8 Broken);
    void ReleaseFragments(int32 Barrel,double When);
    void MoveFragments(int32 Barrel,double Age);
    void ShowBarrelDamage(int32 Barrel,double Age);
    void ShowReceiverDamage(const FAquilaReceiverDamage* Damage,double BattleTime,bool bLive);
    UPROPERTY() TObjectPtr<UStaticMesh> IntactReceiver;
    UPROPERTY() TObjectPtr<UStaticMesh> OpenReceiver;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PowerCell;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CellFinish;
    int8 LastCellState=INDEX_NONE;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PowerVent;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PowerArcs;
    friend class FAquilaReceiverDuelFrames;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BarrelVents[2];
    int32 HotSlots[2]={INDEX_NONE,INDEX_NONE};
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> IntactBarrels;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FlyingMetal;
    FTransform ReleasePose[2];
    double ReleaseTime[2]={-1.,-1.};
    TArray<FVector> EmitterStarts;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Swivel;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> DeckRing;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ForwardCover;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> AftCover;
};
