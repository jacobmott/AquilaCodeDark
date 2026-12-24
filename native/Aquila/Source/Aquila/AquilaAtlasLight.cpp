#include "AquilaAtlas.h"
#include "AquilaOrbitStage.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace AquilaStarlight
{
    static constexpr double Unit=.00094194256; // tan(37 degrees) / 800
    static const TCHAR* Ball=TEXT("/Engine/BasicShapes/Sphere.Sphere");
    static const TCHAR* Block=TEXT("/Engine/BasicShapes/Cube.Cube");
    static const TCHAR* Light=TEXT("/Game/Foundation/M_Glow.M_Glow");
    static const TCHAR* Rock=TEXT("/Game/Foundation/M_Hull.M_Hull");

    template<class T> T* Make(AAquilaAtlas* Chart)
    {
        auto* Part=NewObject<T>(Chart);
        Part->SetupAttachment(Chart->GetRootComponent());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        return Part;
    }

    static UMaterialInstanceDynamic* Paint(AAquilaAtlas* Chart,FLinearColor Hue,float Power)
    {
        auto* Mat=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,Light),Chart);
        Mat->SetVectorParameterValue(TEXT("Color"),Hue);
        Mat->SetScalarParameterValue(TEXT("Glow"),Power);
        return Mat;
    }
}

int32 AAquilaAtlas::Group(FLinearColor Light,float Power,bool bBox)
{
    auto* Part=AquilaStarlight::Make<UInstancedStaticMeshComponent>(this);
    Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,bBox ? AquilaStarlight::Block : AquilaStarlight::Ball));
    Part->SetMaterial(0,AquilaStarlight::Paint(this,Light,Power));
    Part->RegisterComponent();
    return Swarms.Add(Part);
}

void AAquilaAtlas::Stamp(int32 Index,FVector Pos,double Radius)
{
    Swarms[Index]->AddInstance(FTransform(FQuat::Identity,Pos,FVector(Radius*.02)));
}

void AAquilaAtlas::Boot()
{
    // Signed distance masks for the lenses, orbital projections and six tool icons.
    for (int32 Kind=0;Kind<Glyphs;++Kind)
    {
        constexpr int Side=256;
        TArray64<uint8> Pixels;
        Pixels.SetNumUninitialized(Side*Side*4);
        auto Clamp=[](double V){ return FMath::Clamp(V,0.,1.); };
        FRandomStream Grain(377);
        for (int32 Y=0;Y<Side;++Y)
        for (int32 X=0;X<Side;++X)
        {
            const double U=(2.*X+1.)/Side-1., V=(2.*Y+1.)/Side-1.;
            const double A=FMath::Abs(U), B=FMath::Abs(V);
            const double R=FMath::Sqrt(U*U+V*V),Theta=FMath::Atan2(V,U);
            auto Stroke=[&](double D,double Half=.028){return Clamp((Half+.01-FMath::Abs(D))*90.);};
            double Alpha=0.;
            FLinearColor Ink=FLinearColor::White;
            const double Halo=FMath::Pow(Clamp(1.-R*R),3.);
            const double Spokes=FMath::Cos(Theta*8.);
            switch (Kind)
            {
                case Fog: Alpha=Halo; break;
                case Spiral:
                {
                    const double Twist=Theta-2.8*FMath::Loge(.18+R)+.09*FMath::Sin(7.*Theta+9.*R);
                    const double Band=FMath::Pow(.5+.5*FMath::Cos(3.*Twist),5.);
                    const double Dust=FMath::Pow(.5+.5*FMath::Cos(6.*Twist+R*12.),3.);
                    const double GrainLight=Grain.FRand();
                    const double Nucleus=FMath::Exp(-R*R*52.);
                    const double Stars=GrainLight>.976 && Band>.25 ? 1. : 0.;
                    Alpha=Clamp((1.-R)*(.12+Band*(.46+.44*GrainLight)+.13*Dust+Stars)+1.5*Nucleus);
                    Ink=FMath::Lerp(FLinearColor(.45f,.67f,1.f),FLinearColor(1.f,.8f,.63f),float(Clamp(1.4*Nucleus+Stars)));
                    break;
                }
                case Nova: Alpha=Halo*(.18+.8*FMath::Pow(Clamp(.5+.5*Spokes),35.))+FMath::Exp(-R*R*24.); break;
                case Ring: Alpha=Stroke(R-.81,.009)+.45*Stroke(R-.92,.014)*(Spokes>.2)+.14*Halo; break;
                case Panel:
                {
                    const double Edge=FMath::Min3(1.-A,1.-B,1.76-A-B);
                    Alpha=Edge>0 ? .55+.28*Clamp(Edge*4.)+.24*Stroke(Edge-.022,.01)+.035*(Y%11==0) : 0.;
                    break;
                }
                case Bracket:
                    Alpha=Stroke(R-.78,.017)*(A<.29 || B<.29)+Stroke(R-.94,.006)*(A<.08 || B<.08);
                    break;
                case Line: Alpha=Clamp((1.-A)*15.); break;
                case Chevron: Alpha=(B<.62)*(Stroke(U+B-.55,.075)+Stroke(U+B,.065)); break;
                case Burst: Alpha=Stroke(R-.46-.18*FMath::Pow(.5+.5*Spokes,3.),.04)+Stroke(R-.19,.09); break;
                case Rail: Alpha=Stroke(V+.6*U,.07)*(A<.64)+Stroke(V+.6*U-.25,.035)*(U<.12 && U>-.68); break;
                case Force: Alpha=Stroke(R-.58,.042)+Stroke(R-.29,.04)+Stroke(R-.11,.11); break;
                default: Alpha=Stroke(A+B-.66,.063)+Stroke(A+B-.23,.18); break;
            }
            const int32 Offset=4*(Y*Side+X);
            Pixels[Offset]=uint8(255*Ink.B);
            Pixels[Offset+1]=uint8(255*Ink.G);
            Pixels[Offset+2]=uint8(255*Ink.R);
            Pixels[Offset+3]=uint8(255.*Clamp(Alpha));
        }
        auto* Map=UTexture2D::CreateTransient(Side,Side,PF_B8G8R8A8,NAME_None,Pixels);
        Map->SRGB=false;
        Map->AddressX=TA_Clamp;
        Map->AddressY=TA_Clamp;
        Map->Filter=TF_Bilinear;
        Map->UpdateResource();
        Maps.Add(Map);
    }

    Group({.003f,.007f,.018f},1.f,true);
    for (int32 I=0;I<3;++I) for (int32 Sign : {-1,1})
    {
        FVector At(0), Scale(502.);
        At[I]=Sign*25000.;
        Scale[I]=.3;
        Swarms[0]->AddInstance(FTransform(FQuat::Identity,At,Scale));
    }
    Group({.32f,.49f,.79f},.54f,true);
    FRandomStream Rand(9135);
    for (int32 I=0;I<9400;++I) Stamp(1,Rand.VRand()*Rand.FRandRange(12500.f,21500.f),Rand.FRandRange(3.f,15.f));
    Group({.09f,.16f,.39f},.49f);
    Group({.15f,.33f,.68f},.82f);
    Group({.4f,.74f,1.f},1.69f);
    Group({1.f,.49f,.135f},3.7f);
    Group({1.f,.74f,.42f},4.3f);
    Group({.23f,.71f,1.f},.46f,true);
    Group({1.f,.36f,.08f},4.f,true);
    Frame();
}

