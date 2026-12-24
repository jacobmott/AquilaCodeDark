#include "AquilaFlightPawn.h"
#include "AquilaFighterHull.h"
#include "AquilaCrewArt.h"
#include "AquilaEnergyVisuals.h"
#include "AquilaInspection.h"
#include "AquilaTune.h"
#include "AquilaGameMode.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
// The fitted hull differs slightly from the collision study. Project each mark
// onto the visible skin once, then carry it in the rotating fighter frame.
FTransform BreachPose(UStaticMeshComponent* Hull,FVector Point)
{
    const FVector Out=Point.GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
    FVector Normal=Out;
    auto* Body=Hull && Hull->GetStaticMesh() ? Hull->GetStaticMesh()->GetBodySetup() : nullptr;
    if (Body)
    {
        Body->CreatePhysicsMeshes();
        const FVector Start=(Point+Out*4.)*100.;
        double Closest=800.;
        for (const auto& Mesh : Body->TriMeshGeometries)
        {
            Chaos::FReal Depth=0.;
            Chaos::FVec3 Contact,FaceNormal;
            int32 Face=INDEX_NONE;
            if (Mesh->Raycast(Start,-Out,Closest,0.,Depth,Contact,FaceNormal,Face) && Depth>0.)
            {
                Closest=Depth;
                Point=(Start-Out*Depth)*.01;
                Normal=FaceNormal.GetSafeNormal(UE_SMALL_NUMBER,Out);
                if ((Normal | Out)<0.) Normal=-Normal;
            }
        }
    }
    return FTransform(FRotationMatrix::MakeFromZ(Normal).ToQuat(),Point);
}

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
            auto* Pilot=FighterPart(*this,Intact,AquilaCrewArt::Operator(Glacier ? 1 : 0));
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
    // A short, continuous charge at the next alternating port during the long inter-burst reload.
    const double Remaining=F.NextShot-Now;
    const double Lead=AquilaTune::Get(AquilaTune::FightChargeLead)/1000.;
    if (F.Leg==EAquilaEscortLeg::OnStation && F.ShotsLeft>0 && F.LastGunShot>=0. &&
        F.NextShot-F.LastGunShot>1. && Remaining>0. && Remaining<Lead &&
        !(Game()->Arena ? bHideArenaHud : bHideCarrierHud) && !InWalkingRoom() && !AquilaInspection::ReducedMotion())
    {
        const bool Detailed=EscortIntact[Index] && EscortIntact[Index]->GetNumChildrenComponents()>0;
        FVector Port=Detailed ? AquilaCrewArt::Flash(Glacier,F.GunShots+1) :
            F.Attitude.UnrotateVector(F.GunPort(Glacier)-F.Position)/FAquilaCarrierStores::FighterMetre(Glacier);
        if (!Detailed) Port.Y=-Port.Y;
        const double Charge=FMath::SmoothStep(0.,Lead,Lead-Remaining);
        EscortSparks->AddInstance(FTransform(F.Attitude,Frame->GetRelativeTransform().TransformPosition(Port),
            FVector(1.15,.88,.88)*(Unit*Charge/100.)));
    }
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
    const double Ripple=Game()->Arena ? FAquilaFighterArena::RippleSeconds : .65;
    const bool FieldVisible=!Wreck && F.bExposed && (F.Shield>0. || HitAge<Ripple || PassAge<.42);
    Shield->SetVisibility(FieldVisible);
    if (FieldVisible)
    {
        auto* Field=EscortFields[Index].Get();
        const FTransform Pose=Frame->GetComponentTransform();
        const FVector Pass=Pose.TransformPosition(F.PassContact);
        static const FName Hits[]={TEXT("HitA"),TEXT("HitB"),TEXT("HitC")};
        FVector Ages(1.);
        int32 Count=0;
        for (int32 K=F.Impacts.Num()-1; K>=0 && Count<3; --K)
        {
            const auto& B=F.Impacts[K];
            if (B.Kind!=EAquilaBurst::Shield || Now-B.At>=Ripple) continue;
            const FVector P=Pose.TransformPosition(B.Local);
            Field->SetVectorParameterValue(Hits[Count],FLinearColor(P.X,P.Y,P.Z));
            Ages[Count++]=(Now-B.At)/Ripple;
        }
        Field->SetVectorParameterValue(TEXT("Ages"),FLinearColor(Ages.X,Ages.Y,Ages.Z));
        Field->SetScalarParameterValue(TEXT("Reach"),Unit*(Game()->Arena ? 82. : 46.));
        Field->SetVectorParameterValue(TEXT("PassA"),FLinearColor(Pass.X,Pass.Y,Pass.Z));
        Field->SetVectorParameterValue(TEXT("PassAges"),FLinearColor(FMath::Min(1.,PassAge/.42),1.,1.));
        Field->SetScalarParameterValue(TEXT("PassRadius"),Unit*5.);
    }
    RenderFighterImpacts(Index,F,Now);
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
            const double Pulse=AquilaInspection::ReducedMotion() ? .8 : .8+.2*FMath::Sin(Now*12.+K);
            EscortSparks->AddInstance(FTransform(FQuat::Identity,Hot,FVector(1.5,.8,1.)*(Heat*Pulse*Unit*.025)));
        }
    }
}

