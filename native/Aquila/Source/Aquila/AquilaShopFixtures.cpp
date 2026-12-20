#include "AquilaMachineShop.h"
#include "AquilaDuelWing.h"
#include "AquilaInspection.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace AquilaShopFixtures
{
    // Metres. Clamp the workbench to the far side of the gallery rail.
    // The observer stands on the gallery and faces +Y, so +X is screen left.
    constexpr double X=FAquilaShopRoute::Counter, Y=-27.34, Z=9.57, Spacing=2.53;
    constexpr int32 Steps=12;
}

FVector AAquilaMachineShop::OrderPoint(bool Turret) const
{
    using namespace AquilaShopFixtures;
    return Point(X+(Turret ? -Spacing : Spacing),Y,Z+.55);
}

FVector AAquilaMachineShop::StockPoint() const
{
    using namespace AquilaShopFixtures;
    return Point(X,Y,Z+.42);
}

FVector AAquilaMachineShop::OrderBadge(bool Turret) const
{
    using namespace AquilaShopFixtures;
    return Point(X+(Turret ? -Spacing : Spacing),Y-.843,Z-.18);
}

FVector AAquilaMachineShop::StockBadge() const
{
    using namespace AquilaShopFixtures;
    return Point(X,Y-.843,Z-.18);
}

void AAquilaMachineShop::FrameCounter(UCameraComponent& Camera) const
{
    using namespace AquilaShopFixtures;
    Camera.SetWorldLocationAndRotation(Point(X,-33.2,11.77),
        GetActorTransform().TransformRotation(FRotator(-13.8,90.,0.).Quaternion()));
}

