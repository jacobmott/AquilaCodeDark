#include "AquilaAtlas.h"
#include "AquilaSkyNoise.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace AquilaForest
{
using Ink=FLinearColor;
using AquilaSkyNoise::Noise;
using AquilaSkyNoise::Field;

// A sheltered spur of land on the south side of the road. Keep the saw,
// the track and the fallen trunk on the same contact plane.
constexpr double West=-68.,South=-100.,Width=100.,Depth=87.;
static float Margin(float X,float Y)
{
    const float U=(X+18.f)/48.f,V=(Y+55.f)/41.f;
    return 1.f-U*U-V*V+.11f*Noise(X*.17f,Y*.17f);
}

static double Height(double X,double Y)
{
    const double Edge=Margin(X,Y);
    const double Clear=FMath::Max(FMath::Abs(X+14.)-11.,-49.-Y);
    const double Rise=FMath::SmoothStep(0.,16.,Clear)*FMath::SmoothStep(19.,35.,-Y);
    const double Hill=2.95+2.31*Noise(X*.078,Y*.081)+.68*Noise(X*.39,Y*.33);
    const double Drop=FMath::SmoothStep(-.04,.17,Edge)*FMath::SmoothStep(14.,21.,-Y);
    return -.45+(.57+Rise*Hill)*Drop;
}

static double Trail(double X,double Y)
{
    // Pad, double wheel ruts, and the flared end of the logging track.
    const double Track=FMath::Abs(X+16.);
    const double Pad=FMath::Sqrt(FMath::Square((X+14.)*.84)+FMath::Square((Y+38.)*.75));
    return FMath::Min(FMath::Max(Track-2.18,-40.-Y),Pad-4.4);
}

struct FTree
{
    FVector Foot;
    double Height,Radius;
};

static UMaterialInstanceDynamic* Finish(UMaterialInstanceDynamic* Surface,TArray64<uint8>& Pixels,int32 W,int32 H,bool Solid)
{
    auto* Map=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Pixels);
    Map->SRGB=true;
    Map->Filter=Solid ? TF_Nearest : TF_Bilinear;
    Map->AddressX=Map->AddressY=TA_Clamp;
    Map->UpdateResource();
    Surface->SetTextureParameterValue(TEXT("SlateUI"),Map);
    Surface->SetVectorParameterValue(TEXT("TintColorAndOpacity"),Ink::White);
    Surface->SetScalarParameterValue(TEXT("OpacityFromTexture"),0.f);
    return Surface;
}

static void Floor(UProceduralMeshComponent& Mesh,UMaterialInstanceDynamic* Surface,const TArray<FTree>& Grove)
{
    TArray<FVector> P,N;
    TArray<int32> F;
    TArray<FVector2D> UV;
    constexpr int32 NX=120,NY=105;
    for (int32 J=0;J<=NY;++J)
    for (int32 I=0;I<=NX;++I)
    {
        const double U=double(I)/NX,V=double(J)/NY;
        const double X=West+Width*U,Y=South+Depth*V;
        const int32 K=P.Num(),B=K-NX-1;
        P.Add({X,Y,Height(X,Y)});
        UV.Add({U,V});
        N.Add(FVector::UpVector);
        if (I && J) F.Append({B-1,K-1,K,B-1,K,B});
    }
    Mesh.CreateMeshSection(0,P,F,N,UV,{},{},false);

    // Bake canopy shade, leaf litter and tracks in one tile, once per visit.
    constexpr int32 W=1536,H=1344;
    TArray64<uint8> Pixels;
    Pixels.SetNumUninitialized(4*W*H);
    ParallelFor(H,[&](int32 J)
    {
        const float Y=South+(J+.5f)*Depth/H;
        TArray<float> Shade;
        Shade.Init(1.f,W);
        for (const FTree& T:Grove)
        {
            const double R=T.Radius*1.73;
            const double D=FMath::Abs(Y-T.Foot.Y-T.Height*.14);
            if (D>=R) continue;
            const double X0=T.Foot.X-T.Height*.19;
            const int32 A=FMath::Max(0,FMath::FloorToInt((X0-R-West)*W/Width));
            const int32 B=FMath::Min(W,FMath::CeilToInt((X0+R-West)*W/Width));
            for (int32 I=A;I<B;++I)
            {
                const double X=West+(I+.5)*Width/W;
                const float Falloff=(FMath::Square(X-X0)+D*D)/(R*R);
                Shade[I]*=.48f+.52f*FMath::SmoothStep(.14f,1.f,Falloff);
            }
        }
        for (int32 I=0;I<W;++I)
        {
            const float X=West+(I+.5f)*Width/W;
            const float Moss=Field(X*.42f,Y*.48f,4),Grain=Noise(8.1f*X,8.1f*Y);
            const float Dirt=1.f-FMath::SmoothStep(-.78f,1.36f,float(Trail(X,Y))+Moss+Grain*.13f);
            const float Rut=FMath::Abs(X+16.f)-.97f;
            const float Tracks=FMath::Exp(-27.f*Rut*Rut)*FMath::SmoothStep(-40.f,-38.f,Y);
            const float Sun=FMath::Clamp(Shade[I]+Moss*.39f,.27f,1.2f);
            const Ink Needles=FMath::Lerp(Ink(.026f,.065f,.039f),Ink(.226f,.284f,.071f),.49f+.61f*Moss);
            const Ink Loam=Ink(.28f,.141f,.064f)*(1.f-.52f*Tracks+.18f*Moss);
            Ink Tone=FMath::Lerp(Needles,Loam,Dirt)*(Sun*(.89f+.26f*Grain));
            Tone+=Ink(.015f,.03f,.043f)*(1.f-Sun);
            const FColor C=Tone.ToFColor(true);
            const int32 K=4*(J*W+I);
            Pixels[K]=C.B; Pixels[K+1]=C.G; Pixels[K+2]=C.R; Pixels[K+3]=255;
        }
    });
    Mesh.SetMaterial(0,Finish(Surface,Pixels,W,H,false));
}

