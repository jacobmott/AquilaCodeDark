#include "AquilaTurretTrial.h"
#include "AquilaGunRig.h"
#include "AquilaDamageEffects.h"
#include "AquilaDuelContact.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
constexpr double TickSeconds = 1. / 120.;
constexpr double FeedStop = 1.0, FeedReturn = 4.4;
constexpr double PulseStartTime = 1.25;
const FVector LoadedAt[] = {FVector(-17,-8,-6), FVector(-28,-8,-6)};
using AquilaReceiver::PowerAt;
using AquilaReceiver::EmptyAt;
const FVector ReserveSize(8,4,4);

void Show(USceneComponent* C, bool Visible)
{
    if (C->GetVisibleFlag() != Visible) C->SetVisibility(Visible);
}
}

AAquilaTurretTrial::AAquilaTurretTrial()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Fitting"));
    Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Observer"));
    Eye->SetupAttachment(RootComponent);
    Eye->FieldOfView = 49.f;
    Section = CreateDefaultSubobject<USceneComponent>(TEXT("Cutaway"));
    Section->SetupAttachment(RootComponent);
}

UMaterialInterface* AAquilaTurretTrial::Finish(FLinearColor Color, float Glow)
{
    const TCHAR* Path = Glow > 0 ? TEXT("/Game/Foundation/M_Glow.M_Glow") : TEXT("/Game/Foundation/M_Hull.M_Hull");
    auto* Material = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,Path), this);
    Material->SetVectorParameterValue(TEXT("Color"), Color);
    if (Glow > 0) Material->SetScalarParameterValue(TEXT("Glow"), Glow);
    return Material;
}

UStaticMeshComponent* AAquilaTurretTrial::Part(USceneComponent* Parent, UStaticMesh* Mesh, UMaterialInterface* Material,
                                                FVector Position, FVector Dimensions)
{
    auto* C = NewObject<UStaticMeshComponent>(this);
    C->SetMobility(EComponentMobility::Movable);
    C->SetupAttachment(Parent);
    C->SetStaticMesh(Mesh);
    if (Material) C->SetMaterial(0, Material);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetGenerateOverlapEvents(false);
    C->SetRelativeLocation(Position);
    C->SetRelativeScale3D(Dimensions / 100.);
    C->RegisterComponent();
    return C;
}

void AAquilaTurretTrial::BeginPlay()
{
    Super::BeginPlay();
    Gun.Mount = 6;
    Gun.Weapon = EAquilaWeapon::TwinTurrets;
    BuildStation();
    Restart(EAquilaTrialCase::Supply);
    SetCutaway(true);
}

