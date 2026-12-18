#include "AquilaTreasureRoom.h"
#include "AquilaGameMode.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace AquilaProjection
{
// Unlit surface masks, shared by all controls and all six display mounts in this visit.
enum Pattern { Screen, Soft, Dial, Sun };
UTexture2D* PatternMap(Pattern Style)
{
    constexpr int Side=512;
    TArray64<uint8> Pixels;
    Pixels.SetNumUninitialized(Side*Side*4);
    auto Unit=[](double V){ return FMath::Clamp(V,0.,1.); };
    for (int Y=0;Y<Side;++Y)
    for (int X=0;X<Side;++X)
    {
        const double U=(2.*X+1.)/Side-1., V=(2.*Y+1.)/Side-1.;
        const double W=FMath::Abs(U),H=FMath::Abs(V);
        const double R=FMath::Sqrt(U*U+V*V);
        const double Angle=FMath::Atan2(V,U);
        double A=0.,Intensity=1.;
        if (Style==Screen)
        {
            const double Edge=FMath::Min3(1.-W,1.-H,(1.88-W-H)*.71);
            // Subtle luminous grid and clipped corners. Keep the background legible through the projection.
            const double Raster=Y%8==0 ? .11 : .0;
            const double Grid=X%64==0 || Y%64==0 ? .06 : .0;
            Intensity=Unit(.38+.23*W*W+.19*H*H+Raster+Grid);
            A=Edge<0 ? 0. : Edge<.011 ? 1. : .72+Grid+Raster;
        }
        if (Style==Soft) A=FMath::Pow(Unit(1.-R*R),4.);
        if (Style==Dial)
        {
            const double Marks=FMath::Cos(Angle*48.)>.63 && R>.845 && R<.898 ? .7 : 0.;
            const double Inner=FMath::Abs(R-.742)<.009 ? .42 : .0;
            const double Outer=FMath::Abs(R-.925)<.014 && FMath::Cos(Angle*6.)>-.72 ? .9 : 0.;
            A=Unit(Marks+Inner+Outer+.25*FMath::Exp(-21.*FMath::Abs(R-.77))+.16*Unit(1.-R));
        }
        if (Style==Sun)
        {
            const double Beams=FMath::Pow(Unit(.5+.5*FMath::Cos(Angle*19.+2.3*FMath::Sin(Angle*7.))),12.);
            const double Haze=FMath::Pow(Unit(1.-R),3.1);
            A=Unit(.5*Haze+.8*Beams*FMath::Square(Unit(1.-R))+.17*Unit(1.-R*6.));
        }
        const int Offset=4*(Y*Side+X);
        Pixels[Offset]=Pixels[Offset+1]=Pixels[Offset+2]=uint8(Intensity*255.);
        Pixels[Offset+3]=uint8(A*255.);
    }
    auto* Map=UTexture2D::CreateTransient(Side,Side,PF_B8G8R8A8,NAME_None,Pixels);
    Map->SRGB=false;
    Map->AddressX=TA_Clamp;
    Map->AddressY=TA_Clamp;
    Map->Filter=TF_Bilinear;
    Map->UpdateResource();
    return Map;
}
}

UMaterialInstanceDynamic* AAquilaTreasureRoom::PaintLight(UTexture2D* Pattern,FLinearColor Color)
{
    auto* M=UMaterialInstanceDynamic::Create(Projector,this);
    M->SetTextureParameterValue(TEXT("SlateUI"),Pattern);
    M->SetVectorParameterValue(TEXT("TintColorAndOpacity"),Color);
    M->SetScalarParameterValue(TEXT("OpacityFromTexture"),1.f);
    return M;
}

UProceduralMeshComponent* AAquilaTreasureRoom::Project(USceneComponent* Parent,UMaterialInterface* Finish,
    FTransform Frame,double Width,double Height,int32 Layer)
{
    auto* Face=NewObject<UProceduralMeshComponent>(this);
    Face->SetupAttachment(Parent);
    Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Face->SetCastShadow(false);
    Face->SetGenerateOverlapEvents(false);
    Face->SetCanEverAffectNavigation(false);
    Face->SetTranslucentSortPriority(Layer);
    Face->SetRelativeLocationAndRotation(Frame.GetLocation()*100.,Frame.GetRotation());
    const double W=Width*50., H=Height*50.;
    TArray<FVector> V={{0,W,H},{0,-W,H},{0,-W,-H},{0,W,-H}};
    TArray<FVector> N;
    N.Init(FVector(1,0,0),4);
    TArray<FColor> C;
    C.Init(FColor::White,4);
    Face->CreateMeshSection(0,V,{0,2,1,0,3,2},N,{{0,0},{1,0},{1,1},{0,1}},C,{},false);
    Face->SetMaterial(0,Finish);
    Face->RegisterComponent();
    return Face;
}

