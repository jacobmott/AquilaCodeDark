#include "AquilaSkyNoise.h"
#include "AquilaOrbitStage.h"
#include "AquilaAtlasData.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace AquilaHighOrbit
{
    // Sky directions intercept a sphere, including the rapid foreshortening
    // near its tangent. Store angular radiance once, independent of the viewport.
    constexpr int32 Width=4096,Height=1024;
    constexpr double Extra=.066;
    using AquilaSkyNoise::Field;
    using AquilaSkyNoise::Noise;
    using AquilaSkyNoise::Grid;
    static UTexture2D* MakeOrbit()
    {
        TArray64<uint8> Pixels;
        Pixels.SetNumUninitialized(Width*Height*4);
        const double Range=1.+AquilaDockArt::Altitude/AquilaDockArt::Radius;
        const double Silhouette=FMath::Asin(1./Range);
        ParallelFor(Height,[&](int32 J)
        {
            const double Angle=(J+.5)*(Silhouette+Extra)/Height;
            const float Gap=float(Silhouette-Angle);
            const double Side=FMath::Sin(Angle);
            const double Ray=Range*FMath::Cos(Angle)-FMath::Sqrt(FMath::Max(0.,1.-Range*Range*Side*Side));
            const float Disc=float(Side*Ray);
            const float Thin=FMath::Exp(-FMath::Abs(Gap)*132.f);
            const float AirDepth=FMath::Exp(-FMath::Abs(Gap)*(Gap>0.f ? 15.f : 65.f));
            for (int32 I=0;I<Width;++I)
            {
                const float Azimuth=(I+.5f)*UE_TWO_PI/Width;
                const float C=FMath::Cos(Azimuth), S=FMath::Sin(Azimuth);
                const float X=Disc*C,Y=Disc*S;
                const float Day=FMath::SmoothStep(-.15f,.13f,.074f-Y+.22f*X);
                FLinearColor Ink(.002f,.005f,.014f);
                if (Gap>=0.f)
                {
                    const float Warp=Field(14*X,14*Y,4);
                    const float Ridge=Field(22*X+Warp,22*Y+3.f,8);
                    const float Land=FMath::SmoothStep(.048f,.115f,Ridge);
                    const float Shoal=FMath::Exp(-28.f*FMath::Abs(Ridge-.06f));
                    const FLinearColor Sea(.006f,.044f+.12f*Shoal,.128f+.11f*Shoal);
                    const FLinearColor Rock(.068f+.081f*Ridge,.116f+.069f*Warp,.119f+.047f*Ridge);
                    // Shear the fine vapour field around large storm centres.
                    const float A=.0131f/(.003f+FMath::Square(X-.173f)+FMath::Square(Y+.057f));
                    const float U=FMath::Cos(A)*(X-.173f)-FMath::Sin(A)*(Y+.057f);
                    const float V=FMath::Sin(A)*(X-.173f)+FMath::Cos(A)*(Y+.057f);
                    const float Cloud=Field(U*37.f+Warp*2.f,V*79.f+Warp*3.6f,7);
                    const float Vapour=FMath::SmoothStep(-.07f,.49f,Cloud+.23f*Warp);
                    const float Strand=FMath::Abs(Field(U*132.f,V*255.f+Cloud*2.f,4));
                    const float Light=FMath::Clamp(.5f+.32f*C-.27f*S,.1f,1.f);
                    const FLinearColor Foam=FLinearColor(.74f,.85f,.98f)*(.44f+.59f*Strand+.4f*Cloud);
                    Ink+=FMath::Lerp(FMath::Lerp(Sea,Rock,Land),Foam,Vapour*.93f)*((.05f+.92f*Day)*Light);
                    const float Night=FMath::Max(0.f,Grid(I,J)-.81f)*5.2f;
                    Ink+=FLinearColor(1.f,.42f,.087f)*(Night*Land*(1.f-Day)*(1.f-Vapour)*
                        FMath::SmoothStep(.19f,.48f,Field(X*173.f,Y*182.f,3)));
                }
                const float Sun=.26f+.74f*Day;
                Ink+=FLinearColor(.016f,.15f,.53f)*(AirDepth*Sun);
                Ink+=FLinearColor(.42f,.72f,1.f)*(Thin*Sun);
                Ink.A=Gap>=0.f ? 1.f : FMath::Clamp(1.f+Gap/float(Extra),0.f,1.f);
                const FColor Pixel=Ink.ToFColor(true);
                const int32 At=(I+J*Width)*4;
                Pixels[At]=Pixel.B;
                Pixels[At+1]=Pixel.G;
                Pixels[At+2]=Pixel.R;
                Pixels[At+3]=Pixel.A;
            }
        });
        auto* Map=UTexture2D::CreateTransient(Width,Height,PF_B8G8R8A8,NAME_None,Pixels);
        Map->SRGB=true;
        Map->AddressY=TA_Clamp;
        Map->Filter=TF_Bilinear;
        Map->UpdateResource();
        return Map;
    }
}

