#include "AquilaTreasureRoom.h"
#include "AquilaTune.h"
#include "AquilaInspection.h"
#include "AquilaGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

FColor AAquilaTreasureRoom::Tint(int32 Grade)
{
    static const FColor Colors[]={{183,196,206},{86,242,142},{63,166,255},{198,111,255},{255,136,43},{255,233,45}};
    return Colors[FMath::Clamp(Grade,0,5)];
}

void AAquilaTreasureRoom::Engrave(int32 Index,USceneComponent* Parent,const FTransform& Pose,double Width)
{
    auto& Mark=Stamps[Index];
    auto Frame=Pose;
    auto Block=[&](double X,double Size,double Depth,EFinish Finish)
    {
        Part(Pose.TransformPosition({X,0.,0.}),{Depth,Size,Size},Finish,false,Pose.Rotator(),BoxShape,Parent);
    };
    Block(.002,Width*1.13,.013,Bronze);
    Block(.009,Width,.008,Window);
    Frame.SetTranslation(Pose.TransformPosition({.014,0.,0.}));
    Mark.Letter=Project(Parent,Inlay,Frame,Width,Width,7);
    Mark.Width=Width;
}

// Reader, lamp and target all travel with their parent, including animated moving frames.
USceneComponent* AAquilaTreasureRoom::Reader(int32 Index,USceneComponent* Parent,const FTransform& Pose,double Width,double Height)
{
    auto* Mount=BridgeFrame(Parent,Pose.GetLocation());
    Mount->SetRelativeRotation(Pose.GetRotation());
    Part({-.02,0,0},{.038,Width,Height},Trim,false,FRotator::ZeroRotator,BoxShape,Mount);
    Part({0,0,0},{.012,Width-.028,Height-.018},Window,false,FRotator::ZeroRotator,BoxShape,Mount);
    Stamps[Index].Reader=Mount;
    return Mount;
}

void AAquilaTreasureRoom::Button(int32 Index,FTransform Face,double Width,double Height,double Font)
{
    auto& B=Keys[Index];
    B.Face=Face;
    B.Width=Width;
    B.Height=Height;
    auto* Surface=Index<=Wreck ? Sides[0].Get() : RootComponent.Get();
    const auto R=Face.Rotator();
    auto At=[&](double X,double U,double V){return Face.TransformPosition(FVector(X,-U,V));};
    auto Tile=[&](double X,double U,double V,FVector Size,EFinish Finish,double Roll=0.,EShape Shape=BoxShape)
    {
        const auto Turn=(Face.GetRotation()*FRotator(0,0,Roll).Quaternion()).Rotator();
        Part(At(X,U,V),Size,Finish,false,Turn,Shape,Surface);
    };
    const bool Route=Index<=Wreck;
    const double W=Height*.65;
    const double Offset=-W*.62;
    Tile(-.084,0.,0.,{.156,Width,Height},Spine);
    Tile(-.031,0.,0.,{.05,Width-.042,Height-.042},Window);
    B.Plate=Project(Surface,Paint[0],Face,Width-.042,Height-.042,3);
    Engrave(Index,Surface,FTransform(R,At(0.,Width*.5-W*.66,0.)),W);
    // A different silhouette for each action, inset grade colours for the six selectors.
    if (Route)
    {
        const bool Broken=Index==Wreck;
        if (Broken)
        {
            for (double S : {-1.,1.})
            {
                Tile(.015,Offset+S*.22,0.,{.165,.35,.109},Armor,S*21.);
                Tile(.022,Offset+S*.3,.003,{.222,.075,.186},Bronze,S*21.);
            }
        }
        else
        {
            Tile(-.017,Offset,0.,{.348,.367,.367},Index==Garden ? Ice : Armor,0.,OvalShape);
            Tile(.015,Offset+.306,.09,{.126,.126,.126},Index==Garden ? Armor : Window,0.,OvalShape);
            Project(Surface,PaintLight(Halo,{.19f,.88f,1.17f,.69f}),
                FTransform(R,At(.023,Offset,0.)),.668,.668,4);
        }
    }
    else if (Index>=Bin0)
    {
        Tile(.012,Offset,0.,{.074,.282,.19},Trim);
        Tile(.052,Offset,0.,{.022,.289,.047},Window);
        for (double S : {-1.,1.}) Tile(.054,Offset+.1*S,0.,{.034,.029,.203},Pale);
    }
    else if (Index==Suit)
    {
        // A sealed sensor housing for the remote mining units.
        Tile(.01,Offset,0.,{.157,.25,.162},Armor);
        Tile(.086,Offset,0.,{.047,.244,.132},Window);
        Tile(.111,Offset,0.,{.034,.105,.105},Pale,0.,OvalShape);
        Tile(.133,Offset,0.,{.027,.073,.073},Ice,0.,OvalShape);
        for (double S : {-1.,1.}) Tile(.039,Offset+.136*S,0.,{.114,.038,.086},Amber);
    }
    else if (Index==Stock)
    {
        for (int32 I=-1;I<=1;++I)
            Tile(.025,Offset+I*.09,I*.024,{.083,.062,.163+.064*I},I==1 ? Ice : Pale);
    }
    else if (Index==Exit)
    {
        Tile(.024,Offset,0.,{.051,.216,.03},Amber);
        for (double S : {-1.,1.}) Tile(.024,Offset+.058,S*.047,{.051,.15,.036},Amber,-S*39.);
    }
    else
    {
        Tile(.014,Offset,0.,{.097,.218,.218},Bronze,45.);
        Tile(.066,Offset,0.,{.015,.151,.151},Ice,45.);
        Tile(.079,Offset,0.,{.017,.091,.091},Window,45.);
        for (double S : {-1.,1.}) Tile(.024,Offset+S*.365,0.,{.067,.297,.043},Amber);
    }
    // The reveal plate sits on the switch's mechanical guides, leaving the engraving exposed.
    const double D=Route ? .193 : .14;
    const double Span=Width-W*1.32;
    for (double S : {-1.,1.})
        Tile(D*.49,Offset+S*(Span*.5-.033),0.,{D,.03,Height*.71},Bronze);
    auto* Display=Reader(Index,Surface,FTransform(R,At(D,Offset,0.)),Span,Height-.009);
    B.Ink=Sign(TEXT(""),{.012,0.,0.},Font,FColor::White,0.,Display);
    Display->SetVisibility(false,true);
}

