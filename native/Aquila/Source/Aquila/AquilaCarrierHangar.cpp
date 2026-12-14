#include "AquilaBoardingBay.h"
#include "AquilaCarrierLayout.h"
#include "AquilaShopRoute.h"
#include "Camera/CameraTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
using namespace AquilaCarrier;

struct FDeckSurface
{
    TArray<FVector> Points, Normals;
    TArray<int32> Indices;

    void Triangle(FVector A,FVector B,FVector C,FVector Facing,TArray<TArray<FVector>>& Solids)
    {
        FVector N=FVector::CrossProduct(C-A,B-A).GetSafeNormal();
        if (FVector::DotProduct(N,Facing)<0.) { Swap(B,C); N=-N; }
        const int32 First=Points.Num();
        A*=100.; B*=100.; C*=100.;
        Points.Append({A,B,C});
        Normals.Append({N,N,N});
        Indices.Append({First,First+1,First+2});
        // Sixteen centimetres of plate behind each face. Convex collision supports walking and sweeps.
        const FVector Back=N*16.;
        Solids.Add({A,B,C,A-Back,B-Back,C-Back});
    }
    void Quad(FVector A,FVector B,FVector C,FVector D,FVector Facing,TArray<TArray<FVector>>& Solids)
    {
        Triangle(A,B,C,Facing,Solids);
        Triangle(A,C,D,Facing,Solids);
    }
};

struct FBerth
{
    double X, Scale;
    const TCHAR* Name;
};
constexpr FBerth DeltaBerths[]={{75,.68,TEXT("02   TENDER")},{-167,.60,TEXT("03   ESCORT")},
    {-265,.69,TEXT("04   SURVEY")},{-365,.70,TEXT("05   ESCORT")},{-458,.65,TEXT("06   RESEARCH")}};
constexpr FBerth GlacierBerths[]={{79,.64,TEXT("02   TENDER")},{167,.56,TEXT("03   ESCORT")},
    {-164,.48,TEXT("04   SURVEY")},{-255,.59,TEXT("05   ESCORT")},{-346,.58,TEXT("06   RESEARCH")}};
}

FString AAquilaBoardingBay::SurveyShipName(const USceneComponent* Target) const
{
    const int32 Index=StoredShips.IndexOfByPredicate([Target](const auto& Frame){ return Frame.Get()==Target; });
    return Index==INDEX_NONE ? TEXT("Peregrine") : (bDeltaTree ? DeltaBerths : GlacierBerths)[Index].Name;
}

bool AAquilaBoardingBay::OnHangarDeck(FVector WorldLocation) const
{
    const auto P=GetActorTransform().InverseTransformPosition(WorldLocation)/100.;
    const double D=HangarDoorY()-P.Y;
    if (D>=-1. && D<82. && FMath::Abs(P.X)<(D<58. ? 42. : 73.)) return true;
    const auto Rows=AquilaCarrier::Profile(bDeltaTree);
    const auto S=AquilaCarrier::Section(Rows,P.X);
    return P.X>=Rows[0].X && P.X<=Rows.Last().X && D>=S.Outboard && D<=S.Inboard && P.Z<36.;
}

void AAquilaBoardingBay::HangarOverview(FMinimalViewInfo& View) const
{
    const auto Rows=AquilaCarrier::Profile(bDeltaTree);
    const double X=Rows[0].X+10.;
    const auto S=AquilaCarrier::Section(Rows,X);
    const FVector Eye(X,HangarDoorY()-S.Outboard-11.,S.OuterRoof-3.);
    const FVector Target(X+178.,Eye.Y-65.,8.);
    View.Location=Eye*100.;
    View.Rotation=(Target-Eye).Rotation();
    View.FOV=82.;
}

