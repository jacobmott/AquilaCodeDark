#include "AquilaOrbitStage.h"
#include "AquilaOrbitBattle.h"
#include "AquilaInspection.h"
#include "AquilaTune.h"
#include "AquilaBurst.h"
#include "AquilaCrewArt.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace AquilaOrbitArt
{
    const FVector Globe(2150,-3500,-4200);
    constexpr double Radius=3890.;

    // Wrap real weather bands around the sphere. Seamless 3D noise keeps the
    // terminator continuous at the poles and across the longitude seam.
    UTexture2D* Atmosphere(bool bLimb)
    {
        constexpr int32 Width=640;
        const int32 Height=bLimb ? Width : Width/2;
        TArray64<uint8> Map;
        Map.SetNumUninitialized(Width*Height*4);
        for (int32 Y=0; Y<Height; ++Y)
        {
            const double V=(Y+.5)/Height;
            const double Z=FMath::Cos(UE_DOUBLE_PI*V), Ring=FMath::Sin(UE_DOUBLE_PI*V);
            for (int32 X=0; X<Width; ++X)
            {
                const double U=(X+.5)/Width;
                double Alpha;
                if (bLimb)
                {
                    const double R=2.36*FMath::Sqrt(FMath::Square(U-.5)+FMath::Square(V-.5));
                    Alpha=FMath::Exp(-34.*FMath::Abs(R-1.));
                }
                else
                {
                    const double Angle=UE_TWO_PI*U;
                    const FVector P(FMath::Cos(Angle)*Ring,FMath::Sin(Angle)*Ring,Z);
                    const double Twist=FMath::PerlinNoise3D(P*3.);
                    const FVector Vortex=P*6.+FVector(0.,0.,Z*16.+Twist*1.8);
                    double Cloud=0.;
                    for (int32 I=0; I<5; ++I)
                    {
                        const int32 Frequency=1<<I;
                        Cloud+=FMath::PerlinNoise3D(Vortex*Frequency)/Frequency;
                    }
                    const double Light=FMath::Clamp(.4+.32*P.X-.5*P.Y+.45*P.Z,.05,1.);
                    Alpha=Light*FMath::Clamp(Cloud-.046,.0,.75);
                }
                const int32 I=4*(Y*Width+X);
                Map[I]=Map[I+1]=Map[I+2]=255;
                Map[I+3]=uint8(255.*Alpha);
            }
        }
        auto* Texture=UTexture2D::CreateTransient(Width,Height,PF_B8G8R8A8,NAME_None,Map);
        Texture->SRGB=false;
        Texture->Filter=TF_Bilinear;
        Texture->UpdateResource();
        return Texture;
    }
}

AAquilaOrbitStage::AAquilaOrbitStage()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Orbit"));
    RootComponent->SetMobility(EComponentMobility::Movable);
    PrimaryActorTick.bCanEverTick=false;
}

UStaticMeshComponent* AAquilaOrbitStage::Part(UStaticMesh* Asset)
{
    auto* Component=NewObject<UStaticMeshComponent>(this);
    Component->SetupAttachment(RootComponent);
    Component->SetStaticMesh(Asset);
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->SetGenerateOverlapEvents(false);
    Component->SetCanEverAffectNavigation(false);
    Component->SetCastShadow(false);
    Component->RegisterComponent();
    return Component;
}

void AAquilaOrbitStage::Place(int32 Index,const FTransform& Pose)
{
    auto* Asset=Craft[Index].Get();
    if (!Asset) return;
    if (Used==Models.Num()) Models.Add(Part(Asset));
    auto* PartMesh=Models[Used++].Get();
    if (PartMesh->GetStaticMesh()!=Asset) PartMesh->SetStaticMesh(Asset);
    PartMesh->SetRelativeTransform(Pose);
    PartMesh->SetVisibility(true);
}

