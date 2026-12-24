#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AquilaOrbitStage.generated.h"

struct FAquilaAtlasWorld;
struct FAquilaOrbitBattle;
struct FAquilaBase;
enum class EAquilaCutterKit : uint8;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UProceduralMeshComponent;

namespace AquilaDockArt
{
    enum EProp { Mill, Dish, Crate, Fighter, Magazine, Shield, Wrench, Pod, Gate, Orrery, Spiral, Planetary,
        Vault, Tower, Tug, Beacon, Return, Add, Minus, SurveyRobot, Hull0 };

    // The yard uses one drawing unit per metre. Small holographic selector models
    // are the only hulls allowed to use another scale inside the port.
    constexpr double Lengths[]={226., 322., 552., 1280.};
    inline double HullLength(int32 Tier) { return Lengths[FMath::Clamp(Tier,0,3)]; }
    inline FVector Anchor(int32 Tier) { return {0.,0.,Tier==3 ? 467. : 280.}; }
    inline FRotator Attitude(int32 Tier) { return {0.,Tier==3 ? 28. : 109.,0.}; }

    constexpr double Radius=6200000., Altitude=430000.;
    inline FVector Centre() { return FVector(.237,-.118,-1.).GetSafeNormal()*(Radius+Altitude); }
    inline double Limb(double Distance) { return FMath::Asin(Radius/Distance); }
}

namespace AquilaOrbitArt
{
    enum EModel { Delta, Glacier, DeltaFighter, GlacierFighter, DeltaPilot, GlacierPilot, TornKeel, TornWing, LostAft, LostBow };
    enum EEffect { Alloy, Dark, Blue, Scarlet, Amber, Mint, Ice, White, Canopy, Shell, Gas, Flash, Steel, Slate, Lamp, Pearl, Violet, Inset,
        Bark, Sapwood, Pine, Leaf };
}

// Tactical scale. Ships, salvage and shuttles use the site's local centimetres.
// This view never advances the simulation or owns a drop.
UCLASS()
class AAquilaOrbitStage : public AActor
{
    GENERATED_BODY()
public:
    AAquilaOrbitStage();
    void Prop(int32 Kind,FVector At,double Radius,double Yaw,bool Active,FQuat Mount=FQuat::Identity);
    void Render(const FAquilaOrbitBattle& Battle,const FAquilaAtlasWorld& World,float Seconds,int32 LostTier=INDEX_NONE);
    void RenderYard(const FAquilaAtlasWorld& World,const FAquilaBase* Yard,float Seconds);

private:
    friend class AAquilaFlightPawn;
    friend class FAquilaConsoleWalk;
    friend class FAquilaCoreWalk;
    friend struct FAquilaConsole;
    friend class AAquilaAtlas;
    friend struct FAquilaShipwrightArt;
    void DrawCity(int32 City,float Seconds);
    void DrawPier(float Seconds,bool Freight);
    void DrawHorizon(const FVector& Eye,const FAquilaAtlasWorld& World);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Horizon;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Stratosphere;
    FVector YardEye=FVector::ZeroVector;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Craft;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Models;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> HullPool;
    TArray<int32> HullClasses;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Effects;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Planet;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Air;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Weather;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Ocean;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Haze;
    int32 Used=0,DrawnHulls=0;

    UStaticMeshComponent* Part(UStaticMesh* Asset);
    void Place(int32 Index,const FTransform& Pose);
    void SetupStage();
    void StartFrame(const FAquilaAtlasWorld& World,float Seconds,const FVector& Eye);
    void FinishFrame();
    int32 Shape(int32 Kind,FVector Center,FVector Size,FQuat Turn=FQuat::Identity);
    void Segment(int32 Kind,FVector A,FVector B,double Width);
    void DrawHull(int32 Tier,const FVector& At,const FQuat& Turn,double Length,bool Friendly);
    void DrawCutterKit(EAquilaCutterKit Kit,FVector At,FQuat Turn,bool Active);
    void PlateHull(int32 Tier,const FVector& At,const FQuat& Turn,double Size,int32 Half);
    void DrawMiner(const FVector& At,const FVector& Facing,const FVector& Dock,float Seconds);
};
