// Included by AquilaAtlasLight.cpp. The survey chart has its own fixed scale.
// Surface maps live on true spheres, so flying around one reveals its far side.
namespace AquilaSurvey
{
    constexpr double Distances[]={452.,635.,798.,996.,1080.,1320.};
    constexpr double Angles[]={.21,3.91,2.22,5.26,3.015,.66};
    constexpr double Radii[]={105.,126.,110.,131.,119.,153.};

    FVector OrbitOffset(double A,double R)
    {
        const double S=R*FMath::Sin(A), C=R*FMath::Cos(A);
        return {.76*S,C,.53*S+.12*C};
    }

    FVector Sphere(double U,double V)
    {
        const double R=FMath::Sin(UE_DOUBLE_PI*V);
        return {R*FMath::Cos(UE_TWO_PI*U),R*FMath::Sin(UE_TWO_PI*U),FMath::Cos(UE_DOUBLE_PI*V)};
    }

    // Shared grid topology for the globes and thin annular ribbons. Outward
    // winding follows the engine's clockwise front face convention.
    template<typename F>
    void Grid(UProceduralMeshComponent* Part,int32 Section,int32 W,int32 H,bool Sheet,F Position)
    {
        TArray<FVector> Points,Normals;
        TArray<FVector2D> UV;
        TArray<FColor> Colors;
        TArray<int32> Indices;
        const int32 Count=(W+1)*(H+1);
        Points.Reserve(Count);
        Normals.Reserve(Count);
        UV.Reserve(Count);
        Colors.Init(FColor::White,Count);
        Indices.Reserve(W*H*(Sheet ? 12 : 6));
        for (int32 Y=0;Y<=H;++Y)
        for (int32 X=0;X<=W;++X)
        {
            const double U=double(X)/W, V=double(Y)/H;
            const FVector P=Position(U,V);
            const int32 K=Points.Add(P);
            UV.Emplace(U,V);
            Normals.Add(Sheet ? FVector::UpVector : P.GetSafeNormal());
            if (Y==H || X==W) continue;
            const int32 L=K+W+1;
            if (Sheet || Y!=0) Indices.Append({K,K+1,L});
            if (Sheet || Y+1!=H) Indices.Append({K+1,L+1,L});
            if (Sheet) Indices.Append({K,L,K+1,K+1,L,L+1});
        }
        Part->CreateMeshSection(Section,Points,Indices,Normals,UV,Colors,{},false);
    }

