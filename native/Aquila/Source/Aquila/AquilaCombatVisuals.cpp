#include "AquilaFlightPawn.h"
#include "AquilaDuelContact.h"
#include "AquilaEnergyVisuals.h"
#include "AquilaInspection.h"
#include "AquilaTune.h"
#include "AquilaSimulation.h"
#include "AquilaGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
constexpr float ShieldSeconds = 0.68f;
constexpr float ShieldFlashSeconds = 0.24f;
constexpr float ArmorSeconds = 0.44f;
constexpr float HullSeconds = 0.78f;
constexpr float DestructionSeconds = 2.45f;
constexpr int32 MaxBursts = 80;

float Lifetime(EAquilaBurst Kind)
{
    switch (Kind)
    {
    case EAquilaBurst::Shield: return ShieldSeconds;
    case EAquilaBurst::Armor: return ArmorSeconds;
    case EAquilaBurst::Hull: return HullSeconds;
    default: return DestructionSeconds;
    }
}

// First surface on the complete incoming line. The reference point may already be inside.
bool SphereContact(FVector Point, FVector Direction, double Radius, FVector& Contact)
{
    const FVector Nearest = Point - Direction * FVector::DotProduct(Point, Direction);
    const double Chord = Radius * Radius - Nearest.SizeSquared();
    if (Chord < 0) return false;
    Contact = Nearest - Direction * FMath::Sqrt(Chord);
    return true;
}
}

void FAquilaPhaseRipple::Apply(UMaterialInstanceDynamic* Material, TConstArrayView<FAquilaPhaseRipple> Ripples,
    const FTransform& WorldFromShip, double Radius)
{
    static const FName Points[] = {TEXT("PassA"), TEXT("PassB"), TEXT("PassC")};
    FVector Ages(1.);
    for (int32 I = 0; I < FMath::Min(Ripples.Num(), 3); ++I)
    {
        const FVector Point = WorldFromShip.TransformPosition(Ripples[I].Point);
        Material->SetVectorParameterValue(Points[I], FLinearColor(Point.X, Point.Y, Point.Z));
        Ages[I] = Ripples[I].Age / Seconds;
    }
    Material->SetVectorParameterValue(TEXT("PassAges"), FLinearColor(Ages.X, Ages.Y, Ages.Z));
    Material->SetScalarParameterValue(TEXT("PassRadius"), Radius * WorldFromShip.GetScale3D().GetAbsMax());
}