void AAquilaBoardingBay::BuildCarrierHall()
{
    const auto Rows=AquilaCarrier::Profile(bDeltaTree);
    const double Y=HangarDoorY();
    const EFinish Guide=bDeltaTree ? Amber : Ice;
    const FColor White(228,237,243), Signal=bDeltaTree ? FColor(255,208,134) : FColor(153,225,250);
    auto P=[Y](double X,double D,double Z) { return FVector(X,Y-D,Z); };
    FDeckSurface Floor, Roof, Walls;
    TArray<TArray<FVector>> Solids;
    auto Wall=[&](FVector A,FVector B,FVector Toward,double Sill=0.)
    {
        Walls.Quad({A.X,A.Y,Sill},{B.X,B.Y,Sill},B,A,Toward,Solids);
    };
    for (int32 I=1; I<Rows.Num(); ++I)
    {
        const auto& A=Rows[I-1];
        const auto& B=Rows[I];
        const auto AO=P(A.X,A.Outboard,A.OuterRoof), AI=P(A.X,A.Inboard,A.InnerRoof);
        const auto BO=P(B.X,B.Outboard,B.OuterRoof), BI=P(B.X,B.Inboard,B.InnerRoof);
        Roof.Quad(AO,BO,BI,AI,-FVector::UpVector,Solids);
        Floor.Quad(P(A.X,A.Outboard,0),P(B.X,B.Outboard,0),P(B.X,B.Inboard,0),P(A.X,A.Inboard,0),
                   FVector::UpVector,Solids);
        if (A.X>=73. || B.X<=-73.) Wall(AO,BO,-FVector::RightVector);
        // The opening at the rear meets the existing crew passage at its original sill.
        if (A.X==0.) { Wall(AI,P(2.3,192.,32.),FVector::RightVector,4.8); Wall(P(2.3,192.,32.),BI,FVector::RightVector); }
        else if (B.X==0.) { Wall(AI,P(-2.3,192.,32.),FVector::RightVector); Wall(P(-2.3,192.,32.),BI,FVector::RightVector,4.8); }
        else Wall(AI,BI,FVector::RightVector);
        if (I==1) Wall(AO,AI,FVector::ForwardVector);
        if (I==Rows.Num()-1) Wall(BO,BI,-FVector::ForwardVector);

        // Transverse ribs follow both roof facets and meet the walls at each end.
        const int32 Bays=FMath::Max(1,FMath::CeilToInt((B.X-A.X)/19.));
        for (int32 J=0; J<Bays; ++J)
        {
            const double T=(J+.5)/Bays;
            FVector Out=FMath::Lerp(AO,BO,T), In=FMath::Lerp(AI,BI,T), Diagonal=FMath::Lerp(AO,BI,T);
            Out.Z-=.42; In.Z-=.42; Diagonal.Z-=.42;
            for (auto End : {Out,In})
            {
                Beam(End,Diagonal,1.0,.84,Rib,false);
                const auto Mid=FMath::Lerp(End,Diagonal,.22)-FVector(0,0,.49);
                const auto Tip=FMath::Lerp(End,Diagonal,.85)-FVector(0,0,.49);
                Beam(Mid,Tip,.32,.14,Ice,false);
            }
            const double X=In.X, Inner=Y-In.Y;
            Part(P(X,Inner-.25,(In.Z-.3)*.5),{.86,.50,In.Z-.3},Rib,false);
            Part(P(X,Inner-.55,4.),{1.52,.12,.26},Guide,false);
            Beam(P(X,Y-Out.Y+.16,.011),P(X,Inner-.16,.011),.09,.022,Rib,false);
        }
    }
    auto* Liner=NewObject<UProceduralMeshComponent>(this,TEXT("CarrierDeckLiner"));
    Liner->SetupAttachment(RootComponent);
    Liner->SetCollisionProfileName(TEXT("BlockAll"));
    Liner->SetGenerateOverlapEvents(false);
    Liner->bUseComplexAsSimpleCollision=false;
    Liner->bUseAsyncCooking=false;
    const FDeckSurface* Surfaces[]={&Floor,&Roof,&Walls};
    const EFinish Finish[]={FlightDeck,Bulkhead,Bulkhead};
    for (int32 I=0; I<3; ++I)
    {
        const auto& S=*Surfaces[I];
        Liner->CreateMeshSection_LinearColor(I,S.Points,S.Indices,S.Normals,{},{},{},true);
        Liner->SetMaterial(I,Materials[Finish[I]]);
    }
    Liner->SetCollisionConvexMeshes(Solids);
    Liner->RegisterComponent();
    auto Stripe=[&](double X,double D,double W,double L,EFinish Color)
    { Part(P(X,D,.041),{W,L,.035},Color,false); };
    auto Mark=[&](double X,double D,double Scale)
    {
        for (double Side : {-1.,1.})
        {
            Stripe(X+Side*33.*Scale,D, .27,70.*Scale,Marking);
            for (double End : {-1.,1.})
                Stripe(X+Side*27.*Scale,D+End*35.*Scale,12.*Scale,.30,Marking);
        }
        Stripe(X,D,8.*Scale,.32,Guide);
        Stripe(X,D,.32,8.*Scale,Guide);
    };
    Mark(0,137.,1.04);
    for (auto Stand : bDeltaTree ? MakeArrayView(DeltaBerths) : MakeArrayView(GlacierBerths))
    {
        const bool Shift=bShopDeck && Stand.X< -140. && Stand.X> -200.;
        if (Shift) Stand.X=FAquilaShopRoute::StandX;
        const auto Left=AquilaCarrier::Section(Rows,Stand.X-34.*Stand.Scale);
        const auto Right=AquilaCarrier::Section(Rows,Stand.X+34.*Stand.Scale);
        const double D=Shift ? FAquilaShopRoute::StandDepth : FMath::Min(Left.Inboard,Right.Inboard)-46.*Stand.Scale-4.;
        Mark(Stand.X,D,Stand.Scale);
        auto* CraftFrame=BridgeFrame(RootComponent,P(Stand.X,D+61.*Stand.Scale,0.));
        CraftFrame->SetRelativeScale3D(FVector(Stand.Scale));
        StoredShips.Add(CraftFrame);
        Shuttle(CraftFrame,Stand.Name);
        const auto S=AquilaCarrier::Section(Rows,Stand.X);
        const double Yaw=FVector(-(Right.Inboard-Left.Inboard)/(68.*Stand.Scale),1,0).Rotation().Yaw;
        if (!bShopDeck) Sign(Stand.Name,P(Stand.X,S.Inboard-1.05,14.),2.4,Signal,Yaw);
    }
    for (double X=Rows[0].X+12.; X<Rows.Last().X-4.; X+=31.)
    {
        const auto S=AquilaCarrier::Section(Rows,X);
        const double W=S.Inboard-S.Outboard;
        for (double T : {.22,.72})
            Lamp(P(X,S.Outboard+W*T,FMath::Lerp(S.OuterRoof,S.InnerRoof,T)-5.),White,7000.,84.);
        // The outer lane follows the ship's skin. Stored spacecraft sit along the inboard wall.
        if (FMath::Abs(X)>48.)
            Stripe(X,S.Outboard+W*.30,8.,.34,Guide);
    }
    for (double D=92.; D<187.; D+=5.) Stripe(38.,D,.18,3.,Ice);
    for (double X=2.; X<39.; X+=4.) Stripe(X,187.,2.5,.18,Ice);
    if (!bShopDeck)
    {
        Sign(TEXT("01    PEREGRINE"),P(0,191.1,17.),2.55,Signal);
        Sign(TEXT("CREW  /  AIRLOCK"),P(0,191.1,6.7),1.15,White);
    }
}
