#include "AquilaMachineShop.h"
#include "AquilaDuelWing.h"
#include "AquilaHullLayout.h"
#include "AquilaCrewArt.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
double ShopEase(double T,double Begin,double End)
{
    const double F=FMath::Clamp((T-Begin)/(End-Begin),0.,1.);
    return F*F*(3.-2.*F);
}
}

AAquilaMachineShop::AAquilaMachineShop()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("MachineShop"));
}

USceneComponent* AAquilaMachineShop::Node(USceneComponent* Parent)
{
    auto* Component=NewObject<USceneComponent>(this);
    Component->SetupAttachment(Parent ? Parent : RootComponent.Get());
    Component->RegisterComponent();
    return Component;
}

UStaticMeshComponent* AAquilaMachineShop::Block(FVector At,FVector Size,EFinish Tint,USceneComponent* Parent,
    FRotator Angles,bool Solid,bool Round)
{
    auto* Part=NewObject<UStaticMeshComponent>(this);
    Part->SetupAttachment(Parent ? Parent : RootComponent.Get());
    Part->SetRelativeLocationAndRotation(At*100.,Angles);
    Part->SetRelativeScale3D(Size);
    Part->SetStaticMesh(Round ? Tube.Get() : Cube.Get());
    Part->SetMaterial(0,Finish[Tint]);
    Part->SetCastShadow(false);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCollisionEnabled(Solid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
    if (Solid) Part->SetCollisionResponseToAllChannels(ECR_Block);
    Part->RegisterComponent();
    return Part;
}

void AAquilaMachineShop::Sign(const FString& Text,FVector At,double Height,double Yaw,FColor Tint,USceneComponent* Parent)
{
    auto* Label=NewObject<UTextRenderComponent>(this);
    Label->SetupAttachment(Parent ? Parent : RootComponent.Get());
    Label->SetRelativeLocationAndRotation(At*100.,FRotator(0,Yaw,0));
    Label->SetText(FText::FromString(Text));
    Label->SetWorldSize(Height*100.);
    Label->SetHorizontalAlignment(EHTA_Center);
    Label->SetVerticalAlignment(EVRTA_TextCenter);
    Label->SetTextRenderColor(Tint);
    Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Label->SetCastShadow(false);
    Label->RegisterComponent();
}

UStaticMeshComponent* AAquilaMachineShop::Visual(const TCHAR* Part,USceneComponent* Parent)
{
    auto* Mesh=NewObject<UStaticMeshComponent>(this);
    Mesh->SetupAttachment(Parent ? Parent : RootComponent.Get());
    Mesh->SetStaticMesh(FCString::Strcmp(Part,TEXT("Pilot"))==0 ? AquilaCrewArt::Operator(Glacier ? 1 : 0) :
        AquilaHulls::LoadRigPart(Glacier,Part,TEXT("Crew")));
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCastShadow(false);
    Mesh->RegisterComponent();
    return Mesh;
}

bool AAquilaMachineShop::PilotInReach(FVector Visitor) const
{
    if (!Pilot || !Pilot->IsVisible() || !Body->IsVisible()) return false;
    const auto P=Local(Visitor);
    return FMath::Abs(P.X-Dock)<=2. && FMath::Abs(P.Y-WalkY)<2.8 && FMath::Abs(P.Z-WalkZ-.9)<.45;
}

FVector AAquilaMachineShop::PilotPosition() const
{
    return Body->GetComponentTransform().TransformPosition(AquilaCrewArt::Optic(Glacier)*100.);
}

void AAquilaMachineShop::Build(const FAquilaDuelWing& W)
{
    Glacier=W.bGlacier;
    bCrewArt=AquilaCrewArt::Installed(Glacier);
    Target=FMath::Max(0,W.Job==INDEX_NONE ? W.Vacancy() : W.Job);
    Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    Tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Metal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_Hull.M_Hull"));
    auto* Light=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_Glow.M_Glow"));
    const FLinearColor Colors[]={
        {.013f,.026f,.042f},{.045f,.076f,.108f},{.13f,.19f,.24f},{.33f,.43f,.51f},
        Glacier ? FLinearColor(.025f,.32f,.51f) : FLinearColor(.78f,.245f,.042f),
        {.99f,.52f,.055f},{.74f,.92f,1.f},{.06f,.72f,1.f},{1.f,.32f,.04f},{.023f,.12f,.175f}};
    for (int32 I=0;I<UE_ARRAY_COUNT(Colors);++I)
    {
        auto* M=UMaterialInstanceDynamic::Create(I>=Lamp ? Light : Metal,this);
        M->SetVectorParameterValue(TEXT("Color"),Colors[I]);
        M->SetScalarParameterValue(TEXT("Glow"),I==Glass ? .75f : 1.85f);
        Finish.Add(M);
    }
    MakeHall(W);
    if (bCrewArt)
    {
        for (const TCHAR* Piece : {TEXT("Landing"),TEXT("ShopLiner"),TEXT("Guide"),TEXT("Ribs")})
            Visual(Piece);
    }
    MakeTrolley(W);
    if (W.MountJob!=INDEX_NONE || !W.EmptyMounts.IsEmpty())
        MakeDispatch(W.MountJob!=INDEX_NONE ? W.MountJob : W.EmptyMounts[0]);
    MakeFixtures(W);

    // The first shop frame can already accept an order. Prioritize this room,
    // including the hidden assembly pieces, without waiting on the game thread.
    TInlineComponentArray<UStaticMeshComponent*> Meshes(this);
    for (auto* Mesh : Meshes)
        if (Mesh->IsPSOPrecaching())
            Mesh->CheckPSOPrecachingAndBoostPriority(EPSOPrecachePriority::Highest);

    UE_LOG(LogTemp,Display,TEXT("Shop clearances | %s | envelope %.2f x %.2f x %.2f m | fits=%d | berth=%d"),
        W.Carrier(),Envelope.X,Envelope.Y,Envelope.Z,Fits(),Target+1);
}

void AAquilaMachineShop::MakeHall(const FAquilaDuelWing& W)
{
    const auto Accent=Glacier ? Ice : Gold;
    const auto Ink=Glacier ? FColor(119,228,255) : FColor(255,185,85);
    const auto White=FColor(217,241,255);
    const auto R=FRotator::ZeroRotator;
    // A narrow shop widens only behind the partition for the neighbouring survivor.
    for (const double Z : {-0.46,FAquilaShopRoute::Ceiling-.4})
    {
        Block({32,0,Z},{136,76,.8},Z<0 ? Shadow : Iron);
        Block({66,58,Z},{68,40,.8},Z<0 ? Shadow : Iron);
    }
    for (int32 I=-4;I<=11;++I)
    {
        const double X=8.*I+3.;
        for (int32 J=-4;J<=4;++J)
            Block({X,J*8.,-.15},{7.86,7.84,.29},(I+J)%3==0 ? Iron : Steel);
        for (double S : {-1.,1.})
        {
            Block({X,S*10.,.045},{7.72,.64,.11},Shadow);
            Block({X,S*10.,.108},{7.7,.25,.045},Panel);
            Block({X,S*10.7,.035},{6.6,.11,.05},Accent);
            Block({X,S*21.,.03},{7.95,.21,.06},Stripe);
            Block({X,S*20.4,.03},{4.8,.12,.05},Panel);
            if (bCrewArt) continue;
            Block({X,S*17.,23.9},{7.7,1.65,1.25},Shadow);
            Block({X,S*17.,23.23},{6.5,.72,.12},Lamp);
        }
        if (!bCrewArt) Block({X,0,24.3},{.82,76.,1.},Steel);
        Block({X,0,.016},{2.,.19,.032},Stripe);
    }
    for (double End : {-35.,99.})
    {
        const double S=End<0. ? 1. : -1.;
        if (End<0.)
        {
            // Split the end wall around the 4.6 m entrance. The ramp meets the gallery at 8 m.
            Block({End,4.65,12.5},{1.,66.7,25.},Iron,nullptr,R,true);
            Block({End,-35.65,12.5},{1.,4.7,25.},Iron,nullptr,R,true);
            Block({End,WalkY,3.75},{1.,4.6,7.5},Iron,nullptr,R,true);
            Block({End,WalkY,18.5},{1.,4.6,13.},Iron,nullptr,R,true);
            // Keep the entrance completely unmarked. All lettering sits on a solid wall.
            if (!bCrewArt)
                Sign(TEXT("MACHINE SHOP"),{-35.53,0.,11.},1.66,180,White);
        }
        else Block({End,20.,12.5},{1.,116.,25.},Iron,nullptr,R,true);
        if (bCrewArt) continue;
        for (int32 I=End<0. ? -3 : -4;I<=(End<0. ? 3 : 9);++I)
        {
            const double Y=8.*I;
            Block({End+S,Y,12.},{1.6,1.8,24.},Steel);
            Block({End+1.85*S,Y,11.},{.22,.84,14.},Paint);
            Block({End+2.*S,Y,14.},{.18,.2,6.},Lamp);
            Block({End+.7*S,Y+4.,16.},{.6,5.8,4.},Glass);
            Block({End+S,Y+4.,13.8},{.3,6.,.19},Accent);
        }
        Block({End+2.4*S,0.,8.},{.7,38.,9.},Shadow);
        Block({End+2.85*S,0.,11.7},{.2,37.,.15},Accent);
        Sign(End<0 ? TEXT("M A C H I N E    S H O P") : TEXT("F L I G H T    D E C K"),
            {End+3.*S,0.,8.4},3.2,End<0 ? 0 : 180,White);
        Sign(FString(W.Carrier()).ToUpper(),{End+3.*S,0.,5.2},1.4,End<0 ? 0 : 180,Ink);
    }
    for (double Y : {-37.,37.})
    {
        const double S=Y<0. ? 1. : -1.;
        for (int32 I=-3; I<=7; ++I)
        {
            const double X=12.*I+6.;
            if (Y>0 && X>32.) continue;
            if (bCrewArt)
            {
                Block({X,Y-S*.7,12.5},{12.,.6,25.},Iron,nullptr,R,true);
                continue;
            }
            Block({X,Y,12.5},{12.,1.,25.},Iron,nullptr,R,true);
            Block({X,Y+S,11.},{11.6,1.,9.},Shadow);
            for (int32 K=-1;K<=1;++K)
            {
                Block({X+K*3.4,Y+S*1.65,12.},{3.1,.35,3.4},Glass);
                Block({X+K*3.4,Y+S*1.9,13.6},{2.95,.08,.15},Lamp);
            }
            for (double H : {5.,16.,20.})
                Block({X,Y+S*1.6,H},{12.,.62,.45},H==16. ? Paint : Steel);
            Block({X-5.6,Y+S*2.,12.},{1.2,2.,24.},Steel);
            Block({X-5.6,Y+S*2.9,12.},{.34,.3,8.},Accent);
            if (I!=-3 || Y>0.) Block({X-5.6,Y+S*5.,21.3},{1.1,1.35,9.},Panel,nullptr,FRotator(0,0,45.*S));
        }
    }
    // A raised crew gallery has its own opening beside the moving freight doors.
    auto* WalkFloor=Block({32,WalkY,WalkZ-.22},{128.,5.8,.44},Steel,nullptr,R,true);
    WalkFloor->SetVisibility(!bCrewArt);
    for (double S : {-1.,1.})
    {
        const double Y=WalkY+S*2.78;
        auto* Guard=Block({32,Y,WalkZ+.56},{128.,.17,1.12},Shadow,nullptr,R,true);
        Guard->SetVisibility(false);
        if (!bCrewArt)
        {
            Block({32,Y,WalkZ+.15},{128.,.17,.3},Shadow);
            Block({32,Y,WalkZ+1.14},{128.,.21,.09},Paint);
            Block({32,Y,WalkZ+.8},{128.,.19,.055},Accent);
            Block({32,WalkY+S*2.28,WalkZ+.012},{128.,.1,.024},Stripe);
        }
        if (S>0.) Block({95.85,WalkY,WalkZ+.75},{.3,5.8,1.5},Steel,nullptr,R,true);
    }
    if (!bCrewArt) for (int32 I=0;I<32;++I)
    {
        const double X=4.*I-30.;
        Block({X,WalkY,WalkZ+.01},{3.91,3.9,.02},Iron);
        Block({X,WalkY,WalkZ+.028},{1.6,.06,.025},Lamp);
        Block({X,WalkY+2.8,4.6},{.22,.22,9.2},Panel);
        Block({X,WalkY-2.8,8.55},{.22,.22,1.2},Panel);
    }
    // The gallery remains open alongside the moving freight leaves.
    Block({32.,0.,22.15},{2.8,55.,5.7},Iron);
    Block({32.,52.,12.5},{2.,50.,25.},Steel,nullptr,R,true);
    Block({65.,78.,12.5},{68.,1.,25.},Iron,nullptr,R,true);
    Sign(FString::Printf(TEXT("BERTH    %02d"),Target+1),{68.,77.46,10.35},2.0,-90.,White);
    for (int32 I=0;I<2;++I)
    {
        const double S=I ? 1. : -1.;
        Block({32.,S*24.6,10.},{3.,5.,20.},Shadow);
        Block({32.,S*22.5,9.7},{3.1,.6,19.4},Accent);
        // Five interleaved leaves stack inside each jamb, clear of the crew passage.
        for (int32 K=0;K<5;++K)
        {
            auto* Leaf=Node();
            Door[I*5+K]=Leaf;
            Block({0,0,9.55},{.32,4.41,19.1},Iron,Leaf);
            Block({0,0,6.},{.4,4.38,1.25},Paint,Leaf);
            Block({0,-S*2.,9.55},{.42,.18,18.9},K==0 ? Lamp : Steel,Leaf);
        }
        for (double End : {-1.,1.})
            for (int32 K=-4;K<=4;++K)
                Block({Dock+End*21.8,K*4.,.13},{.5,2.,.12},Accent);
    }
    // A second parked craft is a surviving neighbour, never a free replacement.
    const int32 Other=Target^1;
    Block({Dock,52.,.12},{46.,45.,.34},Steel);
    if (W.Slots.IsValidIndex(Other) && W.Slots[Other].Leg==EAquilaEscortLeg::Berthed)
    {
        auto* Ship=NewObject<UStaticMeshComponent>(this);
        Ship->SetupAttachment(RootComponent);
        Ship->SetStaticMesh(AquilaHulls::LoadRigPart(Glacier,TEXT("FighterHull"),bCrewArt ? TEXT("Crew") : TEXT("Fighter")));
        if (bCrewArt) Visual(TEXT("Pilot"),Ship);
        const double Stand=Ship->GetStaticMesh() ? 1.95-Ship->GetStaticMesh()->GetBoundingBox().Min.Z*.01 : 7.8;
        Ship->SetRelativeLocation(FVector(Dock,52.,Stand)*100.);
        Ship->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Ship->RegisterComponent();
        Block({Dock,52.,1.12},{24.,14.,1.66},Iron);
        for (double X : {-7.,7.})
        {
            Block({Dock+X,52.,2.5},{2.5,10.,2.1},Steel);
            Block({Dock+X,45.,1.23},{2.5,.12,.3},Accent);
        }
    }
}

void AAquilaMachineShop::MakeTrolley(const FAquilaDuelWing& W)
{
    Cart=Node();
    const EFinish Accent=Glacier ? Ice : Gold;
    if (bCrewArt) Visual(TEXT("Cradle"),Cart);
    else
    {
        Block({0,0,.99},{32.,19.,1.19},Shadow,Cart);
        Block({0,0,1.64},{31.6,17.6,.44},Steel,Cart);
        Block({0,0,2.23},{24.,7.2,.82},Shadow,Cart);
        for (double X : {-7.,7.})
        {
            Block({X,0,3.1},{2.8,11.,2.45},Iron,Cart);
            Block({X,0,4.32},{3.1,11.3,.32},Paint,Cart);
            Block({X,0,3.1},{1.4,11.2,.45},Accent,Cart);
        }
        for (double S : {-1.,1.})
        {
            Block({0,S*9.65,1.22},{34.,1.7,1.75},Paint,Cart);
            Block({0,S*10.54,1.35},{31.,.08,.23},Accent,Cart);
            Block({0,S*4.6,2.23},{24.,2.,.75},Iron,Cart);
            for (int32 K=-3;K<=3;++K)
            {
                Block({K*4.8,S*10.,.66},{1.14,1.14,1.74},Shadow,Cart,FRotator(0,0,90),false,true);
                Block({K*4.8,S*10.9,.66},{.8,.8,.1},Panel,Cart,FRotator(0,0,90),false,true);
                Block({K*4.8,S*10.99,.66},{.36,.36,.09},Gold,Cart,FRotator(0,0,90),false,true);
            }
            Block({S*16.1,0,1.04},{.45,18.,1.55},Iron,Cart);
            for (int32 K=-10;K<=10;++K)
                Block({S*16.35,K*.78,1.04},{.06,.32,1.23},Stripe,Cart,FRotator(0,0,-34));
        }
    }
    Gantry=Node();
    Curtain=Node(Gantry);
    for (double S : {-1.,1.})
    {
        // Overhead carriage keeps the crew's sight line and the freight lane clear.
        Block({0,S*25.,23.75},{50.,1.8,1.65},Shadow);
        Block({0,S*25.,22.9},{50.,.65,.32},Panel);
        Block({0,S*25.,22.2},{3.9,3.4,1.4},Paint,Gantry);
        Block({0,S*25.,21.5},{3.9,3.5,.22},Accent,Gantry);
        Block({0,S*21.,10.},{.12,.12,16.},Ice,Curtain);
        for (int32 K=-3;K<=3;++K)
        {
            Block({K*7.5,S*27.5,22.8},{.27,.27,5.},Panel);
            Block({K*7.5,S*27.5,22.5},{4.7,1.4,.54},Iron);
            Block({K*7.5,S*27.5,22.18},{3.8,.55,.09},Lamp);
        }
    }
    Block({0,0,21.},{2.85,53.,1.7},Paint,Gantry);
    Block({0,0,19.75},{2.1,44.,.98},Shadow,Gantry);
    Block({0,0,19.13},{.36,40.,.22},Ice,Curtain);
    for (int32 I=-3;I<=3;++I)
    {
        Block({0,I*5.,18.8},{1.75,2.9,1.25},Steel,Gantry);
        Block({0,I*5.,18.07},{1.28,2.2,.22},Accent,Gantry);
    }
    auto Craft=[&](USceneComponent* Parent,const TCHAR* Key)
    {
        if (bCrewArt) return Visual(Key,Parent);
        auto* Mesh=NewObject<UStaticMeshComponent>(this);
        Mesh->SetupAttachment(Parent);
        Mesh->SetStaticMesh(AquilaHulls::LoadRigPart(Glacier,Key,TEXT("Fighter")));
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        Mesh->RegisterComponent();
        return Mesh;
    };
    Body=Craft(Cart,TEXT("FighterHull"));
    if (bCrewArt)
    {
        Pilot=Visual(TEXT("Pilot"),Body);
        Pilot->SetVisibility(false);
    }
    if (Body->GetStaticMesh())
    {
        const auto Bounds=Body->GetStaticMesh()->GetBoundingBox();
        Envelope=Bounds.GetSize()*.01;
        Lift=2.65-Bounds.Min.Z*.01;
    }
    Body->SetRelativeLocation({0.,0.,Lift*100.});
    const TCHAR* Pieces[]={TEXT("FighterBody"),TEXT("FighterStarboard"),TEXT("FighterPort")};
    for (int32 I=0;I<3;++I)
    {
        Mount[I]=Node(Cart);
        Section[I]=Craft(Mount[I],Pieces[I]);
    }
}

bool AAquilaMachineShop::Fits() const
{
    if (!Body->GetStaticMesh()) return false;
    for (const auto& Piece : Section) if (!Piece->GetStaticMesh()) return false;
    const auto Box=Body->GetStaticMesh()->GetBoundingBox();
    return Box.Min.Y>-2190 && Box.Max.Y<2190 && Box.Max.Z+Lift*100.<1900 &&
           Box.Min.X>-2700 && Box.Max.X<2700;
}

double AAquilaMachineShop::CartPosition(double Work)
{
    return Dock*ShopEase(Work,13.,25.);
}

void AAquilaMachineShop::Display(const FAquilaDuelWing& W,UCameraComponent& Camera,bool DeckView)
{
    const bool Ordered=W.Job!=INDEX_NONE;
    const bool Dispatch=W.MountJob!=INDEX_NONE;
    const double T=W.Work;
    Travel=Dispatch ? 11.*ShopEase(T,10.,18.) : CartPosition(T);
    Cart->SetRelativeLocation({Travel*100.,0.,0.});
    const bool Stocked=W.Slots.IsValidIndex(Target) && W.Slots[Target].Leg==EAquilaEscortLeg::Berthed;
    if (Stocked && !Ordered) Body->SetRelativeLocation({(Dock-Travel)*100.,0.,Lift*100.});
    Body->SetVisibility(Stocked || (Ordered && T>=9.));
    // The pilot has a separate mesh and can finish loading before the hull.
    if (Pilot) Pilot->SetVisibility(Stocked && !W.InProgress() && Body->GetSceneProxy()!=nullptr);
    if (Cargo)
    {
        Cargo->SetVisibility(Dispatch,true);
        Accepted->SetVisibility(Dispatch && !W.InProgress(),true);
        const double Transfer=ShopEase(T,18.,26.);
        Cargo->SetRelativeLocation({Travel*100.,2370.*Transfer,450.+60.*FMath::Sin(PI*Transfer)});
        Cover->SetRelativeLocation({0.,0.,425.*(1.-ShopEase(T,1.,9.))});
    }
    UpdateFixtures(W);
    for (int32 I=0; I<3; ++I)
    {
        const double Side=I==1 ? 1. : I==2 ? -1. : 0.;
        const double Join=ShopEase(T,1.+I*1.65,4.8+I*1.65);
        Section[I]->SetVisibility(Ordered && T<9.);
        Mount[I]->SetRelativeLocation(FVector(0.,Side*4.*(1.-Join),Lift+(I ? 4. : 2.8)*(1.-Join))*100.);
    }
    const double Sweep=ShopEase(T,4.3,11.9);
    Gantry->SetRelativeLocation({-2200.+4400.*Sweep,0.,0.});
    Curtain->SetVisibility(T>4.3 && T<11.9,true);
    const double Open=Dispatch ? 0. : ShopEase(T,10.,13.);
    for (int32 I=0;I<2;++I)
        for (int32 K=0;K<5;++K)
            Door[I*5+K]->SetRelativeLocation({3100.+K*50.,(I ? 1. : -1.)*FMath::Lerp(220.+440.*K,2440.,Open),0.});
    FVector Eye,Focus;
    if (!DeckView && !W.HasOrder())
    {
        FrameCounter(Camera);
        return;
    }
    if (Dispatch && !DeckView)
    {
        const double Transfer=ShopEase(T,18.,26.);
        Eye={Travel+12.-18.*Transfer,-24.+26.*Transfer,14.8};
        Focus={Travel,23.7*Transfer,9.4};
    }
    else if (DeckView)
    {
        Eye={92.,-26.,18.};
        Focus={FMath::Clamp(Travel,48.,Dock),1.,6.};
    }
    else if (Travel<10.)
    {
        Eye={23.-6.*ShopEase(T,0.,14.),-32.,18.6};
        Focus={Travel,0.,Ordered ? Lift : 5.};
    }
    else
    {
        Eye={FMath::Max(53.,Travel+24.),-29.,18.};
        Focus={FMath::Max(Travel,19.),0.,Lift-.75};
    }
    Camera.SetWorldLocationAndRotation(GetActorTransform().TransformPosition(100.*Eye),
        GetActorTransform().TransformVectorNoScale(Focus-Eye).Rotation());
}
