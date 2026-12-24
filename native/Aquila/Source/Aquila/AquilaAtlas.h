#pragma once

#include "CoreMinimal.h"
#include "AquilaOrbitBattle.h"
#include "AquilaShipyard.h"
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
    friend class AAquilaPracticeHUD;
    friend class AAquilaTuneController;
    friend class FAquilaPracticeWalk;
    friend class FAquilaConsoleWalk;
    friend class FAquilaServiceWalk;
    friend class FAquilaRobotTour;
    friend class FAquilaCoreWalk;
    friend class FAquilaWorkshopWalk;
    friend struct FAquilaConsole;
    friend class FAquilaAtlasWalk;
    friend class FAquilaRaidWalk;
    enum class EGroundLens { Lander, Field, Chase, Sensor, Mine, City, Free, Miner, Cutter, Cover };
    static constexpr int32 SendGuards=260;
    enum EContactOrder { HailMine=261, ProposeSplit, SignSplit, EndCall, ProposeDesign, ProposeRescue,
        ApproachPod, EvadeMines, ProposeDepot=290, TrackSignal, ProposeRebuild, ProposeVisit };
    enum class ECall { Closed, Greeting, Terms, DesignTerms, RescueTerms, Warning, DepotTerms, RebuildTerms, Restoring, VisitTerms };
    bool HearingTerms() const
    {
        return Call==ECall::Terms || Call==ECall::DesignTerms || Call==ECall::RescueTerms ||
            Call==ECall::DepotTerms || Call==ECall::RebuildTerms || Call==ECall::VisitTerms;
    }
    ECall Call=ECall::Closed;
    TSharedPtr<struct FAquilaExchange> Exchange;
    UPROPERTY() TObjectPtr<class UAudioComponent> ChannelAudio;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Projections;
    FVector BridgeEye=FVector::ZeroVector;
    FRotator BridgeLook=FRotator::ZeroRotator;
    bool bBridgeCursor=false;
    float ChannelTime=0.f;
    void CloseChannel();
    void BeginExchange();
    void AdvanceExchange(float Seconds);
    void PlayRadio(const TArray<int16>& Stereo,int32 Rate);
    void BeaconTone();
    void MineTone();
    bool HeardExchange() const;
    bool ContactOrder(int32 Key);
    void DrawContact();
    void ContactInput(APlayerController& PC);
    bool bGround=false;
    // A shore visit is a view of a paused sortie. Its clock never enters a save.
    bool bVisiting=false;
    double ShoreTime=0.,LiftTime=-1.,NextSurf=0.;
    enum class EShoreView { Tour, Pier, Repair, Steps, Harbour, Free, Ferry };
    EShoreView ShoreView=EShoreView::Tour;
    double FerryTime=-1.;
    bool bFirstCrossing=false;
    bool SignalFerry();
    void FerryCamera();
    void DrawFerry();
    enum class EPassage { None, Waiting, Outbound, Exploring, Returning };
    EPassage Passage=EPassage::None;
    double DockTime=0.,BellTime=-100.;
    int32 IslandView=0,Chimes=0,LastChime=0;
    bool RideFerry();
    void AdvanceFerry(double Seconds);
    void IslandCamera();
    void VisitLookout(int32 View);
    void DrawIslands();
    double HatchAt=-1.,DiveAt=-1.,ChartAt=-1.;
    bool bDepthScene=false;
    bool BelowWater() const { return DiveAt>=0. && ShoreTime>=DiveAt; }
    bool ToggleObservatory();
    void DeepCamera();
    void DrawHatch();
    void DrawObservatory();
    void DrawReef();
    void OceanSound();
    UPROPERTY() TObjectPtr<class UTexture2D> DuskTexture;
    UPROPERTY() TObjectPtr<class UTexture2D> WaterTexture;
    UPROPERTY() TObjectPtr<class UTexture2D> SandTexture;
    void BeginVisit();
    void LiftOff();
    void EndVisit();
    void AdvanceVisit(float Seconds);
    void ShoreCamera();
    void ShoreSound(bool Engines);
    void DrawPier();
    FVector Shuttle() const;
    EGroundLens GroundLens=EGroundLens::Lander;
    FVector OrbitEye=FVector::ZeroVector;
    FRotator OrbitLook=FRotator::ZeroRotator;
    int32 Watched=0;
    int32 ForestSide=0;
    double Arm=11.,Pan=0.,ChaseTilt=0.;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Coast;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> MineTerrain;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> ForestTerrain;
    FIntVector4 ForestAddress=FIntVector4(-1,-1,-1,-1);
    void BuildForest();
    void DrawForester();
    bool FollowForester(bool Larger=false);
    bool GuardCover();
    void DrawGuardCoverOrder();
    bool FollowFleet();
    bool RecallDropship(int32 Side=0);
    // Local input only. The campaign records the order at pickup, never the key press.
    int32 HeldRecall[2]={};
    bool ReadRecallInput(APlayerController& PC);
    void TickWithRecalls(float Seconds);
    void DrawFleetOrders();
    void DrawHarvestOrders();
    void ForesterCamera();
    void BuildMineTerrain();
    void DrawIronMine();
    bool FollowMiner();
    bool SendMinerBack();
    void MinerCamera();
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sky;
    bool bInlet=false;
    UPROPERTY() TObjectPtr<class UTexture2D> BeachTexture;
    UPROPERTY() TObjectPtr<class UTexture2D> InletTexture;
    void ToggleSurface();
    void SetLens(EGroundLens Lens);
    void GroundInput(APlayerController& PC,float Seconds);
    void PanSurface(APlayerController& PC,float Seconds);
    void FlySurface(FVector Motion,double Yaw,double Pitch,double Wheel);
    void UpdateLens();
    void DrawLanding();
    void BuildCoast();
    enum Layer { Universe, Galaxy, System, Orbit, Berth, Raid };
    enum Order { ReadOnly=0, Menu=1, Home, Reset, Previous, Next, JumpBack, Jump, Explore, History, Confirm,
        Hunt, Defend, Mine, Collect, Flee, Upgrade, Resume, Hold, Bread=30, Trait=40,
        LocalBase=50, FoundBase, Chart, Growth, Shift, Freight, NextPort, Launch, Extract, StartWave,
        PortNext, FitRecycler=62, FitRelay, CashSupply, WreckSignal,
        SelectHull=66, BuildHull=70, Pack=74, Unpack=79, Service=84, Earlier=88, Later, WarpTo, Locate, Survey=92, Point=100 };
    enum Brush { Fog, Spiral, Nova, Ring, Panel, Chevron, Burst, Rail, Force, Diamond, Bracket, Line, Glyphs };
    struct Node { int32 Key; FVector Center; double HalfWidth,HalfHeight; FString Tip; };
    struct Cache { int32 Ore=0; bool Equipped=false; };
    UPROPERTY() TObjectPtr<AAquilaFlightPawn> Host;
    UPROPERTY() TObjectPtr<AAquilaGameMode> Mode;
    UPROPERTY() TObjectPtr<AAquilaOrbitStage> Stage;
    UPROPERTY() TObjectPtr<UMaterialInterface> Projector;
    UPROPERTY() TObjectPtr<UMaterialInterface> PickupInk;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Maps;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Swarms;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Plates;
    UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Words;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Beads;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Worlds;
    TArray<FAquilaAtlasMark> Marks;
    // The two map layers remember independent choices across breadcrumb travel.
    TArray<int32> Results;
    int32 Selection[2]={INDEX_NONE,INDEX_NONE};
    int32 ResultIndex=INDEX_NONE;
    float TurningTime=0.f, Approach=0.f;
    void ChartFlight(float Seconds);
    void WriteAt(FVector At,FQuat Facing,const FString& Text,double Height,FColor Tint,bool bUnlit=false);
    void Beacon(int32 Key,FVector At,double Radius,const FString& Name,const FString& Hint,int32 Symbol,bool On=false);
    void Compass();
    void Armillary(FVector At,double Radius,FLinearColor Hue,double Seed,bool Active);
    void Dive();
    FRotator ScanFrom=FRotator::ZeroRotator,ScanTo=FRotator::ZeroRotator;
    bool Searching() const;
    int32 MapReadyFrames=0;
    bool ChartReady() const { return MapReadyFrames>=4; }
    void PrepareChart();
    void Rank();
    void StepResult(int32 Direction);
    void DrawResults(FString Hint);
    void GuideMark(int32 Key,bool Hover);
    void DrawSurvey();
    FString TrafficHint(int32 Danger) const;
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

    FAquilaShipyard Yard;
    static constexpr int32 TimberDeck=327;
    FAquilaKestrelDeck Kestrel;
    void OpenKestrel();
    void KestrelOrder(int32 Slot);
    void KestrelInput(APlayerController& PC);
    void AdvanceKestrel(double Seconds);
    void DrawKestrel();
    void DrawKestrelTable();
    void DrawKestrelRaider(FVector At,FQuat Turn,double Size);
    void DrawExposedSide();
    void DrawKestrelField();
    void DrawKestrelRoutes();
    void DrawKestrelBrief();
    void PoseKestrel();
    int32 PickKestrel(FVector Ray) const;
    bool bCampaign=false, bPortFault=false;
    int32 FreightTarget=INDEX_NONE, HomePort=INDEX_NONE;
    float SinceCheckpoint=0.f;
    FString Outcome;
    int32 ReturnedCases=0;
    float ArrivalTime=0.f;
    void OpenCampaign();
    bool Deliver();
    void SaveRun();
    void DockAt(int32 G,int32 SystemId,int32 PlanetId);
    void PatrolRoute(int32 G);
    void AtStage(int32 LayerIndex);
    void ReturnToMap(int32 LayerIndex);
    bool CampaignOrder(int32 Key);
    void RunRaid(float Seconds);
    // The player can leave any camera and fly freely without moving the machines.
    enum EDockView { ApproachView, Concourse, Outfitting, Industry, Logistics, Construction, Navigation, Pier, Gantry, Muster, ViewCount };
    static constexpr int32 RoleSwitch=270;
    FAquilaLandingPlan Draft;
    double WingPreview[2]={};
    void DrawMuster();
    enum EDockOrder { Visit=200, Inspect=220, ExitDeck=240, EmptySocket, Tank, HullInfo, ChartInfo, FreightInfo, Manifest };
    int32 Deck=ApproachView;
    float Course=0.f, OpenTime=0.f, Notice=0.f, Discharge=0.f;
    FVector ApproachEye=FVector::ZeroVector;
    FQuat ApproachAim=FQuat::Identity;
    FString Feedback;
    int32 LastDockOrder=INDEX_NONE;
    void VisitDeck(int32 ViewIndex,bool Cut=false);
    void FlyDock(float Seconds);
    bool DockInput(APlayerController& PC);
    void DockProp(int32 Key,int32 Kind,FVector At,double Radius,const FString& Hint,bool Lit=true);
    void DockTarget(int32 Key,FVector At,double Radius,const FString& Hint);
    void DrawModules(const FAquilaBase& Base);
    void DrawFitting(const FAquilaBase& Base);
    enum ERefitOrder { OpenTrial=280, TryStock, TrySilk, TryIce, ChangeTactic, QuoteKit, BuyKit, LeaveTrial };
    TSharedPtr<struct FAquilaRefitTrial> Trial;
    void RefitOrder(int32 Key);
    void RefitInput(APlayerController& PC);
    void DrawTrial();
    enum EFoundryKey { Catalog=310, Consult=315, PlaceOrder, Handover, DismissQuote, FlyPast, EndPass };
    static FVector FoundryEye() { return {570.,-1150.,545.}; }
    static FVector FoundryAim() { return FoundryEye()+FRotator(-14.,-35.,0.).Vector()*1000.; }
    static FQuat FoundryView() { return (FoundryAim()-FoundryEye()).ToOrientationQuat(); }
    int32 DisplayTier=0, QuotedTier=INDEX_NONE;
    double SpeakingUntil=0., DeskLean=0.;
    double HullPass=-1., LaunchClock=0.;
    FQuat SampleHeading=FQuat::Identity;
    void FloatType(FVector At,FQuat Facing,const FString& Text,double Height,FColor Tint);
    void InspectHull(float Seconds);
    static FQuat YardHeading() { return FRotator(0.,-35.,0.).Quaternion(); }
    static constexpr double GalleryStep=.96;
    static FVector ShopFloor() { return FoundryEye()+YardHeading().RotateVector(FVector(GalleryStep,0.,-3.12)); }
    void DrawCatalog(const FAquilaBase& Base,int32 SecondsLeft);
    void DrawWorkshop(const FAquilaBase& Base);
    void DrawContract(const FAquilaBase& Base,double Progress,int32 Remaining);
    void DrawShowroom(const FAquilaBase& Base,int32 SecondsLeft,double Completion);
    // Review clocks use film time in isolated automation only.