void AAquilaTreasureRoom::BuildPanels()
{
    const FLinearColor Colors[]={{.014f,.04f,.066f,.38f},{.01f,.27f,.48f,.62f},
        {.012f,.51f,.76f,.67f},{1.f,.335f,.025f,.74f},{.03f,1.f,.68f,.78f}};
    for (auto Color : Colors) Paint.Add(PaintLight(Glass,Color));
    for (int I=0; I<6; ++I)
    {
        FLinearColor Color=FLinearColor(Tint(I))*1.28f;
        Color.A=.88f;
        Paint.Add(PaintLight(Glass,Color));
    }
    const FRotator Front(0,180,0);
    for (int I=0;I<2;++I)
    {
        const double Y=I ? 3.17 : -3.17;
        Sides[I]=BridgeFrame(RootComponent,FVector::ZeroVector);
        auto* Rack=Sides[I].Get();
        for (double S : {-1.,1.})
        {
            const double Rail=Y+1.396*S;
            Part({1.618,Rail,2.09},{.225,.161,4.15},Trim,false,FRotator::ZeroRotator,BoxShape,Rack);
            Part({1.49,Rail,2.18},{.054,.046,3.45},Window,false,FRotator::ZeroRotator,BoxShape,Rack);
            Part({1.589,Rail,.113},{.78,.367,.214},Graphite,false,FRotator::ZeroRotator,BoxShape,Rack);
            for (int32 J=0;J<5;++J)
                Part({1.472,Rail,1.04+.703*J},{.063,.049,.23},Ice,false,FRotator::ZeroRotator,BoxShape,Rack);
        }
        for (double Z : {.69,3.94})
            Part({1.61,Y,Z},{.245,2.812,.121},Bronze,false,FRotator::ZeroRotator,BoxShape,Rack);
    }
    // Shuttle dock. Its two destinations have different geology. The broken hull accepts salvage contracts.
    for (int32 I=0;I<3;++I)
        Button(I,FTransform(Front,FVector(1.41,-3.17,3.47-.92*I)),2.63,.514,.154);
    auto* Left=Sides[0].Get();
    Part({1.562,-3.17,1.036},{.314,2.67,.485},Graphite,false,FRotator::ZeroRotator,BoxShape,Left);
    Part({1.395,-3.17,1.238},{.021,2.56,.022},Ice,false,FRotator::ZeroRotator,BoxShape,Left);
    Engrave(Track,Left,FTransform(Front,FVector(1.402,-2.042,.967)),.278);
    auto* Guide=Reader(Track,Left,FTransform(Front,FVector(1.384,-3.355,.967)),2.23,.314);
    Status=Sign(TEXT(""),{.012,0,0},.127,{255,215,133},0.,Guide);
    Guide->SetVisibility(false,true);
    Shuttle=NewObject<UStaticMeshComponent>(this);
    Shuttle->SetupAttachment(Left);
    Shuttle->SetStaticMesh(Cube);
    Shuttle->SetRelativeRotation(FRotator(0,0,45));
    Shuttle->SetRelativeScale3D({.074,.106,.106});
    Shuttle->SetMaterial(0,Materials[Amber]);
    Shuttle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Shuttle->RegisterComponent();

    // Six bins store crates by grade or a resource by grade. Each cell lights in proportion to its contents.
    auto* Right=Sides[1].Get();
    for (int32 I=0;I<6;++I)
    {
        const double Z=3.633-I*.49;
        Part({1.58,3.17,Z},{.29,2.705,.445},Spine,false,FRotator::ZeroRotator,BoxShape,Right);
        Engrave(Row0+I,Right,FTransform(Front,FVector(1.432,4.299,Z)),.276);
        for (int32 J=0;J<6;++J)
        {
            const double Y=2.015+.366*J;
            Part({1.384,Y,Z},{.137,.294,.39},Trim,false,FRotator::ZeroRotator,BoxShape,Right);
            Part({1.315,Y,Z},{.021,.22,.342},Window,false,FRotator::ZeroRotator,BoxShape,Right);
            Cells[I][J]=Project(Right,Paint[5+J],FTransform(Front,FVector(1.301,Y,Z)),.208,.33,3);
        }
        auto* Display=Reader(Row0+I,Right,FTransform(Front,FVector(1.28,2.985,Z)),2.215,.43);
        Detail[I]=Sign(TEXT(""),{.012,0,.093},.143,Tint(5-I),0.,Display);
        Amount[I]=Sign(TEXT(""),{.012,0,-.094},.131,FColor::White,0.,Display);
        Display->SetVisibility(false,true);
    }

    // The lid carries the seal's readout. The pulse is inset on its actual diamond latch.
    Engrave(SealInfo,Lock,FTransform(Front,FVector(-.091,0,0)),.119);
    // Keep the freight tag under the inspection plate. Every forest has the same seal.
    TimberSeal=BridgeFrame(CrateLid,{-1.07,0,.13});
    Part({.018,0,0},{.052,.946,.218},Bronze,false,FRotator::ZeroRotator,BoxShape,TimberSeal);
    Part({-.009,0,0},{.006,.91,.19},Window,false,FRotator::ZeroRotator,BoxShape,TimberSeal);
    for (double S : {-1.,1.})
        Part({-.014,.422*S,0},{.004,.022,.128},Amber,false,FRotator::ZeroRotator,BoxShape,TimberSeal);
    Sign(TEXT("TIMBER"),{-.016,0,0},.151,FColor(255,219,132),180.,TimberSeal);
    TimberSeal->SetVisibility(false,true);
    auto* SealFace=Reader(SealInfo,CrateLid,FTransform(Front,FVector(-1.087,0,.13)),.972,.241);
    SealLabel=Sign(TEXT(""),{.013,0,0},.082,FColor::White,0.,SealFace);
    SealFace->SetVisibility(false,true);

    // Three angled cargo consoles linked to the deck, each supporting two selectors and one action row.
    for (int32 I=-1;I<=1;++I)
    {
        const FRotator R(59.,180.+I*21.,0);
        const FTransform Frame(R,FVector(-1.93-.34*FMath::Abs(I),1.945*I,.76));
        auto At=[&](double X,double U,double V){ return Frame.TransformPosition(FVector(X,-U,V)); };
        for (double S : {-1.,1.})
        {
            Part(At(-.078,S*.925,0),{.232,.072,.978},Bronze,false,R);
            const auto Top=At(-.087,S*.688,.137);
            Part({Top.X,Top.Y,Top.Z*.5},{.136,.116,Top.Z},Trim,false,FRotator(0,I*21.,0));
        }
        Part(At(-.136,0.,0.),{.155,1.895,.89},Inset,false,R);
        Part(At(.035,0,.426),{.041,1.77,.022},I==0 ? Amber : Ice,false,R);
        for (int32 S=0;S<2;++S)
            Button(Bin0+2*(I+1)+S,FTransform(R,At(.086,S?.453:-.453,.199)),.844,.333,.12);
        if (I<=0) Button(I<0 ? Suit : OpenCrate,FTransform(R,At(.086,0,-.196)),1.75,.338,.126);
        else
        {
            Button(Stock,FTransform(R,At(.086,-.332,-.196)),1.07,.338,.113);
            Button(Exit,FTransform(R,At(.086,.573,-.196)),.61,.338,.105);
        }
    }
}