void AAquilaOrbitStage::SetupStage()
{
    using namespace AquilaOrbitArt;
    Craft.SetNum(LostBow+1);
    for (int32 Side=0; Side<2; ++Side)
    {
        const bool Enemy=Side==1;
        Craft[Delta+Side]=AquilaHulls::LoadMesh(Enemy);
        const bool Crewed=AquilaCrewArt::Installed(Enemy);
        Craft[DeltaFighter+Side]=AquilaHulls::LoadRigPart(Enemy,TEXT("FighterHull"),Crewed ? TEXT("Crew") : TEXT("Fighter"));
        if (Crewed) Craft[DeltaPilot+Side]=AquilaCrewArt::Operator(Side);
    }
    if (AquilaHulls::Layout(true).bReviewed)
        Craft[TornKeel]=AquilaHulls::LoadRigPart(true,TEXT("AftHull"),TEXT("Wreck"));
    Craft[TornWing]=AquilaHulls::LoadRigPart(false,TEXT("FighterStarboard"),TEXT("Fighter"));
    if (AquilaHulls::Layout(false).bReviewed)
    {
        Craft[LostAft]=AquilaHulls::LoadRigPart(false,TEXT("AftHull"),TEXT("Wreck"));
        Craft[LostBow]=AquilaHulls::LoadRigPart(false,TEXT("Prow"),TEXT("Wreck"));
    }

    auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    const auto Load=[](const TCHAR* Name)
    {
        return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Foundation/%s.%s"),Name,Name));
    };
    auto* Glow=Load(TEXT("M_Glow"));
    auto* HullPaint=Load(TEXT("M_Hull"));
    auto* Projector=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"));
    const auto Paint=[&](bool Limb,FLinearColor Tint)
    {
        auto* Finish=UMaterialInstanceDynamic::Create(Projector,this);
        Finish->SetTextureParameterValue(TEXT("SlateUI"),Atmosphere(Limb));
        Finish->SetScalarParameterValue(TEXT("OpacityFromTexture"),1.f);
        Finish->SetVectorParameterValue(TEXT("TintColorAndOpacity"),Tint);
        return Finish;
    };
    Planet=Part(Ball);
    Ocean=UMaterialInstanceDynamic::Create(Load(TEXT("M_Planet")),this);
    Planet->SetMaterial(0,Ocean);
    Weather=Part(Ball);
    Weather->SetMaterial(0,Paint(false,{.32f,.54f,.63f,.65f}));
    Weather->SetTranslucentSortPriority(-5);
    Air=Part(Plane);
    Haze=Paint(true,FLinearColor::White);
    Air->SetMaterial(0,Haze);
    Air->SetTranslucentSortPriority(-6);

    const FLinearColor Colors[]={
        {.50f,.59f,.68f},{.06f,.09f,.14f},{.035f,.86f,2.2f},{2.8f,.10f,.035f},
        {2.9f,1.28f,.08f},{.1f,1.9f,.61f},{.08f,.46f,.96f},{3.f,2.6f,2.f},{.025f,.13f,.22f}
    };
    for (int32 I=0; I<=Leaf; ++I)
    {
        auto* Batch=NewObject<UInstancedStaticMeshComponent>(this);
        Batch->SetupAttachment(RootComponent);
        Batch->SetStaticMesh(I==Flash ? Plane : I>=Canopy && I<=Gas ? Ball : Box);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetGenerateOverlapEvents(false);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCastShadow(false);
        if (I>=Bark)
        {
            const FLinearColor Wood[]={{.23f,.075f,.031f},{.91f,.49f,.18f},{.023f,.17f,.095f},{.17f,.43f,.12f}};
            auto* Coat=UMaterialInstanceDynamic::Create(HullPaint,this);
            Coat->SetVectorParameterValue(TEXT("Color"),Wood[I-Bark]);
            Batch->SetMaterial(0,Coat);
        }
        else if (I>=AquilaOrbitArt::Steel)
        {
            const FLinearColor Paints[]={{.22f,.30f,.38f},{.026f,.049f,.089f},{2.8f,1.37f,.51f},
                {1.3f,1.92f,2.42f},{1.52f,.15f,3.8f}};
            auto* Coat=UMaterialInstanceDynamic::Create(I<=Slate ? HullPaint : Glow,this);
            Coat->SetVectorParameterValue(TEXT("Color"),Paints[I==Inset ? 3 : I-AquilaOrbitArt::Steel]);
            if (I>Slate) Coat->SetScalarParameterValue(TEXT("Glow"),1.f);
            Batch->SetMaterial(0,Coat);
        }
        else if (I<Shell)
        {
            auto* Material=UMaterialInstanceDynamic::Create(I<=Dark ? HullPaint : Glow,this);
            Material->SetVectorParameterValue(TEXT("Color"),Colors[I]);
            if (I>Dark) Material->SetScalarParameterValue(TEXT("Glow"),1.6f);
            Batch->SetMaterial(0,Material);
        }
        else if (I==Shell)
        {
            auto* Material=UMaterialInstanceDynamic::Create(Load(TEXT("M_HullShield")),this);
            Material->SetVectorParameterValue(TEXT("Ages"),FLinearColor::White);
            Material->SetScalarParameterValue(TEXT("ShellStrength"),3.f);
            Batch->SetMaterial(0,Material);
        }
        else
        {
            Batch->SetMaterial(0,Load(I==Flash ? TEXT("M_CombatBurst") : TEXT("M_ImpactVolume")));
            Batch->SetNumCustomDataFloats(3);
        }
        Batch->RegisterComponent();
        Effects.Add(Batch);
    }
}

int32 AAquilaOrbitStage::Shape(int32 Kind,FVector Center,FVector Size,FQuat Turn)
{
    return Effects[Kind]->AddInstance(FTransform(Turn,Center,Size/100.));
}

void AAquilaOrbitStage::Segment(int32 Kind,FVector A,FVector B,double Width)
{
    const FVector Span=B-A;
    if (Span.SizeSquared()>.001)
        Shape(Kind,(A+B)*.5,FVector(Span.Size(),Width,Width),Span.ToOrientationQuat());
}

void AAquilaOrbitStage::FinishFrame()
{
    for (int32 I=Used; I<Models.Num(); ++I) Models[I]->SetVisibility(false);
    for (int32 I=DrawnHulls; I<HullPool.Num(); ++I) HullPool[I]->SetVisibility(false);
}

void AAquilaOrbitStage::StartFrame(const FAquilaAtlasWorld& World,float Seconds,const FVector& Eye)
{
    using namespace AquilaOrbitArt;
    if (!Planet) SetupStage();
    if (Horizon) Horizon->SetVisibility(false);
    Planet->SetVisibility(true);
    Weather->SetVisibility(true);
    Used=DrawnHulls=0;
    for (auto& Batch : Effects) Batch->ClearInstances();

    const FLinearColor Tone=World.Hue.GetClamped()*.28f+World.Surface*.63f+FLinearColor(.04f,.09f,.13f);
    Ocean->SetVectorParameterValue(TEXT("Color"),Tone*.14f);
    Ocean->SetVectorParameterValue(TEXT("Clouds"),Tone*.23f);
    Haze->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor(Tone.R,Tone.G,Tone.B,.93f));
    const double Tilt=-18.+World.Planet*7.;
    Planet->SetRelativeTransform(FTransform(FRotator(Tilt,Seconds*.36,Tilt),Globe,FVector(Radius/50.)));
    Weather->SetRelativeTransform(FTransform(FRotator(Tilt,Seconds*.57,Tilt),Globe,FVector(Radius*1.003/50.)));
    // The apparent limb of a nearby sphere projects beyond its equator.
    const double Distance=(Eye-Globe).Size();
    Air->SetVisibility(Distance>Radius*1.02);
    const double Halo=Radius*1.18/FMath::Sqrt(FMath::Max(.01,1.-FMath::Square(Radius/FMath::Max(1.,Distance))));
    Air->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromZ(Eye-Globe).ToQuat(),Globe,FVector(Halo/50.)));
}

