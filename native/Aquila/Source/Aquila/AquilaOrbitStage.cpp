#include "AquilaOrbitStage.h"
#include "AquilaOrbitBattle.h"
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
    Craft.SetNum(TornWing+1);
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
    for (int32 I=0; I<=Inset; ++I)
    {
        auto* Batch=NewObject<UInstancedStaticMeshComponent>(this);
        Batch->SetupAttachment(RootComponent);
        Batch->SetStaticMesh(I==Flash ? Plane : I>=Canopy && I<=Gas ? Ball : Box);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetGenerateOverlapEvents(false);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCastShadow(false);
        if (I>=AquilaOrbitArt::Steel)
        {
            const FLinearColor Paints[]={{.22f,.30f,.38f},{.026f,.049f,.089f},{2.8f,1.37f,.51f},{1.3f,1.92f,2.42f}};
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

void AAquilaOrbitStage::Render(const FAquilaOrbitBattle& Battle,const FAquilaAtlasWorld& World,float Seconds)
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
    auto Ship=[&](FVector P,FVector Direction,bool Large,bool Friend,bool Raider,bool Flag,float Field,float Health,int32 Haul,int32 Rank)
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
    };
    if (!Battle.bAway)
        Ship(Battle.Flagship,Battle.Facing,true,true,false,true,Battle.Shield,Battle.Hull,0,0);
    for (const auto& S : Battle.Ships)
        Ship(S.Position,S.Facing,S.bLarge,S.bFriendly,S.bRaider,false,S.Shield,S.Hull,S.Haul,S.ClassIndex);
    if (Battle.bRaid && !Battle.bAway && Battle.EscapeLeft>0.f)
    {
        const double RadiusNow=248.+Battle.EscapeLeft*52.;
        Ring(Battle.Flagship,RadiusNow,Seconds*1.9,Mint);
        Ring(Battle.Flagship,RadiusNow+21.,-Seconds*1.9,Ice);
        for (int32 I=0;I<12;++I)
        {
            const double Angle=I*UE_TWO_PI/12.+Seconds;
            const FVector At=Battle.Flagship+FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.)*RadiusNow;
            Segment(Blue,At,At+FVector(0.,0.,140.*FMath::Frac(Seconds*1.1+I*.13)),4.);
        }
    }

    if (!Battle.bAway && Battle.bShuttle)
    {
        const FQuat Turn=Battle.ShuttleFacing.ToOrientationQuat();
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
        for (int32 I=0; I<Battle.ShuttleLoad(); ++I)
            Crate(At(-5.-20.*(I/2),I%2 ? 10. : -10.,19.),Turn,17.);
        const FVector Gauge=Battle.Shuttle+Up*62.-Right*30.;
        Segment(Mint,Gauge,Gauge+Right*(.6*Battle.ShuttleHull),5.);
        Ring(Battle.Shuttle-FVector(0.,0.,25.),66.,-Seconds,Mint);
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

    auto Burst=[&](int32 Layer,FVector P,double Size,float Phase,EAquilaBurst Kind,float Seed)
    {
        const int32 Index=Shape(Layer,P,FVector(Size),Layer==Flash ? Billboard : FQuat::Identity);
        const float Data[]={Phase,float(Kind),Seed};
        Effects[Layer]->SetCustomData(Index,MakeArrayView(Data));
    };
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
        if (Battle.bRaid)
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
