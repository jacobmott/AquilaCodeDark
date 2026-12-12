#include "AquilaDuelContact.h"
#include "AquilaGunRig.h"
#include "Chaos/TriangleMeshImplicitObject.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"

namespace
{
struct FPartMesh
{
    FBox Bounds{ForceInit};
    TArray<Chaos::FTriangleMeshImplicitObjectPtr> Triangles;

    void Read(UStaticMesh* Mesh)
    {
        if (!Mesh || !Mesh->GetBodySetup()) return;
        Bounds=Mesh->GetBoundingBox();
        auto* Body=Mesh->GetBodySetup();
        Body->CreatePhysicsMeshes();
        Triangles=Body->TriMeshGeometries;
    }

    void Sweep(const FTransform& Pose,const FVector& From,const FVector& To,int32 Barrel,AquilaDuelContact::FSurface& Hit,bool TwoSided=false, bool InwardOnly=false) const
    {
        if (Triangles.IsEmpty()) return;
        const FVector A=Pose.InverseTransformPosition(From), B=Pose.InverseTransformPosition(To);
        const FVector Delta=B-A;
        if (!FMath::LineBoxIntersection(Bounds,A,B,Delta)) return;
        const double Length=Delta.Size();
        if (Length<=UE_SMALL_NUMBER) return;
        for (const auto& Mesh:Triangles)
        {
            Chaos::FReal Time=0.;
            Chaos::FVec3 Point,Normal;
            int32 Face;
            bool Found=false;
            double Offset=0.;
            const FVector Direction=Delta/Length;
            while (Offset<Length && Mesh->Raycast(A+Direction*Offset,Direction,Length-Offset,0.,Time,Point,Normal,Face))
            {
                Time+=Offset;
                if (!InwardOnly) { Found=true; break; }
                // Two-sided collision normals can face the ray on exit. Use the triangle's original winding.
                Normal=Mesh->GetFaceNormal(Face);
                if (FVector::DotProduct(Normal,Direction)<-UE_SMALL_NUMBER) { Found=true; break; }
                Offset=Time+.001;
            }
            // Imported sheets can wind either way. Search for back faces before the nearest front face.
            if (TwoSided && Mesh->GetCullsBackFaceRaycast())
            {
                double Reach=Found ? Time-.001 : Length;
                Chaos::FReal BackTime=0.;
                Chaos::FVec3 BackPoint,BackNormal;
                while (Reach>0. && Mesh->Raycast(A+Direction*Reach,-Direction,Reach,0.,BackTime,BackPoint,BackNormal,Face))
                {
                    Time=Reach-BackTime;
                    Point=BackPoint;
                    Normal=FVector::DotProduct(BackNormal,Direction)>0. ? -BackNormal : BackNormal;
                    Found=true;
                    Reach=Time-.001;
                }
            }
            if (Found && Time/Length<Hit.Fraction)
            {
                Hit={Pose.TransformPosition(Point),Pose.TransformVectorNoScale(Normal).GetSafeNormal(),Barrel,Time/Length};
            }
        }
    }
};

struct FGunMeshes
{
    FPartMesh Head, OpenHead, Ring, Slides[2], Remnants[2];
};

struct FDuelMeshes
{
    FPartMesh Hull, Shield, Hatches[AquilaHulls::GunCount];
    FGunMeshes Guns[4];
    FBox ShipBounds{ForceInit};
    explicit FDuelMeshes(bool bGlacier)
    {
        const auto& Layout=AquilaHulls::Layout(bGlacier);
        Hull.Read(AquilaHulls::LoadMesh(bGlacier));
        Shield.Read(AquilaHulls::LoadShieldMesh(bGlacier));
        ShipBounds=Hull.Bounds.TransformBy(Layout.MeshToShip);
        if (!Layout.bArticulated) return;
        const TCHAR* Ship=bGlacier ? TEXT("Glacier") : TEXT("Delta");
        auto Read=[&](FPartMesh& Part,const TCHAR* Kit,const FString& Name)
        {
            const FString Path=FString::Printf(TEXT("/Game/Foundation/CarrierRig/%s/%s%s/StaticMeshes/%s.%s"),Ship,Ship,Kit,*Name,*Name);
            Part.Read(LoadObject<UStaticMesh>(nullptr,*Path));
        };
        for (const auto& Model:AquilaWeapons::Models)
        {
            const int32 Family=int32(Model.Weapon);
            if (!Layout.bStudyGun[Family]) continue;
            const auto& Kit=AquilaHulls::StudyKits[Family];
            auto& Gun=Guns[Family];
            Read(Gun.Head,Kit.Folder,TEXT("Head")+FString(Model.Asset).RightChop(3));
            Read(Gun.Ring,Kit.Folder,Kit.Ring);
            Read(Gun.Slides[0],Kit.Folder,Kit.Slide);
            if (Model.Weapon==EAquilaWeapon::TwinTurrets)
            {
                Read(Gun.OpenHead,Kit.Folder,TEXT("DamagedReceiver"));
                Read(Gun.Slides[1],Kit.Folder,TEXT("BurstBarrelA"));
                Read(Gun.Remnants[0],TEXT("Fracture"),TEXT("StumpB"));
                Read(Gun.Remnants[1],TEXT("Fracture"),TEXT("StumpA"));
            }
        }
        for (int32 Mount=0;Mount<Layout.NumGuns;++Mount)
        {
            if (Layout.bRetractable)
                Read(Hatches[Mount],TEXT("Panels"),FString::Printf(TEXT("Hatch%02d"),Mount+1));
            const auto Seat=FAquilaTurret{Mount}.MountedPose(bGlacier);
            ShipBounds+=FBox::BuildAABB(Seat.GetLocation(),FVector(110.*Seat.GetScale3D().X));
        }
    }
};

const FDuelMeshes& Meshes(bool bGlacier)
{
    static const FDuelMeshes Ships[]={FDuelMeshes(false),FDuelMeshes(true)};
    return Ships[int32(bGlacier)];
}
}