void AAquilaTreasureRoom::BuildLight()
{
    using namespace AquilaProjection;
    Glass=PatternMap(Screen);
    Mist=PatternMap(Soft);
    Shaft=PatternMap(Sun);
    Halo=PatternMap(Dial);
    Rays=PaintLight(Shaft,FLinearColor::White);
    Flare=PaintLight(Halo,FLinearColor::White);
    Wave=Project(RootComponent,Flare,FTransform(FRotator(90,0,0),FVector(0.,0.,1.39)),1.,1.,1);
    BeamFan=Project(RootComponent,Rays,FTransform(FRotator(0,180,0),FVector(.32,0,1.53)),1.,1.,1);
    Sparks=NewObject<UInstancedStaticMeshComponent>(this);
    Sparks->SetupAttachment(RootComponent);
    Sparks->SetStaticMesh(Cube);
    Sparks->SetMaterial(0,Stripe);
    Sparks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sparks->SetCastShadow(false);
    Sparks->RegisterComponent();
    auto* Shade=PaintLight(Glass,{.004f,.021f,.043f,1.23f});
    for (int I=0;I<6;++I)
    {
        auto& P=Prizes[I];
        P.Mount=BridgeFrame(RootComponent,{0,0,0});
        P.Gem=BridgeFrame(P.Mount,{0,0,0});
        FLinearColor Color(Tint(I));
        Color*=2.3f;
        Color.A=.83f;
        P.Orbit=Project(P.Mount,PaintLight(Halo,Color),FTransform(FRotator(17,180,0),FVector(.18,0,.048)),1.28,1.28);
        Color.A=.34f;
        Project(P.Mount,PaintLight(Mist,Color),FTransform(FRotator(0,180,0),FVector(.2,0,0)),1.98,1.98,-1);
        P.Tag=Project(P.Mount,Shade,FTransform(FRotator(0,180,0),FVector(-.055,0,-.72)),1.425,.402,5);
        P.Name=Sign(TEXT(""),{-.07,0,-.625},.136,Tint(I),180,P.Mount);
        P.Count=Sign(TEXT(""),{-.07,0,-.801},.154,FColor(243,251,255),180,P.Mount);
        P.Mount->SetVisibility(false,true);
    }
    BeamFan->SetVisibility(false);
    Wave->SetVisibility(false);
}

void AAquilaTreasureRoom::PreparePrizes()
{
    // The transaction has already committed. No cosmetic random calls touch the cargo stream.
    const auto& Hold=Mode->Cargo;
    for (int I=0; I<=Tier; ++I)
    {
        auto& P=Prizes[I];
        if (P.Type!=Hold.LastType[I])
        {
            TArray<USceneComponent*> Old;
            P.Gem->GetChildrenComponents(false,Old);
            for (auto* Piece : Old) Piece->DestroyComponent();
            P.Type=Hold.LastType[I];
            Sculpt(P.Type,I,P.Gem);
        }
        P.Mount->SetVisibility(false,true);
        P.Name->SetText(FText::FromString(I==5 ? TEXT("LEGENDARY") : Hold.Grade(I)));
        P.Count->SetText(FText::FromString(FString::Printf(TEXT("+%d  %s"),Hold.LastAmount[I],Hold.Resource(P.Type))));
    }
    Elapsed=0.;
}