    template<typename F>
    UTexture2D* PaintMap(int32 W,int32 H,F Pixel)
    {
        TArray64<uint8> Bytes;
        Bytes.SetNumUninitialized(W*H*4);
        for (int32 Y=0;Y<H;++Y)
        for (int32 X=0;X<W;++X)
        {
            const FLinearColor C=Pixel((X+.5)/W,(Y+.5)/H);
            const FColor Value=C.ToFColorSRGB();
            const int32 K=4*(Y*W+X);
            Bytes[K]=Value.B;
            Bytes[K+1]=Value.G;
            Bytes[K+2]=Value.R;
            Bytes[K+3]=Value.A;
        }
        auto* Texture=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Bytes);
        Texture->SRGB=true;
        Texture->AddressX=TA_Wrap;
        Texture->AddressY=TA_Clamp;
        Texture->Filter=TF_Bilinear;
        Texture->UpdateResource();
        return Texture;
    }

    FLinearColor Blend(FLinearColor A,FLinearColor B,double Weight)
    {
        return A+(B-A)*float(FMath::Clamp(Weight,0.,1.));
    }

    // Sample noise on the unit normal, not the UV plane. The longitude seam
    // closes even on detailed coastlines, fissures and polar cloud bands.
    FLinearColor Surface(FVector N,FVector Offset,FVector Light,int32 Zone)
    {
        const FVector P=Offset+N*3.4;
        const double Broad=FMath::PerlinNoise3D(P);
        const double Fine=FMath::PerlinNoise3D(P*3.42);
        const double Grain=FMath::PerlinNoise3D(P*10.77);
        const double Land=Broad+.39*Fine+.16*Grain;
        const double Lat=N.Z+.23*N.Y;
        const double Ice=FMath::Abs(Lat)+Land*.27;
        const double Day=N.Dot(Light);
        FLinearColor Albedo,Emission=FLinearColor::Black;
        if (Zone==0)
        {
            Albedo=Blend({.029f,.013f,.045f},{.64f,.17f,.04f},.23+Land+.48*Fine);
            const double Fire=FMath::Clamp(1.16-10.*FMath::Abs(Land),0.,1.);
            Emission=Blend({.48f,.032f,.005f},{1.f,.65f,.04f},Fire*Fire)*float(Fire);
        }
        else if (Zone==1 || Zone==2)
        {
            const double Coast=Land-(Zone==1 ? .36 : -.015);
            const FLinearColor Sea=Blend({.005f,.059f,.34f},{.02f,.76f,.9f},.86+1.62*Coast);
            const FLinearColor Soil=Blend({.31f,.73f,.21f},{.015f,.19f,.095f},.46+Fine+Grain*.56);
            Albedo=Blend(Sea,Soil,Coast*44.);
            const double Stream=FMath::PerlinNoise3D(P*1.58+FVector(2.,0.,Lat*4.+3.*Broad));
            Albedo=Blend(Albedo,{.83f,.96f,1.f},(Stream+.27*Grain-.21)*4.);
            Albedo=Blend(Albedo,{.77f,.93f,1.f},(Ice-.84)*8.);
        }
        else if (Zone==3)
        {
            const double Band=Lat+.057*Land;
            const double Storm=FMath::Sin(19.*Band)+.44*FMath::Sin(57.*Band)+.25*FMath::Sin(108.*Band);
            Albedo=Blend({.38f,.083f,.046f},{1.f,.83f,.46f},.55+.38*Storm+.25*Grain);
            Albedo=Blend(Albedo,{.78f,.87f,.92f},.72-8.*FMath::Abs(Band+.22));
        }
        else if (Zone==4)
        {
            const double Facets=FMath::FloorToInt((Land+.56)*6.)/6.;
            Albedo=Blend({.084f,.021f,.22f},{.85f,.42f,1.f},Facets);
            Emission=FLinearColor(.31f,.51f,.95f)*float(FMath::Max(0.,.85-13.*FMath::Abs(Land-.22)));
        }
        else
        {
            Albedo=Blend({.026f,.21f,.43f},{.8f,.97f,1.f},.54+1.4*Land+.36*Ice);
            Albedo=Blend(Albedo,{.11f,.57f,.87f},.87-12.*FMath::Abs(Broad+.18*Fine));
        }
        const float Sunlight=float(.051+.19*FMath::SmoothStep(-.15,.24,Day)+.88*FMath::Max(0.,Day));
        FLinearColor C=Albedo*Sunlight+Emission+FLinearColor(.003f,.008f,.032f);
        C.A=1.f;
        return C;
    }
}