bool AquilaDuelContact::HasCarrierSurfaces(const FAquilaCampaign& C,bool Glacier)
{
    return C.DuelStats && C.DuelStats->bSpatialTwins && !C.bFixedRangeProp && !Meshes(Glacier).Hull.Triangles.IsEmpty();
}

bool AquilaDuelContact::ShieldEntry(bool bGlacier, const FVector& Start, const FVector& End, FSurface& Hit)
{
    const FTransform Pose = AquilaHulls::Layout(bGlacier).MeshToShip *
        FTransform(FQuat::Identity, FVector::ZeroVector, FVector(AquilaHulls::ShieldScale));
    Meshes(bGlacier).Shield.Sweep(Pose, Start, End, INDEX_NONE, Hit, false, true);
    return Hit.Fraction <= 1. && FVector::DotProduct(Hit.Normal, End-Start) < 0.;
}

void FAquilaCampaign::SelectDuelTwin(bool bEnemy)
{
    if (!DuelStats || !DuelStats->bSpatialTwins) return;
    int32& Item=DuelStats->TwinItem[int32(bEnemy)];
    Item=INDEX_NONE;
    const auto& Layout=AquilaHulls::Layout(bEnemy);
    const auto& Rack=Loadout.ForShip(bEnemy).Rack;
    if (!Layout.bStudyGun[int32(EAquilaWeapon::TwinTurrets)] || !Rack) return;
    const auto& Shapes=Meshes(bEnemy);
    const auto& Twin=Shapes.Guns[int32(EAquilaWeapon::TwinTurrets)];
    if (Shapes.Hull.Triangles.IsEmpty() || Twin.Head.Triangles.IsEmpty() ||
        Twin.Slides[0].Triangles.IsEmpty() || Twin.Slides[1].Triangles.IsEmpty()) return;
    // Use the foremost installed twin. A same-position pair uses the first inventory item.
    double Forward=-DBL_MAX;
    for (int32 I=0;I<Rack->Stock.Num();++I)
    {
        const auto& Gun=Rack->Stock[I];
        if (Gun.Mount==INDEX_NONE || Gun.Weapon!=EAquilaWeapon::TwinTurrets) continue;
        const double X=Layout.Guns[Gun.Mount].GetLocation().X;
        if (X>Forward) { Forward=X; Item=I; }
    }
}

const FAquilaTurret* FAquilaCampaign::DuelTwin(bool bEnemy) const
{
    if (!DuelStats) return nullptr;
    const auto& Rack=Loadout.ForShip(bEnemy).Rack;
    const int32 Item=DuelStats->TwinItem[int32(bEnemy)];
    if (!Rack || !Rack->Stock.IsValidIndex(Item)) return nullptr;
    const auto& Gun=Rack->Stock[Item];
    return Gun.Mount!=INDEX_NONE && Gun.Weapon==EAquilaWeapon::TwinTurrets ? &Gun : nullptr;
}

