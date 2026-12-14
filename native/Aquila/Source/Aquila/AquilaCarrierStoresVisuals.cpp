#include "AquilaFlightPawn.h"
#include "AquilaFighterHull.h"
#include "AquilaCrewArt.h"
#include "AquilaGameMode.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
UStaticMeshComponent* FighterPart(AActor& Owner,USceneComponent* Parent,UStaticMesh* Asset,UMaterialInterface* Override=nullptr)
{
    auto* Mesh=NewObject<UStaticMeshComponent>(&Owner);
    Mesh->SetupAttachment(Parent);
    Mesh->SetStaticMesh(Asset);
    Mesh->SetRelativeScale3D(FVector(.01)); // Imported centimetres to fighter metres.
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    if (Override) for (int32 I=0; I<Mesh->GetNumMaterials(); ++I) Mesh->SetMaterial(I,Override);
    Mesh->RegisterComponent();
    return Mesh;
}

UProceduralMeshComponent* FighterSurface(AActor& Owner,USceneComponent* Parent,UMaterialInterface* Skin,bool Glacier,int32 Piece)
{
    auto* Mesh=NewObject<UProceduralMeshComponent>(&Owner);
    Mesh->SetupAttachment(Parent);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    TArray<FVector> V,N;
    TArray<FVector2D> UV;
    TArray<int32> T;
    for (const auto& F : FAquilaFighterHull::ForShip(Glacier).Faces)
    {
        if (Piece!=INDEX_NONE && Piece!=F.Piece) continue;
        const FVector Normal=FVector::CrossProduct(F.B-F.A,F.C-F.A).GetSafeNormal();
        const int32 I=V.Num();
        for (const FVector P : {F.A,F.B,F.C})
        {
            V.Add(P); N.Add(Normal); UV.Add(FVector2D((P.X+18.)/42.,(P.Y+18.)/36.));
        }
        T.Append({I,I+2,I+1});
    }
    Mesh->CreateMeshSection_LinearColor(0,V,T,N,UV,{},{},false);
    Mesh->SetMaterial(0,Skin);
    Mesh->RegisterComponent();
    return Mesh;
}
}

void AAquilaFlightPawn::BuildFighterModel(int32 Index,bool Glacier,UMaterialInterface* Skin)
{
    constexpr auto Sphere=TEXT("/Engine/BasicShapes/Sphere.Sphere");
    constexpr auto Cylinder=TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
    auto* Frame=NewObject<USceneComponent>(this);
    Frame->SetupAttachment(RootComponent);
    Frame->RegisterComponent();
    EscortModels[Index]=Frame;
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_HullShield.M_HullShield"));
    EscortFields[Index]=UMaterialInstanceDynamic::Create(Material,this);
    if (!FAquilaFighterHull::ForShip(Glacier).StudioSurface.IsEmpty())
    {
        auto* Hull=AquilaHulls::LoadRigPart(Glacier,TEXT("FighterHull"),TEXT("Fighter"));
        const TCHAR* Names[]={TEXT("FighterBody"),TEXT("FighterStarboard"),TEXT("FighterPort")};
        const bool HasCrew=AquilaCrewArt::Installed(Glacier);
        auto* VisibleHull=HasCrew ? AquilaHulls::LoadRigPart(Glacier,TEXT("FighterHull"),TEXT("Crew")) : Hull;
        auto* Intact=FighterPart(*this,Frame,VisibleHull);
        EscortIntact[Index]=Intact;
        if (HasCrew)
        {
            auto* Pilot=FighterPart(*this,Intact,AquilaHulls::LoadRigPart(Glacier,TEXT("Pilot"),TEXT("Crew")));
            Pilot->SetRelativeScale3D(FVector::OneVector);
        }
        for (int32 K=0; K<3; ++K)
            EscortPieces[Index*3+K]=FighterPart(*this,Frame,AquilaHulls::LoadRigPart(Glacier,Names[K],TEXT("Fighter")));
        EscortShields[Index]=FighterPart(*this,Frame,Hull,EscortFields[Index]);
        EscortShields[Index]->SetRelativeScale3D(FVector(.01*AquilaHulls::ShieldScale));
        return;
    }
    for (int32 K=0; K<3; ++K) EscortPieces[Index*3+K]=FighterSurface(*this,Frame,Skin,Glacier,K);
    auto* Middle=EscortPieces[Index*3].Get();
    Shape(Middle,Sphere,{5.,0.,4.1},{14.,5.4,3.1},1);
    Shape(Middle,Sphere,{5.,0.,4.45},{12.5,4.9,2.8},6);
    for (int32 Wing=0; Wing<2; ++Wing)
    {
        const double S=Wing ? -1. : 1.;
        auto* Part=EscortPieces[Index*3+Wing+1].Get();
        Shape(Part,Sphere,{-11.,S*5.9,.9},{13.,3.6,3.},1);
        Shape(Part,Cylinder,{-17.,S*5.9,.9},{2.65,2.65,.5},Glacier ? 2 : 5)->SetRelativeRotation(FRotator(90,0,0));
    }
    EscortShields[Index]=FighterSurface(*this,Frame,EscortFields[Index],Glacier,INDEX_NONE);
    EscortShields[Index]->SetRelativeScale3D(FVector(AquilaHulls::ShieldScale));
}

