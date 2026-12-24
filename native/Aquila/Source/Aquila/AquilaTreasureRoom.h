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
    friend class FAquilaRaidWalk;
    UPROPERTY() TObjectPtr<AAquilaBoardingWalker> Visitor;
    UPROPERTY() TObjectPtr<AAquilaFlightPawn> Host;
    UPROPERTY() TObjectPtr<AAquilaGameMode> Mode;
    UPROPERTY() TObjectPtr<USceneComponent> CrateRoot;
    UPROPERTY() TObjectPtr<USceneComponent> CrateLid;
    UPROPERTY() TObjectPtr<USceneComponent> TimberSeal;
    UPROPERTY() TObjectPtr<USceneComponent> TimberRack;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> TimberBundle;
    UPROPERTY() TObjectPtr<UTextRenderComponent> TimberLabel;
    bool bTimberPair=false;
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
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Inlay;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LitInlay;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HeldInlay;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> RimLight;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Rim;
    UPROPERTY() TObjectPtr<USceneComponent> Sides[2];
    float Spread=0.f;
    FTransform KeyPose(int32 Key) const;
    struct FPrize
    {
        USceneComponent* Mount=nullptr;
        USceneComponent* Gem=nullptr;
        UProceduralMeshComponent* Orbit=nullptr;
        UTextRenderComponent* Name=nullptr;
        UTextRenderComponent* Count=nullptr;
        int32 Type=INDEX_NONE;
    };
    FPrize Prizes[FAquilaCargo::Tiers];
    double Elapsed=0.;
    void BuildLight();
    void Sculpt(int32 Type,int32 Grade,USceneComponent* Pivot);
    void RevealTimber(int32 Kind,int32 Count);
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
    enum { Row0=KeyCount, Track=Row0+6, SealInfo, Reward0, Marks=Reward0+6 };
    struct FMark
    {
        UProceduralMeshComponent* Letter=nullptr;
        USceneComponent* Reader=nullptr;
        double Width=0.;
    };
    FMark Stamps[Marks];
    int32 Reading=INDEX_NONE;
    int32 Pinned=INDEX_NONE, Suppressed=INDEX_NONE, Nearby=INDEX_NONE;
    float RimAge=0.f;
    void Approach(int32 Index,float Seconds);
    bool Review(int32 Mark,bool Click);
    bool Dismiss();
    void Engrave(int32 Index,USceneComponent* Parent,const FTransform& Pose,double Width);
    USceneComponent* Reader(int32 Index,USceneComponent* Parent,const FTransform& Pose,double Width,double Height);
    void Inspect(int32 Index);
    bool InspectFromEntry(int32 Index);
    bool InspectSeal() { return InspectFromEntry(SealInfo); }
    bool InspectReward(int32 Grade) { return Grade>=0 && Grade<6 && InspectFromEntry(Reward0+Grade); }
    UTextRenderComponent* Status=nullptr;
    UTextRenderComponent* SealLabel=nullptr;
    UTextRenderComponent* Detail[6]={};
    UTextRenderComponent* Amount[6]={};
    UProceduralMeshComponent* Cells[6][6]={};
    UStaticMeshComponent* Shuttle=nullptr;
    FGuid WreckId;
    FString Target;
    bool bStock=false, bOpening=false;
    bool Loading=true;
    int32 ReadyFrames=0;
    bool DeckReady();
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
    int32 PointedAt(const FVector& Origin,const FVector& Aim,int32* Inspected=nullptr,int32* Closest=nullptr) const;
    void Activate(int32 Key);
    void Refresh();
    void ShowRoute();
};
