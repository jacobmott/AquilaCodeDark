#include "AquilaCrewArt.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescriptionBuilder.h"
#include "MeshUVChannelInfo.h"
#include "StaticMeshAttributes.h"

namespace
{
// The original gallery, pilot camera and instruments share one eye point.
// Build the replacement around that point in centimetres. Use one mesh so
// small tactical models do not create a component for every gear and finger.
struct FOperatorFrame
{
    enum ECoat { Recess, Carbon, Nickel, Ceramic, Trim, Signal, Light, Count };
    FMeshDescription Data;
    FMeshDescriptionBuilder Builder;
    FPolygonGroupID Groups[Count];
    UStaticMesh* Model;
    const FVector Origin;

    explicit FOperatorFrame(int32 Variant)
        : Model(NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient)),
          Origin(AquilaCrewArt::Optic(Variant==1)*100.)
    {
        const FLinearColor Tint=Variant ? FLinearColor(.04f,.36f,.69f) : FLinearColor(.86f,.19f,.027f);
        const FLinearColor Colors[Count]={
            {.008f,.015f,.026f},{.034f,.064f,.093f},{.23f,.32f,.39f},{.70f,.82f,.86f},Tint,
            Variant ? FLinearColor(.035f,1.42f,1.9f) : FLinearColor(2.2f,.51f,.033f),{2.8f,3.4f,3.6f}
        };
        FStaticMeshAttributes(Data).Register();
        Builder.SetMeshDescription(&Data);
        Builder.SetNumUVLayers(1);
        auto* Metal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_Hull.M_Hull"));
        auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_Glow.M_Glow"));
        for (int32 I=0;I<Count;++I)
        {
            const FName Name(*FString::Printf(TEXT("OperatorFinish%d"),I));
            auto* Surface=UMaterialInstanceDynamic::Create(I<Signal ? Metal : Glow,Model);
            Surface->SetVectorParameterValue(TEXT("Color"),Colors[I]);
            if (I>=Signal) Surface->SetScalarParameterValue(TEXT("Glow"),1.f);
            // Runtime meshes skip the editor's UV density pass. Each unit of
            // planar UV in Facet covers one metre, including the narrow rims.
            auto& Slot=Model->GetStaticMaterials().Emplace_GetRef(Surface,Name);
            Slot.UVChannelData=FMeshUVChannelInfo(100.f);
            Groups[I]=Builder.AppendPolygonGroup(Name);
        }
    }

    using FRim=TArray<FVector,TInlineAllocator<24>>;
    void Facet(ECoat Paint,const FRim& Rim,const FVector& Center)
    {
        const FVector Tangent=(Rim[1]-Rim[0]).GetSafeNormal();
        FVector N=(Tangent^(Rim[2]-Rim[0])).GetSafeNormal();
        const bool Flip=(N | (Rim[0]-Center))>0.;
        if (!Flip) N*=-1.;
        TArray<FVertexInstanceID,TInlineAllocator<24>> IDs;
        for (const FVector& P:Rim)
        {
            auto V=Builder.AppendInstance(Builder.AppendVertex(P+Origin));
            Builder.SetInstanceTangentSpace(V,N,Tangent,1);
            Builder.SetInstanceUV(V,FVector2D(P|Tangent,P|(N^Tangent))*.01);
            IDs.Add(V);
        }
        for (int32 I=1;I+1<IDs.Num();++I)
            Builder.AppendTriangle(IDs[0],IDs[Flip?I+1:I],IDs[Flip?I:I+1],Groups[Paint]);
    }

    void Join(ECoat Paint,const FRim& A,const FRim& B,const FVector& Center)
    {
        for (int32 I=0;I<A.Num();++I)
        {
            const int32 J=(I+1)%A.Num();
            Facet(Paint,{A[I],A[J],B[J],B[I]},Center);
        }
    }

    // Chamfered housings. A second shoulder catches light along the cover plate.
    void Shell(ECoat Paint,FVector C,FVector Size,double Corner=1.,FRotator Aim=FRotator::ZeroRotator)
    {
        const FVector H=Size*.5;
        const double R=FMath::Min(Corner,.8*FMath::Min(H.Y,H.Z));
        const double Edge=FMath::Min(H.X*.55,.36*R);
        const FQuat Q=Aim.Quaternion();
        auto Profile=[&](double X,double Inset)
        {
            const double Y=H.Y-Inset,Z=H.Z-Inset,D=R-Inset*.5;
            FRim Points={{X,Y-D,Z},{X,Y,Z-D},{X,Y,-Z+D},{X,Y-D,-Z},
                         {X,-Y+D,-Z},{X,-Y,-Z+D},{X,-Y,Z-D},{X,-Y+D,Z}};
            for (FVector& P:Points) P=C+Q.RotateVector(P);
            return Points;
        };
        const auto Back=Profile(-H.X,0.),Lip=Profile(H.X-Edge,0.),Front=Profile(H.X,Edge);
        Facet(Paint,Back,C);
        Join(Paint,Back,Lip,C);
        Join(Paint,Lip,Front,C);
        Facet(Paint,Front,C);
    }

