#include "AquilaAtlas.h"
#include "AquilaSkyNoise.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace AquilaShore
{
using AquilaSkyNoise::Field;
using AquilaSkyNoise::Noise;
using Ink=FLinearColor;
constexpr float Arc=1.83f;

static Ink Dusk(float Az,float Height)
{
    const float X=FMath::Cos(Az),Y=FMath::Sin(Az);
    const float H=FMath::Max(0.f,Height);
    Ink C=Ink(.007f,.022f,.072f)+Ink(.06f,.28f,.36f)*FMath::Exp(-4.f*H)
            +Ink(.72f,.34f,.13f)*FMath::Exp(-13.f*H);
    const float Halo=FMath::Sqrt(FMath::Square(X-.8f)+FMath::Square(Y+.6f)+FMath::Square(H-.165f));
    C+=Ink(1.f,.53f,.19f)*(FMath::Exp(-Halo*5.f)+2.f*FMath::Exp(-Halo*24.f)+(Halo<.036f ? 2.f : 0.f));
    // Pale banded primary, behind the upper cloud deck.
    const float U=(Y*.887f-X*.462f)*5.f,V=(H-.32f)*5.f;
    const float Disc=U*U+V*V;
    if (X>0.f && Disc<1.f)
    {
        const float Z=FMath::Sqrt(1.f-Disc),B=V+.36f*U-.22f*Z;
        const float Bands=.7f+.26f*Noise(1.f,B*19.f)+.07f*FMath::Sin(B*153.f);
        C+=Ink(.48f,.68f,.74f)*((FMath::Max(0.f,.26f*Z-.87f*U-.38f*V)*Bands+.28f*FMath::Exp(-6.f*Z)));
    }
    const float R=FMath::Sqrt(U*U+FMath::Square((V+.36f*U)*5.f));
    if (X>0.f && (Disc>1.f || V+.36f*U<0.f) && R>1.29f && R<2.04f)
        C+=Ink(.6f,.5f,.31f)*(.37f+.32f*Noise(R*38.f,0.f));
    const float Mist=Field(X*5.f+H*11.f,Y*8.f+H*28.f,5);
    C+=Ink(.46f,.39f,.33f)*(FMath::Max(0.f,Mist-.12f)*FMath::Exp(-H*3.8f));
    const float Ridge=.06f+.06f*Field(X*9.f,Y*9.f,6);
    if (Height<Ridge) C=Ink(.24f,.31f,.34f)+Ink(.13f,.08f,.06f)*Mist;
    if (Height<.45f*Ridge+Noise(X*23.f,Y*23.f)*.02f) C=Ink(.075f,.155f,.20f)+Ink(.06f,.065f,.08f)*Mist;
    if (Height<0.f) C=Ink(.034f,.222f,.256f);
    return C;
}

static Ink Beach(float X,float Y,bool Inlet)
{
    const float Rock=Field(X*.056f,Y*.056f,5),Grain=Noise(X*2.6f,Y*2.6f);
    const float Main=FMath::Min(116.f-FMath::Abs(X-34.f),39.f-FMath::Abs(Y));
    const float Town=FMath::Min(53.f-FMath::Abs(X-112.f),107.f-FMath::Abs(Y));
    float D=FMath::Max(Main,Town)+Rock*14.f+Grain*.64f;
    if (Inlet)
    {
        const float Channel=FMath::Max(FMath::Abs(X-55.f)-21.f,Y+14.f);
        D=FMath::Min(D,Channel+Rock*2.f);
        for (float Centre:{29.f,109.f})
        {
            const float Radius=FMath::Sqrt(FMath::Square(X-Centre)+FMath::Square((Y+176.f)*1.1f));
            D=FMath::Max(D,27.f-Radius+Rock*6.f+Grain*.55f);
        }
    }
    if (D<0.f)
    {
        const float Waves=Field(X*.17f,Y*.65f,4);
        return Ink(.034f,.222f,.256f)+Ink(.32f,.56f,.52f)*((.54f+.34f*FMath::Sin(D*2.f+4.f*Waves))*FMath::Exp(D*.14f))
               +Ink(.44f,.48f,.52f)*(FMath::Max(0.f,Waves-.33f)*FMath::Exp(D*.034f));
    }
    const float Salt=FMath::Abs(FMath::Sin(8.f*Rock+.19f*Y));
    const float Tracks=FMath::Abs(Y)-2.8f;
    const float Road=1.f-FMath::SmoothStep(8.f,16.f,FMath::Abs(Y));
    const float Shade=1.f-.62f*FMath::SmoothStep(77.f,110.f,X)
        -.28f*FMath::Exp(-.008f*((X-8.f)*(X-8.f)+(Y+23.f)*(Y+23.f)));
    Ink C=Ink(.271f,.128f,.083f)*(.8f+.53f*Rock+.15f*Grain)
            +Ink(.35f,.32f,.29f)*(FMath::Square(Salt)*.21f+FMath::Exp(-.17f*D)*.9f);
    return FMath::Lerp(C,Ink(.122f,.093f,.085f)*(.95f+.44f*Rock+.21f*Grain
        -.22f*FMath::Exp(-.8f*Tracks*Tracks)),Road)*Shade;
}

// Blue light penetrates the trench. Keep the wavering shafts continuous across the seam of the dome.
static Ink Trench(bool Dome,float U,float V)
{
    if (Dome)
    {
        const float A=U*UE_TWO_PI,H=FMath::Cos(V*Arc);
        const float X=FMath::Cos(A),Y=FMath::Sin(A);
        const float Beam=.35f+.65f*FMath::Max(0.f,X*.7f-Y*.7f);
        const float Rays=Field(X*14.f+H*1.8f,Y*14.f,4);
        const float Light=FMath::SmoothStep(-.18f,1.f,H);
        const float Surface=Field(X*(1.f-H)*53.f,Y*(1.f-H)*78.f,5);
        const float Glint=FMath::SmoothStep(.4f,.98f,H);
        Ink C=Ink(.002f,.016f,.057f)+Ink(.008f,.35f,.45f)*
            (Light*(.61f+(1.f-Glint)*Rays*Beam));
        C+=Ink(.27f,.74f,.78f)*(Glint*FMath::Max(0.f,.45f+Surface));
        const float Ridge=.012f+Field(X*5.f,Y*5.f,5)*.12f;
        return H<Ridge ? Ink(.003f,.026f,.064f) : C;
    }
    const float X=U*480.f-289.f,Y=V*480.f-45.f;
    const float R=FMath::Sqrt(X*X+Y*Y);
    const float Fade=1.f-FMath::SmoothStep(14.f,91.f,R);
    const float Reef=Field(X*.23f,Y*.23f,4);
    const float Ridge=FMath::Abs(FMath::Sin(X*.39f+Reef*4.f)+FMath::Sin(Y*.62f-Reef*6.f));
    return Ink(.003f,.022f,.059f)+Ink(.019f,.24f,.31f)*(Fade*(.52f+.4f*Reef+.65f*FMath::Exp(-8.f*Ridge)));
}

static UTexture2D* Raster(bool Dome,bool Inlet=false,bool Depth=false)
{
    const int32 W=Depth ? 1536 : Dome ? 3072 : 1792,H=Dome ? (Depth ? 512 : 896) : W;
    TArray64<uint8> Pixels;
    Pixels.SetNumUninitialized(W*H*4);
    ParallelFor(H,[&](int32 J)
    {
        const float V=(J+.5f)/H;
        for (int32 I=0;I<W;++I)
        {
            const float U=(I+.5f)/W;
            const Ink C=Depth ? Trench(Dome,U,V) :
                Dome ? Dusk(U*UE_TWO_PI,UE_HALF_PI-V*Arc) : Beach(U*480.f-220.f,V*480.f-240.f,Inlet);
            const FColor Texel=C.ToFColor(true);
            const int32 K=(J*W+I)*4;
            Pixels[K]=Texel.B; Pixels[K+1]=Texel.G; Pixels[K+2]=Texel.R; Pixels[K+3]=255;
        }
    });
    auto* Map=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Pixels);
    Map->SRGB=true;
    Map->AddressY=TA_Clamp;
    Map->Filter=TF_Bilinear;
    Map->UpdateResource();
    return Map;
}
}

