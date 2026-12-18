#include "AquilaAtlas.h"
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
            const double Halo=FMath::Pow(Clamp(1.-R*R),3.);
            const double Spokes=FMath::Cos(Theta*8.);
            switch (Kind)
            {
                case Fog: Alpha=Halo; break;
                case Spiral:
                {
                    const double Arm=.5+.5*FMath::Cos(4.*Theta-15.*R+2.*FMath::Cos(7.*Theta)*R);
                    Alpha=Halo*(.18+.58*FMath::Square(Arm)+.26*Grain.FRand())+FMath::Exp(-R*R*65.);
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
                case Chevron: Alpha=(B<.62)*(Stroke(U+B-.55,.075)+Stroke(U+B,.065)); break;
                case Burst: Alpha=Stroke(R-.46-.18*FMath::Pow(.5+.5*Spokes,3.),.04)+Stroke(R-.19,.09); break;
                case Rail: Alpha=Stroke(V+.6*U,.07)*(A<.64)+Stroke(V+.6*U-.25,.035)*(U<.12 && U>-.68); break;
                case Force: Alpha=Stroke(R-.58,.042)+Stroke(R-.29,.04)+Stroke(R-.11,.11); break;
                default: Alpha=Stroke(A+B-.66,.063)+Stroke(A+B-.23,.18); break;
            }
            const int32 Offset=4*(Y*Side+X);
            Pixels[Offset]=Pixels[Offset+1]=Pixels[Offset+2]=255;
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
    Group({.46f,.64f,1.f},.72f,true);
    FRandomStream Rand(9135);
    for (int32 I=0;I<9400;++I) Stamp(1,Rand.VRand()*Rand.FRandRange(12500.f,21500.f),Rand.FRandRange(3.f,15.f));
    Group({.13f,.24f,.44f},.48f);
    Group({.22f,.46f,.92f},1.f);
    Group({.36f,.84f,1.f},2.1f);
    Group({1.f,.49f,.135f},3.7f);
    Group({1.f,.74f,.42f},6.f);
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

void AAquilaAtlas::Label(double X,double Y,const FString& Text,double Size,FColor Tint,double Width)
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
    Word->SetVisibility(true);
    if (Word->Text.ToString()!=Text) Word->SetText(FText::FromString(Text));
    constexpr double Depth=172.;
    const double Fit=FMath::Min(Size,Width/FMath::Max(1.,Text.Len()*.572));
    const float Height=float(Fit*Depth*AquilaStarlight::Unit);
    if (Word->WorldSize!=Height) Word->SetWorldSize(Height);
    if (Word->TextRenderColor!=Tint) Word->SetTextRenderColor(Tint);
    Word->SetRelativeLocationAndRotation(Aim(X,Y,Depth),Look.Quaternion()*FRotator(0,180,0).Quaternion());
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

void AAquilaAtlas::Rebuild()
{
    Marks.Reset();
    for (int32 I=2;I<Swarms.Num();++I) Swarms[I]->ClearInstances();
    PlateCount=BeadCount=0;
    if (Plane==Universe || Plane==Galaxy) DrawField();
    if (Plane==System) DrawPlanets();
    StaticPlates=PlateCount;
    StaticBeads=BeadCount;
    bDirty=false;
}

void AAquilaAtlas::DrawField()
{
    const bool Wide=Plane==Universe;
    const int32 Total=Wide ? AquilaAtlas::Galaxies : AquilaAtlas::Stars;
    FRandomStream Rand(Wide ? 717 : Region*1379+Sector);
    const auto Style=AquilaAtlas::Describe(Region);
    const FLinearColor Glow=Wide ? FLinearColor(.09f,.23f,.69f) : Style.Hue;
    Mask(Spiral,FVector(1680,0,0),6400,3030,Glow*(Wide ? .17f : .38f)+FLinearColor(0,0,0,.5f),-7.,-4);
    Mask(Fog,FVector(850,-410,0),4470,1520,{.19f,.07f,.51f,.2f},-11.,-3);
    Mask(Nova,FVector(720,0,0),1800,1800,{.22f,.5f,1.f,Wide ? .08f : .55f},10.,-2);
    int32 Lenses=0;
    for (int32 I=0;I<Total;++I)
    {
        const double D=FMath::Sqrt(Rand.FRand());
        const double Phase=(I%5)*2.*PI/5.+D*4.5+Rand.FRandRange(-.24f,.24f);
        const double Side=FMath::Sin(Phase)*D;
        const double Depth=FMath::Cos(Phase)*D;
        FVector Position;
        int32 Score=0;
        if (Wide)
        {
            Position=FVector(Rand.FRandRange(-1250.f,1700.f),Rand.FRandRange(-2210.f,2210.f),Rand.FRandRange(-1160.f,1160.f));
            Position.Z*=.72+.28*FMath::Abs(Position.Y/2200.);
            Score=AquilaAtlas::Match(AquilaAtlas::Describe(I),Filters);
        }
        else
        {
            Position=FVector(Depth*1280.,Side*1740.,Depth*622.+Side*245.+Rand.FRandRange(-125.f,125.f));
            Score=Risk==0 ? 70 : AquilaAtlas::Risk(Region,Sector*Total+I)==Risk ? 97 : 18;
        }
        const int32 Band=Score<40 ? 2 : Score<65 ? 3 : Score<75 ? 4 : Score<85 ? 5 : 6;
        const double Radius=(Wide ? 4.05 : 3.9)*Rand.FRandRange(.66f,1.42f)*(Band==2 ? .59 : Band>=5 ? 1.75 : .94);
        Marks.Add({Position,Radius*1.4,Point+I,Score});
        Stamp(Band,Position,Radius);
        if (Band>=4 && Lenses<152 && (Band>=5 || I%14==0))
        {
            const double Width=Radius*(Wide ? 17. : 12.);
            Mask(Wide ? Spiral : Nova,Position,Width,Width*(Wide ? .64 : 1.),
                Band>=5 ? FLinearColor(1.f,.4f,.09f,.59f) : FLinearColor(.2f,.57f,1.f,.58f),I*43.,0);
            ++Lenses;
        }
    }
}

void AAquilaAtlas::DrawPlanets()
{
    const auto Style=AquilaAtlas::Describe(Region,Star);
    const FVector Sun(210,-303,0);
    Gem(Sun,121.,Style.Hue+FLinearColor(.82f,.52f,.2f),9.f);
    Mask(Fog,Sun,950,950,{1.f,.38f,.07f,.42f},0.,-2);
    Mask(Nova,Sun,1640,1640,{1.f,.65f,.19f,.68f},23.,-1);
    FRandomStream Rand(Region*723+Star);
    const double Angles[]={1.10,3.64,2.21,5.05,3.31,.46};
    auto Path=[&](double A,double D)
    {
        return Sun+FVector(.47*D*FMath::Sin(A),D*FMath::Cos(A),D*(.45*FMath::Sin(A)+.16*FMath::Cos(A)));
    };
    for (int32 I=0;I<AquilaAtlas::Planets;++I)
    {
        const double D=415.+I*182.;
        const double Angle=Angles[I]+Rand.FRandRange(-.045f,.045f);
        const FVector Center=Path(Angle,D);
        const double Radius=I==3 ? 141. : Rand.FRandRange(52.f,102.f);
        const FLinearColor Tint=AquilaAtlas::Describe(Region,Star,I).Surface;
        for (int32 K=0;K<300;++K) Stamp(7,Path(K*2.*PI/300.,D),2.55);
        Gem(Center,Radius,Tint,0.f,true);
        Mask(Fog,Center,Radius*4.6,Radius*4.6,Tint,0.,-1);
        if (I==3 || I==5)
        {
            for (int32 J=0;J<580;++J)
            {
                const double A=.051*J, R=Radius*Rand.FRandRange(1.3f,1.78f);
                Stamp(7,Center+FVector(FMath::Cos(A),FMath::Sin(A),FMath::Sin(A)*.34+.23*FMath::Cos(A))*R,3.4);
            }
        }
        Marks.Add({Center,Radius,Point+I,0});
    }
}
