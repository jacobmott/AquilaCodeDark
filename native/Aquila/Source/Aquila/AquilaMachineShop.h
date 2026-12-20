#pragma once

#include "GameFramework/Actor.h"
#include "AquilaShopRoute.h"
#include "AquilaMachineShop.generated.h"

class UCameraComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
struct FAquilaDuelWing;

// Human-scale cutaway of the active pair of berths. All layout dimensions are in metres.
UCLASS()
class AAquilaMachineShop : public AActor
{
    GENERATED_BODY()
public:
    AAquilaMachineShop();
    void Build(const FAquilaDuelWing& Wing);
    void Display(const FAquilaDuelWing& Wing,UCameraComponent& Camera,bool DeckView);
    static double CartPosition(double Work);
    static constexpr double WalkY=FAquilaShopRoute::GalleryY, WalkZ=FAquilaShopRoute::Elevation, Dock=64.;
    FVector Point(double X,double Y,double Z) const { return GetActorTransform().TransformPosition(FVector(X,Y,Z)*100.); }
    FVector Local(FVector World) const { return GetActorTransform().InverseTransformPosition(World)*.01; }
    double SightHeight() const { return Lift; }
    FVector FollowPoint() const;
    FVector OrderPoint(bool Turret) const;
    FVector StockPoint() const;
    FVector OrderBadge(bool Turret) const;
    FVector StockBadge() const;
    bool DispatchReady() const;
    bool Fits() const;
    bool HasCrewArt() const { return bCrewArt; }
    bool PilotInReach(FVector Visitor) const;
    FVector PilotPosition() const;
    FVector Envelope=FVector::ZeroVector;
    int32 Target=0;
    double Travel=0.;
private:
    friend class FAquilaShopGraphics;
    enum EFinish { Shadow,Iron,Steel,Panel,Paint,Stripe,Lamp,Ice,Gold,Glass };
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Finish;
    UPROPERTY() TObjectPtr<USceneComponent> Cart;
    UPROPERTY() TObjectPtr<USceneComponent> Cargo;
    UPROPERTY() TObjectPtr<USceneComponent> Cover;
    UPROPERTY() TObjectPtr<USceneComponent> Accepted;
    UPROPERTY() TObjectPtr<USceneComponent> Gantry;
    UPROPERTY() TObjectPtr<USceneComponent> Curtain;
    UPROPERTY() TObjectPtr<USceneComponent> CounterDisplay;
    UPROPERTY() TObjectPtr<USceneComponent> Samples[2];
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> DeliveryLights;
    UPROPERTY() TObjectPtr<USceneComponent> Door[10];
    UPROPERTY() TObjectPtr<USceneComponent> Mount[3];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Pilot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Section[3];
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Tube;
    bool Glacier=false;
    bool bCrewArt=false;
    UStaticMeshComponent* Visual(const TCHAR* Part,USceneComponent* Parent=nullptr);
    double Lift=0.;
    USceneComponent* Node(USceneComponent* Parent=nullptr);
    UStaticMeshComponent* Block(FVector At,FVector Size,EFinish Tint,USceneComponent* Parent=nullptr,
        FRotator Angles=FRotator::ZeroRotator,bool Solid=false,bool Round=false);
    void Sign(const FString& Text,FVector At,double Height,double Yaw,FColor Tint,USceneComponent* Parent=nullptr);
    void MakeDispatch(int32 Slot);
    void MakeFixtures(const FAquilaDuelWing& Wing);
    void UpdateFixtures(const FAquilaDuelWing& Wing);
    void FrameCounter(UCameraComponent& Camera) const;
    void MakeHall(const FAquilaDuelWing& Wing);
    void MakeTrolley(const FAquilaDuelWing& Wing);
};