void AAquilaTreasureRoom::Highlight(int32 Index)
{
    if (Index<0 || Index>=KeyCount) return;
    auto& B=Keys[Index];
    const bool Bin=Index>=Bin0;
    const int32 Pick=!B.Enabled ? 0 : Hover==Index ? 4 : Bin ? 5+Index-Bin0 : Index==OpenCrate ? 3 : Index==Garden ? 2 : 1;
    B.Plate->SetMaterial(0,Paint[Pick]);
    B.Ink->SetTextRenderColor(!B.Enabled ? FColor(174,193,212) : Bin ? Tint(Index-Bin0) : FColor::White);
}

void AAquilaTreasureRoom::Label(int32 Index,const FString& Text,bool Enabled)
{
    auto& B=Keys[Index];
    B.Enabled=Enabled;
    B.Ink->SetText(FText::FromString(Text));
    Highlight(Index);
}

FTransform AAquilaTreasureRoom::KeyPose(int32 Key) const
{
    auto Pose=Keys[Key].Face;
    if (Key<=Wreck) Pose.AddToTranslation(Sides[0]->GetRelativeLocation()*.01);
    return Pose;
}

void AAquilaTreasureRoom::Inspect(int32 Index)
{
    if (Index!=Reading)
    {
        if (Reading!=INDEX_NONE)
        {
            Stamps[Reading].Reader->SetVisibility(false,true);
            Stamps[Reading].Letter->SetMaterial(0,Inlay);
        }
        Reading=Index;
        if (Reading!=INDEX_NONE) Stamps[Reading].Reader->SetVisibility(true,true);
    }
    if (Reading!=INDEX_NONE)
    {
        auto* Finish=Pinned==Reading ? HeldInlay.Get() : LitInlay.Get();
        if (Stamps[Reading].Letter->GetMaterial(0)!=Finish) Stamps[Reading].Letter->SetMaterial(0,Finish);
    }
}