    void Shaft(ECoat Paint,FVector A,FVector B,double Radius,int32 Sides=12)
    {
        const FQuat Q=(B-A).ToOrientationQuat();
        FRim Start,End;
        for (int32 I=0;I<Sides;++I)
        {
            const double T=(I+.5)*UE_TWO_PI/Sides;
            const FVector P=Q.RotateVector(FVector(0.,Radius*FMath::Cos(T),Radius*FMath::Sin(T)));
            Start.Add(A+P);
            End.Add(B+P);
        }
        const FVector Mid=(A+B)*.5;
        Facet(Paint,Start,Mid);
        Join(Paint,Start,End,Mid);
        Facet(Paint,End,Mid);
    }

    void Optics()
    {
        // Freestanding sensor block with an exposed spindle and two side drives.
        Shaft(Recess,{0,0,-23},{0,0,-6},4.1);
        for (double Z:{-17.,-14.,-11.}) Shaft(Nickel,{0,0,Z},{0,0,Z+1.25},4.7);
        Shell(Carbon,{-2,0,0},{19,23,16},4.);
        Shell(Ceramic,{-1,0,4.8},{21,26,10},3.);
        Shell(Trim,{-1,0,9.65},{17,4,.8},.3);
        Shell(Recess,{6,0,0},{8.5,24,13.7},3.);
        Shell(Nickel,{-3.,0.,-7.},{12.,17.,3.},1.);
        for (double S:{-1.,1.})
        {
            Shaft(Recess,{-2,10*S,0},{-2,13*S,0},6.);
            Shaft(Nickel,{-2,13*S,0},{-2,14*S,0},4.35);
            Shaft(Trim,{-2,14*S,0},{-2,14.7*S,0},3.45);
            Shaft(Carbon,{-2,14.7*S,0},{-2,15*S,0},2.55);
            Shaft(Signal,{-2,15*S,0},{-2,15.25*S,0},1.1);
            Shell(Ceramic,{5.,10.1*S,-4.7},{10.,4.,5.},1.4,FRotator(0.,0.,S*22.));
            for (int32 I=0;I<3;++I)
                Shell(I==0 ? Signal : Nickel,{10.5,S*(8.6+.55*I),2.6-I*1.75},{.7,2.1,.74},.23);
        }
        // Concentric focus rings around a recessed aperture. All stay inside
        // the existing first-person near plane, even with a sideways glance.
        auto Lens=[&](ECoat Paint,double X,double End,double R)
        {
            Shaft(Paint,{X,0,0},{End,0,0},R,24);
        };
        Lens(Nickel,7.,11.2,7.5);
        Lens(Trim,11.2,11.95,6.9);
        Lens(Recess,11.95,12.9,6.25);
        Lens(Signal,12.9,13.15,5.25);
        Lens(Carbon,13.15,13.58,4.48);
        Lens(Nickel,13.58,13.85,3.68);
        Lens(Recess,13.85,14.1,3.23);
        Lens(Signal,14.1,14.45,2.42);
        Lens(Light,14.45,14.64,1.32);
        for (int32 I=0;I<8;++I)
        {
            const FQuat Q(FVector::ForwardVector,I*UE_DOUBLE_PI/4.);
            Shaft(Nickel,Q.RotateVector({12.8,5.83,0}),Q.RotateVector({13.18,5.83,0}),.27,6);
        }
    }