void AAquilaAtlas::Mask(int32 Pattern,FVector At,double W,double H,FLinearColor Tint,double Roll,int32 LayerIndex)
{
    if (PlateCount==Plates.Num())
    {
        auto* Part=AquilaStarlight::Make<UProceduralMeshComponent>(this);
        TArray<FVector> Vertices={{0,.5,.5},{0,-.5,.5},{0,-.5,-.5},{0,.5,-.5}};
        TArray<FVector> Normals;
        Normals.Init(FVector(1,0,0),4);
        TArray<FColor> Colors;
        Colors.Init(FColor::White,4);
        Part->CreateMeshSection(0,Vertices,{0,2,1,0,3,2},Normals,{{0,0},{1,0},{1,1},{0,1}},Colors,{},false);
        Part->SetMaterial(0,UMaterialInstanceDynamic::Create(Projector,this));
        Part->RegisterComponent();
        Plates.Add(Part);
    }
    auto* Surface=Plates[PlateCount++].Get();
    auto* Mat=CastChecked<UMaterialInstanceDynamic>(Surface->GetMaterial(0));
    Mat->SetTextureParameterValue(TEXT("SlateUI"),Maps[Pattern]);
    Mat->SetVectorParameterValue(TEXT("TintColorAndOpacity"),Tint);
    Mat->SetScalarParameterValue(TEXT("OpacityFromTexture"),1.f);
    Surface->SetVisibility(true);
    Surface->SetTranslucentSortPriority(LayerIndex);
    const FQuat Direction=LayerIndex<=0 ? FQuat::Identity : Look.Quaternion();
    Surface->SetRelativeTransform(FTransform(Direction*FRotator(0,180,Roll).Quaternion(),At,FVector(1,W,H)));
}

