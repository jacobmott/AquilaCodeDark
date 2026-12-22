#include "AquilaAtlas.h"
#include "AquilaSkyNoise.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace AquilaMineTerrain
{
using AquilaSkyNoise::Noise;
using Ink=FLinearColor;
enum class ERock { Bluff, Tunnel, Floor, Seam };

// Cross sections share the same thirty-two edges at the lip of the cut.
// Local coordinates are metres. Depth increases inland, along world -Y.
static FVector Tunnel(double U,double Depth)
{
    const double W=2.*U-1.;
    const double Radius=6.66+.49*Noise(8.f*U,Depth*.62)+.25*Noise(25.*U,Depth*1.83);
    const double Crown=8.63+.42*Noise(16.*U,Depth*.47)+.25*Noise(21.*U,Depth*1.21);
    const double Z=.12+Crown*(1.-FMath::Pow(FMath::Abs(W),3.5));
    double X=W*(1.5-.5*W*W)*Radius;
    if (Z<6.25) X=FMath::Sign(X)*FMath::Max(5.68,FMath::Abs(X));
    return {-16.+X,-24.-Depth,Z};
}

static FVector Ridge(double U,double Depth)
{
    const double W=2.*U-1.;
    const double RidgeWidth=FMath::SmoothStep(0.,35.,Depth);
    const double Width=W<0. ? 20.+7.*RidgeWidth : 14.+4.*RidgeWidth;
    const double X=W*Width;
    const double Fold=Noise(7.*U,.11*Depth)+.63*Noise(17.*U,.19*Depth)+.31*Noise(43.*U,.5*Depth);
    const double Crest=FMath::Square((X+6.+.18*Depth)/9.)+FMath::Square((Depth-34.)/18.);
    const double High=17.+17.*FMath::Exp(-Crest)+5.*Fold;
    const double Drop=1.-FMath::SmoothStep(40.,70.,Depth);
    const double H=FMath::Max(13.,High)*(1.-FMath::Square(W))*Drop;
    return {-16.+X,-24.-Depth,H-.42};
}

static FVector Lip(double U,double T)
{
    const FVector A=Tunnel(U,0.),B=Ridge(U,0.);
    FVector P=FMath::Lerp(A,B,T);
    // Sections jut out over the beach, tapering back to the ridge at the top.
    P.Y+=(3.4+2.4*Noise(13.*U,7.*T))*4.*T*(1.-T);
    return P;
}

// One small texture tile per irregular rock panel. Bake lighting into the
// stone at its world position, including the five pairs of tunnel lamps.
static FColor Stone(FVector P,FVector N,ERock Rock)
{
    const float X=P.X+16.,D=-24.-P.Y,Z=P.Z;
    const bool Floor=Rock==ERock::Floor;
    const float S=Floor ? X : X+.71f*D;
    const float T=Floor ? D : Z-.12f*X+.09f*D;
    const float Vein=T+.41f*Noise(S*.83f,T*.66f)+.078f*Noise(S*2.1f,T*3.8f);
    const float Layer=Noise(S*.29f,Vein*3.4f);
    const float Chips=Noise(S*3.82f,T*4.35f)+.42f*Noise(S*13.f,T*12.f);
    const float Quartz=FMath::SmoothStep(.67f,.95f,Layer+.18f*Chips);
    const float Texture=1.f+.21f*Layer+.19f*Chips+.37f*Quartz;
    Ink C;
    if (Rock==ERock::Bluff)
    {
        const float Rust=FMath::SmoothStep(-.35f,.7f,Noise(S*.18f,Vein*.48f)+Layer*.21f);
        const float Sun=FMath::Max(0.f,float(.69*N.X+.36*N.Y+.61*N.Z));
        const float Elevation=FMath::SmoothStep(4.f,26.f,Z+.64f*Chips);
        C=FMath::Lerp(Ink(.105f,.146f,.183f),Ink(.31f,.144f,.091f),Rust);
        C=C*(.44f+.85f*Sun+.32f*Elevation)+Ink(.024f,.035f,.05f)*Elevation;
    }
    else
    {
        const float Wall=FMath::Abs(X);
        const float Day=1.f-FMath::SmoothStep(-2.f,9.f,D);
        const float Facet=FMath::Clamp(float(.7+.36*N.Y+.21*N.X+.11*N.Z),.14f,1.3f);
        const float Gap=D-6.f*FMath::Clamp(FMath::RoundToInt(D/6.f),0,4);
        const float Lamp=FMath::Exp(-.35f*Gap*Gap-.24f*FMath::Square(Wall-4.95f)-.18f*FMath::Square(Z-1.77f));
        const float Rim=FMath::Exp(-.11f*FMath::Square(D-29.f)-.048f*X*X-.094f*FMath::Square(Z-2.f));
        C=Ink(.026f,.063f,.091f)*Facet+Ink(.12f,.148f,.178f)*(Day*Facet);
        C+=Ink(.68f,.27f,.065f)*(Lamp*Facet)+Ink(.35f,.101f,.028f)*(Rim*Facet);
        if (Floor)
        {
            const float Tracks=FMath::Exp(-16.f*FMath::Square(Wall-1.24f));
            C=C*(1.22f-.31f*Tracks);
        }
        if (Rock==ERock::Seam) C+=Ink(.085f,.038f,.016f)*Quartz;
    }
    FColor Pixel=(C*Texture).ToFColor(true);
    Pixel.A=255;
    return Pixel;
}

struct FPanel
{
    FVector A,B,C,D;
    ERock Kind;
    bool Flip;
};

// Return the section facing the tunnel void and the exterior facing sky.
// Unreal front faces run clockwise, opposite the conventional cross product.
static void Build(UProceduralMeshComponent& Mesh,UMaterialInstanceDynamic& Material)
{
    TArray<FPanel> Panels;
    const auto Grid=[&](int32 Width,int32 Rows,ERock Kind,bool Flip,auto Sample)
    {
        for (int32 J=0;J<Rows;++J)
        for (int32 I=0;I<Width;++I)
        {
            const double U=double(I)/Width,V=double(J)/Rows;
            const double R=double(I+1)/Width,B=double(J+1)/Rows;
            Panels.Add({Sample(U,V),Sample(R,V),Sample(R,B),Sample(U,B),Kind,Flip});
        }
    };
    Grid(32,42,ERock::Tunnel,false,[](double U,double V){return Tunnel(U,30.*V);});
    Grid(32,10,ERock::Bluff,true,Lip);
    Grid(32,52,ERock::Bluff,true,[](double U,double V){return Ridge(U,70.*V);});
    // Overlap the last ring on all sides. Pin the central vein face to
    // Y=-54 so the cutter and the removable ore share a stable contact.
    Grid(24,16,ERock::Seam,true,[](double U,double V)
    {
        const double X=15.2*U-7.6,Z=10.*V;
        const double Bulge=FMath::SmoothStep(3.,6.,FMath::Max(FMath::Abs(X),Z))*
            (.48+.44*Noise(U*12.,V*11.));
        return FVector(-16.+X,-54.+Bulge,Z);
    });
    Grid(18,42,ERock::Floor,true,[](double U,double V)
    {
        return FVector(-23.6+15.2*U,-24.-30.*V,.12);
    });

    constexpr int32 Tile=20,Columns=80,Width=Tile*Columns;
    const int32 Height=Tile*FMath::DivideAndRoundUp(Panels.Num(),Columns);
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UV;
    TArray<int32> Faces;
    TArray64<uint8> Pixels;
    Pixels.SetNumZeroed(4*Width*Height);
    for (int32 I=0;I<Panels.Num();++I)
    {
        const FPanel& Q=Panels[I];
        const int32 K=Points.Num();
        Points.Append({Q.A,Q.B,Q.C,Q.D});
        const FVector N=((Q.C-Q.A)^(Q.D-Q.B)).GetSafeNormal()*(Q.Flip ? -1. : 1.);
        for (int32 Index=0;Index<4;++Index) Normals.Add(N);
        if (Q.Flip) Faces.Append({K,K+1,K+2,K,K+2,K+3});
        else Faces.Append({K,K+2,K+1,K,K+3,K+2});
        const double U=(I%Columns)*Tile,V=(I/Columns)*Tile;
        const double Left=(U+.5)/Width,Right=(U+Tile-.5)/Width;
        const double Top=(V+.5)/Height,Bottom=(V+Tile-.5)/Height;
        UV.Append({{Left,Top},{Right,Top},{Right,Bottom},{Left,Bottom}});
    }
    ParallelFor(Panels.Num(),[&](int32 I)
    {
        const FPanel& Q=Panels[I];
        const double Side=Q.Flip ? -1. : 1.;
        const FVector NA=((Q.B-Q.A)^(Q.C-Q.A)).GetSafeNormal()*Side;
        const FVector NB=((Q.C-Q.A)^(Q.D-Q.A)).GetSafeNormal()*Side;
        for (int32 Row=0;Row<Tile;++Row)
        for (int32 Col=0;Col<Tile;++Col)
        {
            const double U=double(Col)/(Tile-1),V=double(Row)/(Tile-1);
            const FVector At=Col>=Row ? Q.A+(Q.B-Q.A)*U+(Q.C-Q.B)*V : Q.A+(Q.C-Q.D)*U+(Q.D-Q.A)*V;
            const FColor C=Stone(At,Col>=Row ? NA : NB,Q.Kind);
            const int32 K=4*(((I/Columns)*Tile+Row)*Width+(I%Columns)*Tile+Col);
            Pixels[K]=C.B; Pixels[K+1]=C.G; Pixels[K+2]=C.R; Pixels[K+3]=255;
        }
    });
    auto* Map=UTexture2D::CreateTransient(Width,Height,PF_B8G8R8A8,NAME_None,Pixels);
    Map->SRGB=true;
    Map->Filter=TF_Bilinear;
    Map->UpdateResource();
    Material.SetTextureParameterValue(TEXT("SlateUI"),Map);
    Material.SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor::White);
    Material.SetScalarParameterValue(TEXT("OpacityFromTexture"),0.f);
    Mesh.CreateMeshSection(0,Points,Faces,Normals,UV,{},{},false);
    Mesh.SetMaterial(0,&Material);
}
}

void AAquilaAtlas::BuildMineTerrain()
{
    if (MineTerrain) return;
    auto* Base=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
    MineTerrain=NewObject<UProceduralMeshComponent>(this);
    MineTerrain->SetupAttachment(RootComponent);
    MineTerrain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MineTerrain->SetGenerateOverlapEvents(false);
    MineTerrain->SetCanEverAffectNavigation(false);
    MineTerrain->SetCastShadow(false);
    AquilaMineTerrain::Build(*MineTerrain,*UMaterialInstanceDynamic::Create(Base,this));
    MineTerrain->RegisterComponent();
}