void AAquilaTurretTrial::BuildStation()
{
    auto* Box = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Ball = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Dark = Finish(FLinearColor(.075f,.10f,.115f));
    Metal = Finish(FLinearColor(.43f,.39f,.29f));
    auto* Ivory = Finish(FLinearColor(.72f,.69f,.56f));
    Gold = Finish(FLinearColor(1.f,.38f,.055f),1.35f);
    Aqua = Finish(FLinearColor(.06f,.78f,.91f),1.45f);
    ShieldFlash = Finish(FLinearColor(.38f,.68f,1.f),2.5f);
    Hot = Finish(FLinearColor(1.f,.13f,.027f),3.f);
    Rig = UAquilaGunRig::Create(this,RootComponent,Gun,bGlacier,FTransform::Identity,false);
    Rig->SetOperationalPose({0,0},1.);
    ClosedShell = Rig->Head->GetStaticMesh();
    const auto& Layout=AquilaHulls::Layout(bGlacier);
    if (Layout.bStudyGun[int32(EAquilaWeapon::TwinTurrets)])
    {
        const TCHAR* Ship=bGlacier ? TEXT("Glacier") : TEXT("Delta");
        const FString Path=FString::Printf(TEXT("/Game/Foundation/CarrierRig/%s/%sStudy/StaticMeshes/DamagedReceiver.DamagedReceiver"),Ship,Ship);
        OpenShell=LoadObject<UStaticMesh>(nullptr,*Path);
    }
    else OpenShell=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Foundation/CarrierTrial/TrialReceiver/StaticMeshes/TrialReceiver.TrialReceiver"));
    ensureMsgf(OpenShell,TEXT("Missing Delta trial receiver. Import the cutaway kit before packaging."));
    Hull = Part(RootComponent,AquilaHulls::LoadMesh(bGlacier),nullptr,FVector::ZeroVector,FVector(100));
    const FTransform ToHull=Layout.MeshToShip.Inverse();
    Hull->SetRelativeTransform(Layout.MeshToShip * Gun.MountedPose(bGlacier).Inverse());
    for (int32 Mount=0; Mount<Layout.NumGuns; ++Mount)
        if (Mount!=Gun.Mount)
            UAquilaGunRig::ClosedHatch(this,Hull,Mount,bGlacier,FAquilaTurret{Mount}.MountedPose(bGlacier)*ToHull,false);

    // A section of the carrier interior. Front and roof are open to the inspection camera.
    Part(Section,Box,Dark,FVector(-85,1,-58),FVector(75,47,4));
    Part(Section,Box,Ivory,FVector(-85,23,-39),FVector(75,3,40));
    Part(Section,Box,Metal,FVector(-121,1,-39),FVector(3,47,40));
    Part(Section,Box,Ivory,FVector(-85,3,-19),FVector(77,43,3));
    Part(Section,Box,Metal,FVector(-85,-22,-57),FVector(78,2,3));
    for (int32 Row=0; Row<2; ++Row)
    {
        const double Z=-49.+15.*Row;
        Part(Section,Box,Dark,FVector(-84,0,Z-3),FVector(66,36,2));
        for (int32 Col=0; Col<6; ++Col)
            Stores.Add(Part(Section,Ball,Gold,FVector(-111.+Col*10.,-11,Z+1),ReserveSize));
    }

    TubeNodes[0]=FVector(-49,-5,-45);
    TubeNodes[1]=FVector(-32,-5,-45);
    TubeNodes[2]=FVector(-16,-5,-23);
    TubeNodes[3]=FVector(-16,-5,Rig->Head->GetRelativeLocation().Z-11.);
    // Open ribs and side rails keep a traveling charge visible through the display tube.
    for (int32 Segment=0; Segment<3; ++Segment)
    {
        const FVector A=TubeNodes[Segment], B=TubeNodes[Segment+1];
        const FQuat Q=FRotationMatrix::MakeFromX(B-A).ToQuat();
        for (const FVector Offset : {FVector(0,-4,-2),FVector(0,4,-2),FVector(0,4,2)})
            Part(Section,Box,Metal,(A+B)*.5+Q.RotateVector(Offset),FVector((B-A).Size(),1.1,1.1))->SetRelativeRotation(Q);
        for (int32 I=0; I<4; ++I)
        {
            const FVector P=FMath::Lerp(A,B,I/4.);
            for (double Sign : {-1.,1.})
            {
                Part(Section,Box,Ivory,P+Q.RotateVector(FVector(0,Sign*4,0)),FVector(1.3,1.,7.))->SetRelativeRotation(Q);
                Part(Section,Box,Ivory,P+Q.RotateVector(FVector(0,0,Sign*3.5)),FVector(1.3,8.,1.))->SetRelativeRotation(Q);
            }
        }
    }
    FeedLight=Part(Section,Box,Aqua,TubeNodes[1]+FVector(0,-5,0),FVector(7,2,4));
    Delivery=Part(Section,Ball,Gold,TubeNodes[0],FVector(6,4,4));
    Part(Section,Box,Ivory,FVector(-18,23,-5),FVector(82,18,5));
    Part(Section,Box,Dark,FVector(23,0,-21),FVector(5,45,32));

    Cell=Part(Rig->Head,Box,Aqua,PowerAt,AquilaReceiver::PowerSize);
    auto* WireLight=Finish(FLinearColor(.27f,.66f,1.f),6.f);
    AquilaDamageEffects::CreatePowerArcs(Rig->Head,WireLight,Arcs);
    Tray=Part(Rig->Head,Box,Metal,FVector(-22.5,-8,-9),FVector(22,11,4));
    for (int32 I=0; I<2; ++I)
    {
        LocalRounds[I]=Part(Rig->Head,Ball,Gold,LoadedAt[I],FVector(8,5,5));
        Tracers[I]=Part(RootComponent,Ball,Gold,FVector::ZeroVector,FVector(22,1.6,1.6));
        LooseRounds.Add(Part(RootComponent,Ball,Gold,FVector::ZeroVector,FVector(8,5,5)));
    }
    for (int32 I=0; I<11; ++I)
        Fragments.Add(Part(RootComponent,Box,I%3 ? Metal.Get() : Ivory,FVector::ZeroVector,FVector(3.+I%4,1.2,2.+I%3)));
    Pulse=Part(RootComponent,Ball,Hot,FVector::ZeroVector,FVector(3,3,13));
    ImpactLight=Part(RootComponent,Ball,Hot,FVector::ZeroVector,FVector(8));
}