void AAquilaFlightPawn::RenderFighterImpacts(int32 Index,const FAquilaFighter& F,double Now)
{
    const bool Breakup=F.Leg==EAquilaEscortLeg::Destroyed && F.WreckAge<1.45;
    const bool InArena=Game()->Arena.IsSet();
    if (!Breakup && (F.Impacts.IsEmpty() || Now-F.Impacts.Last().At>=(InArena ? 1.06 : .84))) return;
    const auto& Pose=EscortModels[Index]->GetRelativeTransform();
    const double Scale=Pose.GetScale3D().X/100.;
    auto Cloud=[&](FVector Point,FVector Normal,double Diameter,double Depth,EAquilaBurst Kind,double Phase,float Seed)
    {
        const FQuat Q=Pose.GetRotation()*FRotationMatrix::MakeFromZ(Normal).ToQuat()*FQuat(FVector::UpVector,Seed);
        const int32 Item=EscortImpacts->AddInstance(FTransform(Q,Pose.TransformPosition(Point),
            FVector(Diameter,Diameter,Depth)*Scale));
        const float Data[]={float(Phase),float(Kind),Seed};
        EscortImpacts->SetCustomData(Item,MakeArrayView(Data));
    };
    const bool Still=AquilaInspection::ReducedMotion();
    const bool ShowCues=!(InArena ? bHideArenaHud : bHideCarrierHud) && !InWalkingRoom() && !Still;
    const double ImpactSize=AquilaTune::Get(AquilaTune::FightImpactSize)/100.;
    const double Reach=AquilaTune::Get(AquilaTune::FightSparkReach)/100.;
    const double TravelScale=Still ? .32*FMath::Min(1.,Reach) : Reach;
    auto Fragments=[&](FVector Point,FVector Normal,int32 Count,double Phase,int32 Seed,bool Cool,bool Shatter,bool Skim=false)
    {
        FRandomStream Random(Seed);
        auto* Batch=Cool ? DefensiveBolts.Get() : EscortSparks.Get();
        const int32 Pieces=Still ? FMath::Max(1,Count/3) : Count;
        for (int32 K=0; K<Pieces; ++K)
        {
            const FVector Scatter=Random.VRand();
            const FVector Ray=Skim ? AquilaEnergy::ArmorSpark(Normal,Scatter) :
                (Scatter+Normal*(Cool ? .45 : 1.12)).GetSafeNormal();
            const double Gap=(Shatter ? 71. : 18.)*Random.FRandRange(.45f,1.f)*Phase*(1.-.32*Phase)*TravelScale;
            const double Span=(Shatter ? 6. : Skim ? 4.5 : 3.)*(1.-Phase)*Random.FRandRange(.6f,1.f);
            Batch->AddInstance(FTransform(Pose.GetRotation()*Ray.Rotation().Quaternion(),
                Pose.TransformPosition(Point+Ray*Gap),FVector(1.,.15,.15)*(Span*Scale)));
        }
    };
    for (const auto& B : F.Impacts)
    {
        const bool Blue=B.Kind==EAquilaBurst::Shield, Gold=B.Kind==EAquilaBurst::Armor;
        const double Life=InArena ? (Blue ? .78 : Gold ? .60 : 1.06) : (Blue ? .56 : Gold ? .46 : .84);
        const double Phase=(Now-B.At)/Life;
        if (Phase<0. || Phase>=1.) continue;
        const int32 Seed=Index*7919+FMath::RoundToInt(B.At*120.)+int32(B.Kind);
        const FVector Normal=B.Local.GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
        const double Width=(Blue ? 20. : Gold ? 12. : 17.)*(1.-.62*FMath::Exp(-9.*Phase))*ImpactSize;
        const double Depth=Width*(Blue ? .68 : Gold ? .74 : 1.12);
        Cloud(B.Local+Normal*(Depth*(.13+.1*Phase)),Normal,Width,Depth,B.Kind,Phase,Seed%24);
        Fragments(B.Local,Normal,Gold ? 6 : 9,Phase,Seed,Blue,false,Gold && ShowCues);
    }
    if (!Breakup) return;

    // Same shock front, secondary fireballs and cooling fragments as a carrier loss.
    const FQuat Billboard=RootComponent->GetComponentQuat().Inverse()*
        FRotationMatrix::MakeFromXY(Camera->GetRightVector(),Camera->GetUpVector()).ToQuat();
    auto Flare=[&](FVector P,double Size,double Phase,float Seed,bool Secondary)
    {
        if (Phase>=1.) return;
        const int32 Item=EscortFlares->AddInstance(FTransform(Billboard,Pose.TransformPosition(P),FVector(Size*Scale)));
        const float Data[]={float(Phase),float(EAquilaBurst::Destruction)+(Secondary ? 1.f : 0.f),Seed};
        EscortFlares->SetCustomData(Item,MakeArrayView(Data));
    };
    const double Age=F.WreckAge;
    Flare(FVector::ZeroVector,83.,Age/.69,Index+1,false);
    for (int32 K=0; K<3; ++K)
    {
        const double Phase=(Age-.06-.095*K)/1.18;
        if (Phase<0. || Phase>=1.) continue;
        const FVector P(-12.+11.*K,K==1 ? 3. : -2.,.5);
        const double Size=24.+5.*K;
        Flare(P,Size,Phase/.52,Index+K+2,true);
        const double Width=Size*(1.15-.85*FMath::Exp(-5.*Phase));
        Cloud(P,FVector::UpVector,Width,Width*1.1,EAquilaBurst::Hull,Phase,Index+K+2);
    }
    Fragments(FVector::ZeroVector,FVector::ZeroVector,36,Age/1.45,Index+17,false,true);
}