    void Body()
    {
        Shaft(Nickel,{0,0,-30},{0,0,-18},7.);
        Shaft(Trim,{0,0,-20},{0,0,-18},7.5);
        Shell(Carbon,{.8,0,-34},{20,32,25},6.);
        Shell(Nickel,{5,0,-26},{13,36,11},4.);
        Shell(Recess,{10,0,-34},{6,20,18},4.);
        for (int I=0;I<5;++I)
            Shell(I==2 ? Signal : Nickel,{13.,0.,-31.-I*2.1},{1.9,11.-I*.95,1.},.29);
        Shaft(Carbon,{4,0,-69},{1,0,-42},7.);
        for (int I=0;I<4;++I)
            Shaft(Nickel,{2.+I*.5,0,-47.-I*4.},{2.+I*.5,0,-49.-I*4.},8.9);
        Shell(Carbon,{6,0,-68},{19,31,14},4.);
        Shell(Trim,{15.,0,-67.},{2.,12.,6.},2.);
        for (double S:{-1.,1.})
        {
            Shell(Ceramic,{9.,11.6*S,-32.},{8.5,12.,18.},3.6,FRotator(-9.,-12.*S,12.*S));
            Shell(Trim,{13.,11.4*S,-32.},{2.2,3.,13.},.6,FRotator(-9.,-12.*S,12.*S));
            Shaft(Nickel,{1.,14.*S,-40.},{8.,10.*S,-64.},1.4);
            Shaft(Carbon,{1.,14.*S,-40.},{5.,11.7*S,-54.},2.45);
            const FVector Arm(0,20*S,-28),Elbow(6.,23.5*S,-55.),Wrist(34.,22*S,-46.);
            auto Joint=[&](FVector At,double Radius)
            {
                const FVector Axis(0,S,0);
                Shaft(Carbon,At-Axis*4.,At+Axis*4.,Radius);
                Shaft(Nickel,At+Axis*4.,At+Axis*5.,Radius*.82);
                Shaft(Recess,At+Axis*5.,At+Axis*5.4,Radius*.62);
                Shaft(Trim,At+Axis*5.4,At+Axis*5.9,Radius*.4,6);
            };
            Joint(Arm,7.);
            Joint(Elbow,5.8);
            Shell(Ceramic,{0.,21.*S,-24.},{17.,12.,11.},3.2);
            Shell(Trim,{8.45,21.*S,-24.},{1.5,8.3,3.8},1.);
            Shell(Signal,{9.25,21.*S,-24.},{.6,4.9,.96},.3);
            for (double K:{-1.,1.})
            {
                const FVector Rail(K*2.95,0,0);
                Shaft(Nickel,Arm+Rail,Elbow+Rail,1.6);
                Shaft(Carbon,Arm+Rail,FMath::Lerp(Arm,Elbow,.58)+Rail,2.42);
                Shaft(Nickel,Elbow+FVector(0,K*2.7,0),Wrist+FVector(0,K*2.7,0),1.48);
            }
            Shell(Ceramic,{22.,22.6*S,-49.25},{15.,10.,9.6},2.,FRotator(18.,0.,0.));
            Shell(Trim,{24.,22.6*S,-49.},{2.3,10.4,10.},1.8,FRotator(18.,0.,0.));
            Shaft(Recess,Wrist-FVector(3.,0.,1.),Wrist+FVector(3.,0.,1.),4.2);
            Shell(Nickel,{37.,22.7*S,-43.},{6.,8.,9.},1.8);
            // Independently linked fingers wrap around the existing control sticks.
            for (int32 I=0;I<3;++I)
            {
                const double Z=-40.6-I*2.55;
                Shaft(Carbon,{37.,25.*S,Z},{42.1,25.3*S,Z},1.15,8);
                Shaft(Ceramic,{42.1,25.3*S,Z},{44.,21.*S,Z-.6},1.08,8);
            }
            Shaft(Carbon,{37.,20.*S,-43.},{40.,19.*S,-38.},1.55,8);
            const FVector Hip(8.,10.*S,-69.),Knee(50.,13.*S,-65.);
            const FVector Ankle(69.,13.*S,-104.);
            Joint(Knee,7.2);
            Shaft(Carbon,Hip,Knee,6.3);
            Shaft(Nickel,Knee,Ankle,4.5);
            Shaft(Carbon,Knee,FMath::Lerp(Knee,Ankle,.62),5.7);
            Shell(Ceramic,{26.,12.*S,-67.},{24.,14.,14.},4.,FRotator(6.,0.,0.));
            Shell(Ceramic,Knee+FVector(5,0,0),{8.,12.,12.},3.);
            Shell(Carbon,Ankle+FVector(4.,0.,-3.),{23.,12.,9.},2.4);
        }
    }

    UStaticMesh* Assemble()
    {
        Optics();
        Body();
        UStaticMesh::FBuildMeshDescriptionsParams Params;
        Params.bFastBuild=true;
        Params.bMarkPackageDirty=false;
        Params.bCommitMeshDescription=false;
        return ensure(Model->BuildFromMeshDescriptions({&Data},Params)) ? Model : nullptr;
    }
};
}

UStaticMesh* AquilaCrewArt::Operator(int32 Variant)
{
    check(IsInGameThread() && Variant>=0 && Variant<2);
    static TWeakObjectPtr<UStaticMesh> Cache[2];
    if (auto* Mesh=Cache[Variant].Get()) return Mesh;
    auto* Built=FOperatorFrame(Variant).Assemble();
    Cache[Variant]=Built;
    return Built;
}