void AAquilaAtlas::DrawPlanets()
{
    using namespace AquilaSurvey;
    static_assert(UE_ARRAY_COUNT(Radii)==AquilaAtlas::Planets);
    const FVector Sun(210,-320,10);
    auto* Solid=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
    if (!Solid) Solid=Projector.Get();
    // Slots 0 to 6 hold the star and planets, 7 and 8 the belts, 9 the orbit guides.
    // Meshes and material instances survive chart changes. Repaint on arrival.
    auto Acquire=[&](int32 Slot,FVector Center,double Scale,UMaterialInterface* Skin)
    {
        if (Slot==Worlds.Num())
        {
            auto* NewBody=AquilaStarlight::Make<UProceduralMeshComponent>(this);
            NewBody->SetMaterial(0,UMaterialInstanceDynamic::Create(Skin,this));
            NewBody->RegisterComponent();
            Worlds.Add(NewBody);
        }
        auto* Body=Worlds[Slot].Get();
        Body->SetRelativeTransform(FTransform(FQuat::Identity,Center,FVector(Scale)));
        Body->SetVisibility(true);
        return Body;
    };
    auto Finish=[](UProceduralMeshComponent* Body,UTexture2D* Texture,float Power)
    {
        auto* Mat=CastChecked<UMaterialInstanceDynamic>(Body->GetMaterial(0));
        Mat->SetTextureParameterValue(TEXT("SlateUI"),Texture);
        Mat->SetScalarParameterValue(TEXT("OpacityFromTexture"),1.f);
        Mat->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor(Power,Power,Power,1.f));
    };

    Mask(Fog,FVector(1830,-80,0),7800,4010,{.042f,.086f,.22f,.36f},14.,-5);
    Mask(Spiral,FVector(2350,-720,50),7650,2480,{.24f,.082f,.42f,.19f},-14.,-4);
    auto* Core=Acquire(0,Sun,122.,Solid);
    if (!Core->GetNumSections())
    {
        Grid(Core,0,64,32,false,AquilaSurvey::Sphere);
        Finish(Core,PaintMap(192,96,[](double U,double V)
        {
            const FVector P=AquilaSurvey::Sphere(U,V);
            const double Heat=.26-.39*P.X+.45*FMath::PerlinNoise3D(P*8.)+.23*FMath::PerlinNoise3D(P*21.);
            return Blend({1.f,.086f,.008f},{1.f,.92f,.47f},Heat);
        }),2.45f);
    }
    Mask(Fog,Sun,1270,1270,{1.f,.27f,.028f,.53f},0.,-3);
    Mask(Nova,Sun,1660,1660,{1.f,.61f,.13f,.54f},16.,-2);
    Mask(Fog,Sun,2290,36,{1.f,.57f,.18f,.56f},-4.,-1);

    FRandomStream Rng(Region*723+Star);
    for (int32 I=0;I<AquilaAtlas::Planets;++I)
    {
        const auto Data=AquilaAtlas::Describe(Region,Star,I);
        const double A=Angles[I]+Rng.FRandRange(-.036f,.036f);
        const FVector Center=Sun+OrbitOffset(A,Distances[I]);
        const FVector Direction=((Sun-Center).GetSafeNormal()+FVector(-.44,-.08,.19)).GetSafeNormal();
        const FVector Seed=Rng.VRand()*33.;
        auto* Globe=Acquire(I+1,Center,Radii[I],Solid);
        if (!Globe->GetNumSections()) Grid(Globe,0,64,32,false,AquilaSurvey::Sphere);
        const int32 Zone=(Star+I)%6;
        Finish(Globe,PaintMap(224,112,[=](double U,double V)
        {
            return AquilaSurvey::Surface(AquilaSurvey::Sphere(U,V),Seed,Direction,Zone);
        }),1.12f);
        FLinearColor Mist=Data.Surface;
        Mist.A=.55f;
        Mask(Fog,Center,Radii[I]*4.24,Radii[I]*4.24,Mist,0.,-2);
        Marks.Add({Center,Radii[I],Point+I,0});
    }

    for (int32 J=0;J<2;++J)
    {
        const int32 I=J ? 5 : 3;
        auto* Belt=Acquire(7+J,Marks[I].Center,Radii[I],Projector);
        if (Belt->GetNumSections()) continue;
        Grid(Belt,0,144,1,true,[J](double U,double V)
        {
            const double A=UE_TWO_PI*U;
            const double C=FMath::Cos(A), S=FMath::Sin(A);
            return FVector(C,S,.31*C+(J ? -.32 : .24)*S)*(1.15+.59*V);
        });
        Finish(Belt,PaintMap(128,96,[J](double U,double V)
        {
            const double Band=.55+.16*FMath::Sin(91.*V)+.16*FMath::Cos(172.*V);
            const double Gap=FMath::Abs(V-.61)<.047 || FMath::Abs(V-.85)<.019 ? .05 : 1.;
            FLinearColor C=J ? FLinearColor(.32f,.85f,1.f) : FLinearColor(1.f,.72f,.39f);
            C.A=float(Band*Gap*(.8+.2*FMath::Cos(UE_TWO_PI*U)));
            return C;
        }),1.f);
    }
    auto* Paths=Acquire(9,Sun,1.,Projector);
    if (!Paths->GetNumSections())
    {
        for (int32 I=0;I<AquilaAtlas::Planets;++I)
        {
            Grid(Paths,I,240,1,true,[I](double U,double V)
            {
                return OrbitOffset(UE_TWO_PI*U,Distances[I]+(V-.5)*5.6);
            });
            if (I) Paths->SetMaterial(I,Paths->GetMaterial(0));
        }
        Paths->SetTranslucentSortPriority(-1);
        Finish(Paths,PaintMap(4,12,[](double,double V)
        {
            return FLinearColor(.21f,.67f,1.f,float(.32*(1.-FMath::Abs(2.*V-1.))));
        }),1.f);
    }
}