void AAquilaFlightPawn::RenderArenaEquipment(int32 Side,int32 Index)
{
    const auto& A=Game()->Arena.GetValue();
    if (!A.Pilot(Side).Flying()) return;
    const auto& Pose=EscortModels[Index]->GetRelativeTransform();
    auto* Light=Side ? DefensiveBolts.Get() : FriendlyRounds.Get();
    auto Part=[&Pose](UInstancedStaticMeshComponent* Batch,FVector P,FVector Size,FQuat Facing=FQuat::Identity)
    {
        Batch->AddInstance(FTransform(Pose.GetRotation()*Facing,Pose.TransformPosition(P),Size*Pose.GetScale3D()/100.));
    };
    auto& Poses=ArenaBreachPoses[Side];
    const auto& Marks=A.Scars[Side];
    if (Poses.Num()>Marks.Num()) Poses.Reset();
    for (int32 I=0; I<Marks.Num(); ++I)
    {
        if (!Poses.IsValidIndex(I)) Poses.Add(BreachPose(EscortIntact[Index],Marks[I].Local));
        const auto& Site=Poses[I];
        const FQuat Surface=Site.GetRotation()*FQuat(FVector::UpVector,I*2.17);
        const FVector P=Site.GetLocation(), N=Surface.GetAxisZ();
        const double Age=A.Time-Marks[I].At;
        const double Heat=.42+.58*FMath::Exp(-.45*Age);
        // Jagged fractures with an exposed, cooling seam along the broken edge.
        Part(ArenaScorch,P,FVector(2.8,2.2,.59),Surface);
        FRandomStream Pattern(7919+Side*123+I*701);
        for (int32 K=0; K<4; ++K)
        {
            const FQuat Edge=Surface*FQuat(FVector::UpVector,K*1.57+Pattern.FRandRange(-.48f,.48f));
            const double Width=(.35+.07*FMath::Sin(A.Time*6.+I+K))*Heat;
            const double Span=Pattern.FRandRange(.73f,1.55f);
            const FVector Rim=Edge.GetAxisX()*Span;
            Part(ArenaScorch,P+Rim*.7,FVector(Span*2.05,1.05,.57),Edge);
            Part(ArenaEmbers,P+N*.34+Rim*.5,FVector(Span*1.14,Width,Width),Edge);
            const FQuat Fork=Edge*FQuat(FVector::UpVector,K%2 ? -.63 : .72);
            Part(ArenaScorch,P+Rim+Fork.GetAxisX()*.42,FVector(1.35,.72,.48),Fork);
            Part(ArenaEmbers,P+N*.29+Rim+Fork.GetAxisX()*.43,FVector(1.,Width*.68,Width*.68),Fork);
        }
    }
    // Use the carrier's translucent exhaust material on the two small engine apertures.
    if (A.Engaged() && A.Thrust[Side]>.025)
    {
        for (int32 Port=0; Port<2; ++Port)
        {
            const double Sign=Port ? 1. : -1.;
            const FVector Tip=Side ? FVector(-20.50,Sign*1.32,.51) : FVector(-18.16,Sign*1.986,2.161);
            auto* Plume=ArenaPlumes[Side*2+Port].Get();
            const double Length=1.+5.5*A.Thrust[Side];
            const FVector P=Tip-FVector(.38*Length,0.,0.);
            const FQuat Q=FRotationMatrix::MakeFromZ(-FVector::ForwardVector).ToQuat();
            Plume->SetRelativeTransform(FTransform(Pose.GetRotation()*Q,Pose.TransformPosition(P),
                FVector(4.2,Side ? 2.5 : 4.2,Length)*Pose.GetScale3D()/100.));
            Plume->SetCustomPrimitiveDataVector4f(0,FVector4f(A.Thrust[Side],float(Side),FMath::Fmod(A.Time*7.+Port,2.*UE_DOUBLE_PI),0));
            Plume->SetVisibility(true);
        }
    }
    for (int32 I=0; I<FAquilaArenaFit::Slots; ++I)
    {
        const auto Type=A.Loadout.Side[Side].Mount[I];
        if (Type==EAquilaArenaTurret::Empty) continue;
        const auto& M=A.Mounts[Side][I];
        const FVector Up=I==2 ? -FVector::UpVector : FVector::UpVector;
        const FVector Center=M.Base+Up*.85;
        const FQuat Facing=FRotationMatrix::MakeFromXZ(M.Aim,Up).ToQuat();
        const FVector Across=Facing.GetAxisY();
        const bool Echo=Type==EAquilaArenaTurret::Echo;
        // Low chassis, floating light band and paired shells for the Echo variant.
        Part(ArenaRings,M.Base,FVector(2.95,2.95,1.36));
        if (!M.Online())
        {
            Part(ArenaRings,Center,FVector(2.48,2.26,1.34),Facing);
            Part(PanelFrames,Center+M.Aim-Up*.33,FVector(1.4,.42,.4),Facing);
            const double Age=A.Time-M.DisabledAt;
            if (Age<3.)
            {
                for (int32 K=0; K<5; ++K)
                {
                    const double Phase=FMath::Frac(Age*2.6+K*.23);
                    const FVector Ray=(Up+Across*FMath::Sin(K*4.)+M.Aim*FMath::Cos(K*4.)).GetSafeNormal();
                    Part(EscortSparks,Center+Ray*(4.*Phase),FVector(1.6,.33,.33)*((1.-Phase)*(1.-Age/3.)),Ray.Rotation().Quaternion());
                }
            }
            continue;
        }
        const double Flash=FMath::Max(0.,1.-(A.Time-M.Last)/.32);
        const double Slide=.47*Flash*Flash;
        Part(Light,M.Base+Up*.46,FVector(2.42,2.42,.22));
        Part(ArenaPods,Center,FVector(2.48,2.26,1.51),Facing);
        // Only the first two strips move earlier. The third always means reloaded.
        const auto& Pilot=A.Pilot(Side);
        const bool Loaded=Echo ? Pilot.SeekersLeft>0 : M.Shots<FAquilaArenaMount::Pulses;
        if (Loaded && !bHideArenaHud && !InWalkingRoom() && !AquilaInspection::ReducedMotion() && A.Engaged())
        {
            const double Left=(Echo ? FMath::Max(M.Next,Pilot.NextEcho) : M.Next)-A.Time;
            const double Lead=AquilaTune::Get(AquilaTune::FightStripLead)/1000.;
            for (int32 Strip=0; Strip<3; ++Strip)
            {
                if (Left>(2-Strip)*.5*Lead) break;
                const FVector Position=Center+Facing.GetAxisZ()*.79+M.Aim*((Strip-1)*.55);
                Part(Echo ? EchoLights.Get() : Light,Position,FVector(.32,1.46,.18),Facing);
            }
        }
        for (int32 K=0; K<(Echo ? 2 : 1); ++K)
        {
            const FVector P=Center+Across*(Echo ? (K ? -.57 : .57) : 0.)-M.Aim*Slide;
            Part(PanelFrames,P+M.Aim*1.21,FVector(1.84,Echo ? .65 : .41,Echo ? .68 : .4),Facing);
            Part(Echo ? EchoLights.Get() : Light,P+M.Aim*2.12,FVector(.28,.38,.38),Facing);
        }
        if (Flash>0.)
        {
            auto* Glow=Echo ? EchoLights.Get() : Light;
            const FVector Tip=Center+M.Aim*(2.1-Slide);
            const double Size=FMath::Sqrt(Flash);
            Part(Glow,Tip+M.Aim*(3.5*Size),FVector(7.5,1.3,1.3)*Size,Facing);
            if (!ArenaFlashes.IsEmpty())
            {
                auto& Flare=*ArenaFlashes[Side*FAquilaArenaFit::Slots+I];
                const FVector4f Tint=Echo ? FVector4f(.76f,.21f,1.f,1.f) :
                    Side ? FVector4f(.06f,.72f,1.25f,1.f) : FVector4f(1.3f,.53f,.06f,1.f);
                Flare.SetCustomPrimitiveDataVector4f(0,Tint);
                Flare.SetCustomPrimitiveDataFloat(5,float(1.-Flash));
                Flare.SetRelativeTransform(FTransform(Pose.GetRotation()*Facing,
                    Pose.TransformPosition(Tip+M.Aim*(4.*Size)),FVector(10.,5.2,5.2)*Pose.GetScale3D()*(Size/100.)));
                Flare.SetVisibility(true);
            }
        }
    }
}