void AAquilaOrbitStage::DrawCutterKit(EAquilaCutterKit Kit,FVector At,FQuat Turn,bool Active)
{
    using namespace AquilaOrbitArt;
    if (Kit==EAquilaCutterKit::Stock) return;
    auto Local=[&](double X,double Y,double Z){return At+Turn.RotateVector(FVector(X,Y,Z));};
    for (double S : {-1.,1.})
    {
        if (Kit==EAquilaCutterKit::Silk)
        {
            // Swept propulsion nacelles. Three brass windings and a hot core.
            Segment(Steel,Local(-9.,S*21.,11.),Local(-70.,S*58.,14.),13.);
            Shape(Dark,Local(-80.,S*56.,14.),{82.,18.,22.},Turn);
            for (int32 N=0;N<3;++N)
                Shape(Amber,Local(-59.-15.*N,S*56.,14.),{5.,21.,25.},Turn);
            Shape(Alloy,Local(-103.,S*56.,14.),{14.,22.,24.},Turn);
            Segment(Amber,Local(-113.,S*56.,14.),Local(Active ? -172. : -126.,S*56.,14.),14.);
            Segment(White,Local(-122.,S*56.,14.),Local(Active ? -180. : -127.,S*56.,14.),5.);
        }
        else
        {
            // Vented radiator fins arc around the forward shield emitters.
            Segment(Steel,Local(-46.,S*33.,11.),Local(55.,S*42.,10.),10.);
            for (int32 N=0;N<6;++N)
            {
                const double X=53.-16.*N;
                const FVector Foot=Local(X,S*40.,12.);
                const FVector Tip=Local(X-19.,S*(54.+N*3.),26.);
                Segment(Alloy,Foot,Tip,9.);
                Segment(Active ? Mint : Ice,Tip,Tip+Turn.GetUpVector()*6.,7.);
            }
        }
    }
}