void AAquilaOrbitStage::DrawHorizon(const FVector& Eye,const FAquilaAtlasWorld& World)
{
    using namespace AquilaHighOrbit;
    Planet->SetVisibility(false);
    Air->SetVisibility(false);
    Weather->SetVisibility(false);
    const double Nominal=AquilaDockArt::Limb(AquilaDockArt::Radius+AquilaDockArt::Altitude);
    if (!Horizon)
    {
        Horizon=NewObject<UProceduralMeshComponent>(this);
        Horizon->SetupAttachment(RootComponent);
        Horizon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Horizon->SetGenerateOverlapEvents(false);
        Horizon->SetCanEverAffectNavigation(false);
        Horizon->SetCastShadow(false);
        Horizon->SetTranslucentSortPriority(-9);
        Horizon->RegisterComponent();
        TArray<FVector> P,Normals;
        TArray<FVector2D> UV;
        TArray<int32> Faces;
        constexpr int32 Columns=256,Rows=48;
        // A truncated spherical sky cap, with its polar pole at local +Z.
        // Only its depth is compressed. Nothing is attached to the camera's rotation.
        for (int32 J=0;J<=Rows;++J)
        {
            const double Angle=(Nominal+Extra)*J/Rows;
            for (int32 I=0;I<=Columns;++I)
            {
                const double A=UE_TWO_PI*I/Columns;
                const FVector N(FMath::Sin(Angle)*FMath::Cos(A),FMath::Sin(Angle)*FMath::Sin(A),FMath::Cos(Angle));
                const int32 K=P.Add(N*24000.);
                Normals.Add(-N);
                UV.Add({double(I)/Columns,double(J)/Rows});
                if (!I || !J) continue;
                const int32 B=K-Columns-1;
                Faces.Append({B-1,K-1,K});
                if (J>1) Faces.Append({B-1,K,B});
            }
        }
        Horizon->CreateMeshSection(0,P,Faces,Normals,UV,{},{},false);
        auto* Glass=LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"));
        Stratosphere=UMaterialInstanceDynamic::Create(Glass,this);
        Stratosphere->SetTextureParameterValue(TEXT("SlateUI"),MakeOrbit());
        Stratosphere->SetScalarParameterValue(TEXT("OpacityFromTexture"),1.f);
        Horizon->SetMaterial(0,Stratosphere);
    }
    const FVector ToPlanet=AquilaDockArt::Centre()-Eye;
    const double Limb=AquilaDockArt::Limb(ToPlanet.Size());
    const double Spread=FMath::Tan(Limb)/FMath::Tan(Nominal);
    const FQuat Basis=FRotationMatrix::MakeFromZX(ToPlanet,FVector::ForwardVector).ToQuat();
    const double Longitude=FMath::DegreesToRadians(double((World.Planet-1)*53+World.Galaxy%7*4));
    Horizon->SetRelativeTransform(FTransform(Basis*FQuat(FVector::UpVector,Longitude),Eye,FVector(Spread,Spread,1.)));
    const auto Tint=World.Surface.GetClamped();
    Stratosphere->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor(.71f+.35f*Tint.R,.76f+.36f*Tint.G,.9f+.3f*Tint.B,1.f));
    Horizon->SetVisibility(true);
}