void AAquilaFlightPawn::BuildCombatVisuals()
{
    auto* Flare = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Foundation/M_CombatBurst.M_CombatBurst"));
    auto* Volume = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Foundation/M_ImpactVolume.M_ImpactVolume"));
    if (!ensureMsgf(Flare && Volume, TEXT("Prepare the Aquila combat materials before packaging."))) return;
    BuildHullShields();
    HotFragments = Instances(Materials[5], TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    for (int32 Side=0; Side<2; ++Side)
        if (AquilaHulls::Layout(Side!=0).bStudyGun[int32(EAquilaWeapon::TwinTurrets)])
            if (auto* Chip=AquilaHulls::LoadRigPart(Side!=0,TEXT("ChipA0"),TEXT("Fracture")))
                HullChips[Side]=Instances(nullptr,Chip);
    DestructionFlares = Instances(Flare, TEXT("/Engine/BasicShapes/Plane.Plane"));
    DestructionFlares->SetNumCustomDataFloats(3);
    ImpactVolumes = Instances(Volume, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    ImpactVolumes->SetNumCustomDataFloats(3);
    CoreVents = Instances(Volume, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    CoreVents->SetNumCustomDataFloats(3);
    BuildCarrierWrecks(Volume);
}

void AAquilaFlightPawn::BuildHullShields()
{
    auto* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Foundation/M_HullShield.M_HullShield"));
    if (!ensureMsgf(Material, TEXT("Prepare the Aquila hull shield material before packaging."))) return;
    for (int32 I = 0; I < 2; ++I)
    {
        if (HullShieldRoots[I]) continue;
        auto* Shell = NewObject<USceneComponent>(this);
        Shell->SetupAttachment(RootComponent);
        Shell->SetRelativeScale3D(FVector(AquilaHulls::ShieldScale));
        Shell->RegisterComponent();
        HullShieldRoots[I] = Shell;
        auto* Surface = UMaterialInstanceDynamic::Create(Material, this);
        HullShieldMaterials[I] = Surface;
        // Expanding a gun about the ship's pivot would leave a second gun hovering away from its mount.
        auto* Skin = NewObject<UStaticMeshComponent>(this);
        Skin->SetupAttachment(Shell);
        UStaticMesh* ShieldHull=AquilaHulls::LoadShieldMesh(I!=0);
        checkf(ShieldHull, TEXT("Missing carrier shield surface on side %d"), I);
        if (AquilaHulls::Layout(I!=0).bRetractable)
        {
            auto* Query=NewObject<UStaticMeshComponent>(this);
            Query->SetupAttachment(HullBodies[I]);
            Query->SetStaticMesh(ShieldHull);
            Query->SetCollisionResponseToAllChannels(ECR_Ignore);
            Query->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Query->SetGenerateOverlapEvents(false);
            Query->SetVisibility(false);
            Query->SetCastShadow(false);
            Query->RegisterComponent();
            ClosedShieldHulls[I]=Query;
        }
        Skin->SetStaticMesh(ShieldHull);
        Skin->SetRelativeTransform(HullBodies[I]->GetRelativeTransform());
        for (int32 Slot = 0; Slot < Skin->GetNumMaterials(); ++Slot) Skin->SetMaterial(Slot, Surface);
        Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Skin->SetCastShadow(false);
        Skin->RegisterComponent();
        Shell->SetVisibility(false, true);
    }
}

FVector AAquilaFlightPawn::HullContact(int32 Side,FVector RayPoint,FVector Direction,FVector& Normal,bool bShield,bool bHullOnly) const
{
    const auto* Root=(Side ? EnemyRoot : ShipRoot).Get();
    const auto& WorldFromShip=Root->GetComponentTransform();
    const double Scale=bShield ? AquilaHulls::ShieldScale : 1.;
    const FVector Middle=(RayPoint-Direction*RayPoint.Dot(Direction))/Scale;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(AquilaHullContact),true);
    // A grazing simulation hit can cross an open arch. Search parallel rays toward the body for the nearest visible contact.
    for (double Offset : {1.,.75,.5,.25,0.})
    {
        const FVector Start=WorldFromShip.TransformPosition(Middle*Offset-Direction*1600.);
        const FVector End=WorldFromShip.TransformPosition(Middle*Offset+Direction*1600.);
        FHitResult First;
        for (USceneComponent* Child : Root->GetAttachChildren())
        {
            auto* Part=(bShield && Child==HullBodies[Side] && ClosedShieldHulls[Side]) ?
                ClosedShieldHulls[Side].Get() : Cast<UStaticMeshComponent>(Child);
            if (!Part || Part==PortUpgradeGlow || ((bHullOnly || bShield) && Child!=HullBodies[Side]) ||
                !FMath::LineBoxIntersection(Part->Bounds.GetBox(),Start,End,End-Start)) continue;
            FHitResult Hit;
            if (Part->LineTraceComponent(Hit,Start,End,Query) && Hit.Time<First.Time) First=Hit;
        }
        if (First.Time<1.f)
        {
            Normal=WorldFromShip.InverseTransformVectorNoScale(First.ImpactNormal).GetSafeNormal();
            return WorldFromShip.InverseTransformPosition(First.ImpactPoint)*Scale;
        }
    }
    // Every socket is measured on the hull. An end-on ray through an opening may miss even at the pivot.
    const auto& Layout=AquilaHulls::Layout(Side!=0);
    const FTransform* Nearest=&Layout.Shield;
    auto Distance=[&](const FTransform& Seat) {
        return FVector::CrossProduct(Seat.GetLocation()-Middle,Direction).SizeSquared();
    };
    for (const FTransform& Seat : Layout.Guns) if (Distance(Seat)<Distance(*Nearest)) Nearest=&Seat;
    Normal=Nearest->GetUnitAxis(EAxis::Z);
    return Nearest->GetLocation()*Scale;
}

FVector AAquilaFlightPawn::RenderRoundPosition(const FAquilaCampaign& C, const FAquilaRound& R, const FVector& Origin) const
{
    const FVector Center = R.bEnemy ? C.ShipPosition : C.EnemyPosition;
    const FVector Raw = (R.Position - Origin) * ExteriorScale;
    if (R.bMeshFlight) return Raw;
    const FVector Offset = (R.Position - Center) * ExteriorScale;
    if (Offset.SizeSquared() > FMath::Square(1600.) || (R.bEnemy ? C.Hull : C.EnemyHull) <= 0) return Raw;
    const FRotator Facing=C.HullFacing(!R.bEnemy);
    const FVector Point = Facing.UnrotateVector(Offset);
    const FVector Direction = Facing.UnrotateVector(R.Velocity.GetSafeNormal());
    const bool bShield = R.HitsShield(R.bEnemy ? C.Shield : C.EnemyShield);
    const int32 TargetIndex = R.bEnemy ? 0 : 1;
    return Raw + Facing.RotateVector(ProjectRoundToSurface(TargetIndex, Point, Direction, bShield) - Point);
}

FVector AAquilaFlightPawn::ProjectRoundToSurface(int32 TargetIndex, FVector Point, FVector Direction,
    bool bShield, bool bStopped) const
{
    FVector Entry, Surface, Normal;
    if (bStopped) return HullContact(TargetIndex, Point, Direction, Normal);
    if (!SphereContact(Point, Direction, (bShield ? FAquilaCampaign::ShieldRadius : FAquilaCampaign::HullRadius) * ExteriorScale, Entry)) return Point;
    const double Remaining = FVector::DotProduct(Entry - Point, Direction);
    if (Remaining < 0 || Remaining >= 1200) return Point;
    Surface = HullContact(TargetIndex, Point, Direction, Normal, bShield);
    // Bring the tracer to the visible plating or field on the damage tick.
    return Point + (Surface - Entry) * (1 - Remaining / 1200.);
}

void AAquilaFlightPawn::UpdatePhaseRipples(const FAquilaCampaign& C, float Seconds)
{
    for (auto& Ripples : PhaseRipples)
    {
        for (auto& Ripple : Ripples) Ripple.Age += Seconds;
        Ripples.RemoveAll([](const auto& Ripple) { return Ripple.Age >= FAquilaPhaseRipple::Seconds; });
    }
    auto& Paths = Game()->PhasePaths;
    for (const auto& Pair : Paths)
    {
        if (CrossedShields.Contains(Pair.Key)) continue;
        const auto& Path = Pair.Value;
        const int32 Side = int32(Path.bTargetEnemy);
        const FVector Direction = (Path.End - Path.Start).GetSafeNormal();
        const FVector Start = Path.bMeshFlight ? Path.Start : ProjectRoundToSurface(Side, Path.Start, Direction, false);
        const FVector End = Path.bMeshFlight ? Path.End : ProjectRoundToSurface(Side, Path.End, Direction, false, Path.bStopped);
        AquilaDuelContact::FSurface Hit;
        if (!AquilaDuelContact::ShieldEntry(Path.bTargetEnemy, Start, End, Hit)) continue;
        auto& List = PhaseRipples[Side];
        if (List.Num() == 3) List.RemoveAt(0, 1, EAllowShrinking::No);
        List.Add({Hit.Point, 0.f, Pair.Key});
        CrossedShields.Add(Pair.Key);
    }
    Paths.Reset();
    for (auto It = CrossedShields.CreateIterator(); It; ++It)
        if (!C.Rounds.ContainsByPredicate([Id=*It](const auto& Round) { return Round.Id == Id; })) It.RemoveCurrent();
}

void AAquilaFlightPawn::RenderShieldShells(const FAquilaCampaign& C, const FVector* Centers, const FQuat* Rotations, bool bFitting)
{
    static const FName Hits[] = {TEXT("HitA"), TEXT("HitB"), TEXT("HitC")};
    for (int32 Side = 0; Side < 2; ++Side)
    {
        auto* Shell = HullShieldRoots[Side].Get();
        if (!Shell) continue;
        auto* Surface = HullShieldMaterials[Side].Get();
        const FTransform WorldFromShip = FTransform(Rotations[Side], Centers[Side]) * RootComponent->GetComponentTransform();
        FVector Ages(1.), LastPoint = FVector::ZeroVector;
        float LastAge = 0.f;
        int32 Count = 0;
        for (int32 K = bFitting ? INDEX_NONE : Bursts.Num()-1; K >= 0 && Count < 3; --K)
        {
            const auto& B = Bursts[K];
            if (B.Kind != EAquilaBurst::Shield || int32(B.bEnemy) != Side) continue;
            if (Count && FVector::DistSquared(B.Point, LastPoint) < FMath::Square(35.) && B.Age-LastAge < .10f) continue;
            LastAge = B.Age;
            LastPoint = B.Point;
            const FVector P = WorldFromShip.TransformPosition(B.Point);
            Surface->SetVectorParameterValue(Hits[Count], FLinearColor(P.X, P.Y, P.Z));
            Ages[Count++] = B.Age / ShieldSeconds;
        }
        const auto& Passes = PhaseRipples[Side];
        const bool bPowered = (Side ? C.EnemyShield : C.Shield) > 0;
        const bool bVisible = (Side ? EnemyRoot : ShipRoot)->IsVisible() && C.Loadout.ForShip(Side!=0).bShield &&
            (bFitting ? SelectedPart == ShieldPart : bPowered || Count || !Passes.IsEmpty());
        if (Shell->IsVisible() != bVisible) Shell->SetVisibility(bVisible, true);
        if (!bVisible) continue;
        Shell->SetRelativeLocationAndRotation(Centers[Side], Rotations[Side]);
        Surface->SetScalarParameterValue(TEXT("Reach"), AquilaHulls::KeelLength * .5 * AquilaHulls::ShieldScale * GetActorScale3D().X);
        Surface->SetVectorParameterValue(TEXT("Ages"), FLinearColor(Ages.X, Ages.Y, Ages.Z));
        FAquilaPhaseRipple::Apply(Surface, bFitting ? TConstArrayView<FAquilaPhaseRipple>() : TConstArrayView<FAquilaPhaseRipple>(Passes),
            WorldFromShip, 32.);
    }
}

void AAquilaFlightPawn::RenderCombatVisuals(const FAquilaCampaign& C, const FVector& Origin, float Seconds)
{
    if (!ImpactVolumes) return;
    if (SeenEncounter != C.EncounterGeneration || VisualCampaignId != C.CampaignId)
    {
        Bursts.Reset();
        CrossedShields.Reset();
        for (auto& List : PhaseRipples) List.Reset();
        SeenImpact = 0;
        SeenEncounter = C.EncounterGeneration;
        VisualCampaignId = C.CampaignId;
    }
    for (auto& Burst : Bursts) Burst.Age += Seconds;
    Bursts.RemoveAll([](const FAquilaVisualBurst& B) { return B.Age >= Lifetime(B.Kind); });
    for (const FAquilaImpact& Hit : C.Impacts)
    {
        if (Hit.Serial <= SeenImpact) continue;
        SeenImpact = Hit.Serial;
        auto Add = [&](EAquilaBurst Kind, FVector Point, FVector Normal) -> FAquilaVisualBurst&
        {
            if (Bursts.Num() >= MaxBursts)
            {
                const int32 Oldest = Bursts.IndexOfByPredicate([](const FAquilaVisualBurst& B) { return B.Kind != EAquilaBurst::Destruction; });
                if (Oldest != INDEX_NONE) Bursts.RemoveAt(Oldest, 1, EAllowShrinking::No);
            }
            return Bursts.Add_GetRef({Kind, Hit.bTargetEnemy, Point, Normal, Hit.Serial});
        };
        const FVector Contact = Hit.LocalContact * ExteriorScale;
        const int32 TargetIndex = Hit.bTargetEnemy ? 1 : 0;
        if (Hit.bShield)
        {
            FVector Normal=Hit.SurfaceNormal;
            const FVector Surface=Normal.IsNearlyZero() ? HullContact(TargetIndex,Contact,Hit.LocalDirection,Normal,true) : Contact;
            const bool AlreadyLit=Bursts.ContainsByPredicate([&](const FAquilaVisualBurst& B) {
                return B.Kind==EAquilaBurst::Shield && B.bEnemy==Hit.bTargetEnemy && B.bContactFlame && B.Age<.19f &&
                    FVector::DistSquared(B.Point, Surface) < FMath::Square(44.);
            });
            auto& Burst=Add(EAquilaBurst::Shield,Surface,Normal);
            Burst.bContactFlame=!AlreadyLit;
        }
        if (Hit.bBlocked || Hit.bHull)
        {
            FVector Normal=Hit.SurfaceNormal;
            const FVector Plating=Normal.IsNearlyZero() || Hit.bShield ? HullContact(TargetIndex,Contact,Hit.LocalDirection,Normal) : Contact;
            auto& Burst=Add(Hit.bBlocked ? EAquilaBurst::Armor : EAquilaBurst::Hull, Plating, Normal);
            const auto* Twin=C.DuelTwin(Hit.bTargetEnemy);
            if (Hit.StruckMount!=INDEX_NONE || Twin)
            {
                const int32 Mount=Hit.StruckMount!=INDEX_NONE ? Hit.StruckMount : Twin->Mount;
                const auto Seat=FAquilaTurret{Mount}.MountedPose(Hit.bTargetEnemy);
                // A shell landing beside a broken barrel should produce a flash on the same scale.
                // Blend back to the fleet-size hit across the surrounding deck, in fitting coordinates.
                const double Distance=Seat.InverseTransformPosition(Plating).Size();
                const double DeckBlend=Hit.StruckMount!=INDEX_NONE ? 0. : FMath::SmoothStep(110.,260.,Distance);
                Burst.SizeScale=FMath::Lerp(Seat.GetScale3D().X*.45,1.,DeckBlend);
            }
        }
        if (Hit.bDestroyed) Add(EAquilaBurst::Destruction, FVector::ZeroVector, FVector::UpVector);
    }

    UpdatePhaseRipples(C, Seconds);
    const FVector Centers[] = {(C.ShipPosition - Origin) * ExteriorScale, (C.EnemyPosition - Origin) * ExteriorScale};
    const FQuat Rotations[] = {ShipRoot->GetRelativeRotation().Quaternion(), EnemyRoot->GetRelativeRotation().Quaternion()};
    RenderShieldShells(C, Centers, Rotations);

    DestructionFlares->ClearInstances();
    ImpactVolumes->ClearInstances();
    HotFragments->ClearInstances();
    for (auto& Chips : HullChips) if (Chips) Chips->ClearInstances();
    RenderCoreFailure(C,Centers,Rotations);
    RenderCarrierWrecks(C,Origin,true);
    const bool Still=AquilaInspection::ReducedMotion();
    const double ImpactSize=AquilaTune::Get(AquilaTune::FightImpactSize)/100.;
    const double Reach=AquilaTune::Get(AquilaTune::FightSparkReach)/100.;
    const double TravelScale=Still ? .32*FMath::Min(1.,Reach) : Reach;
    const FQuat Billboard = RootComponent->GetComponentQuat().Inverse() *
        FRotationMatrix::MakeFromXY(Camera->GetRightVector(), Camera->GetUpVector()).ToQuat();
    auto DestructionFlare = [&](FVector Position, double Diameter, float Phase, float Seed, bool bSecondary = false)
    {
        const int32 Index = DestructionFlares->AddInstance(FTransform(Billboard, Position, FVector(Diameter / 100.)));
        const float Data[] = {Phase, float(EAquilaBurst::Destruction) + (bSecondary ? 1.f : 0.f), Seed};
        DestructionFlares->SetCustomData(Index, MakeArrayView(Data));
    };
    for (const auto& B : Bursts)
    {
        const int32 I = int32(B.bEnemy);
        const FVector Normal = Rotations[I].RotateVector(B.Normal);
        const FVector P = Centers[I] + Rotations[I].RotateVector(B.Point);
        const float Phase = B.Age / Lifetime(B.Kind);
        const bool bDeath = B.Kind == EAquilaBurst::Destruction;
        FRandomStream Random(int32(B.Serial * 7919u + uint32(B.Kind) * 397u));
        const float Seed = Random.FRandRange(0, 24);
        if (bDeath)
        {
            // Secondary detonations open along the keel, inside one larger expanding shock front.
            // The first shock lights the silhouette, then clears so its separating plates stay visible.
            if (Phase<.42f) DestructionFlare(P, 2300., Phase/.42f, Seed);
            for (int32 K = 0; K < 5; ++K)
            {
                const float Delay = 0.035f + K * 0.047f;
                const FVector Offset(-530 + K * 260, Random.FRandRange(-135,135), Random.FRandRange(-50,90));
                const float Size = Random.FRandRange(420, 780);
                if (Phase > Delay)
                {
                    const float GasAge=(Phase-Delay)/(1.f-Delay);
                    if (GasAge<.48f) DestructionFlare(P + Rotations[I].RotateVector(Offset),Size,GasAge/.48f,Seed+K+1,true);
                    const double Diameter=Size*(.32+.9*(1.-FMath::Exp(-5.*GasAge)));
                    const int32 Gas=ImpactVolumes->AddInstance(FTransform(Rotations[I],P+Rotations[I].RotateVector(Offset),
                        FVector(Diameter,Diameter*.87,Diameter*1.1)/100.));
                    const float Cloud[]={GasAge,float(EAquilaBurst::Hull),Seed+K};
                    ImpactVolumes->SetCustomData(Gas,MakeArrayView(Cloud));
                }
            }
        }
        else if (B.Kind!=EAquilaBurst::Shield || (B.bContactFlame && B.Age<ShieldFlashSeconds))
        {
            const float Life = B.Kind==EAquilaBurst::Shield ? B.Age/ShieldFlashSeconds : Phase;
            const double Diameter = (B.Kind==EAquilaBurst::Hull ? 155. : B.Kind==EAquilaBurst::Armor ? 104. : 144.) * B.SizeScale;
            const double Width = Diameter * (.45 + .55 * (1.-FMath::Exp(-9.*Life))) * ImpactSize;
            const double Height = Width * (B.Kind==EAquilaBurst::Shield ? .55 : B.Kind==EAquilaBurst::Armor ? .74 : 1.12);
            const FQuat Face = Rotations[I] * FRotationMatrix::MakeFromZ(B.Normal).ToQuat();
            const FQuat Orientation = Face * FQuat(FVector::UpVector,Seed);
            const FVector Center = P + Normal * (Height*(.13+.10*Life));
            const int32 Index = ImpactVolumes->AddInstance(FTransform(Orientation,Center,FVector(Width,Width,Height)/100.));
            const float Data[] = {Life,float(B.Kind),Seed};
            ImpactVolumes->SetCustomData(Index,MakeArrayView(Data));
        }
        if (B.Kind == EAquilaBurst::Shield) continue;
        const bool Skim = B.Kind == EAquilaBurst::Armor && !bHideCarrierHud && !InWalkingRoom() && !Still;
        // Keep the contact and material cue, but constrain fast peripheral debris.
        const int32 Pieces = Still ? (bDeath ? 12 : 2) : bDeath ? 36 : (B.Kind == EAquilaBurst::Hull ? 9 : 5);
        for (int32 K = 0; K < Pieces; ++K)
        {
            const FVector Scatter = Random.VRand();
            const FVector Dir = bDeath ? Scatter : Skim ? AquilaEnergy::ArmorSpark(Normal,Scatter) :
                (Normal * 1.25 + Scatter).GetSafeNormal();
            const double Speed = Random.FRandRange(0.48f, 1.f) * (bDeath ? 1150 : 420) * B.SizeScale;
            const double Span = (bDeath ? 90. : Skim ? 54. : 36.) * (1 - Phase) * Random.FRandRange(0.5f, 1.f) * B.SizeScale;
            const FVector Travel = Dir * (Speed * B.Age * (1 - 0.35 * Phase) * TravelScale);
            HotFragments->AddInstance(FTransform(Dir.Rotation(), P + Travel, FVector(Span, Span * 0.12, Span * 0.12) / 100.));
        }
        if (B.Kind==EAquilaBurst::Hull && HullChips[I])
        {
            const auto Bounds=HullChips[I]->GetStaticMesh()->GetBounds();
            for (int32 K=0; K<3; ++K)
            {
                const FVector Dir=(Normal*1.1 + Random.VRand()).GetSafeNormal();
                const double Radius=Random.FRandRange(3.5f,6.5f)*B.SizeScale;
                const double Scale=Radius/FMath::Max(1.,Bounds.SphereRadius)*(1.-FMath::SmoothStep(.72,1.,double(Phase)));
                const FVector Center=P+Dir*(Radius+B.Age*B.SizeScale*Random.FRandRange(100.f,190.f));
                const FVector Axis=Random.VRand();
                const FQuat Spin(Axis,K*2.1 + B.Age*Random.FRandRange(6.f,11.f));
                // The authored chip has a mount-relative origin. Spin it about its own metal center.
                HullChips[I]->AddInstance(FTransform(Spin,Center-Spin.RotateVector(Bounds.Origin)*Scale,FVector(Scale)));
            }
        }
    }
}
