#include "AquilaAtlas.h"
#include "AquilaSkyNoise.h"
#include "AquilaWood.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace AquilaForest
{
using Ink=FLinearColor;
using AquilaSkyNoise::Noise;
using AquilaSkyNoise::Field;

// The wooded point is 3.5 times its former area (48 x 41 metre radii).
// Leave a strip of open water beyond the cape and west of the landing pad.
constexpr double West=-126.,South=-184.,Width=184.,Depth=172.;
constexpr int32 FleetLanes=4;
// Grow the west and south halves of the cape, away from the pad and town.
// The same grid always covers the trail at one metre per quad. Coarser
// sampling is confined to the distant slopes, with no texture size increase.
constexpr double DivideX=-34.,DivideY=-94.;
static double Expand(double U,double Divide,double Stretch)
{
    return U<Divide ? Divide+(U-Divide)*Stretch : U;
}

static float Margin(float X,float Y,double Stretch=1.)
{
    const float U=(X+34.f)/(84.f*(X<DivideX ? Stretch : 1.)),V=(Y+94.f)/(82.f*(Y<DivideY ? Stretch : 1.));
    const float Edge=1.f-U*U-V*V+.098f*Noise(X*.086f,Y*.086f)+.046f*Noise(X*.26f,Y*.26f);
    // The short neck blends into the existing beach, clear of the pad.
    return FMath::Max(Edge,.30f-.018f*FMath::Abs(X+16.f)-.05f*FMath::Max(0.f,-Y-38.f));
}

static double Height(double X,double Y,double Stretch,int32 Lanes)
{
    const double Edge=Margin(X,Y,Stretch);
    // All three cuts and the full length of the return route share one plane.
    const bool Fleet=Lanes==FleetLanes;
    const double EndX=Lanes==1 ? -1. : -16.+8.*Lanes;
    double Clear=FMath::Max3(-25.-X,X-EndX,-94.-Y);
    if (Fleet)
    {
        // One continuous beach under the two pads, then a flat strip for
        // the wing's longer trail. Leave the ridge beyond the last clearing.
        const double Apron=FMath::Max3(-72.-X,X,-68.-Y);
        const double Trail=FMath::Max3(-42.-X,X,-128.-Y);
        Clear=FMath::Min(Apron,Trail);
    }
    const double Rise=FMath::SmoothStep(0.,19.,Clear)*FMath::SmoothStep(24.,50.,-Y);
    const double Ridge=FMath::SmoothStep(64.,130.,-Y)*(.5+.5*Noise(X*.04,Y*.028));
    const double Hill=3.45+Ridge*10.8+2.31*Noise(X*.078,Y*.081)+.68*Noise(X*.39,Y*.33);
    const double Drop=FMath::SmoothStep(-.04,.17,Edge)*FMath::SmoothStep(12.,17.,-Y);
    return -.45+(.57+Rise*Hill)*Drop;
}

static double CutDistance(double Y)
{
    return FMath::Min3(FMath::Abs(Y+39.),FMath::Abs(Y+60.),FMath::Abs(Y+81.));
}

// Reflect each point into its nearest logging lane. Preserve the original
// texture coordinates everywhere on a single-machine landing.
static double LaneX(double X,int32 Lanes)
{
    if (Lanes==FleetLanes) return X-8.*FMath::Clamp(FMath::RoundToInt((X+16.)/8.),-2,1);
    return Lanes==1 ? X : X-8.*FMath::Clamp(FMath::RoundToInt((X+16.)/8.),0,Lanes-1);
}

static double LaneY(double X,double Y,int32 Lanes)
{
    return Lanes==FleetLanes && X<-20. ? Y+32. : Y;
}

static double Trail(double X,double Y)
{
    const double Track=FMath::Max(FMath::Abs(X+16.)-2.18,-82.-Y);
    const double Pad=FMath::Sqrt(FMath::Square((X+14.)*.84)+FMath::Square(CutDistance(Y)*.75));
    return FMath::Min(Track,Pad-4.4);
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

// On a triangle crossing sea level, two edges meet at the isolated
// vertex. Their submerged or exposed fractions multiply to an area ratio.
static double DryFraction(double A,double B,double C)
{
    const bool P=A>0.,Q=B>0.,R=C>0.;
    if (P==Q && Q==R) return P ? 1. : 0.;
    if (P==Q) Swap(A,C);
    else if (P==R) Swap(A,B);
    const double Share=(A/(A-B))*(A/(A-C));
    return A>0. ? Share : 1.-Share;
}

static double Floor(UProceduralMeshComponent& Mesh,UMaterialInstanceDynamic* Surface,TArray<FTree>& Grove,double Stretch,int32 Lanes)
{
    TArray<FVector> P,N;
    TArray<int32> F;
    TArray<FVector2D> UV;
    constexpr int32 NX=184,NY=172;
    const double Inverse=1./Stretch;
    double Dry=0.;
    for (int32 J=0;J<=NY;++J)
    for (int32 I=0;I<=NX;++I)
    {
        const double U=double(I)/NX,V=double(J)/NY;
        const double X=Expand(West+Width*U,DivideX,Stretch),Y=Expand(South+Depth*V,DivideY,Stretch);
        const int32 K=P.Num(),B=K-NX-1;
        P.Add({X,Y,Height(X,Y,Stretch,Lanes)});
        UV.Add({U,V});
        N.Add(FVector::UpVector);
        if (I && J)
        {
            F.Append({B-1,K-1,K,B-1,K,B});
            const double Triangle=.5*(X-P[K-1].X)*(Y-P[B].Y);
            Dry+=Triangle*(DryFraction(P[B-1].Z,P[K-1].Z,P[K].Z)+DryFraction(P[B-1].Z,P[K].Z,P[B].Z));
        }
    }
    Mesh.CreateMeshSection(0,P,F,N,UV,{},{},false);

    // Seat the distant trees on the actual triangles after stretching.
    if (Stretch>1.) for (auto& T:Grove)
    {
        if (T.Foot.X>=DivideX && T.Foot.Y>=DivideY) continue;
        const double U=Expand(T.Foot.X,DivideX,Inverse)-West,V=Expand(T.Foot.Y,DivideY,Inverse)-South;
        const int32 I=FMath::FloorToInt(U),J=FMath::FloorToInt(V),A=J*(NX+1)+I;
        const double H=U-I,K=V-J;
        T.Foot.Z=P[A].Z*(1.-FMath::Max(H,K))+P[A+NX+2].Z*FMath::Min(H,K)+
            P[A+(H>K ? 1 : NX+1)].Z*FMath::Abs(H-K);
    }

    // Bake canopy shade, leaf litter and tracks in one tile, once per visit.
    constexpr int32 W=1840,H=1720;
    TArray64<uint8> Pixels;
    Pixels.SetNumUninitialized(4*W*H);
    ParallelFor(H,[&](int32 J)
    {
        const float Y=Expand(South+(J+.5f)*Depth/H,DivideY,Stretch);
        TArray<float> Shade;
        Shade.Init(1.f,W);
        for (const FTree& T:Grove)
        {
            const double R=T.Radius*1.73;
            const double D=FMath::Abs(Y-T.Foot.Y-T.Height*.14);
            if (D>=R) continue;
            const double X0=T.Foot.X-T.Height*.19;
            const int32 A=FMath::Max(0,FMath::FloorToInt((Expand(X0-R,DivideX,Inverse)-West)*W/Width));
            const int32 B=FMath::Min(W,FMath::CeilToInt((Expand(X0+R,DivideX,Inverse)-West)*W/Width));
            for (int32 I=A;I<B;++I)
            {
                const double X=Expand(West+(I+.5)*Width/W,DivideX,Stretch);
                const float Falloff=(FMath::Square(X-X0)+D*D)/(R*R);
                Shade[I]*=.48f+.52f*FMath::SmoothStep(.14f,1.f,Falloff);
            }
        }
        for (int32 I=0;I<W;++I)
        {
            const float X=Expand(West+(I+.5f)*Width/W,DivideX,Stretch);
            const float Moss=Field(X*.42f,Y*.48f,4),Grain=Noise(8.1f*X,8.1f*Y);
            const float Lane=LaneX(X,Lanes);
            const float Along=LaneY(X,Y,Lanes);
            const float Dirt=1.f-FMath::SmoothStep(-.78f,1.36f,float(Trail(Lane,Along))+Moss+Grain*.13f);
            const float Rut=FMath::Abs(Lane+16.f)-.97f;
            const float Tracks=FMath::Exp(-23.f*Rut*Rut)*FMath::SmoothStep(-82.f,-80.f,Along);
            const float Sun=FMath::Clamp(Shade[I]+Moss*.39f,.27f,1.2f);
            const float Band=Y+(Lanes==FleetLanes ? 32.f*FMath::SmoothStep(18.f,24.f,-X) : 0.f);
            const float Copper=FMath::Max(0.f,1.f-FMath::Abs(Band+60.f)*.074f);
            const Ink Needles=FMath::Lerp(Ink(.026f,.065f,.039f),Ink(.226f,.284f,.071f)+
                Ink(.195f,-.074f,-.026f)*Copper,.49f+.61f*Moss);
            const Ink Loam=Ink(.28f,.141f,.064f)*(1.f-.52f*Tracks+.18f*Moss);
            Ink Tone=FMath::Lerp(Needles,Loam,Dirt)*(Sun*(.89f+.26f*Grain));
            Tone+=Ink(.015f,.03f,.043f)*(1.f-Sun);
            // A warm strand separates the dark understory from the blue water.
            const float Beach=(1.f-FMath::SmoothStep(.08f,.21f,Margin(X,Y,Stretch)+.05f*Moss))*
                FMath::SmoothStep(27.f,50.f,-Y);
            Tone=FMath::Lerp(Tone,Ink(.54f,.35f,.21f)*(.92f+.25f*Moss+.18f*Grain),Beach);
            const FColor C=Tone.ToFColor(true);
            const int32 K=4*(J*W+I);
            Pixels[K]=C.B; Pixels[K+1]=C.G; Pixels[K+2]=C.R; Pixels[K+3]=255;
        }
    });
    Mesh.SetMaterial(0,Finish(Surface,Pixels,W,H,false));
    return Dry;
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

    // Faceted crowns break up the spires of the firs. A broad collar of
    // copper leaves marks the middle cutting ground on both trips past it.
    void Crown(FVector Centre,double R,double H,Ink Color,int32 Sides)
    {
        const double Twist=Pick(0.,6.28);
        const FVector Top=Centre+FVector(0.,0.,H),Bottom=Centre-FVector(0.,0.,H*.7);
        for (int32 I=0;I<Sides;++I)
        {
            const double A=Twist+I*UE_DOUBLE_TWO_PI/Sides;
            const FVector U=Centre+Axis(A)*R,V=Centre+Axis(A+UE_DOUBLE_TWO_PI/Sides)*R;
            const FVector Shoulder=FMath::Lerp((U+V)*.5,Top,.41)+(U+V-Centre*2.)*.17;
            const Ink C=Color*(.72f+.24f*FMath::Cos(A+.58)+Pick(-.14,.12));
            Facet(Top,U,Shoulder,C*1.16f);
            Facet(Top,Shoulder,V,C);
            Facet(U,V,Shoulder,C*.78f);
            Facet(Bottom,V,U,C*.44f);
        }
    }

    void Tree(const FTree& T,bool Outer=false,int32 Kind=0)
    {
        // Match the cut tree's bark, shadow and sunlit crown on the outer slopes.
        static const Ink Bark[]={Ink(.235f,.092f,.043f),Ink(.44f,.134f,.032f),Ink(.416f,.042f,.025f),
            Ink(.60f,.70f,.75f),Ink(.10f,.03f,.19f)};
        static const Ink Shade[]={Ink::Black,Ink(.018f,.25f,.165f),Ink(.03f,.16f,.057f),
            Ink(.10f,.34f,.42f),Ink(.16f,.044f,.35f)};
        static const Ink Sunlit[]={Ink::Black,Ink(.13f,.57f,.29f),Ink(.295f,.45f,.072f),
            Ink(.50f,.89f,.90f),Ink(.66f,.36f,.93f)};
        const double H=T.Height,R=T.Radius;
        const FVector Base=T.Foot-FVector(0.,0.,.45),Up(0.,0.,H);
        const FVector Lean=Axis(Pick(0.,6.28))*Pick(.05,.085)*H;
        const double Thick=H*Pick(.015,.028);
        const double Twist=Pick(0.,6.28);
        const bool Near=FMath::Abs(Base.X+13.)<23. && Base.Y>-100.;
        const bool Far=Outer || FMath::Abs(Base.X+20.)>50. || Base.Y<-119.;
        const int32 Sides=Near ? 8 : Outer ? 4 : 5;
        const double Copper=FMath::Max(0.,1.-FMath::Abs(Base.Y+60.)*.073);
        const bool Birch=!Kind && Seed.FRand()<.09+.5*Copper;
        const auto Centre=[&](double V){ return Base+Up*V+Lean*V; };
        for (int32 I=0;I<Sides;++I)
        {
            const double A=Twist+I*UE_DOUBLE_TWO_PI/Sides;
            const FVector U=Axis(A)*Thick,V=Axis(A+UE_DOUBLE_TWO_PI/Sides)*Thick;
            const double Light=.70+.35*FMath::Cos(A+.64);
            const Ink Grain=(Birch ? Ink(.38f,.25f,.155f) : Bark[Kind])*(Light*Pick(.6,1.16));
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

        if (Birch)
        {
            const Ink Leaves=FMath::Lerp(Ink(.72f,.135f,.035f),Ink(.83f,.514f,.067f),Seed.FRand());
            Crown(Centre(.75),R,H*.29,Leaves,Near ? 8 : 6);
            if (!Far)
                for (int32 I=0;I<4;++I)
                    Crown(Centre(.51+I*.071)+Axis(Twist+I*2.39)*(.58*R),
                        R*.61,H*.173,Leaves*float(.58+.11*I),5);
            return;
        }
        const Ink Needles=Seed.FRand()<.08f ? Ink(.57f,.25f,.042f) :
            FMath::Lerp(Ink(.018f,.16f,.151f),Ink(.111f,.31f,.114f),Seed.FRand());
        const int32 Layers=Near ? 6 : Outer ? 3 : Far ? 4 : 5;
        const double Skirt=Pick(.18,.39);
        for (int32 J=0;J<Layers;++J)
        {
            const double U=double(J)/(Layers-1);
            const double V=FMath::Lerp(Skirt,.865,U);
            const double Span=R*(1.-.69*U)*Pick(.86,1.12);
            const FVector Tip=Centre(FMath::Min(1.,V+(Outer ? .36 : .22))),Knot=Centre(V+.046);
            const int32 Wings=Near ? 9 : Outer ? 5 : Far ? 6 : 7;
            const double Spin=Twist+J*2.39;
            for (int32 I=0;I<Wings;++I)
            {
                const double A=Spin+UE_DOUBLE_TWO_PI*I/Wings;
                const FVector Out=Axis(A),Side=Axis(A+UE_DOUBLE_HALF_PI);
                if (Far)
                {
                    // A closed skirt resolves the far silhouettes without
                    // drawing thousands of individual boughs at the horizon.
                    const FVector P1=Centre(V)+Out*Span;
                    const FVector P2=Centre(V)+Axis(A+UE_DOUBLE_TWO_PI/Wings)*Span;
                    const Ink Color=Kind ? FMath::Lerp(Shade[Kind],Sunlit[Kind],float(.22+.67*U)) : Needles;
                    const Ink C=Color*(.61+.27*U+.31*FMath::Cos(A+.68))+Ink(.01f,.035f,.046f);
                    Facet(Tip,P1,P2,C);
                    Facet(Knot,P2,P1,C*.42f);
                    continue;
                }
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

    void Understory(int32 Lanes)
    {
        const bool Fleet=Lanes==FleetLanes;
        for (int32 I=0;I<(Fleet ? 8100 : 5300);++I)
        {
            const double X=Pick(Fleet ? -46. : -35.,4.),Y=Pick(Fleet ? -128. : -96.,-17.);
            const double Along=LaneY(X,Y,Lanes);
            if (Margin(X,Y)<.18 || Trail(LaneX(X,Lanes),Along)<Pick(-.31,1.07)) continue;
            if (Lanes>1 && Y>-32.) continue;
            if (Fleet && X<-19. && Y>-67.) continue;
            const FVector At(X,Y,Height(X,Y,1.,Lanes)-.07);
            const bool Rust=Seed.FRand()<(FMath::Abs(Along+60.)<9. ? .34f : .06f);
            const double H=Pick(.25,.92);
            const Ink Green=Rust ? Ink(.68f,.21f,.046f) :
                Y<-70. ? Ink(.14f,.39f,.215f) : Ink(.18f,.36f,.095f);
            for (int32 J=0;J<5;++J)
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
    const auto& Site=Yard.Battle.World;
    const int32 Kind=Yard.Battle.ForestKind();
    const int32 Band=Yard.Battle.bForestSurvey ? Site.Danger : 1;
    const auto& Landing=Yard.Battle.Landing;
    const int32 Lanes=Landing.Fleet() ? FleetLanes : Landing.Harvesters;
    const FIntVector4 Address(Site.Galaxy,Site.System,Site.Planet,Band+8*(Lanes-1));
    if (ForestTerrain && Address==ForestAddress) return;
    const double Scale=AquilaWood::Area(Band);
    // One half of each axis stays fixed. The mean span along each axis
    // becomes sqrt(area), so doubling area doesn't quadruple the footprint.
    const double Stretch=2.*FMath::Sqrt(Scale)-1.;
    auto* Base=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
    if (ForestTerrain)
    {
        ForestTerrain->UnregisterComponent();
        ForestTerrain->ClearAllMeshSections();
    }
    else
    {
        ForestTerrain=NewObject<UProceduralMeshComponent>(this);
        ForestTerrain->SetupAttachment(RootComponent);
        ForestTerrain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        ForestTerrain->SetGenerateOverlapEvents(false);
        ForestTerrain->SetCanEverAffectNavigation(false);
        ForestTerrain->SetCastShadow(false);
    }

    // Reserve the route, both camera booms and the fall of each pine.
    // Use a constant seed so reloading never moves a standing tree.
    FStand Stand;
    TArray<FTree> Grove;
    auto Plant=[&](double X,double Y,double H,double R)
    {
        if (Lanes>1)
        {
            const double Buffer=R*1.3+H*.065;
            if (Y+Buffer>-34. && X+Buffer>-69. && X-Buffer<9.) return;
            if (Lanes==FleetLanes)
            {
                if (Y+Buffer>-68. && X-Buffer<2. && X+Buffer>-77.) return;
                if (Y+Buffer>-126. && X+Buffer>-41. && X-Buffer<1.) return;
                // Keep large trees on the west headland out of the descent path.
                if (Y+Buffer>-65. && X<-70. && H+12.>(-X-66.)*.44) return;
            }
            else if (Y+Buffer>-94. && X+Buffer>-25. && X-Buffer<8.*Lanes-16.) return;
        }
        const FVector Foot(X,Y,AquilaForest::Height(X,Y,Stretch,Lanes));
        if (Grove.ContainsByPredicate([&](const FTree& T)
            {return FVector::DistSquared2D(T.Foot,Foot)<FMath::Square((R+T.Radius)*.96);})) return;
        Grove.Add({Foot,H,R});
    };
    for (int32 I=0;I<5100;++I)
    {
        const double X=Stand.Pick(West,West+Width),Y=Stand.Pick(South,-22.);
        if (Margin(X,Y)<.21) continue;
        const double H=Stand.Pick(7.,16.4)+FMath::SmoothStep(39.,116.,-Y)*9.;
        const double R=H*Stand.Pick(.126,.215);
        const double Reach=R*1.3+H*.065;
        if (Y+Reach>-93. && FMath::Abs(X+16.)<5.+Reach) continue;
        if (CutDistance(Y)<9.+Reach && X+Reach>-23. && X-Reach<2.) continue;
        Plant(X,Y,H,R);
    }
    // A second stream keeps the original clearing and understory stable.
    // Only the land beyond the old treeline gets a new stand, seeded per site.
    const int32 Inner=Grove.Num();
    FRandomStream Outer{int32(GetTypeHash(Address))};
    const int32 Trials=FMath::RoundToInt((Scale-1.)*6200.);
    const double Left=Expand(West,DivideX,Stretch),Bottom=Expand(South,DivideY,Stretch);
    for (int32 I=0;I<Trials;++I)
    {
        const double X=FMath::Lerp(Left,West+Width,double(Outer.FRand()));
        const double Y=FMath::Lerp(Bottom,-29.,double(Outer.FRand()));
        if ((X>-51. && Y>-108.) || Margin(X,Y)>=.21 || Margin(X,Y,Stretch)<.19) continue;
        const double H=Outer.FRandRange(9.f,19.f)+FMath::SmoothStep(68.,175.,-Y)*6.;
        Plant(X,Y,H,H*Outer.FRandRange(.114f,.198f));
    }
    const double Dry=AquilaForest::Floor(*ForestTerrain,UMaterialInstanceDynamic::Create(Base,this),Grove,Stretch,Lanes);
    for (int32 I=0;I<Inner;++I) Stand.Tree(Grove[I]);
    Stand.Understory(Lanes);
    for (int32 I=Inner;I<Grove.Num();++I)
        Stand.Tree(Grove[I],true,Outer.FRand()<.36f ? Kind : 0);
    Stand.Build(*ForestTerrain,UMaterialInstanceDynamic::Create(Base,this));
    ForestTerrain->RegisterComponent();
    ForestAddress=Address;
    UE_LOG(LogTemp,Display,TEXT("Forest terrain | danger %d | kind %d | trees %d | dry %.2f m2"),
        Site.Danger,Kind,Grove.Num(),Dry);
}