void AAquilaMachineShop::MakeFixtures(const FAquilaDuelWing& W)
{
    using namespace AquilaShopFixtures;
    const auto Accent=Glacier ? Ice : Gold;
    const auto R=FRotator::ZeroRotator;
    // Recessed equipment lockers along the aft bulkhead. The gallery opening
    // and the crew route remain clear on the other side of the end wall.
    for (int32 I=-3;I<5;++I)
    {
        const double Row=I*7.7;
        Block({-34.27,Row,10.},{.38,7.5,19.95},Shadow);
        Block({-34.,Row-3.68,10.},{.77,.62,19.8},Steel);
        Block({-33.59,Row-3.68,8.},{.11,.15,10.},Accent);
        Block({-33.95,Row,3.5},{.3,6.8,6.3},Steel);
        Block({-33.75,Row,5.91},{.1,6.7,.46},Paint);
        Block({-33.91,Row,15.7},{.82,6.79,1.8},Panel);
        Block({-33.46,Row,15.21},{.13,5.6,.31},Lamp);
        for (int32 N=-2;N<=2;++N)
        {
            Block({-33.88,Row+1.24*N,10.8},{.55,.94,6.97},Iron);
            Block({-33.54,Row+1.24*N,12.85},{.12,.83,.44},N==0 ? Accent : Steel);
        }
    }
    auto* Bench=Node();
    Bench->SetRelativeLocation(FVector(X,Y,Z)*100.);
    CounterDisplay=Node(Bench);
    Block({0,0,-.47},{7.4,1.41,.21},Shadow,Bench);
    Block({0,-.71,-.48},{7.2,.055,.062},Paint,Bench);
    for (int32 I=-1;I<=1;++I)
    {
        const bool Ready=I ? W.CanOrder(I<0) : W.HasParts();
        const auto Band=Ready ? Accent : Iron;
        auto* Pedestal=Node(Bench);
        Pedestal->SetRelativeLocation({I*Spacing*100.,0,0});
        Block({0,0,-.22},{1.88,1.51,.39},Iron,Pedestal);
        Block({0,0,-.045},{1.94,1.56,.07},Steel,Pedestal);
        Block({0,-.79,-.18},{.47,.08,.41},Steel,Pedestal,FRotator(0.,0.,24.));
        Block({0,-.84,-.16},{.41,.055,.36},Shadow,Pedestal,FRotator(0.,0.,24.));
        for (double S : {-1.,1.})
        {
            Block({S*.76,-.51,-1.07},{.19,.24,1.23},Steel,Pedestal,FRotator(0.,0.,-20.));
            Block({S*.76,-.66,-.65},{.22,.27,.2},Paint,Pedestal);
            Block({S*.55,-.762,-.18},{.49,.02,.056},Band,Pedestal);
            Block({S*.89,-.76,-.19},{.11,.063,.32},Panel,Pedestal);
        }
        auto* Stand=Node(CounterDisplay);
        Stand->SetRelativeLocation({I*Spacing*100.,0,0});
        if (!I)
        {
            // A single open crate with three precision spools and a rack of ingots.
            Block({0,0,.08},{1.51,1.23,.16},Shadow,Stand);
            if (!Ready) continue;
            Block({0,.56,.5},{1.42,.095,.77},Steel,Stand,FRotator(0.,0.,-12.));
            Block({0,.57,.79},{1.16,.07,.05},Accent,Stand);
            for (double S : {-1.,1.})
            {
                Block({S*.68,0,.3},{.14,1.1,.42},Paint,Stand);
                Block({S*.68,-.54,.31},{.1,.1,.26},Panel,Stand);
            }
            for (int32 K=-1;K<=1;++K)
            {
                const double U=.396*K;
                Block({U,-.12,.42},{.27,.27,.55},Gold,Stand,R,false,true);
                for (double H : {.21,.36,.51,.66})
                    Block({U,-.12,H},{.337,.337,.063},Iron,Stand,R,false,true);
                Block({U,-.12,.71},{.26,.26,.05},Iron,Stand,R,false,true);
                Block({U,-.12,.74},{.16,.16,.026},Lamp,Stand,R,false,true);
                Block({U,.34,.44},{.337,.21,.56},Steel,Stand);
            }
            Block({0,-.55,.23},{1.23,.09,.18},Steel,Stand);
            continue;
        }

        // A bearing and its illuminated lip carry each scale sample.
        Block({0,0,.029},{1.48,1.48,.071},Shadow,Stand,R,false,true);
        Block({0,0,.073},{1.43,1.43,.033},Band,Stand,R,false,true);
        Block({0,0,.1},{1.35,1.35,.054},Steel,Stand,R,false,true);
        Block({0,0,.13},{1.17,1.17,.03},Iron,Stand,R,false,true);
        const int32 Index=I<0 ? 1 : 0;
        auto* Pivot=Node(Stand);
        Samples[Index]=Pivot;
        if (I>0)
        {
            Pivot->SetRelativeLocation({0,0,62.});
            Block({0,0,.31},{.26,.26,.39},Panel,Stand,R,false,true);
            auto* Sample=NewObject<UStaticMeshComponent>(this);
            Sample->SetupAttachment(Pivot);
            Sample->SetStaticMesh(Body->GetStaticMesh());
            Sample->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Sample->SetGenerateOverlapEvents(false);
            Sample->SetCastShadow(false);
            if (const UStaticMesh* Hull=Body->GetStaticMesh())
            {
                const auto Bounds=Hull->GetBoundingBox();
                const double Scale=165./FMath::Max(1.,Bounds.GetSize().GetMax());
                Sample->SetRelativeScale3D(FVector(Scale));
                Sample->SetRelativeLocation(-Bounds.GetCenter()*Scale);
            }
            Sample->RegisterComponent();
            if (bCrewArt) Visual(TEXT("Pilot"),Sample);
        }
        else
        {
            // Twin barrels, elevation trunnions, insulated housings and muzzle collars.
            Block({0,0,.215},{.99,.99,.16},Shadow,Stand,R,false,true);
            Block({0,0,.32},{.81,.81,.082},Panel,Stand,R,false,true);
            Pivot->SetRelativeLocation({-14.,0,62.});
            Block({-.025,0,0},{.68,.72,.45},Steel,Pivot);
            Block({-.105,0,.25},{.48,.48,.09},Panel,Pivot);
            Block({-.13,0,.337},{.32,.33,.098},Iron,Pivot);
            Block({.035,0,.34},{.028,.23,.058},Ready ? Ice : Glass,Pivot);
            for (double S : {-1.,1.})
            {
                Block({-.06,S*.375,-.019},{.53,.112,.36},Paint,Pivot);
                Block({0,S*.454,0},{.24,.24,.072},Shadow,Pivot,FRotator(0.,0.,90.),false,true);
                Block({0,S*.494,0},{.15,.15,.019},Panel,Pivot,FRotator(0.,0.,90.),false,true);
                auto Bore=[&](double U,double D,double L,EFinish Mat)
                {
                    Block({U,S*.183,.04},{D,D,L},Mat,Pivot,FRotator(90.,0.,0.),false,true);
                };
                Bore(.38,.239,.25,Shadow);
                Bore(.502,.224,.05,Band);
                Bore(.704,.151,.41,Panel);
                Bore(.953,.203,.185,Iron);
                Bore(1.045,.196,.029,Panel);
                Bore(1.063,.134,.013,Shadow);
            }
        }
    }
    auto* Light=NewObject<UPointLightComponent>(this);
    Light->SetupAttachment(CounterDisplay);
    Light->SetRelativeLocation({0.,-145.,224.});
    Light->SetIntensityUnits(ELightUnits::Lumens);
    Light->SetIntensity(415.f);
    Light->SetAttenuationRadius(480.f);
    Light->SetCastShadows(false);
    Light->RegisterComponent();

    // Keep the progress strip attached to the moving load. The cart carries
    // fighter deliveries and the sealed case carries turret deliveries.
    for (int32 I=0;I<Steps;++I)
    {
        const double N=I-(Steps-1)*.5;
        DeliveryLights.Add(Block({N*1.86,-11.1,1.42},{1.64,.1,.32},Shadow,Cart));
        if (Cargo) DeliveryLights.Add(Block({N*1.08,-6.26,7.08},{.89,.09,.24},Shadow,Cargo));
    }
}

void AAquilaMachineShop::UpdateFixtures(const FAquilaDuelWing& W)
{
    using namespace AquilaShopFixtures;
    if (CounterDisplay->IsVisible()==W.HasOrder())
        CounterDisplay->SetVisibility(!W.HasOrder(),true);
    if (!W.HasOrder())
    {
        const double T=AquilaInspection::ReducedMotion() ? 0. : GetWorld()->GetTimeSeconds();
        Samples[0]->SetRelativeRotation(FRotator(6.,-148.+(W.CanOrder(false) ? 15.*FMath::Sin(T*.6) : 0.),17.));
        Samples[1]->SetRelativeRotation(FRotator(10.,-32.+(W.CanOrder(true) ? 18.*FMath::Sin(T*.7) : 0.),0.));
        return;
    }
    const int32 Lit=FMath::Clamp(int32(W.Work*Steps/W.DeliverySeconds),0,Steps);
    const bool Turret=W.MountJob!=INDEX_NONE;
    for (int32 I=0;I<Steps;++I)
    {
        auto* Bar=DeliveryLights[Cargo ? I*2+int32(Turret) : I].Get();
        auto* Skin=Finish[I<Lit ? (W.InProgress() ? (Glacier ? Ice : Gold) : Lamp) : Shadow].Get();
        if (Bar->GetMaterial(0)!=Skin) Bar->SetMaterial(0,Skin);
    }
}