bool AquilaDuelContact::NearTwin(const FAquilaCampaign& C,bool Side,const FVector& Start,const FVector& Direction)
{
    const auto* Gun=C.DuelTwin(Side);
    if (!Gun) return false;
    const auto Seat=Gun->MountedPose(Side);
    // Enclose the raised or stowing twin in every orientation. Only a real triangle can register damage.
    const FVector Offset=Seat.GetLocation()-Start;
    const double Along=FMath::Max(0.,FVector::DotProduct(Direction,Offset));
    return (Offset-Direction*Along).SizeSquared()<=FMath::Square(110.*Seat.GetScale3D().X);
}

bool AquilaDuelContact::AimAtTwin(const FAquilaCampaign& C,bool Side,FVector& ShipPoint)
{
    const auto* Gun=C.DuelTwin(Side);
    const auto& Cycle=C.Guns[int32(Side)];
    if (!Gun || Cycle.Deployment<1.) return false;
    const int32 Item=C.DuelStats->TwinItem[int32(Side)];
    const auto* Receiver=Cycle.Receivers.Find(Item);
    if (Receiver && (Receiver->PowerLostAt>=0. || C.DuelStats->TwinAim!=EAquilaTwinAim::Barrel)) return false;
    const auto Head=FAquilaRigPose::Tracking(C,*Gun,Side,false).HeadToShip(*Gun,Side,Cycle.Deployment);
    if (C.DuelStats->TwinAim!=EAquilaTwinAim::Barrel)
    {
        // Delta's longer paired tubes obscure the cutaway's central mark from this deck view.
        const FVector Unoccupied=Side ? AquilaReceiver::EmptyAt : FVector(-24.,-10.,-5.);
        ShipPoint=Head.TransformPosition(C.DuelStats->TwinAim==EAquilaTwinAim::Power ? AquilaReceiver::PowerAt : Unoccupied);
        return true;
    }
    const uint8 Broken=Cycle.BrokenBarrels[Item];
    if (Broken==3) return false;
    const int32 Barrel=(Broken&1) ? 1 : 0;
    const auto& Mesh=Meshes(Side).Guns[int32(EAquilaWeapon::TwinTurrets)].Slides[Barrel];
    if (Mesh.Triangles.IsEmpty()) return false;
    // Aim once at launch. Use the target's bearing to the ship here so two phase guns cannot recurse.
    FVector Rim=Mesh.Bounds.GetCenter();
    Rim.X=Mesh.Bounds.Max.X;
    Rim.Z+=Mesh.Bounds.GetExtent().Z*.82;
    ShipPoint=Head.TransformPosition(Rim);
    return true;
}