void AAquilaTurretTrial::Restart(EAquilaTrialCase Which)
{
    Case=Which;
    FAquilaDuelLoadout Fit;
    Fit.Resolute.Rack.Emplace().Stock.Add(Gun);
    Fit.Resolute.Armor=Which==EAquilaTrialCase::Armor ? EAquilaArmor::Reinforced : EAquilaArmor::BareHull;
    Fit.Sentinel.Rack.Emplace();
    if (Which==EAquilaTrialCase::Exchange)
    {
        FAquilaTurret Opponent=Gun;
        Opponent.Ammo=EAquilaAmmo::Phase;
        Fit.Sentinel.Rack->Stock.Add(Opponent);
    }
    Fit.Sentinel.bShield=false;
    Fit.Sentinel.Armor=EAquilaArmor::BareHull;
    Range=FAquilaCampaign();
    Range.BeginDuel(Fit);
    Range.bFixedRangeProp=Which!=EAquilaTrialCase::Exchange;
    Range.Order=EAquilaOrder::Hold;
    Range.EnemyPosition=Range.ShipPosition+FVector(14000,0,0);
    Range.EnemyHull=10000.;
    if (Which==EAquilaTrialCase::Exchange) Range.Hull=10000.;
    auto& Supply=Range.TrialSupply.Emplace(Gun.Mount);
    const FAquilaRigPose BenchPose{0,0};
    const FTransform Head=BenchPose.HeadToShip(Gun,bGlacier,1.);
    for (int32 I=0; I<2; ++I)
    {
        const FVector Muzzle=BenchPose.Muzzle(Gun,bGlacier,I);
        Supply.ClearBore[I]=AquilaDuelContact::ClearDeparture(Range,bGlacier,Gun,I,Head,Muzzle,
            Muzzle+Head.GetUnitAxis(EAxis::X)*AquilaHulls::KeelLength*2.);
    }
    if (Which==EAquilaTrialCase::Supply) Supply.Loaded[1]=false;
    // Spill and ignition begin with local rounds present so both outcomes can be inspected.
    Range.Guns[0].Clock[0]=Which==EAquilaTrialCase::Supply ? 1.25 :
        (Which==EAquilaTrialCase::Spill || Which==EAquilaTrialCase::Ignition) ? 2.7 : .2;
    bAutomaticFeed=true; bBreached=false; Remainder=0; PulseId=0; HitTime=-1;
    LastExchangeImpact=0; ExchangeStage=0; SurvivingShotsAtFirst=0;
    Contact=EAquilaTrialContact::None;
    Rig->Head->SetStaticMesh(ClosedShell);
    for (auto& B : Rig->Barrels) B->SetRelativeTransform(FTransform::Identity);
    Rig->SetOperationalPose({0,0},1.);
    Cell->SetRelativeLocationAndRotation(PowerAt,FRotator::ZeroRotator);
    Tray->SetRelativeRotation(FRotator::ZeroRotator);
    RenderStation();
}

void AAquilaTurretTrial::LaunchTestPulse()
{
    FVector Mark=EmptyAt;
    if (Case==EAquilaTrialCase::Power) Mark=PowerAt;
    if (Case==EAquilaTrialCase::Spill || Case==EAquilaTrialCase::Ignition) Mark=Tray->GetRelativeLocation();
    if (Case==EAquilaTrialCase::Barrel)
        Mark=Rig->Barrels[0]->GetStaticMesh()->GetBoundingBox().GetCenter();
    PlaceProbe(Mark);
    LaunchTime=Range.BattleTime;
    auto& R=Range.Rounds.AddDefaulted_GetRef();
    R.bEnemy=true; R.Weapon=EAquilaWeapon::TwinTurrets;
    R.Ammo=Case==EAquilaTrialCase::Shield ? EAquilaAmmo::Standard : EAquilaAmmo::Phase;
    R.Turret=0; R.Id=PulseId=++Range.DuelStats->NextRoundId;
    R.Velocity=FVector(0,0,-9000);
    R.Position=Range.ShipPosition+FVector(0,0,Range.ShieldRadius+4500);
}