void AAquilaFlightPawn::RenderFighter(int32 Index,bool Glacier,const FAquilaFighter& F,const FVector& Origin,double Now)
{
    const bool Wreck=F.Leg==EAquilaEscortLeg::Destroyed;
    const bool Visible=F.Flying() || Wreck;
    if (Visible && !EscortModels[Index]) BuildFighterModel(Index,Glacier,ArmorFinish(Glacier,Game()->Campaign.Loadout.ForShip(Glacier).Armor));
    auto* Frame=EscortModels[Index].Get();
    if (!Frame) return;
    if (Frame->IsVisible()!=Visible) Frame->SetVisibility(Visible,true);
    if (!Visible) return;
    const double Unit=FAquilaCarrierStores::FighterMetre(Glacier)*ExteriorScale;
    Frame->SetRelativeTransform(FTransform(F.Attitude,(F.Position-Origin)*ExteriorScale,FVector(Unit)));
    const double Flash=1.-(Now-F.LastGunShot)/.105;
    if (!Wreck && Flash>0.)
    {
        // Move the light to the modeled recess without changing the simulation or its saved outcomes.
        const bool Detailed=EscortIntact[Index] && EscortIntact[Index]->GetNumChildrenComponents()>0;
        const FVector Center=Detailed ? Frame->GetRelativeTransform().TransformPosition(
            AquilaCrewArt::Flash(Glacier,F.GunShots)) : (F.GunPort(Glacier)-Origin)*ExteriorScale;
        const int32 Spark=EscortSparks->AddInstance(FTransform(F.Attitude,Center,FVector(3.2,1.25,1.25)*(Unit*Flash/100.)));
#if WITH_DEV_AUTOMATION_TESTS
        const uint8 Bit=1u<<(2*int32(Glacier)+(F.GunShots%2));
        if (CrewFilmSide!=INDEX_NONE && Detailed && !(FilmedLights & Bit))
        {
            FTransform Instance;
            if (EscortSparks->GetInstanceTransform(Spark,Instance,true))
            {
                const FVector Local=EscortIntact[Index]->GetComponentTransform().InverseTransformPosition(Instance.GetLocation())*.01;
                UE_LOG(LogTemp,Display,TEXT("Inlay light | %s | shot %d | local %.4f %.4f %.4f"),
                    Glacier ? TEXT("Glacier") : TEXT("Delta"),F.GunShots,Local.X,Local.Y,Local.Z);
                FilmedLights|=Bit;
            }
        }
#else
        (void)Spark;
#endif
    }
    const double Age=Wreck ? F.WreckAge : 0.;
    if (EscortIntact[Index] && EscortIntact[Index]->IsVisible()==Wreck) EscortIntact[Index]->SetVisibility(!Wreck,true);
    for (int32 Part=0; Part<3; ++Part)
    {
        const double Side=Part==1 ? 1. : Part==2 ? -1. : 0.;
        auto* Piece=EscortPieces[3*Index+Part].Get();
        Piece->SetVisibility(Wreck || !EscortIntact[Index],true);
        Piece->SetRelativeLocationAndRotation(FVector(-.7+Side*.6,Side*2.7,Side*.8)*Age,
            FRotator((3.-Side*4.)*Age,Side*8.*Age,(5.+Side*7.)*Age));
    }
    auto* Shield=EscortShields[Index].Get();
    const double HitAge=Now-F.LastShieldHit, PassAge=Now-F.LastPass;
    const bool FieldVisible=!Wreck && F.bExposed && (F.Shield>0. || HitAge<.65 || PassAge<.42);
    Shield->SetVisibility(FieldVisible);
    if (FieldVisible)
    {
        auto* Field=EscortFields[Index].Get();
        const FTransform Pose=Frame->GetComponentTransform();
        const FVector P=Pose.TransformPosition(F.ShieldContact), Pass=Pose.TransformPosition(F.PassContact);
        Field->SetVectorParameterValue(TEXT("HitA"),FLinearColor(P.X,P.Y,P.Z));
        Field->SetVectorParameterValue(TEXT("Ages"),FLinearColor(FMath::Min(1.,HitAge/.65),1.,1.));
        Field->SetScalarParameterValue(TEXT("Reach"),Unit*46.);
        Field->SetVectorParameterValue(TEXT("PassA"),FLinearColor(Pass.X,Pass.Y,Pass.Z));
        Field->SetVectorParameterValue(TEXT("PassAges"),FLinearColor(FMath::Min(1.,PassAge/.42),1.,1.));
        Field->SetScalarParameterValue(TEXT("PassRadius"),Unit*5.);
        if (HitAge>=0. && HitAge<.40)
        {
            const auto& Placement=Frame->GetRelativeTransform();
            const FVector Point=Placement.TransformPosition(F.ShieldContact);
            const FVector Normal=Placement.TransformVectorNoScale(F.ShieldContact.GetSafeNormal());
            const double Phase=HitAge/.40, Size=(4.+4.*FMath::Sin(Phase*PI))*Unit;
            const int32 Hit=EscortImpacts->AddInstance(FTransform(FRotationMatrix::MakeFromZ(Normal).ToQuat(),
                Point,FVector(Size,Size,Size*.60)/100.));
            const float Data[]={float(Phase),float(EAquilaBurst::Shield),float(Index+1)};
            EscortImpacts->SetCustomData(Hit,MakeArrayView(Data));
        }
    }
    const double Heat=Wreck ? 1.-Age/7. : 1.-(Now-F.LastHullHit)/.7;
    if (Heat>0.)
    {
        for (int32 K=0; K<(Wreck ? 3 : 1); ++K)
        {
            const auto* Piece=EscortPieces[Index*3+K].Get();
            FVector P=K==0 ? F.HullContact : FVector(-6.,K==1 ? 5. : -5.,1.);
            if (Wreck && EscortIntact[Index])
                P=.01*Piece->GetSocketTransform(TEXT("WreckHeat"),RTS_Component).GetLocation();
            const FVector Hot=Frame->GetRelativeTransform().TransformPosition(Piece->GetRelativeTransform().TransformPositionNoScale(P));
            const double Pulse=.8+.2*FMath::Sin(Now*12.+K);
            EscortSparks->AddInstance(FTransform(FQuat::Identity,Hot,FVector(1.5,.8,1.)*(Heat*Pulse*Unit*.025)));
        }
    }
}

