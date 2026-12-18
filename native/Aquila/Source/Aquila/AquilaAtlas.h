#pragma once

#include "CoreMinimal.h"
#include "AquilaOrbitBattle.h"
#include "GameFramework/Actor.h"
#include "AquilaAtlas.generated.h"

class AAquilaFlightPawn;
class AAquilaGameMode;
class AAquilaOrbitStage;
class UInstancedStaticMeshComponent;
class UTextRenderComponent;
class UProceduralMeshComponent;

struct FAquilaAtlasMark
{
    FVector Center;
    double Radius;
    int32 Key;
    int32 Strength;
};

struct FAquilaAtlasSite
{
    FAquilaOrbitBattle Battle;
    double Departed=0.;
};

// Charts and orders are meshes in the same 3D scene as the objects they select.
// Keeping the actor while back in the menu also preserves partially looted sites.
UCLASS()
class AAquilaAtlas : public AActor
{
    GENERATED_BODY()
public:
    AAquilaAtlas();
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void Advance(float Seconds);
    void CameraView(struct FMinimalViewInfo& View) const;

private:
    friend class AAquilaFlightPawn;
    friend class FAquilaAtlasWalk;
    enum Layer { Universe, Galaxy, System, Orbit };
    enum Order { Menu=1, Home, Reset, Previous, Next, JumpBack, Jump, Explore, History, Confirm,
        Hunt, Defend, Mine, Collect, Flee, Upgrade, Resume, Hold, Bread=30, Trait=40, Point=100 };
    enum Brush { Fog, Spiral, Nova, Ring, Panel, Chevron, Burst, Rail, Force, Diamond, Glyphs };
    struct Node { int32 Key; FVector Center; double HalfWidth,HalfHeight; FString Tip; };
    struct Cache { int32 Ore=0; bool Equipped=false; };
    UPROPERTY() TObjectPtr<AAquilaFlightPawn> Host;
    UPROPERTY() TObjectPtr<AAquilaGameMode> Mode;
    UPROPERTY() TObjectPtr<AAquilaOrbitStage> Stage;
    UPROPERTY() TObjectPtr<UMaterialInterface> Projector;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Maps;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Swarms;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Plates;
    UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Words;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Beads;
    TArray<FAquilaAtlasMark> Marks;
    TArray<Node> Nodes;
    TMap<int64,FAquilaAtlasSite> Visited;
    TMap<int32,Cache> Stores;
    int64 Current=INDEX_NONE;
    int32 Plane=Universe, Region=0, Sector=0, Star=0, Planet=INDEX_NONE, Risk=0, Filters[6]={};
    int32 Pending=INDEX_NONE, Focus=INDEX_NONE, PendingKey=INDEX_NONE;
    int32 PlateCount=0,TextCount=0,BeadCount=0,StaticPlates=0,StaticBeads=0;
    bool bConfirm=false,bDirty=true,bAutoFrame=true;
    float Time=0.f,Flash=0.f,Warp=0.f;
    FVector BurstOrigin=FVector::ZeroVector;
    FVector Eye=FVector::ZeroVector,Destination=Eye,Start=Eye;
    FRotator Look=FRotator::ZeroRotator,Initial=Look;
    FVector2D LastMouse=FVector2D::ZeroVector;
    bool bTurning=false;
    FString Message;

    void Boot();
    void Frame();
    void Travel(int32 Key);
    void Choose(int32 Key);
    void Arrive(int32 Key);
    void EnterOrbit(bool bResume=false);
    void Withdraw();
    void Simulate(float Seconds);
    void Follow(const FAquilaOrbitBattle& Battle,float Seconds);
    bool PlotCourse(FVector Ray);
    void ReadInput(APlayerController& PC,float Seconds);
    void Rebuild();
    void Draw();
    void FiltersAndSectors();
    void Lens(int32 Key,double X,double Y,const FString& Name,const FString& Hint,bool On,int32 Symbol);
    void Details();
    void Commands();
    void DrawField();
    void DrawPlanets();
    FString DescribeMark(int32 Key) const;
    int32 Hit(FVector Ray) const;
    FVector Aim(double X,double Y,double Depth=205.) const;
    int32 Group(FLinearColor Light,float Power,bool bBox=false);
    void Stamp(int32 Index,FVector Pos,double Radius);
    void Mask(int32 Pattern,FVector At,double W,double H,FLinearColor Tint,double Roll=0.,int32 LayerIndex=1);
    void Label(double X,double Y,const FString& Text,double Size,FColor Tint,double Width);
    void Gem(FVector At,double Radius,FLinearColor Color,float Glow,bool bLit=false);
    void Button(int32 Key,double X,double Y,const FString& Text,const FString& Hint,bool bOn=false,
        double Width=192.,int32 Symbol=Diamond);
};