// A single opaque mesh for all stationary vegetation. Each facet samples
// one baked swatch, so the canopy costs no per-frame tree submissions.
struct FStand
{
    FRandomStream Seed{18371};
    TArray<FVector> P,Normals;
    TArray<FVector2D> UV;
    TArray<int32> Indices;
    TArray64<uint8> Pixels;
    static constexpr int32 Columns=512;
    double Pick(double A,double B) { return A+(B-A)*Seed.FRand(); }
    static FVector Axis(double A) { return {FMath::Cos(A),FMath::Sin(A),0.}; }

    void Facet(FVector A,FVector B,FVector C,Ink Paint)
    {
        // Give both sides their own outward normal. Opposed triangles
        // with identical depth left black slivers on the narrow leaves.
        const int32 I=P.Num(),K=I/6;
        const FVector N=((C-A)^(B-A)).GetSafeNormal();
        const FVector Offset=N*.003;
        P.Append({A,B,C,A-Offset,C-Offset,B-Offset});
        Normals.Append({N,N,N,-N,-N,-N});
        Indices.Append({I,I+1,I+2,I+3,I+4,I+5});
        const FVector2D Texel((K%Columns+.5)/Columns,K/Columns+.5);
        UV.Append({Texel,Texel,Texel,Texel,Texel,Texel});
        const FColor Shade=Paint.ToFColor(true);
        Pixels.Add(Shade.B); Pixels.Add(Shade.G); Pixels.Add(Shade.R); Pixels.Add(255);
    }

    void Tree(const FTree& T)
    {
        const double H=T.Height,R=T.Radius;
        const FVector Base=T.Foot-FVector(0.,0.,.34),Up(0.,0.,H);
        const FVector Lean=Axis(Pick(0.,6.28))*Pick(.05,.085)*H;
        const double Thick=H*Pick(.015,.028);
        const double Twist=Pick(0.,6.28);
        const bool Near=FVector::DistSquared2D(Base,FVector(-16.,-35.,0.))<29.*29.;
        const int32 Sides=Near ? 9 : 5;
        const auto Centre=[&](double V){ return Base+Up*V+Lean*V; };
        for (int32 I=0;I<Sides;++I)
        {
            const double A=Twist+I*UE_DOUBLE_TWO_PI/Sides;
            const FVector U=Axis(A)*Thick,V=Axis(A+UE_DOUBLE_TWO_PI/Sides)*Thick;
            const double Light=.70+.35*FMath::Cos(A+.64);
            const Ink Grain=Ink(.235f,.092f,.043f)*(Light*Pick(.6,1.16));
            const FVector Top=Centre(.9);
            Facet(Base+U,Base+V,Top+V*.18,Grain);
            Facet(Base+U,Top+V*.18,Top+U*.18,Grain*.91f);
            if (Near)
            {
                const FVector Root=Base+U*Pick(2.8,5.6);
                Facet(Root,Base+V,Centre(.115)+U*.81,Grain*.78f);
                Facet(Root,Base+U,Centre(.115)+U*.81,Grain);
            }
        }

        const bool Gold=Seed.FRand()<.105f;
        const Ink Needles=Gold ? Ink(.62f,.215f,.038f) :
            FMath::Lerp(Ink(.018f,.16f,.151f),Ink(.111f,.31f,.114f),Seed.FRand());
        const int32 Layers=Near ? 7 : 5;
        const double Skirt=Pick(.18,.39);
        for (int32 J=0;J<Layers;++J)
        {
            const double U=double(J)/(Layers-1);
            const double V=FMath::Lerp(Skirt,.865,U);
            const double Span=R*(1.-.69*U)*Pick(.86,1.12);
            const FVector Tip=Centre(FMath::Min(1.,V+.22)),Knot=Centre(V+.046);
            const int32 Wings=Near ? 11 : 7;
            const double Spin=Twist+J*2.39;
            for (int32 I=0;I<Wings;++I)
            {
                const double A=Spin+UE_DOUBLE_TWO_PI*I/Wings;
                const FVector Out=Axis(A),Side=Axis(A+UE_DOUBLE_HALF_PI);
                const FVector D=Centre(V+Pick(-.046,.011))+Out*Span*Pick(.77,1.23);
                const FVector L=Centre(V+.034)+Axis(A-4.2/Wings)*Span*.62;
                const FVector B=Centre(V+.034)+Axis(A+4.2/Wings)*Span*.62;
                const float Sun=.53f+.28f*U+.32f*FMath::Cos(A+.68)+Pick(-.10,.10);
                const Ink C=Needles*Sun+Ink(.008f,.019f,.033f);
                Facet(Tip,L,D,C*.81f);
                Facet(Tip,D,B,C);
                Facet(Knot,D,L,C*.44f);
                Facet(Knot,B,D,C*.53f);
                if (Near)
                {
                    const FVector Twig=FMath::Lerp(Knot,D,.67);
                    Facet(Twig+FVector(0.,0.,Span*.16),D+Side*.27*Span,D-Out*.13*Span,C*1.13f);
                    Facet(Twig+FVector(0.,0.,Span*.13),D-Side*.24*Span,D-Out*.20*Span,C*.80f);
                }
            }
        }
    }