void AAquilaAtlas::BuildCoast()
{
    using namespace AquilaShore;
    const auto Make=[this](bool Dome)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(this);
        Part->SetupAttachment(RootComponent);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetTranslucentSortPriority(Dome ? -10 : -7);
        Part->RegisterComponent();
        TArray<FVector> P,Normals;
        TArray<FVector2D> UV;
        TArray<int32> Faces;
        const int32 Columns=Dome ? 256 : 3,Rows=Dome ? 64 : 3;
        const double Span[]={-2200.,-240.,240.,2200.};
        for (int32 J=0;J<=Rows;++J)
        for (int32 I=0;I<=Columns;++I)
        {
            const double U=double(I)/Columns,V=double(J)/Rows;
            const int32 K=P.Num();
            if (Dome)
            {
                const double A=UE_DOUBLE_TWO_PI*U,B=V*Arc;
                const FVector N(FMath::Sin(B)*FMath::Cos(A),FMath::Sin(B)*FMath::Sin(A),FMath::Cos(B));
                P.Add(N*3000.);
                Normals.Add(-N);
                UV.Add({U,V});
            }
            else
            {
                P.Add({20.+Span[I],Span[J],0.});
                Normals.Add(FVector::UpVector);
                UV.Add({I<2 ? .0003 : .9997,J<2 ? .0003 : .9997});
            }
            if (!I || !J) continue;
            const int32 B=K-Columns-1;
            Faces.Append({B-1,K-1,K});
            if (J>1 || !Dome) Faces.Append({B-1,K,B});
        }
        Part->CreateMeshSection(0,P,Faces,Normals,UV,{},{},false);
        auto* Surface=UMaterialInstanceDynamic::Create(Projector,this);
        Surface->SetScalarParameterValue(TEXT("OpacityFromTexture"),1.f);
        Surface->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor::White);
        Part->SetMaterial(0,Surface);
        return Part;
    };
    if (!Sky) Sky=Make(true);
    if (!Coast) Coast=Make(false);
    bInlet=bVisiting;
    bDepthScene=BelowWater();
    auto& DomeTexture=bDepthScene ? WaterTexture : DuskTexture;
    if (!DomeTexture) DomeTexture=Raster(true,false,bDepthScene);
    CastChecked<UMaterialInstanceDynamic>(Sky->GetMaterial(0))->SetTextureParameterValue(TEXT("SlateUI"),DomeTexture);
    Coast->SetRelativeLocation({0.,0.,bDepthScene ? -32. : 0.});
    auto& Texture=bDepthScene ? SandTexture : bInlet ? InletTexture : BeachTexture;
    if (!Texture) Texture=Raster(false,bInlet,bDepthScene);
    CastChecked<UMaterialInstanceDynamic>(Coast->GetMaterial(0))->SetTextureParameterValue(TEXT("SlateUI"),Texture);
}