void AAquilaTurretTrial::PlaceProbe(const FVector& Mark)
{
    const auto HeadToBench=Rig->Head->GetComponentTransform().GetRelativeTransform(GetActorTransform());
    ProbeStart=HeadToBench.TransformPosition(Mark+FVector(0,0,90));
    ProbeEnd=HeadToBench.TransformPosition(Mark-FVector(0,0,24));
    PulseSurface=HeadToBench.TransformPosition(FVector(Mark.X,Mark.Y,Case==EAquilaTrialCase::Shield ? 31. : 7.));
}

void AAquilaTurretTrial::ReadExchange()
{
    // The cutaway maps real duel contacts to two marked places so the observer can compare the outcomes.
    if (ExchangeStage>=2) return;
    auto& S=Range.TrialSupply.GetValue();
    for (const auto& Hit:Range.Impacts)
    {
        if (Hit.Serial<=LastExchangeImpact || Hit.bTargetEnemy || !Hit.bHull || Hit.bBlocked) continue;
        LastExchangeImpact=Hit.Serial;
        if (ExchangeStage==0)
        {
            PlaceProbe(Rig->Barrels[0]->GetStaticMesh()->GetBoundingBox().GetCenter());
            Resolve(Hit);
            SurvivingShotsAtFirst=S.Fired[1];
            ExchangeStage=1;
        }
        else if (Range.BattleTime-HitTime>=1. && S.Fired[1]>SurvivingShotsAtFirst && (S.Loaded[0] || S.Loaded[1]))
        {
            PlaceProbe(Tray->GetRelativeLocation());
            Resolve(Hit);
            ExchangeStage=2;
        }
    }
}

void AAquilaTurretTrial::Resolve(const FAquilaImpact& Hit)
{
    HitTime=Range.BattleTime;
    const auto& Head=Rig->Head->GetComponentTransform();
    const FVector Start=GetActorTransform().TransformPosition(ProbeStart), End=GetActorTransform().TransformPosition(ProbeEnd);
    const FVector LocalStart=Head.InverseTransformPosition(Start), LocalEnd=Head.InverseTransformPosition(End);
    const FVector Entry=FMath::Lerp(LocalStart,LocalEnd,(LocalStart.Z-7.)/(LocalStart.Z-LocalEnd.Z));
    ImpactAt=GetActorTransform().InverseTransformPosition(Head.TransformPosition(Entry));
    if (Hit.bShield && !Hit.bHull && !Hit.bBlocked) { Contact=EAquilaTrialContact::Shield; ImpactAt.Z+=24; return; }
    if (Hit.bBlocked) { Contact=EAquilaTrialContact::Armor; return; }
    if (!Hit.bHull) return;

    // The exercise projects the game's registered contact into the cutaway. Test the displayed
    // pieces in their current local transforms. A pulse crossing the opening may miss every piece.
    double Nearest=2.;
    Contact=EAquilaTrialContact::Empty;
    auto CheckPart=[&](UStaticMeshComponent* C,EAquilaTrialContact Id)
    {
        const auto Transform=C->GetComponentTransform();
        FVector Point,Normal; float Time=0;
        if (FMath::LineExtentBoxIntersection(C->GetStaticMesh()->GetBoundingBox(),
            Transform.InverseTransformPosition(Start),Transform.InverseTransformPosition(End),
            FVector::ZeroVector,Point,Normal,Time) && Time<Nearest)
        {
            Nearest=Time; Contact=Id;
            ImpactAt=GetActorTransform().InverseTransformPosition(Transform.TransformPosition(Point));
        }
    };
    CheckPart(Cell,EAquilaTrialContact::Power);
    CheckPart(Tray,EAquilaTrialContact::Loader);
    auto& S=Range.TrialSupply.GetValue();
    for (int32 I=0; I<2; ++I)
    {
        if (S.Loaded[I]) CheckPart(LocalRounds[I],EAquilaTrialContact::Loader);
        CheckPart(Rig->Barrels[I],I ? EAquilaTrialContact::BarrelB : EAquilaTrialContact::BarrelA);
    }
    bBreached=Contact!=EAquilaTrialContact::BarrelA && Contact!=EAquilaTrialContact::BarrelB;
    if (bBreached && OpenShell) Rig->Head->SetStaticMesh(OpenShell);
    if (Contact==EAquilaTrialContact::BarrelA || Contact==EAquilaTrialContact::BarrelB)
        S.BreakBarrel(Contact==EAquilaTrialContact::BarrelB ? 1 : 0,Range.BattleTime);
    if (Contact==EAquilaTrialContact::Power) S.bPower=false;
    if (Contact==EAquilaTrialContact::Loader)
    {
        S.SpillLocalRounds();
        if ((Case==EAquilaTrialCase::Ignition || Case==EAquilaTrialCase::Exchange) && S.Spilled>0)
        {
            S.bPower=false;
            S.BreakBarrel(0,Range.BattleTime);
        }
    }
}