void AAquilaTreasureRoom::AnimateLight(float Seconds)
{
    const double Time=GetWorld()->GetTimeSeconds();
    for (int I=0; I<2; ++I)
        Sweep[I]->SetRelativeLocation({148.5,I ? 317. : -317.,77.+350.*FMath::Frac(Time*.195+.5*I)});
    const bool Open=Tier>=0 && Reveal>0.f;
    // Split the projection around the display. Keep dispatch hit tests in the moving panel's space.
    const float Previous=Spread;
    Spread=FMath::FInterpConstantTo(Spread,Open && !bStock ? 1.f : 0.f,Seconds,1.65f);
    if (Spread!=Previous)
        for (int I=0; I<2; ++I)
            Sides[I]->SetRelativeLocation(FVector(-245.,I ? 49. : -49.,0.)*FMath::SmoothStep(0.f,1.f,Spread));
    if (Open) Elapsed+=Seconds;
    // The main find is last. A staggered arc leaves it room to rise through the middle.
    for (int I=0;I<6;++I)
    {
        auto& P=Prizes[I];
        const bool Visible=Open && I<Shown;
        if (Visible!=P.Mount->IsVisible()) P.Mount->SetVisibility(Visible,true);
        if (!Visible) continue;
        const bool Hero=I==Tier;
        const double Age=FMath::Max(0.,Elapsed-2.6*(.28+I/8.5));
        const double U=FMath::SmoothStep(0.,Hero ? .55 : .47,Age);
        const double Pop=FMath::Sin(U*UE_DOUBLE_PI);
        const double Y=Hero ? 0. : .824*(I-(Tier-1)*.5);
        const double Bob=(Hero ? .044 : .027)*FMath::Sin(2.85*Age+I);
        const double Z=Hero ? (Tier==0 ? 2.51 : 2.88) : 1.557+.14*Y*Y;
        const FVector PrizePosition(Hero ? -.43 : -.81+.065*FMath::Square(Y),Y,Z+Bob);
        const FVector Pos=FMath::Lerp(FVector(-.22,0.,1.39),PrizePosition,U)+FVector(-.25,0.,Hero ? .48 : .425)*Pop;
        P.Mount->SetRelativeLocation(Pos*100.);
        P.Mount->SetRelativeScale3D(FVector((Hero ? 1.08 : .546)*(.019+.981*U+.31*Pop)));
        P.Gem->SetRelativeRotation(FRotator(5.*FMath::Sin(2.*Age),40.*Age+150.*U+57.*I,3.*FMath::Cos(Age)));
        P.Orbit->SetRelativeRotation(FRotator(10.+11.*FMath::Sin(1.4*Age),180.,-36.*Age));
        P.Tag->SetVisibility(U>.88);
        P.Name->SetVisibility(U>.88);
        P.Count->SetVisibility(U>.88);
    }
    if (!Open || Reveal<.148f)
    {
        Wave->SetVisibility(false);
        BeamFan->SetVisibility(false);
        if (Sparks->GetInstanceCount()) Sparks->ClearInstances();
        return;
    }

    const double Age=FMath::Max(0.,Elapsed-.39);
    const double Lift=FMath::SmoothStep(0.,.31,Age);
    const double Pulse=FMath::Sin(UE_DOUBLE_PI*FMath::SmoothStep(0.,.94,Age));
    const double Top=FMath::SmoothStep(.28+Tier/8.5,.28+Tier/8.5+.19,double(Reveal));
    const double Strike=FMath::Sin(Top*UE_DOUBLE_PI);
    FLinearColor Color(Tint(Tier));
    FLinearColor Shine=Color*float(1.38+2.42*Pulse+1.35*Strike);
    Shine.A=float(Lift*(.34+.38*Pulse+.16*Strike));
    Rays->SetVectorParameterValue(TEXT("TintColorAndOpacity"),Shine);
    BeamFan->SetVisibility(true);
    BeamFan->SetRelativeLocationAndRotation(FVector(-1.,0.,152.+Top*(Tier==0 ? 99. : 136.)),FRotator(0.,180.,14.*Age));
    BeamFan->SetRelativeScale3D(FVector(1.,3.3+Pulse*2.3+Strike,4.1+Pulse*2.+Strike));
    const double WaveAge=FMath::Min(1.,Age/.845);
    Wave->SetVisibility(WaveAge<1.);
    Wave->SetRelativeScale3D(FVector(.14+WaveAge*5.55));
    Color*=3.6f;
    Color.A=float(.93*(1.-WaveAge));
    Flare->SetVectorParameterValue(TEXT("TintColorAndOpacity"),Color);

    // A short ballistic spray followed by slow ascending motes. One shared draw batch.
    const bool Burst=Age<1.35;
    const int Num=Burst ? 52+Tier*10 : 18+Tier*4;
    TArray<FTransform,TInlineAllocator<112>> Trail;
    for (int I=0; I<Num; ++I)
    {
        const double A=I*2.39996323+.2*Age;
        const double V=FMath::Frac(I*.763145+.149);
        const double T=Burst ? Age : FMath::Frac((Age-1.35)*.47+V);
        const double D=Burst ? .15+T*(.65+1.64*V) : .58+.77*FMath::Frac(.439*I);
        const double Z=Burst ? T*(1.73+4.92*FMath::Frac(.371*I))-4.43*T*T : 2.16*T;
        const FVector Loc(-.36+.49*D*FMath::Cos(A),D*FMath::Sin(A),1.4+Z);
        const double Size=Burst ? .033*Lift*FMath::Max(0.,1.-T/1.35) : .018*FMath::Sin(T*UE_DOUBLE_PI);
        if (Z<0. || Size<.001) continue;
        const FRotator Spin(90.-T*165.,I*37.,A*57.);
        Trail.Emplace(Spin,Loc*100.,FVector(Size,Size,Size*(Burst ? 1.5+V*4. : 1.56)));
    }
    while (Sparks->GetInstanceCount()>Trail.Num()) Sparks->RemoveInstance(Sparks->GetInstanceCount()-1);
    for (int I=0;I<Trail.Num();++I)
    {
        if (I<Sparks->GetInstanceCount()) Sparks->UpdateInstanceTransform(I,Trail[I],false,I+1==Trail.Num(),true);
        else Sparks->AddInstance(Trail[I]);
    }
}