bool AquilaDuelContact::Sweep(const FAquilaCampaign& C,bool Side,const FVector& Start,const FVector& End,FSurface& Hit,int32 EmittingMount)
{
    const auto& Mesh=Meshes(Side);
    if (!FMath::LineBoxIntersection(Mesh.ShipBounds,Start,End,End-Start)) return false;
    const auto& Layout=AquilaHulls::Layout(Side);
    const bool Outgoing=EmittingMount!=INDEX_NONE;
    Mesh.Hull.Sweep(Layout.MeshToShip,Start,End,INDEX_NONE,Hit,true);
    if (Outgoing && Hit.Fraction<=1.) return true;
    const auto& Fit=C.Loadout.ForShip(Side);
    const auto& Rack=Fit.Rack;
    const bool TrialDeck=Outgoing && C.TrialSupply.IsSet();
    const auto& Cycle=C.Guns[int32(Side)];
    for (int32 Mount=0;Mount<Layout.NumGuns;++Mount)
    {
        if (Mount==EmittingMount) continue;
        // Neighboring hardware and closed hatches can stop the same flight before it reaches the watched twin.
        const double Radius=110.*Layout.GunScale*Layout.UpperScale[Mount];
        if (FMath::PointDistToSegmentSquared(Layout.Guns[Mount].GetLocation(),Start,End)>Radius*Radius) continue;
        int32 Item=INDEX_NONE;
        if (!TrialDeck)
        {
            if (Rack) Item=Rack->At(Mount);
            else for (int32 I=0; I<Fit.StarterCount(); ++I)
                if (Fit.Starter(I).Mount==Mount) { Item=I; break; }
        }
        const double Travel=Item==INDEX_NONE ? 0. : Cycle.Deployment;
        if (Travel<.28)
            Mesh.Hatches[Mount].Sweep(FAquilaRigPose::HatchPose(Travel)*FAquilaTurret{Mount}.MountedPose(Side),Start,End,INDEX_NONE,Hit,Outgoing);
        if (Travel<=.28) continue;
        const auto Gun=Rack ? Rack->Stock[Item] : Fit.Starter(Item);
        const auto& Parts=Mesh.Guns[int32(Gun.Weapon)];
        const auto Tracking=FAquilaRigPose::Tracking(C,Gun,Side);
        const auto Head=Tracking.HeadToShip(Gun,Side,Travel);
        const bool Watched=!Outgoing && C.DuelStats && Item==C.DuelStats->TwinItem[int32(Side)] && Gun.Weapon==EAquilaWeapon::TwinTurrets;
        const bool Breached=Cycle.Receivers.Contains(Item);
        const auto& Shell=Breached && !Parts.OpenHead.Triangles.IsEmpty() ? Parts.OpenHead : Parts.Head;
        const double Previous=Hit.Fraction;
        Shell.Sweep(Head,Start,End,INDEX_NONE,Hit,Outgoing);
        if (Watched)
        {
            const FVector A=Head.InverseTransformPosition(Start), B=Head.InverseTransformPosition(End);
            const FBox Cell=FBox::BuildAABB(AquilaReceiver::PowerAt,AquilaReceiver::PowerSize*.5);
            if (Hit.Fraction<Previous)
            {
                // Continue inside the receiver in the direction of the actual contact. The preset does not decide the outcome.
                const FVector Entry=Head.InverseTransformPosition(Hit.Point);
                const FVector Through=(B-A).GetSafeNormal()*Shell.Bounds.GetSize().Size();
                Hit.Receiver=FMath::LineBoxIntersection(Cell,Entry,Entry+Through,Through) ?
                    EAquilaReceiverContact::Power : EAquilaReceiverContact::Casing;
            }
            if (Breached)
            {
                FVector P,N; float T=0.f;
                if (FMath::LineExtentBoxIntersection(Cell,A,B,FVector::ZeroVector,P,N,T) && T<Hit.Fraction)
                    Hit={Head.TransformPosition(P),Head.TransformVectorNoScale(N),INDEX_NONE,T,EAquilaReceiverContact::Power};
            }
        }
        Parts.Ring.Sweep(FAquilaRigPose{Tracking.Yaw,0}.HeadToShip(Gun,Side,Travel),Start,End,INDEX_NONE,Hit,Outgoing);
        const auto* Times=Cycle.LastMuzzleTime.Find(Mount);
        const bool IsTwin=Gun.Weapon==EAquilaWeapon::TwinTurrets;
        for (int32 I=0;I<(IsTwin ? 2 : 1);++I)
        {
            const double Age=Times && (*Times)[I]>=0. ? C.BattleTime-(*Times)[I] : -1.;
            if (IsTwin && (Cycle.BrokenBarrels[Item]&(1<<I)))
            {
                if (!Parts.Remnants[I].Triangles.IsEmpty()) Parts.Remnants[I].Sweep(Head,Start,End,INDEX_NONE,Hit,Outgoing);
                else Parts.Slides[I].Sweep(FAquilaRigPose::ShortenedBarrel(Parts.Slides[I].Bounds.Min.X)*Head,Start,End,INDEX_NONE,Hit,Outgoing);
                continue;
            }
            const FTransform Slide(FAquilaRigPose::SlideOffset(Gun.Weapon,Age));
            const int32 Barrel=IsTwin && C.DuelStats && Item==C.DuelStats->TwinItem[int32(Side)] ? I : INDEX_NONE;
            Parts.Slides[I].Sweep(Slide*Head,Start,End,Barrel,Hit,Outgoing);
        }
    }
    return Hit.Fraction<=1.;
}

bool AquilaDuelContact::ClearDeparture(const FAquilaCampaign& C,bool Side,const FAquilaTurret& Gun,int32 Barrel,
    const FTransform& Head,const FVector& Muzzle,const FVector& Destination)
{
    const auto& Shapes=Meshes(Side);
    const auto& Slide=Shapes.Guns[int32(Gun.Weapon)].Slides[Gun.Weapon==EAquilaWeapon::TwinTurrets ? (Barrel&1) : 0];
    FSurface Hit;
    if (Slide.Bounds.IsValid)
    {
        FVector Root=Head.InverseTransformPosition(Muzzle);
        Root.X=FMath::Min(Root.X,Slide.Bounds.Min.X);
        if (Sweep(C,Side,Head.TransformPosition(Root),Muzzle,Hit,Gun.Mount)) return false;
    }
    const double Reach=FVector::Distance(Muzzle,Shapes.ShipBounds.GetCenter())+Shapes.ShipBounds.GetExtent().Size()+1.;
    const FVector Exit=Muzzle+(Destination-Muzzle).GetClampedToMaxSize(Reach);
    return !Sweep(C,Side,Muzzle,Exit,Hit,Gun.Mount);
}