bool AAquilaTreasureRoom::Dismiss()
{
    if (Reading==INDEX_NONE) return false;
    Suppressed=Reading;
    Pinned=INDEX_NONE;
    Inspect(INDEX_NONE);
    return true;
}

bool AAquilaTreasureRoom::Review(int32 Mark,bool Click)
{
    // Dismissing a reader must not reopen it until the pointer moves or selects again.
    if (Mark!=Suppressed || Click) Suppressed=INDEX_NONE;
    if (Click && Pinned!=INDEX_NONE && (Mark==Pinned || Mark==INDEX_NONE))
        return Dismiss();
    if (Click && Mark!=INDEX_NONE) Pinned=Mark;
    Inspect(Pinned!=INDEX_NONE ? Pinned : Mark==Suppressed ? INDEX_NONE : Mark);
    return Pinned!=INDEX_NONE || Mark!=INDEX_NONE;
}

void AAquilaTreasureRoom::Approach(int32 Index,float Seconds)
{
    const float Duration=AquilaTune::Get(AquilaTune::PortSweep)/1000.f;
    if (Index!=Nearby) RimAge=0.f;
    Nearby=Index;
    // One shared glint follows the nearest moving socket. Never rotate the glyph.
    if (Index==INDEX_NONE || Reading!=INDEX_NONE || RimAge>=Duration ||
        !Stamps[Index].Letter->IsVisible() || AquilaInspection::ReducedMotion())
    {
        RimAge=Duration;
        Rim->SetVisibility(false);
        return;
    }
    RimAge=FMath::Min(Duration,RimAge+Seconds);
    const float U=RimAge/Duration;
    const auto& Stamp=Stamps[Index];
    auto Pose=Stamp.Letter->GetComponentTransform();
    Pose.AddToTranslation(Pose.GetRotation().GetForwardVector()*.09);
    Pose.SetRotation(Pose.GetRotation()*FQuat(FVector::ForwardVector,UE_DOUBLE_TWO_PI*U));
    Pose.SetScale3D(Pose.GetScale3D()*Stamp.Width);
    Rim->SetWorldTransform(Pose);
    RimLight->SetVectorParameterValue(TEXT("TintColorAndOpacity"),
        FLinearColor(3.6f,5.f,5.f,FMath::Sin(UE_PI*U)));
    Rim->SetVisibility(U<1.f);
}