void AAquilaFlightPawn::RenderCarrierStores(const FVector& Origin)
{
    const auto& C=Game()->Campaign;
    const auto* Flight=C.DuelStats && C.DuelStats->Flight && !Game()->bFittingOpen ? &C.DuelStats->Flight.GetValue() : nullptr;
    const auto& Arena=Game()->Arena;
    if (!Flight && !Arena && !EchoLights) return;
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
        EscortFlares=Instances(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_CombatBurst.M_CombatBurst")),
            TEXT("/Engine/BasicShapes/Plane.Plane"));
        EscortFlares->SetNumCustomDataFloats(3);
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
    EscortFlares->ClearInstances();
    PanelFrames->ClearInstances();
    PanelLatches->ClearInstances();
    if (Arena && !ArenaPods)
    {
        ArenaPods=Instances(Materials[0],Sphere);
        ArenaRings=Instances(Materials[1],Sphere);
        auto* Soot=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_Glow.M_Glow")),this);
        Soot->SetVectorParameterValue(TEXT("Color"),FLinearColor(.016f,.008f,.005f));
        Soot->SetScalarParameterValue(TEXT("Glow"),.6f);
        ArenaScorch=Instances(Soot,Sphere);
        ArenaEmbers=Instances(Materials[5],Sphere);
        auto* Gas=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_EnginePlume.M_EnginePlume"));
        for (int32 I=0; I<4; ++I)
        {
            auto* Plume=Shape(RootComponent,Sphere,FVector::ZeroVector,FVector::OneVector,2);
            Plume->SetMaterial(0,Gas);
            ArenaPlumes.Add(Plume);
        }
        if (auto* Surface=AquilaEnergy::Material())
        {
            for (int32 I=0; I<2*FAquilaArenaFit::Slots; ++I)
            {
                auto* Flare=Shape(RootComponent,Sphere,FVector::ZeroVector,FVector::OneVector,2);
                Flare->SetMaterial(0,Surface);
                Flare->SetCustomPrimitiveDataFloat(4,4.f+int32(EAquilaWeapon::PulseRepeater));
                Flare->SetCustomPrimitiveDataFloat(7,float(I*1.3));
                ArenaFlashes.Add(Flare);
            }
        }
        ArenaFill=NewObject<UDirectionalLightComponent>(this);
        ArenaFill->SetupAttachment(RootComponent);
        ArenaFill->SetRelativeRotation(FRotator(65.,-20.,0.));
        ArenaFill->SetLightColor(FLinearColor(.64f,.8f,1.f));
        ArenaFill->SetIntensity(1.85f);
        ArenaFill->SetCastShadows(false);
        ArenaFill->RegisterComponent();
    }
    if (ArenaPods)
    {
        ArenaPods->ClearInstances();
        ArenaRings->ClearInstances();
        ArenaScorch->ClearInstances();
        ArenaEmbers->ClearInstances();
        if (!Arena) for (auto& Poses : ArenaBreachPoses) Poses.Reset();
        for (const auto& Plume : ArenaPlumes) Plume->SetVisibility(false);
        for (const auto& Flare : ArenaFlashes) Flare->SetVisibility(false);
        ArenaFill->SetVisibility(Arena && ArenaView!=INDEX_NONE &&
            ((ArenaLens==EAquilaArenaLens::Orbit && ArenaLook.Pitch>0.) || ArenaSlot==2));
    }
    for (int32 Side=0;Side<2;++Side)
    {
        auto* Panels=ReservePanels[Side].Get();
        Panels->ClearInstances();
        const auto* Stores=Arena ? &Arena->Wings[Side] : Flight ? &Flight->Stores[Side] : nullptr;
        for (int32 I=0; I<FAquilaCarrierStores::MaxFighters; ++I)
        {
            const int32 Index=Side*FAquilaCarrierStores::MaxFighters+I;
            if (Stores) RenderFighter(Index,Side!=0,Stores->Fighters[I],Origin,Arena ? Arena->Time : C.BattleTime);
            else if (EscortModels[Index]) EscortModels[Index]->SetVisibility(false,true);
        }
        if (Arena) RenderArenaEquipment(Side,Side*FAquilaCarrierStores::MaxFighters);
        if (!Flight) continue;
        const FVector Center=Side ? C.EnemyPosition : C.ShipPosition;
        if (C.BattleTime<Stores->DecoyUntil && Stores->LastDecoyHit<Stores->DecoyUntil-7.)
        {
            const double Age=C.BattleTime-(Stores->DecoyUntil-7.);
            const bool Still=AquilaInspection::ReducedMotion();
            const double Scatter=FMath::SmoothStep(0.,.9,Age);
            const FVector Echo=(FMath::Lerp(Center,Stores->DecoyPosition,Scatter)-Origin)*ExteriorScale;
            for (int32 I=0;I<11;++I)
            {
                const double Clock=Still ? 0. : Age;
                const double A=I*2.4+Clock*.65;
                const FVector Ray(FMath::Cos(A),FMath::Sin(A),.72*FMath::Sin(I*3.7+Clock*.4));
                const double Flicker=Still ? .72 : .65+.35*FMath::Sin(Clock*8.+I);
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
    if (Arena)
    {
        // The offscreen clock can outrun pipeline compilation. Present both
        // intact ships before the opening pass, including on a cold direct start.
        if (!Game()->bArenaReady)
        {
            auto Prepared=[](UPrimitiveComponent* Part)
            {
                if (!Part->IsPSOPrecaching()) return true;
                Part->CheckPSOPrecachingAndBoostPriority(EPSOPrecachePriority::Highest);
                return false;
            };
            bool Ready=Stars->GetSceneProxy()!=nullptr && Prepared(ArenaScorch) && Prepared(ArenaEmbers);
            for (const auto& Flare : ArenaFlashes) Ready &= Prepared(Flare.Get());
            for (auto* Batch : {Stars.Get(),FriendlyRounds.Get(),DefensiveBolts.Get(),SeekerLights.Get(),
                EscortSparks.Get(),EscortImpacts.Get(),EscortFlares.Get(),ArenaPods.Get(),ArenaRings.Get(),PanelFrames.Get(),EchoLights.Get()})
                Ready &= Prepared(Batch);
            for (int32 Slot : {0,FAquilaCarrierStores::MaxFighters})
            {
                Ready &= Prepared(EscortShields[Slot].Get());
                auto* Hull=EscortIntact[Slot].Get();
                if (!Hull) continue; // Procedural fallback has no intact mesh.
                // A wall capture is outside the walker's main view. It can draw a ready
                // fighter without updating the main viewport's on-screen timestamp.
                Ready &= Prepared(Hull) && Hull->GetSceneProxy() && (InMemoryRoom() || Hull->GetLastRenderTimeOnScreen()>0.f);
                for (USceneComponent* Child : Hull->GetAttachChildren())
                    if (auto* Pilot=Cast<UStaticMeshComponent>(Child)) Ready &= Prepared(Pilot);
            }
            if (Ready)
            {
                Game()->bArenaReady=true;
                UE_LOG(LogTemp,Display,TEXT("Fighter arena | graphics ready"));
            }
        }
        if (ArenaView==INDEX_NONE && bArenaPaths)
        {
            const double WidthScale=AquilaTune::Get(AquilaTune::FightPathWidth)/100.;
            for (int32 Side=0; Side<2; ++Side)
            {
                const auto& F=Arena->Pilot(Side);
                if (!F.Flying()) continue;
                auto* Dots=Side ? DefensiveBolts.Get() : FriendlyRounds.Get();
                for (int32 I=0; I<Arena->TrailCount; ++I)
                {
                    const FVector Point=Arena->Trail[Side][I];
                    const double Gap=FVector::Dist(Point,F.Position)/Arena->Unit;
                    if (Gap<26. || (I && Point==Arena->Trail[Side][I-1])) continue;
                    // Short dashes follow sampled flight, independent of the nose during a bank.
                    const FVector Segment=(I ? Arena->Trail[Side][I-1] : F.Position)-Point;
                    const double Size=Arena->Unit*ExteriorScale*(1.55-.085*I);
                    const double Span=FMath::Clamp(Segment.Size()*ExteriorScale*.54,Size,Size*4.);
                    Dots->AddInstance(FTransform(Segment.Rotation(),(Point-Origin)*ExteriorScale,
                        FVector(Span,Size*WidthScale,Size*WidthScale)/100.));
                }
            }
        }
        for (const auto& T : Arena->PulseTrails)
        {
            const FVector Drift=(T.To-T.From)*ExteriorScale;
            const double Width=Arena->Unit*ExteriorScale*1.62*(1.-(Arena->Time-T.At)/T.Life);
            auto* Lights=T.Side ? DefensiveBolts.Get() : FriendlyRounds.Get();
            Lights->AddInstance(FTransform(Drift.Rotation(),((T.From+T.To)*.5-Origin)*ExteriorScale,
                FVector(Drift.Size()*1.19,Width,Width)/100.));
        }
        for (const auto& R : Arena->Rounds)
        {
            const double Scale=Arena->Unit*ExteriorScale;
            const double Length=FMath::Min(Scale*(R.bEchoSeeker ? 19. : R.Turret!=INDEX_NONE ? 23. : 12.),R.Velocity.Size()*R.Age*ExteriorScale);
            const double Width=Scale*(R.bEchoSeeker ? 2.4 : R.Turret!=INDEX_NONE ? 2.2 : 1.1);
            const FVector Tip=(R.Position-Origin)*ExteriorScale;
            auto* Lights=R.bEchoSeeker ? EchoLights.Get() : R.bEnemy ? DefensiveBolts.Get() : FriendlyRounds.Get();
            Lights->AddInstance(FTransform(R.Velocity.Rotation(),Tip-R.Velocity.GetSafeNormal()*(Length*.5),
                FVector(Length,Width,Width)/100.));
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
        if (R.bDrawnToDecoy && !bHideCarrierHud && !InWalkingRoom() && Length>15.)
        {
            // The seeker stays identifiable. Twin violet bands tie it to the decoy that took its lock.
            for (double T : {.56,.84})
                EchoLights->AddInstance(FTransform(Forward.Rotation(),Point-Forward*(Length*T),
                    FVector(.036,.116,.116)));
        }
    }
}