void AAquilaAtlas::WriteAt(FVector At,FQuat Facing,const FString& Text,double WorldHeight,FColor Tint,bool bUnlit)
{
    if (TextCount==Words.Num())
    {
        auto* Part=AquilaStarlight::Make<UTextRenderComponent>(this);
        Part->SetHorizontalAlignment(EHTA_Center);
        Part->SetVerticalAlignment(EVRTA_TextCenter);
        Part->RegisterComponent();
        Words.Add(Part);
    }
    auto* Word=Words[TextCount++].Get();
    // Captions share this pool with lit lettering on ships and consoles.
    // Restore the component default on the very next non-caption use.
    UMaterialInterface* Ink=bUnlit && PickupInk ? PickupInk.Get() : GetDefault<UTextRenderComponent>()->GetMaterial(0);
    if (Word->GetMaterial(0)!=Ink) Word->SetTextMaterial(Ink);
    Word->SetVisibility(true);
    if (Word->Text.ToString()!=Text) Word->SetText(FText::FromString(Text));
    const float Height=float(WorldHeight);
    if (Word->WorldSize!=Height) Word->SetWorldSize(Height);
    if (Word->TextRenderColor!=Tint) Word->SetTextRenderColor(Tint);
    Word->SetRelativeLocationAndRotation(At,Facing);
}

void AAquilaAtlas::Gem(FVector At,double Radius,FLinearColor Color,float Glow,bool bLit)
{
    if (BeadCount==Beads.Num())
    {
        auto* Part=AquilaStarlight::Make<UStaticMeshComponent>(this);
        Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,AquilaStarlight::Ball));
        Part->RegisterComponent();
        Beads.Add(Part);
    }
    auto* Bead=Beads[BeadCount++].Get();
    Bead->SetVisibility(true);
    auto* Mat=Cast<UMaterialInstanceDynamic>(Bead->GetMaterial(0));
    const FName Kind=bLit ? TEXT("Rock") : TEXT("Star");
    if (!Mat || !Bead->ComponentHasTag(Kind))
    {
        Mat=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,bLit ? AquilaStarlight::Rock : AquilaStarlight::Light),this);
        Bead->SetMaterial(0,Mat);
        Bead->ComponentTags={Kind};
    }
    Mat->SetVectorParameterValue(TEXT("Color"),Color);
    if (!bLit) Mat->SetScalarParameterValue(TEXT("Glow"),Glow);
    Bead->SetRelativeTransform(FTransform(FQuat::Identity,At,FVector(Radius*.02)));
}

// On a cold start the map text can arrive seconds before its instanced stars.
// Keep the real components registered while their render pipelines catch up.
void AAquilaAtlas::PrepareChart()
{
    if (ChartReady()) return;
    bool Ready=true;
    auto Check=[&Ready](UPrimitiveComponent* Part)
    {
        if (Part->IsPSOPrecaching())
        {
            Part->CheckPSOPrecachingAndBoostPriority(EPSOPrecachePriority::Highest);
            Ready=false;
        }
        if (!Part->GetSceneProxy()) Ready=false;
    };
    for (const auto& Stars : Swarms)
        if (Stars->GetInstanceCount()) Check(Stars);
    if (Tools)
        for (const auto& MetalBatch : Tools->Effects)
            if (MetalBatch->GetInstanceCount()) Check(MetalBatch);
    if (BeadCount>0) Check(Beads[0]);
    if (PlateCount>0) Check(Plates[0]);
    if (Ready) ++MapReadyFrames;
    else MapReadyFrames=0;
    if (ChartReady())
    {
        UE_LOG(LogTemp,Display,TEXT("%s"),Host ? TEXT("Atlas | chart geometry ready") : TEXT("Dispatch | instruments ready"));
    }
}

void AAquilaAtlas::Rebuild()
{
    // The distant sky spans several kilometres around the navigable field.
    // At the yard the planet cap is 24 km from the eye, which can travel
    // 8.2 km off centre. Keep the opaque sky walls outside that whole volume.
    // Star points keep their existing density and location.
    Swarms[0]->SetRelativeScale3D(FVector(Plane<=Galaxy ? 30. : Plane==Berth ? 1.5 : 1.));
    Swarms[1]->SetRelativeScale3D(FVector(Plane<=Galaxy ? 30. : 1.));
    Marks.Reset();
    Results.Reset();
    ResultIndex=INDEX_NONE;
    for (auto& Body : Worlds) Body->SetVisibility(false);
    for (int32 I=2;I<Swarms.Num();++I) Swarms[I]->ClearInstances();
    PlateCount=BeadCount=0;
    if (Plane==Universe || Plane==Galaxy)
    {
        DrawField();
        Rank();
    }
    if (Plane==System) DrawPlanets();
    StaticPlates=PlateCount;
    StaticBeads=BeadCount;
    bDirty=false;
}

#include "AquilaAtlasDeepField.inl"
#include "AquilaAtlasWorlds.inl"