void AAquilaOrbitStage::Render(const FAquilaOrbitBattle& Battle,const FAquilaAtlasWorld& World,float Seconds,int32 LostTier)
{
    using namespace AquilaOrbitArt;
    const auto* View=UGameplayStatics::GetPlayerCameraManager(this,0);
    const auto Inverse=GetActorTransform().Inverse();
    const FVector Eye=View ? Inverse.TransformPosition(View->GetCameraLocation()) : FVector(-2450.,0.,1050.);
    const FQuat Gaze=View ? Inverse.GetRotation()*View->GetCameraRotation().Quaternion() : (-Eye).ToOrientationQuat();
    const FVector Right=Gaze.GetRightVector(), Up=Gaze.GetUpVector();
    const FVector ToEye=-Gaze.GetForwardVector();
    const FQuat Billboard=FRotationMatrix::MakeFromXY(Right,Up).ToQuat();
    StartFrame(World,Seconds,Eye);
    if (Battle.bRaid) DrawHorizon(Eye,World);
    auto Crate=[&](FVector Center,FQuat Turn,double Diameter)
    {
        Shape(Dark,Center,FVector(Diameter),Turn);
        for (double S : {-1.,1.})
            Shape(Amber,Center+Turn.RotateVector(FVector(.29*S*Diameter,0.,0.)),
                  FVector(.15,1.04,1.04)*Diameter,Turn);
    };
    auto Ring=[&](FVector Center,double R,double Spin,int32 Kind)
    {
        constexpr int32 Steps=24;
        auto Point=[&](int32 I)
        {
            const double Phase=Spin+UE_TWO_PI*I/Steps;
            return Center+FVector(FMath::Cos(Phase)*R,FMath::Sin(Phase)*R,0.);
        };
        for (int32 I=0; I<Steps; ++I)
            if (I%6<4) Segment(Kind,Point(I),Point(I+1),3.);
    };

    // Resource lift. A pair of photovoltaic wings marks the shuttle's pickup point.
    const FVector Dock=Battle.Port;
    Shape(Alloy,Dock,{65.,36.,39.});
    Shape(Canopy,Dock+FVector(0.,0.,20.),{44.,37.,40.});
    Shape(Ice,Dock-FVector(0.,0.,12.),{70.,40.,6.});
    for (double S : {-1.,1.})
    {
        Segment(Alloy,Dock,Dock+FVector(0.,104.*S,0.),6.);
        for (int32 I=0; I<3; ++I)
        {
            const FVector Panel=Dock+FVector(0.,S*(46.+26.*I),0.);
            Shape(Dark,Panel,{90.,24.,6.});
            Shape(Canopy,Panel+FVector(0.,0.,3.),{88.,23.,4.});
            Shape(Ice,Panel+FVector(-44.,0.,3.),{3.,20.,4.});
        }
    }
    const FVector Down=((Battle.bRaid ? AquilaDockArt::Centre() : Globe)-Dock).GetSafeNormal();
    if (Battle.bRaid && Battle.bMiner)
        DrawMiner(Battle.Miner,Battle.MinerFacing,Dock,Seconds);
    if (Battle.bHarvesting || (Battle.bRaid && Battle.bMiner))
    {
        Ring(Dock,129.,Seconds*.6,Mint);
        const double Shaft=Battle.bRaid ? 12000. : (Dock-Globe).Size()-Radius;
        Segment(Ice,Dock,Dock+Down*Shaft,3.);
        for (int32 I=0; I<11; ++I)
        {
            const double D=FMath::Frac(I/11.+Seconds*.33)*Shaft;
            Segment(Mint,Dock+Down*(Shaft-D),Dock+Down*(Shaft-D-30.),6.);
        }
    }

    // Reuse original crew, hulls and carrier material slots. Symbols occupy space
    // above each ship and move with it, so a free camera can inspect any unit.
    const bool Reduced=AquilaInspection::ReducedMotion();
    auto Ship=[&](FVector P,FVector Direction,bool Large,bool Friend,bool Raider,bool Flag,float Field,float Health,int32 Haul,int32 Rank,float Wait)
    {
        const int32 Side=int32(!Friend);
        const int32 Color=Raider ? Amber : Friend ? Blue : Scarlet;
        const int32 Tier=Flag ? Battle.Fit.Tier : Friend || Raider ? -1 : Rank-1;
        const bool Custom=Battle.bRaid && Tier>=0 && Tier<3;
        const double Length=Custom ? (Flag ? 226. : 178.)+Tier*57. :
            Flag ? 380. : Large ? 328. : Raider ? 114. : Battle.bRaid && !Friend ? 106. : 143.;
        const auto Turn=Direction.ToOrientationQuat();
        const auto Local=[&](double X,double Y,double Z){return P+Turn.RotateVector(FVector(X,Y,Z)*Length);};
        // At tactical scale a battery stands in for the detailed gun assembly.
        auto Battery=[&](FVector Foot,FQuat Seat,double Width)
        {
            const FVector Base=Foot+Seat.GetUpVector()*(Width*.31);
            Shape(Dark,Base,FVector(1.2,1.,.7)*Width,Seat);
            Shape(Alloy,Base+Seat.GetUpVector()*(Width*.36),FVector(1.,.88,.23)*Width,Seat);
            for (double S : {-1.,1.})
            {
                const FVector Mouth=Base+Seat.RotateVector(FVector(1.3,.29*S,.1)*Width);
                Segment(Alloy,Mouth-Seat.GetForwardVector()*Width,Mouth,Width*.2);
                Shape(Color,Mouth,FVector(Width*.22),Seat);
            }
        };
        if (Custom)
        {
            DrawHull(Tier,P,Turn,Length,Friend);
            if (Flag) DrawCutterKit(Battle.Kit,P,Turn,Battle.Kit==EAquilaCutterKit::Ice ?
                Battle.Cooling() : Battle.bHunting || Battle.bMoving);
        }
        else if (Large)
        {
            const FTransform Pose(Turn,P,FVector(Length/AquilaHulls::KeelLength));
            const auto& Hull=AquilaHulls::Layout(!Friend);
            Place(Delta+Side,Hull.MeshToShip*Pose);
            for (int32 Index : {6,14,26})
            {
                const auto Seat=Hull.Guns[Index]*Pose;
                Battery(Seat.GetLocation(),Seat.GetRotation(),Length*.037);
            }
        }
        else
        {
            const auto* Asset=Craft[DeltaFighter+Side].Get();
            const double Scale=Length/(Asset ? FMath::Max(1.,Asset->GetBoundingBox().GetSize().X) : 4000.);
            const FTransform Pose(Turn,P,FVector(Scale));
            Place(DeltaFighter+Side,Pose);
            Place(DeltaPilot+Side,Pose);
            // Same seats as the fighter arena, converted from local metres.
            const FVector Fore=Side ? FVector(10.5,0.,1.42) : FVector(-5.,-10.,-.55);
            const FVector Aft=Side ? FVector(-10.8,0.,3.88) : FVector(-5.,10.,-.55);
            Battery(Pose.TransformPosition(Fore*100.),Turn,Length*.082);
            Battery(Pose.TransformPosition(Aft*100.),Side ? Turn*FQuat(FVector::UpVector,UE_DOUBLE_PI) : Turn,Length*.082);
            Battery(Pose.TransformPosition(FVector(23.,0.,Side ? -493. : -613.)),
                    Turn*FQuat(FVector::ForwardVector,UE_DOUBLE_PI),Length*.076);
        }
        if (Field>0.f && Custom)
            Shape(Shell,P,FVector(1.2,.76,.51)*Length,Turn);
        else if (Field>0.f)
            Shape(Shell,P,FVector(1.14,Large ? .55 : .99,Large ? .33 : .44)*Length,Turn);
        if (!Custom) for (double S : {-1.,1.})
        {
            const double Y=S*(Large ? .106 : .155);
            Segment(Color,Local(-.425,Y,0.),Local(-.54,Y,0.),Large ? 9. : 6.);
            Segment(White,Local(-.46,Y,0.),Local(-.53,Y,0.),Large ? 5. : 3.);
        }
        const FVector Pin=P+Up*(Custom ? Length*.32 : Large ? 113. : 72.)+ToEye*8.;
        const double Span=Large ? 55. : 31.;
        for (double S : {-1.,1.})
        {
            Segment(Color,Pin+Right*S*Span,Pin+Right*S*(Span+14.)+Up*10.,5.);
            if (Flag && Battle.bUpgraded)
                Segment(Mint,Pin+Right*S*Span+Up*14.,Pin+Right*S*(Span+14.)+Up*24.,4.);
        }
        if (Health<100.f) Segment(Dark,Pin+Right*Span*(.02*Health-1.),Pin+Right*Span,5.);
        if (Health>0.f) Segment(Color,Pin-Right*Span,Pin+Right*Span*(.02*Health-1.),5.);
        if (Field>0.f) Segment(Ice,Pin-Right*Span+Up*8.,Pin+Right*Span*(.02*Field-1.)+Up*8.,4.);
        if (Haul>0) Crate(Local(-.14,0.,.18),Turn,22.);
        const double Preview=AquilaTune::Get(AquilaTune::OrbitReady)/1000.;
        // The jaws beside the health rail close during the final part
        // of reload. A closed diamond means ready, not a guaranteed hit.
        if (!Raider && Health>0.f && !Battle.bAway && Battle.BreakLeft<=0.f && Battle.EscapeLeft<=0.f && Wait<=float(Preview))
        {
            const FVector Center=Pin+Right*(Span+34.);
            const double MarkerRadius=9.*AquilaTune::Scale(AquilaTune::OrbitDiamond);
            const double Gap=Wait<=0.f ? 0. : Reduced ? 9. : 11.*FMath::SmoothStep(0.,Preview,double(Wait));
            for (double Sign : {-1.,1.})
            {
                const FVector Tip=Center+Right*(Sign*(Gap+MarkerRadius));
                for (double Edge : {-1.,1.})
                    Segment(Wait<=0.f ? White : Friend ? Ice : Amber,Tip,Center+Up*(Edge*MarkerRadius)+Right*(Sign*Gap),4.);
            }
        }
    };
    if (!Battle.bAway)
        Ship(Battle.Flagship,Battle.Facing,true,true,false,true,Battle.Shield,Battle.Hull,0,0,Battle.BatteryWait());
    for (const auto& S : Battle.Ships)
        Ship(S.Position,S.Facing,S.bLarge,S.bFriendly,S.bRaider,false,S.Shield,S.Hull,S.Haul,S.ClassIndex,S.Cooldown);
    if (Battle.bRaid && !Battle.bAway && Battle.EscapeLeft>0.f)
    {
        const double RadiusNow=248.+Battle.EscapeLeft*52.;
        Ring(Battle.Flagship,RadiusNow,Seconds*1.9,Mint);
        Ring(Battle.Flagship,RadiusNow+21.,-Seconds*1.9,Ice);
        const double Height=140.*AquilaTune::Scale(AquilaTune::OrbitJump);
        for (int32 I=0;I<12 && Height>0.;++I)
        {
            const double Angle=I*UE_TWO_PI/12.+Seconds;
            const FVector At=Battle.Flagship+FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.)*RadiusNow;
            Segment(Blue,At,At+FVector(0.,0.,Height*FMath::Frac(Seconds*1.1+I*.13)),4.);
        }
    }

    auto Burst=[&](int32 Layer,FVector P,double Size,float Phase,EAquilaBurst Kind,float Seed)
    {
        const int32 Index=Shape(Layer,P,FVector(Size),Layer==Flash ? Billboard : FQuat::Identity);
        const float Data[]={Phase,float(Kind),Seed};
        Effects[Layer]->SetCustomData(Index,MakeArrayView(Data));
    };
    if (Battle.Ambush!=FAquilaOrbitBattle::EAmbush::None && !Battle.Incoming() && Battle.Fuse()>-39)
    {
        const bool Still=AquilaInspection::ReducedMotion();
        const FVector Origin=Battle.MineCenter(),Guide=Battle.SafePoint();
        const double Flight=FMath::Clamp(-Battle.Fuse()/39.,0.,1.);
        const double Spin=Still ? 0. : (Battle.FuseTicks-Battle.Fuse())*.017;
        if (Battle.Armed())
        {
            // Exactly the same radius as the combat test, in the flight plane.
            for (int32 I=0;I<48;++I)
            {
                auto Edge=[&](double Index)
                {
                    const double A=UE_TWO_PI*Index/48.;
                    return Origin+FVector(FMath::Cos(A),FMath::Sin(A),0.)*Battle.BlastRadius;
                };
                Segment(Scarlet,Edge(I),Edge(I+.84),8.);
                if (I%6==0 && I/6*30<Battle.Fuse())
                    Segment(Amber,Edge(I),Edge(I)+FVector(0.,0.,68.),11.);
            }
            const FVector Along=(Guide-Origin).GetSafeNormal();
            const FVector Across(-Along.Y,Along.X,0.);
            for (int32 I=1;I<=5;++I)
            {
                const FVector Tip=FMath::Lerp(Origin,Guide,I*.16)+FVector::UpVector*16.;
                const bool Lit=Still || (Battle.Fuse()/5+I)%5==0;
                for (double Side : {-1.,1.})
                {
                    const FVector Foot=Tip-Along*48.+Across*(Side*48.);
                    Segment(Slate,Foot,Tip,19.);
                    Segment(Lit ? Ice : Blue,Foot+ToEye*9.,Tip+ToEye*9.,11.);
                }
            }
            Ring(Guide,123.,Spin*.3,Blue);
            for (double Side : {-1.,1.})
            {
                const FVector P=Guide+Across*Side*91.;
                Segment(Blue,P,P+FVector::UpVector*88.,13.);
                Shape(Ice,P+FVector::UpVector*90.,FVector(23.),Billboard);
            }
        }
        for (int32 I=0;I<3;++I)
        {
            const double A=UE_TWO_PI*I/3.-1.57;
            const FVector P=Origin+FVector(FMath::Cos(A)*211.,FMath::Sin(A)*211.,43.);
            if (Battle.Armed())
            {
                const FQuat Body=Billboard*FQuat(FVector::UpVector,Spin+.7*I);
                Shape(Steel,P,FVector(62.),Body);
                Shape(Dark,P,FVector(59.),Body*FQuat(FVector::UpVector,.785));
                for (int32 J=0;J<6;++J)
                {
                    const FVector Axis=(Body*FQuat(FVector::UpVector,J*UE_TWO_PI/6.)).GetRightVector();
                    Segment(Alloy,P+Axis*30.,P+Axis*55.,9.);
                    Shape(Scarlet,P+Axis*56.,FVector(13.),Body);
                }
                Shape(Scarlet,P+ToEye*35.,FVector(38.),Body);
                Shape(Amber,P+ToEye*57.,FVector(18.),Body);
            }
            else if (!Still)
            {
                // A fast shock front with slower, cooling fragments.
                const double Fade=1.-Flight;
                const double Travel=1.-Fade*Fade*Fade;
                Burst(Gas,P,165.+155.*Travel,float(Flight),EAquilaBurst::Hull,4.f+I);
                Burst(Flash,P,460.,float(Flight),EAquilaBurst::Destruction,7.f+I);
                for (int32 J=0;J<16;++J)
                {
                    const double Ray=A+J*2.4;
                    const FVector Axis=FVector(FMath::Cos(Ray),FMath::Sin(Ray),FMath::Sin(4.*Ray)).GetSafeNormal();
                    const FVector Tip=P+Axis*(Travel*(127.+J*7.));
                    Segment(J%3 ? Amber : Scarlet,Tip-Axis*(56.*Fade),Tip,8.*Fade);
                }
            }
        }
        if (!Battle.Armed() && Flight<.7)
            Ring(Origin,Battle.BlastRadius*(Still ? 1. : .35+Flight),0.,Battle.Exposed() ? Scarlet : Amber);
    }
    if (Battle.Tracking() || Battle.ClearedBay())
    {
        using TrailState=FAquilaOrbitBattle::ETrace;
        const double Clock=AquilaInspection::ReducedMotion() ? 0. : Seconds;
        const FVector Signal=Battle.SignalPoint();
        if (Battle.Tracking())
        {
            Ring(Signal,131.,Clock*.36,Violet);
            const FVector Start=Battle.Flagship+FVector::UpVector*28.;
            for (int32 I=0;I<12;++I)
            {
                const double T=(I+FMath::Frac(Clock*3.))/12.;
                const FVector P=FMath::Lerp(Start,Signal,T);
                Shape(Violet,P,FVector(I%3==0 ? 13. : 6.),Billboard);
            }
        }
        if (Battle.Trace<TrailState::Depot)
        {
            // A wake in the flight plane with one or two expanding wavefronts.
            const int32 Count=Battle.Trace==TrailState::First ? 1 : 2;
            for (int32 I=0;I<Count;++I)
            {
                const double Pulse=FMath::Frac(.67*Clock+.5*I+.24);
                Ring(Signal,32.+90.*Pulse,-Clock*.6,Ice);
            }
            for (double S:{-1.,1.})
            {
                const FVector Tip=Signal+Up*54.*S;
                Segment(Violet,Signal+Right*37.*S,Tip,10.);
                Segment(Violet,Signal-Right*37.*S,Tip,10.);
            }
            Shape(White,Signal,FVector(23.),Billboard);
        }
        else
        {
            // Twin armoured silos flank an open gantry. The empty berth stays in orbit.
            const FQuat Turn=FRotator(0.,-19.,0.).Quaternion();
            auto Bay=[&](double X,double Y,double Z){return Signal+Turn.RotateVector({X,Y,Z});};
            const int32 Light=Battle.ClearedBay() ? Mint : Violet;
            Shape(Slate,Bay(36.,0.,29.),{108.,256.,49.},Turn);
            Shape(Steel,Bay(80.,0.,70.),{54.,189.,46.},Turn);
            Shape(Canopy,Bay(51.,0.,78.),{31.,144.,31.},Turn);
            for (int32 I=-3;I<=3;++I) Shape(Lamp,Bay(39.,I*17.,79.),{7.,11.,7.},Turn);
            for (double S:{-1.,1.})
            {
                const double Y=115.*S;
                Shape(Steel,Bay(2.,Y,48.),{160.,73.,88.},Turn);
                Shape(Slate,Bay(-81.,Y,49.),{11.,61.,77.},Turn);
                for (int32 I=0;I<4;++I)
                {
                    Shape(Alloy,Bay(-60.+I*42.,Y,48.),{10.,80.,99.},Turn);
                    Shape(I==3 ? Light : Amber,Bay(-88.,Y,20.+I*18.),{5.,46.,7.},Turn);
                }
                Segment(Steel,Bay(42.,Y,73.),Bay(42.,Y,174.),9.);
                Segment(Alloy,Bay(-18.,Y,85.),Bay(42.,Y,159.),6.);
                Shape(Scarlet,Bay(42.,Y,176.),FVector(12.),Turn);
                Segment(Steel,Bay(-4.,Y,19.),Bay(-96.,57.*S,19.),14.);
                Shape(Light,Bay(-83.,57.*S,27.),{74.,9.,6.},Turn);
            }
            if (!Battle.ClearedBay()) Crate(Bay(-42.,0.,57.+5.*FMath::Sin(Clock*2.)),Turn,67.);
            else Shape(Mint,Bay(-39.,0.,23.),{80.,59.,6.},Turn);
        }
    }
    if (Battle.Assisting())
    {
        const bool Still=AquilaInspection::ReducedMotion();
        const double Clock=Still ? 0. : Seconds;
        const double Pull=double(Battle.Transfer)/Battle.TransferTicks;
        const FVector Signal=Battle.Lifeboat();
        const FVector Lock=Battle.Flagship+FVector::UpVector*56.;
        const FVector Center=FMath::Lerp(Signal,Lock,FMath::SmoothStep(.36,1.,Pull));
        const bool LowAir=Battle.AirLeft<=30*AquilaTune::Get(AquilaTune::CallLowAir);
        const int32 Hue=Battle.Transfer ? Mint : LowAir ? Scarlet : Amber;
        const double Tilt=.11*FMath::Sin(Clock*1.3);
        // Billboard depth points away from the viewer. Present both cabin windows to the bridge.
        const FQuat Turn=Billboard*FQuat(FVector::UpVector,Tilt-.21)*FQuat(FVector::RightVector,UE_DOUBLE_PI-.18);
        auto At=[&](double X,double Y,double Z){return Center+Turn.RotateVector({X,Y,Z});};
        Shape(Steel,Center,{96.,80.,54.},Turn);
        Shape(Alloy,At(0.,-5.,5.),{112.,57.,51.},Turn);
        Shape(Dark,At(0.,4.,30.),{92.,47.,15.},Turn);
        Shape(Amber,At(0.,-35.,19.),{86.,12.,21.},Turn);
        for (double S : {-1.,1.})
        {
            Shape(Canopy,At(22.*S,6.,39.),{36.,35.,15.},Turn);
            Shape(Ice,At(22.*S,9.,47.),{21.,16.,4.},Turn);
            Shape(Mint,At(22.*S,-6.,47.),{11.,4.,4.},Turn);
            Shape(Slate,At(48.*S,-23.,19.),{18.,34.,24.},Turn);
            Segment(Amber,At(52.*S,-21.,32.),At(40.*S,34.,32.),8.);
            Segment(White,At(41.*S,-7.,0.),At(71.*S,-39.,-4.),11.);
            Shape(Hue,At(69.*S,-39.,-3.),FVector(13.),Turn);
            if (Battle.Transfer)
            {
                const FVector From=At(44.*S,-18.,0.);
                Segment(Mint,From,Lock,2.5);
                Shape(White,FMath::Lerp(From,Lock,Still ? Pull : FMath::Frac(Clock*1.8)),FVector(8.),Turn);
            }
        }
        Segment(Steel,At(0.,34.,0.),At(0.,62.,0.),5.);
        Shape(Hue,At(0.,65.,0.),FVector(12.),Turn);
        // Outer halo loses one segment per second. Inner lights fill as the pod docks.
        Ring(Signal,131.+22.*FMath::Sin(Clock*3.),Clock*.44,Hue);
        for (int32 I=0;I<18;++I)
        {
            const FQuat Dial=Billboard*FQuat(FVector::UpVector,UE_TWO_PI*I/18.);
            const FVector Axis=Dial.GetRightVector();
            Shape(I*30<Battle.AirLeft ? Hue : Slate,Signal+Axis*109.,{23.,7.,6.},Dial);
            if (I*5<Battle.Transfer) Shape(Mint,Signal+Axis*94.,{20.,6.,6.},Dial);
        }
    }
    if (!Battle.bAway && Battle.bShuttle)
    {
        const FQuat Turn=Battle.ShuttleFacing.ToOrientationQuat();
        if (Battle.CoveringShuttle())
        {
            Shape(Shell,Battle.Shuttle,{133.,113.,83.},Turn);
            const FVector Link=Battle.Shuttle-Battle.Flagship;
            for (int32 I=1;I<10;++I)
                Segment(Mint,Battle.Flagship+Link*(I*.1),Battle.Flagship+Link*(I*.1+.042),3.);
        }
        auto At=[&](double X,double Y,double Z){return Battle.Shuttle+Turn.RotateVector(FVector(X,Y,Z));};
        Shape(Alloy,At(5.,0.,0.),{87.,35.,20.},Turn);
        Shape(Canopy,At(30.,0.,11.),{39.,30.,19.},Turn);
        for (double S : {-1.,1.})
        {
            Shape(Dark,At(-9.,S*25.,0.),{41.,32.,10.},Turn);
            Shape(Alloy,At(-10.,S*34.,0.),{56.,12.,18.},Turn);
            Shape(Mint,At(-42.,S*34.,0.),{13.,10.,12.},Turn);
            Shape(Mint,At(0.,S*40.,0.),{15.,4.,15.},Turn);
        }
        if (Battle.Recovery==FAquilaOrbitBattle::ERecovery::Inbound)
        {
            Crate(At(-15.,0.,28.),Turn,36.);
            Segment(Ice,At(-38.,-20.,13.),At(-38.,20.,13.),5.);
        }
        else for (int32 I=0; I<Battle.ShuttleLoad(); ++I)
            Crate(At(-5.-20.*(I/2),I%2 ? 10. : -10.,19.),Turn,17.);
        const FVector Gauge=Battle.Shuttle+Up*62.-Right*30.;
        Segment(Mint,Gauge,Gauge+Right*(.6*Battle.ShuttleHull),5.);
        Ring(Battle.Shuttle-FVector(0.,0.,25.),66.,-Seconds,Mint);
    }

    // A transponder survives on the broken spine. Keep personal wrecks
    // distinct from the small, freely contested enemy salvage markers.
    if (LostTier!=INDEX_NONE)
    {
        using State=FAquilaOrbitBattle::ERecovery;
        const FVector Site=Battle.BeaconPosition();
        const double Drift=AquilaInspection::ReducedMotion() ? 0. : Seconds;
        const double Length=226.+LostTier*54.;
        for (int32 Half : {-1,1})
        {
            const double Tilt=Half*FMath::Sin(.24*Drift);
            const FQuat Turn=FRotator(16.+Half*13.+Tilt*3.,74.+Half*17.,32.*Half+Tilt*8.).Quaternion();
            const FVector Joint=Site+FVector(0.,Half*(53.+LostTier*5.),Half*19.-32.);
            if (LostTier<3)
            {
                const double Scale=Length/1000.;
                auto Offset=[&](FVector Local){return Joint+Turn.RotateVector(Local*Scale);};
                PlateHull(LostTier,Joint,Turn,Scale,Half);
                // The shattered plating keeps its port stripe and unlit bridge.
                if (Half==(LostTier==2 ? -1 : 1))
                {
                    const FVector Bridge=LostTier==2 ? FVector(-161.,0.,158.) : FVector(110.,0.,LostTier ? 68. : 83.);
                    Shape(Canopy,Offset(Bridge),FVector(136.,112.,58.)*Scale,Turn);
                    Shape(Slate,Offset(Bridge+FVector(-6.,0.,33.)),FVector(98.,83.,13.)*Scale,Turn);
                }
                if (Half>0 && !LostTier)
                    for (double Side:{-1.,1.})
                        Segment(Blue,Offset({54.,Side*127.,67.}),Offset({257.,Side*101.,57.}),Length*.017);
                if (Half<0)
                {
                    const double Width=LostTier==1 ? 298. : LostTier==2 ? 201. : 178.;
                    for (double Side:{-1.,1.})
                    {
                        Shape(Dark,Offset({-480.,Width*Side,0.}),FVector(41.,85.,76.)*Scale,Turn);
                        Shape(Slate,Offset({-506.,Width*Side,0.}),FVector(16.,60.,53.)*Scale,Turn);
                        if (!LostTier) for (int32 K=0;K<3;++K)
                            Shape(Dark,Offset({-320.+52.*K,Side*165.,82.}),FVector(26.,99.,22.)*Scale,Turn);
                    }
                }
            }
            else
            {
                const int32 PartIndex=Half<0 ? LostAft : LostBow;
                if (const auto* Mesh=Craft[PartIndex].Get())
                {
                    const auto Bounds=Mesh->GetBounds();
                    const double Size=Length*.29/FMath::Max(1.,Bounds.SphereRadius);
                    const FVector Pivot=Joint+Turn.GetForwardVector()*(Half*Length*.22);
                    Place(PartIndex,FTransform(Turn,Pivot-Turn.RotateVector(Bounds.Origin*Size),FVector(Size)));
                }
            }
            for (int32 J=-2;J<=2;++J)
            {
                const FVector Base=Joint+Turn.RotateVector(FVector(0.,J*10.,-5.+4.*(J%2)));
                const FVector Tip=Base+Turn.RotateVector(FVector(-Half*(16.+6.*(J%2)),3.*J,7.*Half));
                Segment(Steel,Base,Tip,6.);
                Shape(J%2 ? Amber : Scarlet,Tip,{4.,6.,4.},Turn);
            }
        }
        if (Battle.Recovery==State::Ready || Battle.Recovery==State::Ordered)
        {
            const int32 Signal=Battle.Recovery==State::Ready ? Amber : Ice;
            const FVector BoxAt=Site+FVector(0.,0.,16.);
            Ring(Site,Length*.79,Drift*.4,Signal);
            Crate(BoxAt,FRotator(14.,Drift*17.,32.).Quaternion(),54.);
            for (int32 K=0;K<2;++K)
            {
                const FVector Apex=BoxAt+Up*(57.+K*21.+4.*FMath::Sin(Drift*2.));
                for (double Side : {-1.,1.}) Segment(Signal,Apex,Apex+Right*(26.*Side)+Up*15.,6.);
            }
            if (Battle.Recovery==State::Ordered && Battle.bShuttle && !Battle.ShuttleLoad())
                Segment(Ice,Battle.Shuttle,BoxAt,2.);
        }
    }
    // Keep a beacon at every claim. Bound the expensive spinning hull fragments
    // if a long fight has accumulated more wrecks than fit the tactical view.
    int32 Remaining=24;
    for (const auto& W : Battle.Wrecks)
    {
        if (W.Crates<=0) continue;
        const FVector P=W.Position;
        const double RadiusHere=W.bLarge ? 95. : 44.;
        const double Phase=Seconds*.45+P.X*.018;
        if (Remaining-- > 0)
        {
            const int32 Index=W.bLarge ? TornKeel : TornWing;
            if (const auto* Mesh=Craft[Index].Get())
            {
                const auto Bounds=Mesh->GetBounds();
                const FQuat Spin=FRotator(22.,Phase*14.,Phase*19.).Quaternion();
                const double Scale=.89*RadiusHere/FMath::Max(1.,Bounds.SphereRadius);
                const FVector Pivot=P-FVector(0.,0.,RadiusHere*.52);
                Place(Index,FTransform(Spin,Pivot-Spin.RotateVector(Bounds.Origin*Scale),FVector(Scale)));
            }
            Ring(P,RadiusHere,Phase,Amber);
            const int32 Count=FMath::Min(8,W.Crates);
            for (int32 I=1; I<Count; ++I)
            {
                const double Theta=Phase+UE_TWO_PI*I/Count;
                const FVector Offset(.71*FMath::Cos(Theta),.71*FMath::Sin(Theta),.34+.14*FMath::Sin(3.*Theta));
                Crate(P+Offset*RadiusHere,FRotator(19.,Theta*49.,35.).Quaternion(),22.);
            }
        }
        Crate(P+FVector(0.,0.,24.+6.*FMath::Sin(Phase*3.)),FRotator(0.,Phase*43.,24.).Quaternion(),34.);
        const FVector Top=P+FVector(0.,0.,W.bLarge ? 160. : 100.);
        Segment(Amber,P+FVector(0.,0.,39.),Top,3.);
        Shape(Amber,Top,{16.,16.,16.},FRotator(45.,Seconds*66.,45.).Quaternion());
    }
    FinishFrame();

    for (const auto& S : Battle.Shots)
    {
        const int32 Color=S.bFriendly ? Blue : Scarlet;
        const float Phase=FMath::Clamp(1.f-S.Life/(S.bBlast ? .8f : .22f),0.f,1.f);
        FRandomStream Stream(FMath::RoundToInt(S.End.X*9.+S.End.Y*21.));
        const float Seed=Stream.FRandRange(1.f,20.f);
        if (S.bBlast)
        {
            Burst(Flash,S.End,640.,Phase,EAquilaBurst::Destruction,Seed);
            Burst(Gas,S.End,175.+206.*Phase,Phase,EAquilaBurst::Hull,Seed);
            for (int32 I=0; I<20; ++I)
            {
                const FVector Ray=Stream.VRand();
                const FVector Point=S.End+Ray*(Phase*Stream.FRandRange(100.f,260.f));
                Segment(I%3 ? Amber : Scarlet,Point,Point+Ray*25.,6.*(1.01-Phase));
            }
            continue;
        }
        const FVector Path=S.End-S.Start;
        const FVector At=S.Start+Path*Phase;
        Segment(Color,S.Start,S.End,3.);
        Segment(White,At,At+Path*FMath::Min(.17f,1.f-Phase),6.);
        FVector Impact=S.End-Path.GetSafeNormal()*33.+ToEye*19.;
        if (!Reduced)
        {
            // Locate the near face of the hit, including shots aimed at a carrier's center.
            const FVector Normal=(ToEye*.55-Path.GetSafeNormal()).GetSafeNormal();
            const double Reach=FVector::DistSquared(S.End,Battle.Flagship)<FMath::Square(60.)
                ? 61.+17.*Battle.Fit.Tier : 38.;
            Impact=S.End+Normal*Reach;
            const double Scale=1.-Phase;
            if (S.bShield)
            {
                const auto Axes=FRotationMatrix::MakeFromX(Normal);
                const FVector Side=Axes.GetUnitAxis(EAxis::Y), Vertical=Axes.GetUnitAxis(EAxis::Z);
                auto Ripple=[&](int32 I)
                {
                    const double A=I*UE_TWO_PI/12.;
                    return Impact+(Side*FMath::Cos(A)+Vertical*FMath::Sin(A))*(14.+Phase*Reach)
                        -Normal*(Phase*Phase*Reach*.4);
                };
                for (int32 I=0;I<12;++I)
                    Segment(I%3 ? Blue : White,Ripple(I),Ripple(I+1),.7+4.*Scale);
            }
            else for (int32 I=0;I<7;++I)
            {
                const FVector Ray=(Stream.VRand()+Normal*.67).GetSafeNormal();
                const FVector Point=Impact+Ray*(Phase*Stream.FRandRange(63.f,134.f));
                Segment(I%2 ? Amber : White,Point,Point+Ray*16.,.7+3.3*Scale);
            }
        }
        Burst(Flash,Impact,245.,Phase,S.bShield ? EAquilaBurst::Shield : EAquilaBurst::Hull,Seed);
        Burst(Gas,Impact,S.bShield ? 120. : 94.,Phase,S.bShield ? EAquilaBurst::Shield : EAquilaBurst::Hull,Seed);
    }
}