    void Understory()
    {
        for (int32 I=0;I<3600;++I)
        {
            const double X=Pick(-42.,9.),Y=Pick(-61.,-17.);
            if (Margin(X,Y)<.2 || Trail(X,Y)<Pick(-.31,1.07)) continue;
            const FVector At(X,Y,Height(X,Y)-.07);
            const bool Rust=Seed.FRand()<.08f;
            const double H=Pick(.25,.92);
            const Ink Green=Rust ? Ink(.68f,.21f,.046f) : Ink(.18f,.36f,.095f);
            for (int32 J=0;J<6;++J)
            {
                const double A=J*2.399+I;
                const FVector Dir=Axis(A),Perp=Axis(A+UE_DOUBLE_HALF_PI);
                const FVector Tip=At+H*(Dir*Pick(.24,.83)+FVector::UpVector*Pick(.4,1.18));
                const FVector Mid=FMath::Lerp(At,Tip,.57)+FVector::UpVector*H*.22;
                const FVector Side=Perp*H*.128;
                const Ink Tint=Green*Pick(.32,1.35);
                Facet(At,Mid+Side,Mid-Side,Tint*.47f);
                Facet(Tip,Mid-Side,Mid+Side,Tint);
            }
        }
    }

    void Build(UProceduralMeshComponent& Mesh,UMaterialInstanceDynamic* Surface)
    {
        const int32 Rows=FMath::DivideAndRoundUp(P.Num()/6,Columns);
        Pixels.SetNumZeroed(int64(4)*Columns*Rows);
        for (auto& T:UV) T.Y/=Rows;
        Mesh.CreateMeshSection(1,P,Indices,Normals,UV,{},{},false);
        Mesh.SetMaterial(1,Finish(Surface,Pixels,Columns,Rows,true));
    }
};
}

void AAquilaAtlas::BuildForest()
{
    using namespace AquilaForest;
    if (ForestTerrain) return;
    auto* Base=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
    ForestTerrain=NewObject<UProceduralMeshComponent>(this);
    ForestTerrain->SetupAttachment(RootComponent);
    ForestTerrain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ForestTerrain->SetGenerateOverlapEvents(false);
    ForestTerrain->SetCanEverAffectNavigation(false);
    ForestTerrain->SetCastShadow(false);

    // Leave the approach, both camera booms and the full fall of the
    // harvest tree clear. A constant seed keeps tree positions on reload.
    FStand Stand;
    TArray<FTree> Grove;
    for (int32 I=0;I<1300;++I)
    {
        const double X=Stand.Pick(West,West+Width),Y=Stand.Pick(South,-21.);
        if (Margin(X,Y)<.205 || (Y>-32. && X>-22. && X<-10.) ||
            (Y>=-50. && X>=-23. && X<1. && Y<-28.)) continue;
        const double H=Stand.Pick(7.,15.8)+FMath::SmoothStep(46.,77.,-Y)*9.;
        const double R=H*Stand.Pick(.126,.215);
        const FVector Foot(X,Y,AquilaForest::Height(X,Y));
        if (Grove.ContainsByPredicate([&](const FTree& T)
            {return FVector::DistSquared2D(T.Foot,Foot)<FMath::Square((R+T.Radius)*.96);})) continue;
        Grove.Add({Foot,H,R});
    }
    for (const auto& T:Grove) Stand.Tree(T);
    Stand.Understory();
    AquilaForest::Floor(*ForestTerrain,UMaterialInstanceDynamic::Create(Base,this),Grove);
    Stand.Build(*ForestTerrain,UMaterialInstanceDynamic::Create(Base,this));
    ForestTerrain->RegisterComponent();
}