int32 AAquilaTreasureRoom::PointedAt(const FVector& Origin,const FVector& Aim,int32* Inspected,int32* Closest) const
{
    int32 Result=INDEX_NONE;
    double Best=14.;
    auto Cross=[&](const FTransform& Pose,double Width,double Height)
    {
        const FVector Eye=Pose.InverseTransformPosition(Origin), Ray=Pose.InverseTransformVector(Aim);
        if (Eye.X<0 || Ray.X>=-.001) return false;
        const double Distance=-Eye.X/Ray.X;
        const FVector At=Eye+Ray*Distance;
        if (Distance>=Best || FMath::Abs(At.Y)>.5*Width || FMath::Abs(At.Z)>.5*Height) return false;
        Best=Distance;
        return true;
    };
    for (int32 K=0; K<KeyCount; ++K)
    {
        const auto& B=Keys[K];
        if (Cross(KeyPose(K),B.Width,B.Height)) Result=B.Enabled ? K : INDEX_NONE;
    }
    // The visible crate works as well as its release switch. A nearer console still wins.
    FVector Hit,Normal;
    float Fraction=0.f;
    if (Tier>=0 && Reveal==0.f &&
        FMath::LineExtentBoxIntersection(FBox(FVector(-.61,-.84,.61),FVector(.53,.84,1.68)),
            Origin,Origin+Aim*Best,FVector::ZeroVector,Hit,Normal,Fraction))
    {
        Best*=Fraction;
        Result=Keys[OpenCrate].Enabled ? OpenCrate : INDEX_NONE;
    }
    // Inspection always intercepts a hit, even for the F-key look ray without an output pointer.
    int32 Mark=INDEX_NONE, NearMark=INDEX_NONE;
    double BestOffset=2.25;
    for (int32 I=0;I<Marks;++I)
    {
        const auto& S=Stamps[I];
        if (!S.Letter->IsVisible()) continue;
        auto Frame=S.Letter->GetComponentTransform().GetRelativeTransform(GetActorTransform());
        Frame.SetTranslation(Frame.GetTranslation()*.01);
        if (Closest)
        {
            const FVector Eye=Frame.InverseTransformPosition(Origin), Ray=Frame.InverseTransformVector(Aim);
            if (Eye.X<=0. || Ray.X>=-.001) continue;
            const double Distance=-Eye.X/Ray.X;
            if (Distance>Best+S.Width*.5) continue;
            const double Offset=(Eye+Ray*Distance).Size()/S.Width;
            if (Offset<BestOffset) { BestOffset=Offset; NearMark=I; }
        }
        if (!Cross(Frame,S.Width,S.Width)) continue;
        Mark=I;
        Result=INDEX_NONE;
    }
    if (Inspected) *Inspected=Mark;
    if (Closest) *Closest=Mark==INDEX_NONE ? NearMark : Mark;
    return Result;
}

bool AAquilaTreasureRoom::InspectFromEntry(int32 Index)
{
    const FVector Origin(-5.4,0.,1.64);
    const FVector StampPoint=GetActorTransform().InverseTransformPosition(Stamps[Index].Letter->GetComponentLocation())*.01;
    int32 IndexHit=INDEX_NONE;
    PointedAt(Origin,(StampPoint-Origin).GetSafeNormal(),&IndexHit);
    Inspect(IndexHit);
    return IndexHit==Index && Stamps[Index].Reader->IsVisible();
}
