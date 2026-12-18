#pragma once
#include "AquilaBoardingBay.h"
#include "AquilaCargo.h"
#include "AquilaTreasureRoom.generated.h"

class AAquilaBoardingWalker;
class AAquilaFlightPawn;
class AAquilaGameMode;
class UPointLightComponent;
class UProceduralMeshComponent;
class UTexture2D;

// Deck coordinates are metres. Each raised switch shares its transform with its hit surface.
UCLASS()
class AAquilaTreasureRoom : public AAquilaBoardingBay
{
    GENERATED_BODY()
public:
    AAquilaTreasureRoom();
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void UpdateDeck(float Seconds);

private:
    friend class AAquilaFlightPawn;
    friend class FAquilaTreasureWalk;
    UPROPERTY() TObjectPtr<AAquilaBoardingWalker> Visitor;
    UPROPERTY() TObjectPtr<AAquilaFlightPawn> Host;
    UPROPERTY() TObjectPtr<AAquilaGameMode> Mode;
    UPROPERTY() TObjectPtr<USceneComponent> CrateRoot;
    UPROPERTY() TObjectPtr<USceneComponent> CrateLid;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Stripe;
    UPROPERTY() TObjectPtr<UPointLightComponent> PrizeLight;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Paint;
    UPROPERTY() TObjectPtr<UMaterialInterface> Projector;
    UPROPERTY() TObjectPtr<UTexture2D> Glass;
    UPROPERTY() TObjectPtr<UTexture2D> Mist;
    UPROPERTY() TObjectPtr<UTexture2D> Halo;
    UPROPERTY() TObjectPtr<UTexture2D> Shaft;
    UPROPERTY() TObjectPtr<USceneComponent> Lock;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Sparks;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Flare;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Rays;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Wave;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> BeamFan;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Centre;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sweep[2];
    UPROPERTY() TObjectPtr<USceneComponent> Sides[2];
    float Spread=0.f;
    FTransform KeyPose(int32 Key) const;
    struct FPrize
    {
        USceneComponent* Mount=nullptr;
        USceneComponent* Gem=nullptr;
        UProceduralMeshComponent* Orbit=nullptr;
        UProceduralMeshComponent* Tag=nullptr;
        UTextRenderComponent* Name=nullptr;
        UTextRenderComponent* Count=nullptr;
        int32 Type=INDEX_NONE;
    };
    FPrize Prizes[FAquilaCargo::Tiers];
    double Elapsed=0.;
    void BuildLight();
    void Sculpt(int32 Type,int32 Grade,USceneComponent* Pivot);
    void PreparePrizes();
    void AnimateLight(float Seconds);
    UMaterialInstanceDynamic* PaintLight(UTexture2D* Pattern,FLinearColor Color);
    UProceduralMeshComponent* Project(USceneComponent* Parent,UMaterialInterface* Finish,
        FTransform Frame,double Width,double Height,int32 Layer=0);
    enum EKey : int32 { Garden, Barren, Wreck, Suit, OpenCrate, Stock, Exit, Bin0, Bin1, Bin2, Bin3, Bin4, Bin5, KeyCount };
    struct FButton
    {
        FTransform Face;
        double Width=0.,Height=0.;
        UProceduralMeshComponent* Plate=nullptr;
        UTextRenderComponent* Ink=nullptr;
        bool Enabled=false;
    };
    FButton Keys[KeyCount];
    UTextRenderComponent* Status=nullptr;
    UTextRenderComponent* Heading=nullptr;
    UTextRenderComponent* Manifest=nullptr;
    UTextRenderComponent* Outpost[3]={};
    UTextRenderComponent* Receipt[6]={};
    UTextRenderComponent* Detail[6]={};
    UTextRenderComponent* Column[6]={};
    UTextRenderComponent* Amount[6][6]={};
    UTextRenderComponent* Footer=nullptr;
    UTextRenderComponent* Prompt=nullptr;
    UStaticMeshComponent* Shuttle=nullptr;
    FGuid WreckId;
    FString Target;
    bool bStock=false, bOpening=false;
    TSharedPtr<class SWidget> Loading;
    int32 ReadyFrames=0;
    bool DeckReady();
    void ClearLoading();
    int32 Tier=INDEX_NONE, Hover=INDEX_NONE, Job=INDEX_NONE, Shown=0;
    float Reveal=0.f;
    static FColor Tint(int32 Grade);
    void BuildChamber();
    void PoseCrate(int32 Grade,float Fraction);
    void Install();
    void FindWreck();
    void SelectBest();
    void BuildPanels();
    void Button(int32 Index,FTransform Face,double Width,double Height,double Font);
    void Label(int32 Index,const FString& Text,bool Enabled=true);
    void Highlight(int32 Index);
    int32 PointedAt(const FVector& Origin,const FVector& Aim) const;
    void Activate(int32 Key);
    void Refresh();
    void ShowRoute();
};