void AAquilaTurretTrial::Step()
{
    const double Time=Range.BattleTime;
    if (Case==EAquilaTrialCase::Supply && bAutomaticFeed)
        Range.TrialSupply->bFeed=Time<FeedStop || Time>=FeedReturn;
    if (Case!=EAquilaTrialCase::Exchange && Case!=EAquilaTrialCase::Supply && !PulseId && Time>=PulseStartTime) LaunchTestPulse();
    Range.Step(TickSeconds);
    if (Case==EAquilaTrialCase::Exchange) ReadExchange();
    if (PulseId && HitTime<0)
        for (const auto& Hit : Range.Impacts)
            if (Hit.RoundId==PulseId) { Resolve(Hit); break; }
}

void AAquilaTurretTrial::Advance(double Seconds)
{
    if (bPaused) return;
    Remainder+=FMath::Clamp(Seconds,0.,.25);
    while (Remainder+1.e-10>=TickSeconds)
    {
        Step();
        Remainder=FMath::Max(0.,Remainder-TickSeconds);
    }
    const double Duration=Case==EAquilaTrialCase::Exchange ? 10. : Case==EAquilaTrialCase::Supply ? 8. : 6.;
    if (bTour && Range.BattleTime>=Duration) SwitchCase(1);
    else RenderStation();
}

void AAquilaTurretTrial::SwitchCase(int32 Offset)
{
    const int32 N=int32(EAquilaTrialCase::Count);
    Restart(EAquilaTrialCase((int32(Case)+Offset+N)%N));
}

FVector AAquilaTurretTrial::TubePoint(double T) const
{
    const double Scaled=FMath::Clamp(T,0.,1.)*3.;
    const int32 I=FMath::Min(2,FMath::FloorToInt(Scaled));
    return FMath::Lerp(TubeNodes[I],TubeNodes[I+1],Scaled-I);
}