void AAquilaFlightPawn::RenderCarrierStores(const FVector& Origin)
{
    const auto& C=Game()->Campaign;
    const auto* Flight=C.DuelStats && C.DuelStats->Flight && !Game()->bFittingOpen ? &C.DuelStats->Flight.GetValue() : nullptr;
    if (!Flight && !EchoLights) return;
    constexpr auto Sphere=TEXT("/Engine/BasicShapes/Sphere.Sphere");
    constexpr auto Cube=TEXT("/Engine/BasicShapes/Cube.Cube");
    if (!EchoLights)
    {
        auto* Glow=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_Glow.M_Glow")),this);
        Glow->SetVectorParameterValue(TEXT("Color"),FLinearColor(.68f,.18f,1.f));
        Glow->SetScalarParameterValue(TEXT("Glow"),2.5f);
        EchoLights=Instances(Glow,Sphere);
        SeekerLights=Instances(Materials[2],Sphere);
        EscortSparks=Instances(Materials[5],Sphere);
        EscortImpacts=Instances(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_ImpactVolume.M_ImpactVolume")),Sphere);
        EscortImpacts->SetNumCustomDataFloats(3);
        constexpr int32 Slots=2*FAquilaCarrierStores::MaxFighters;
        EscortModels.SetNum(Slots); EscortShields.SetNum(Slots); EscortIntact.SetNum(Slots);
        EscortFields.SetNum(Slots); EscortPieces.SetNum(3*Slots);
        PanelFrames=Instances(Materials[1],Cube);
        PanelLatches=Instances(Materials[7],Cube);
        for (int32 Side=0;Side<2;++Side)
        {
            auto* Skin=ArmorFinish(Side!=0,C.Loadout.ForShip(Side!=0).Armor);
            ReservePanels[Side]=Instances(Skin,Cube);
        }
    }
    EchoLights->ClearInstances();
    SeekerLights->ClearInstances();
    EscortSparks->ClearInstances();
    EscortImpacts->ClearInstances();
    PanelFrames->ClearInstances();
    PanelLatches->ClearInstances();
    for (int32 Side=0;Side<2;++Side)
    {
        auto* Panels=ReservePanels[Side].Get();
        Panels->ClearInstances();
        const auto* Stores=Flight ? &Flight->Stores[Side] : nullptr;
        for (int32 I=0; I<FAquilaCarrierStores::MaxFighters; ++I)
        {
            const int32 Index=Side*FAquilaCarrierStores::MaxFighters+I;
            if (Stores) RenderFighter(Index,Side!=0,Stores->Fighters[I],Origin,C.BattleTime);
            else if (EscortModels[Index]) EscortModels[Index]->SetVisibility(false,true);
        }
        if (!Stores) continue;
        const FVector Center=Side ? C.EnemyPosition : C.ShipPosition;
        if (C.BattleTime<Stores->DecoyUntil && Stores->LastDecoyHit<Stores->DecoyUntil-7.)
        {
            const double Age=C.BattleTime-(Stores->DecoyUntil-7.);
            const double Scatter=FMath::Clamp(Age/.9,0.,1.);
            const FVector Echo=(FMath::Lerp(Center,Stores->DecoyPosition,Scatter)-Origin)*ExteriorScale;
            for (int32 I=0;I<11;++I)
            {
                const double A=I*2.4+Age*.65;
                const FVector Ray(FMath::Cos(A),FMath::Sin(A),.72*FMath::Sin(I*3.7+Age*.4));
                const double Flicker=.65+.35*FMath::Sin(Age*8.+I);
                EchoLights->AddInstance(FTransform(Ray.Rotation(),Echo+Ray*(12.+Scatter*55.),FVector(18.,6.,6.)*(Flicker/100.)));
            }
        }
        if (!C.HullPresent(Side!=0)) continue;
        const auto& Armor=Flight->Protection[Side];
        const FQuat ShipRotation=C.HullFacing(Side!=0).Quaternion();
        for (int32 I=0;I<4;++I)
        {
            if (Armor.ReserveLeft[I]<=0.) continue;
            FVector Normal;
            const FVector Contact=HullContact(Side,Armor.ReserveContact[I]*ExteriorScale,Armor.ReserveDirection[I],Normal,false,true);
            const FQuat Surface=FRotationMatrix::MakeFromZX(Normal,FVector::ForwardVector).ToQuat();
            const double Extension=FMath::SmoothStep(0.,1.,(C.BattleTime-Armor.DeployedAt[I])/1.15);
            for (int32 Tile=-1;Tile<=1;++Tile)
            {
                const FVector Offset(Tile*26.*Extension,0.,3.+2.*(1.-Extension)*FMath::Abs(Tile));
                const FVector Point=(Center-Origin)*ExteriorScale+ShipRotation.RotateVector(Contact+Surface.RotateVector(Offset));
                const FQuat Facing=ShipRotation*Surface;
                PanelFrames->AddInstance(FTransform(Facing,Point,FVector(25.8,35.8,3.)/100.));
                Panels->AddInstance(FTransform(Facing,Point+Facing.GetAxisZ()*1.5,FVector(24.2,33.6,3.)/100.));
                for (double Edge : {-1.,1.})
                    PanelLatches->AddInstance(FTransform(Facing,Point+Facing.RotateVector({0.,Edge*13.3,3.2}),FVector(6.,1.4,.8)/100.));
            }
        }
    }
    if (!Flight) return;
    for (const auto& R : C.Rounds)
    {
        if (!R.bEchoSeeker) continue;
        const FVector Forward=R.Velocity.GetSafeNormal();
        const FVector Point=(R.Position-Origin)*ExteriorScale;
        const double Length=FMath::Min(37.,R.Velocity.Size()*R.Age*ExteriorScale);
        SeekerLights->AddInstance(FTransform(Forward.Rotation(),Point-Forward*(Length*.5),FVector(Length,6.5,6.5)/100.));
    }
}
