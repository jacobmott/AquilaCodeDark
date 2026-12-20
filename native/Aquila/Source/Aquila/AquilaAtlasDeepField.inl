// Included by AquilaAtlasLight.cpp. The navigation points, galactic disks and
// their dust share one inertial frame. No position depends on the viewer.
void AAquilaAtlas::DrawField()
{
    constexpr int32 Pearl=9, IceBlue=10, Indigo=11, Rose=12, Amber=13, Aqua=14, Veil=15;
    if (Swarms.Num()==Pearl)
    {
        Group({1.f,.84f,.65f},2.35f,true);
        Group({.36f,.69f,1.f},1.78f,true);
        Group({.20f,.28f,.88f},.91f,true);
        Group({.75f,.31f,.67f},1.03f,true);
        Group({1.f,.50f,.18f},1.65f,true);
        Group({.12f,.68f,.83f},1.23f,true);
        Group({.09f,.19f,.42f},.54f,true);
    }
    // Send each dust colour to the renderer in one batch.
    TArray<FTransform> Grains[Veil-Pearl+1];
    auto Grain=[&](int32 Material,FVector At,double Radius)
    {
        Grains[Material-Pearl].Emplace(FQuat::Identity,At,FVector(Radius*.02));
    };
    const bool Wide=Plane==Universe;
    const int32 Total=Wide ? AquilaAtlas::Galaxies : AquilaAtlas::Stars;
    const FVector Origin(-2800.,0.,0.);
    const FLinearColor RegionHue=AquilaAtlas::Describe(Region).Hue;
    const int32 Seed=Wide ? 717 : 7901+Region*1379+Sector;
    FRandomStream Haze(Seed);

    // Soft interstellar filaments behind the local group. Offset the brighter
    // strands from each other in depth, leaving large stretches of clear sky.
    for (int32 J=0;J<38;++J)
    {
        const double U=J/37.*2.-1.;
        const double Depth=Haze.FRandRange(176000.f,318000.f);
        const double Height=.18*U+.115*FMath::Sin(4.7*U-.65)+Haze.FRandRange(-.054f,.054f);
        const FVector At=Origin+Depth*FVector(1.,U,Height);
        const FLinearColor C=J%3==0 ? FLinearColor(.11f,.039f,.26f,.13f) :
            J%4==0 ? FLinearColor(.014f,.18f,.25f,.15f) : FLinearColor(.019f,.05f,.21f,.17f);
        Mask(Fog,At,Depth*Haze.FRandRange(.28f,.61f),Depth*Haze.FRandRange(.14f,.46f),
            C,Haze.FRandRange(-46.f,34.f),-8);
    }

    // A luminous disk has a tilted equatorial plane, a thicker bulge, three
    // lanes of clumped stars, sparse halo stars and a bright central source.
    // The faint spiral light sits IN the disk, with stars above and below it.
    auto Disk=[&](FVector Center,FVector Right,FVector Down,double Extent,
                  int32 Source,int32 Count,FLinearColor Dye,int32 Band)
    {
        FRandomStream Dust(Source);
        const FVector Pole=FVector::CrossProduct(Right,Down);
        const auto Face=FRotationMatrix::MakeFromYZ(-Right,-Down).ToQuat();
        const bool Muted=Band<4;
        const float Light=Muted ? .26f : Wide ? 1.f : .47f;
        FLinearColor Halo=Dye;
        Halo.A=.29f*Light;
        Mask(Fog,Center,Extent*2.92,Extent*2.92,Halo,0.,-6);
        Plates[PlateCount-1]->SetRelativeRotation(Face);
        Dye.A=(Wide ? .79f : .44f)*Light;
        Mask(Spiral,Center,Extent*2.,Extent*2.,Dye,0.,-5);
        Plates[PlateCount-1]->SetRelativeRotation(Face);
        Mask(Fog,Center,Extent*.87,Extent*.87,{1.f,.53f,.21f,.52f*Light},0.,-3);
        Mask(Nova,Center,Extent*.59,Extent*.59,{1.f,.90f,.72f,.94f*Light},0.,-1);
        const double Scale=Wide ? FMath::Sqrt(1100./Count)*.0048 : .00064;
        for (int32 J=0;J<Count;++J)
        {
            const double T=Dust.FRand();
            const double R=.013+.971*FMath::Pow(T,1.24);
            const double Blur=J%7==0 ? .55 : .068+.069*(1.-R);
            const double Phi=2.8*FMath::Loge(.18+R)+(J%3)*(2.*PI/3.)+Blur*(Dust.FRand()-Dust.FRand())*2.;
            const double Angle=Phi-.09*FMath::Sin(7.*Phi+9.*R);
            const double Lift=(Dust.FRand()-Dust.FRand())*(.035+.12*FMath::Square(1.-R));
            const FVector At=Center+Extent*(Right*(R*FMath::Cos(Angle))+Down*(R*FMath::Sin(Angle))+Pole*Lift);
            const double Size=Scale*Extent*Dust.FRandRange(.31f,1.28f)*(1.-.44*R);
            const int32 Color=Muted ? Veil : R<.22 ? (J%4 ? Pearl : Amber) :
                J%13==0 ? Pearl : J%9==0 ? Rose : J%4==0 ? Indigo : J%3 ? IceBlue : Aqua;
            Grain(Color,At,Size);
            if (!Wide && J%137==0)
            {
                const double Width=Extent*Dust.FRandRange(.10f,.37f);
                FLinearColor Gas=J%5 ? Dye : FLinearColor(.87f,.25f,.43f);
                Gas.A=J%5 ? .075f : .044f;
                Mask(Fog,At,Width,Width*.71,Gas,Angle*57.29578,-4);
            }
        }
    };

    const FVector Nucleus=Origin+FVector(81000.,-8300.,1600.);
    const double Tilt=.27+.10*FMath::Sin(Region*1.7+Sector*4.3);
    const FVector Major(0.,FMath::Cos(Tilt),FMath::Sin(Tilt));
    const FVector Minor=FVector(.91,Major.Z*.415,-Major.Y*.415).GetSafeNormal();
    const FVector Normal=FVector::CrossProduct(Major,Minor);
    constexpr double Span=65400.;
    if (!Wide)
    {
        const FLinearColor Nebula=FMath::Lerp(FLinearColor(.14f,.38f,.91f),RegionHue,.32f);
        Disk(Nucleus,Major,Minor,Span,Seed,12500,Nebula,4);
    }

    // The first few nearby systems form a foreground constellation. An odd
    // stride assigns catalogue numbers to positions without changing addresses.
    static const FVector LocalGroup[]={
        {15300.,1640.,1190.},{8950.,-2760.,-670.},{11000.,4820.,-2120.},
        {19500.,-8330.,4190.},{32800.,11300.,6990.},{7200.,-900.,2140.},
        {17600.,-1890.,-3530.},{28300.,-14800.,-5360.},{12100.,6610.,1460.}
    };
    static const FLinearColor Colors[]={
        {.39f,.72f,1.f},{.44f,.43f,1.f},{1.f,.51f,.31f},{.14f,.81f,.97f},
        {.73f,.39f,.97f},{.35f,.62f,.96f},{.99f,.64f,.43f},{.22f,.72f,.94f}
    };
    Marks.Reserve(Total);
    for (int32 I=0;I<Total;++I)
    {
        // Independent streams keep all positions stable when filters change.
        // Scramble neighbouring catalogue entries before the linear stream.
        // Directly adjacent seeds draw visible diagonal rows across the sky.
        uint32 Key=uint32(Seed)+uint32(I)*0x9e3779b9u;
        Key=(Key^(Key>>16))*0x7feb352du;
        Key=(Key^(Key>>15))*0x846ca68bu;
        FRandomStream Rand(int32((Key^(Key>>16))&0x7fffffffu));
        const int32 Slot=((I-(Wide ? 1433 : 264))*873+Total*900)%Total;
        const bool Nearby=Slot<int32(UE_ARRAY_COUNT(LocalGroup));
        const int32 Score=Wide ? AquilaAtlas::Match(AquilaAtlas::Describe(I),Filters) :
            !Risk ? 70 : AquilaAtlas::Risk(Region,Sector*Total+I)==Risk ? 97 : 18;
        const int32 Band=Score<40 ? 2 : Score<65 ? 3 : Score<75 ? 4 : Score<85 ? 5 : 6;
        FVector Position;
        if (Nearby)
        {
            Position=Origin+LocalGroup[Slot];
            if (!Wide) Position+=FVector(2300.,190.,80.);
        }
        else if (Slot%5==0)
            Position=Origin+Rand.VRand()*Rand.FRandRange(14600.f,184000.f);
        else if (Wide || Slot%9==0)
        {
            const double Depth=Rand.FRandRange(24000.f,176000.f);
            Position=Origin+FVector(Depth,Depth*Rand.FRandRange(-.86f,.86f),Depth*Rand.FRandRange(-.48f,.48f));
        }
        else
        {
            const double R=Rand.FRandRange(.11f,1.08f);
            const double A=2.8*FMath::Loge(.18+R)+(Slot%3)*(2.*PI/3.)+Rand.FRandRange(-.30f,.30f);
            const double Lift=(Rand.FRand()-Rand.FRand())*(.088+.113*R);
            Position=Nucleus+Span*(Major*(R*FMath::Cos(A))+Minor*(R*FMath::Sin(A))+Normal*Lift);
        }
        const double Range=FVector::Dist(Position,Origin);
        const double Size=FMath::Clamp(1.5*FMath::Sqrt(61000./Range),.76,4.9)*Rand.FRandRange(.61f,1.54f);
        const double Radius=Range*.00094*(Nearby ? 2.3+.43*(Slot%6) : Size)*(Band<4 ? .69 : Band>=5 ? 1.35 : 1.);
        const double Aperture=Nearby && Wide ? (Slot==0 ? 1590. : 910.) : Radius*1.5;
        Marks.Add({Position,Aperture,Point+I,Score});
        Stamp(Band,Position,Radius);
        const FLinearColor Hue=Band>=5 ? FLinearColor(1.f,.55f,.21f) : Colors[I%8];
        if (Wide && Nearby)
        {
            const double Roll=Slot==0 ? .29 : Slot*1.86;
            const FVector Axis(0.,FMath::Cos(Roll),FMath::Sin(Roll));
            const double Tip=Slot==0 ? 1.02 : Rand.FRandRange(.38f,1.29f);
            const FVector Cross(FMath::Sin(Tip),Axis.Z*FMath::Cos(Tip),-Axis.Y*FMath::Cos(Tip));
            Disk(Position,Axis,Cross,Aperture,Seed+I,Slot==0 ? 2610 : 1120,Colors[Slot%8],Band);
        }
        else if ((Wide && (Slot<68 || (Range<59500. && Slot%3==0))) || (!Wide && (Nearby || Slot%13==0)))
        {
            const double W=Radius*(Wide ? 13. : Nearby ? 21. : 11.);
            FLinearColor Glow=Hue;
            Glow.A=Band<4 ? .20f : .93f;
            Mask(Wide ? Spiral : Nova,Position,W,Wide ? W*Rand.FRandRange(.26f,.83f) : W,Glow,I*43.,0);
            if (!Wide && Nearby)
                Mask(Fog,Position,W*1.34,W*1.34,{Hue.R,Hue.G,Hue.B,Glow.A*.31f},0.,-2);
        }
    }
    for (int32 I=Pearl;I<=Veil;++I)
        if (!Grains[I-Pearl].IsEmpty()) Swarms[I]->AddInstances(Grains[I-Pearl],false,false,false);
}