void AAquilaTurretTrial::RenderStation()
{
    const auto& S=Range.TrialSupply.GetValue();
    Rig->ShowShots(Range,false,true);
    for (int32 I=0; I<Stores.Num(); ++I) Show(Stores[I],bCutaway && I<S.Reserve);
    Show(Delivery,bCutaway && S.Destination!=INDEX_NONE);
    Delivery->SetRelativeLocation(TubePoint(S.Progress));
    FeedLight->SetMaterial(0,S.bFeed ? Aqua.Get() : Dark.Get());
    Cell->SetMaterial(0,S.bPower ? Aqua.Get() : Dark.Get());
    if (!S.bPower)
        Cell->SetRelativeLocationAndRotation(PowerAt+FVector(-1,1,-2),FRotator(24,0,19));
    if (!S.bLoader) Tray->SetRelativeRotation(FRotator(-16,0,18));
    const auto* Times=Range.Guns[0].LastMuzzleTime.Find(Gun.Mount);
    for (int32 I=0; I<2; ++I)
    {
        Show(LocalRounds[I],S.Loaded[I]);
        const double Age=Times && (*Times)[I]>=0 ? Range.BattleTime-(*Times)[I] : 10.;
        Show(Tracers[I],Age>=0 && Age<.32);
        const auto Tip=Rig->Head->GetSocketLocation(I ? TEXT("TipA") : TEXT("TipB"));
        Tracers[I]->SetWorldLocation(Tip+Rig->Head->GetForwardVector()*(12.+Age*470.));
        Tracers[I]->SetWorldRotation(Rig->Head->GetComponentQuat());
    }
    Show(Pulse,PulseId!=0 && HitTime<0);
    if (Pulse->GetVisibleFlag())
    {
        const double Flight=(Range.ShieldRadius+4500.-(Case==EAquilaTrialCase::Shield ? Range.ShieldRadius : Range.HullRadius))/9000.;
        Pulse->SetRelativeLocation(FMath::Lerp(ProbeStart,PulseSurface,
            FMath::Clamp((Range.BattleTime-LaunchTime)/Flight,0.,1.)));
    }
    const double Age=HitTime<0 ? -1. : Range.BattleTime-HitTime;
    AquilaDamageEffects::ShowPowerDamage(Rig->Head,Cell,PowerVent,Arcs,bBreached && !S.bPower ? Age : -1.);
    const bool Ignited=Contact==EAquilaTrialContact::Loader && (Case==EAquilaTrialCase::Ignition || Case==EAquilaTrialCase::Exchange) && S.Spilled>0;
    const double BurstAge=Ignited && Age>=.22 ? Age-.22 : Age;
    const double Radius=Ignited && Age>=.22 ? 49. : Contact==EAquilaTrialContact::Shield ? 18. : 11.;
    Show(ImpactLight,Age>=0 && BurstAge<.27);
    if (ImpactLight->GetVisibleFlag())
    {
        ImpactLight->SetRelativeLocation(ImpactAt);
        ImpactLight->SetRelativeScale3D(FVector((.1+FMath::Sin(UE_PI*BurstAge/.27))*Radius/100.));
        ImpactLight->SetMaterial(0,Contact==EAquilaTrialContact::Shield ? ShieldFlash.Get() : Contact==EAquilaTrialContact::Power ? Aqua.Get() : Hot.Get());
    }
    for (int32 I=0; I<Fragments.Num(); ++I)
    {
        const bool Spark=Contact==EAquilaTrialContact::Armor;
        const double T=Ignited && I>=4 ? Age-.22 : Age;
        const bool PowerHit=Contact==EAquilaTrialContact::Power;
        const bool Visible=HitTime>=0 && T>=0 && T<(Spark || PowerHit ? .72 : 2.3) &&
            Contact!=EAquilaTrialContact::Shield && I<(Ignited ? 11 : PowerHit ? 3 : 5);
        auto* Piece=Fragments[I].Get(); Show(Piece,Visible);
        if (!Visible) continue;
        const double Angle=I*2.4;
        const FVector Drift(FMath::Cos(Angle),FMath::Sin(Angle),.23+.13*(I%5));
        Piece->SetRelativeLocationAndRotation(ImpactAt+Drift*T*(20.+4.*I),FRotator(137.*T+I*11.,83.*T+I*31.,0));
        Piece->SetMaterial(0,Spark ? Gold.Get() : Metal.Get());
    }
    for (int32 I=0; I<LooseRounds.Num(); ++I)
    {
        Show(LooseRounds[I],Age>=0 && Age<3. && I<S.Spilled && !Ignited);
        if (LooseRounds[I]->GetVisibleFlag())
            LooseRounds[I]->SetRelativeLocationAndRotation(ImpactAt+FVector(3.+I*12.,-21.+I*13.,18.+I*4.)*Age,
                                                            FRotator(0,70.*Age,40.*Age));
    }
}

void AAquilaTurretTrial::SetCutaway(bool Enabled)
{
    bCutaway=Enabled;
    Hull->SetVisibility(!Enabled,true);
    if (Rig->Well) Show(Rig->Well,!Enabled);
    Section->SetVisibility(Enabled,true);
    RenderStation();
    PositionCamera();
}

void AAquilaTurretTrial::InspectGun(bool Enabled)
{
    bGunView=Enabled;
    Yaw=Enabled ? -64. : -81.;
    Pitch=Enabled ? 48. : 14.;
    Distance=Enabled ? 199. : 335.;
    PositionCamera();
}

void AAquilaTurretTrial::PositionCamera()
{
    const FVector Focus=bGunView ? FVector(-3,0,28) : bCutaway ? FVector(-37,0,-4) : FVector(-5,0,20);
    const FVector Arm=FRotator(Pitch,Yaw,0).Vector()*Distance;
    Eye->SetRelativeLocationAndRotation(Focus+Arm,FRotator(-Pitch,Yaw+180.,0));
}

void AAquilaTurretTrial::UpdateView(APlayerController& PC,float Seconds)
{
    if (PC.IsInputKeyDown(EKeys::RightMouseButton))
    {
        float X=0,Y=0; PC.GetInputMouseDelta(X,Y);
        Yaw+=X*.35; Pitch+=Y*.35;
    }
    Yaw+=80.*Seconds*(int32(PC.IsInputKeyDown(EKeys::Right))-int32(PC.IsInputKeyDown(EKeys::Left)));
    Pitch+=80.*Seconds*(int32(PC.IsInputKeyDown(EKeys::Up))-int32(PC.IsInputKeyDown(EKeys::Down)));
    if (PC.WasInputKeyJustPressed(EKeys::MouseScrollUp)) Distance=FMath::Max(80.,Distance/1.2);
    if (PC.WasInputKeyJustPressed(EKeys::MouseScrollDown)) Distance=FMath::Min(35000.,Distance*1.2);
    PositionCamera();
}