#if WITH_DEV_AUTOMATION_TESTS
    double ReviewClock=0.;
#endif
    double FoundryClock() const;
    bool FoundryOrder(int32 Key);
    void DrawConstruction(const FAquilaBase& Base);
    void DrawMooring(bool Machine,double Progress);
    void DrawServices(const FAquilaBase* Base);
    void DrawDockLights(FVector At,double R,int32 Material,double Phase);
    void DrawTank(const FAquilaBase& Base,int64 Now);
    void DrawPort();
    void DrawRaid();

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
    void Gem(FVector At,double Radius,FLinearColor Color,float Glow,bool bLit=false);
    // The same local surface transform drives the machining, light and pointer test.
    struct Inlay { int32 Key; FVector Center; FQuat Face; double Width; FString Hint; };
    UPROPERTY() TObjectPtr<AAquilaOrbitStage> Tools;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> InlayLight;
    TArray<Inlay> Inlays;
    FVector SurveyRay=FVector::ZeroVector;
    int32 Reading=INDEX_NONE;
    int32 PinIndex=INDEX_NONE,PinKey=INDEX_NONE,QuietIndex=INDEX_NONE;
    FVector PinAnchor=FVector::ZeroVector;
    int32 ApproachMark=INDEX_NONE,LightIndex=INDEX_NONE;
    float LightStart=0.f;
    double LensPixel=0.;
    bool bInvite=true;
    void ResetInspection();
    bool DismissInspection();
    bool InspectClick(FVector Ray);
    FVector MarkAnchor(const Inlay& Item) const;
    void DrawMark(int32 Index,bool Active,double Pulse);
    enum EDispatch { Expedition=1, Match, Simulator, Arena, Map, Treasure, Memory, HistoryBook, Boarding,
        ResumeDelta, ResumeGlacier, ShopDelta, ShopGlacier, ShipCore, CoreBack, ScoutPress, FreightPress, CargoHatch,
        Workshop, CutMagazine, ArmFighter };
    bool bCoreOpen=false, bWorkshop=false;
    void DrawWorkshop();
    double Assembling[2]={-1.,-1.};
    void DrawCore();
    void CoreStand();
    void CoreLight(FVector Center,double Radius,FQuat Face);
    void UpdatePresses();
    void DrawDispatch();
    void PrepareTools();
    void Metal(int32 Material,FVector At,FVector Size,FQuat Face=FQuat::Identity);
    void Instrument(int32 Key,FVector At,double Radius,int32 Kind,const FString& Hint,bool On,FQuat Face);
    void Etch(int32 Key,FVector Surface,FQuat Face,double Width,const FString& Hint);
    int32 FindInlay(FVector Ray,int32* Nearby=nullptr) const;
    void ShowReading();
    void DockSeal(int32 Key,FVector At,double Width,const FString& Tip,double Yaw=180.,double Pitch=19.);
};
