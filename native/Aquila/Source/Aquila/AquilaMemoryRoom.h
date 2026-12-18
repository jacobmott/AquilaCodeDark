#pragma once
#include "AquilaBoardingBay.h"
#include "AquilaMemoryRoom.generated.h"

class AAquilaBoardingWalker;
class AAquilaFlightPawn;
class AAquilaGameMode;
class USceneCaptureComponent2D;
class UProceduralMeshComponent;

UCLASS()
class AAquilaMemoryRoom : public AAquilaBoardingBay
{
    GENERATED_BODY()
public:
    AAquilaMemoryRoom();
    void UpdateDeck(float Seconds);
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    friend class AAquilaFlightPawn;
    friend class FAquilaMemoryWalk;
    UPROPERTY() TObjectPtr<AAquilaBoardingWalker> Visitor;
    UPROPERTY() TObjectPtr<AAquilaFlightPawn> Host;
    UPROPERTY() TObjectPtr<AAquilaGameMode> Mode;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Projector;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Screen;
    UPROPERTY() TObjectPtr<UMaterialInterface> ScreenMaterial;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Progress;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> KeysPaint;

    // Registered components belong to this deck. Coordinates here are in deck metres.
    enum EKey : int32 { PreviousShip, NextShip, PreviousBattle, NextBattle, Play, Restart, Speed, Exit, Filter,
        EnterReplay, ScreenKey, ShipRows, BattleRows=ShipRows+5, KeyCount=BattleRows+5 };
    struct FButton
    {
        FTransform Face;
        double Width=0.,Height=0.;
        UStaticMeshComponent* Plate=nullptr;
        UTextRenderComponent* Ink=nullptr;
        bool Enabled=false;
    };
    FButton Keys[KeyCount];
    UTextRenderComponent* Headers[2]={};
    UTextRenderComponent* Footers[2]={};
    UTextRenderComponent* Details[2]={};
    UTextRenderComponent* Title=nullptr;
    UTextRenderComponent* Counter=nullptr;
    UTextRenderComponent* Hint=nullptr;
    UTextRenderComponent* Empty[3]={};
    UTextRenderComponent* Wayfinding=nullptr;
    struct FHull
    {
        int32 Side=0;
        TArray<int32> Battles;
    };
    TArray<FHull> Hulls;
    TArray<int32> VisibleShips;
    int32 Ship=0, Battle=0, ShipFirst=0, BattleFirst=0, Category=0, Hover=INDEX_NONE;
    int32 LastSecond=INDEX_NONE;
    FRotator VisitorLook=FRotator::ZeroRotator;
    uint64 ReturnedFrame=MAX_uint64;
    bool Live=false, NewSave=false, Dirty=true, WasFinished=false;
    double Linger=0., Warmup=0.;
    void Install();
    void BuildPanels();
    void BuildScreen();
    void AddKey(EKey Key,const FTransform& Face,double Width,double Height,double Font);
    void Label(int32 Key,const FString& Text,bool Enabled=true);
    void Paint(int32 Key);
    int32 PointedAt(const FVector& Origin,const FVector& Aim) const;
    void IndexArchive();
    void FilterShips();
    int32 Selected() const;
    bool CanEnterReplay() const;
    void LoadSelection(bool Run);
    void Activate(int32 Key,int32 Step=1);
    void Refresh();
    void ShowClock();
    void Project(float Seconds);
};
