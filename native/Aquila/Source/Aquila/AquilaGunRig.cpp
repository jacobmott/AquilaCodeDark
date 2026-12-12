#include "AquilaGunRig.h"
#include "AquilaDamageEffects.h"
#include "AquilaDuelContact.h"
#include "AquilaEnergyVisuals.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
// The head socket is offset from each source mesh's original pivot.
constexpr double CenterX[]={13.2,14.05,4.82563,2.};
constexpr double CenterZ[]={19.,21.,23.,19.};
constexpr double Reach[]={44.2,54.05,41.9397,37.};
constexpr double Depth[]={17.,21.5,19.,23.09699};
constexpr double LeafLength=54.;

double EaseTravel(double X)
{
    X=FMath::Clamp(X,0.,1.);
    return X*X*(3.-2.*X);
}

double GunRise(double Travel) { return EaseTravel((Travel-.28)/.49); }
double GunAim(double Travel) { return EaseTravel((Travel-.77)/.23); }

struct FShotMotion
{
    double Stroke, KickTime, ReturnTime, FireTime, Length, Diameter;
    double Recoil(double Age) const
    {
        if (Age<0. || Age>=ReturnTime) return 0.;
        const double Fraction=Age<KickTime ? Age/KickTime : FMath::Square((ReturnTime-Age)/(ReturnTime-KickTime));
        return Stroke*Fraction;
    }
};
// Local mesh units and simulation seconds. Each moving piece slides along the firing axis.
constexpr FShotMotion Motion[]={{16.,.025,.26,.15,74.,39.},{27.,.035,.52,.25,101.,64.},
    {13.,.030,.42,.25,54.,46.},{12.,.022,.24,.15,49.,32.}};

void ShowMuzzleFire(UStaticMeshComponent& Cloud,const FShotMotion& Shot,const FVector& Mouth,double Age,bool bVisible)
{
    const bool Lit=bVisible && Age>=0. && Age<Shot.FireTime;
    if (Lit)
    {
        const double Phase=Age/Shot.FireTime;
        const double Length=Shot.Length*(.48+.52*FMath::Sin(UE_PI*FMath::Sqrt(Phase)));
        const double Width=Shot.Diameter*(.54+.65*FMath::Sin(UE_PI*Phase));
        Cloud.SetRelativeLocation(Mouth+FVector(Length*.5,0,0));
        Cloud.SetRelativeScale3D(FVector(Length,Width,Width)/100.);
        Cloud.SetCustomPrimitiveDataFloat(5,float(Phase));
    }
    if (Cloud.GetVisibleFlag()!=Lit) Cloud.SetVisibility(Lit);
}

FVector2D CoverScales(EAquilaWeapon Weapon,double Pitch,double Hinge,const FBox2D* Fitted)
{
    const double R=Reach[int32(Weapon)],D=Depth[int32(Weapon)],Z=-Hinge-(Fitted ? 1.65 : .4);
    double S,C;
    FMath::SinCos(&S,&C,FMath::DegreesToRadians(Pitch));
    const FVector2D Low=Fitted ? Fitted->Min : FVector2D(-R,-D);
    const FVector2D High=Fitted ? Fitted->Max : FVector2D(R,D);
    FVector2D Corners[]={Low,{High.X,Low.Y},High,{Low.X,High.Y}};
    FVector2D Open(0,0);
    auto Include=[&](const FVector2D& P)
    {
        const double Clearance=10.*FMath::Max(0.,P.Y-Z);
        Open.X=FMath::Max(Open.X,P.X-Clearance+1.2);
        Open.Y=FMath::Max(Open.Y,-P.X-Clearance+1.2);
    };
    for (auto& P:Corners)
    {
        P={P.X*C-P.Y*S,P.X*S+P.Y*C};
        if (!Fitted || P.Y<=Z+.4) Include(P);
    }
    for (int32 I=0;I<4;++I)
    {
        const auto& A=Corners[I];
        const auto& B=Corners[(I+1)%4];
        if ((A.Y-Z)*(B.Y-Z)<0.) Include(FMath::Lerp(A,B,(Z-A.Y)/(B.Y-A.Y)));
    }
    return {FMath::Max(.002,1.-Open.X/LeafLength),FMath::Max(.002,1.-Open.Y/LeafLength)};
}

UStaticMeshComponent* HatchPart(AActor* Owner,USceneComponent* Parent,const FTransform& Seat,bool bGlacier,
    bool bBoarding,const TCHAR* Kit,const TCHAR* Prefix,int32 Mount)
{
    const TCHAR* Ship=bGlacier ? TEXT("Glacier") : TEXT("Delta");
    const FString Part=FString::Printf(TEXT("%s%02d"),Prefix,Mount+1);
    const FString Path=FString::Printf(TEXT("/Game/Foundation/CarrierRig/%s/%s%s/StaticMeshes/%s.%s"),Ship,Ship,Kit,*Part,*Part);
    auto* Model=LoadObject<UStaticMesh>(nullptr,*Path);
    checkf(Model,TEXT("Missing carrier deck part %s"),*Path);
    auto* Piece=NewObject<UStaticMeshComponent>(Owner);
    Piece->SetupAttachment(Parent);
    Piece->SetMobility(EComponentMobility::Movable);
    Piece->SetStaticMesh(Model);
    Piece->SetRelativeTransform(Seat);
    Piece->SetCollisionProfileName(bBoarding ? TEXT("BlockAll") : TEXT("NoCollision"));
    Piece->SetGenerateOverlapEvents(false);
    Piece->RegisterComponent();
    return Piece;
}

}

FAquilaRigPose FAquilaRigPose::Tracking(const FAquilaCampaign& Campaign,const FAquilaTurret& Gun,bool bGlacier,bool bAimAtPart)
{
    FVector Target=(bGlacier ? Campaign.ShipPosition-Campaign.EnemyPosition : Campaign.EnemyPosition-Campaign.ShipPosition)*AquilaHulls::DuelScale;
    FVector Point;
    if (bAimAtPart && Gun.Ammo==EAquilaAmmo::Phase && !FAquilaTurret::IsPlasma(Gun.Weapon) &&
        AquilaDuelContact::AimAtTwin(Campaign,!bGlacier,Point))
    {
        const FRotator TargetFacing=Campaign.HullFacing(!bGlacier);
        Target+=TargetFacing.RotateVector(Point);
    }
    const FRotator Facing=Campaign.HullFacing(bGlacier);
    const FRotator FromSeat=AquilaHulls::Layout(bGlacier).Guns[Gun.Mount].InverseTransformPosition(Facing.UnrotateVector(Target)).Rotation();
    return {FromSeat.Yaw,FromSeat.Pitch};
}

FVector FAquilaRigPose::Muzzle(const FAquilaTurret& Gun,bool bGlacier,int32 Barrel) const
{
    const int32 Family=int32(Gun.Weapon);
    const auto& Layout=AquilaHulls::Layout(bGlacier);
    const FVector Tip=Layout.bStudyGun[Family] ? Layout.StudyMuzzles[Family][Barrel&1] :
        FAquilaTurret::BarrelTip(Gun.Weapon,Barrel)-FVector(CenterX[Family],0,CenterZ[Family]);
    const double Height=Layout.bStudyGun[Family] ? Layout.StudyHinges[Family] : HingeHeight;
    const FVector Offset=FVector(0,0,Height)+FRotator(Pitch,Yaw,0).RotateVector(Tip);
    return Gun.MountedPose(bGlacier).TransformPosition(Offset);
}

FTransform FAquilaRigPose::HeadToShip(const FAquilaTurret& Gun,bool bGlacier,double Travel) const
{
    const double Aim=GunAim(Travel);
    const FRotator Rotation(FRotator::NormalizeAxis(Pitch)*Aim,FRotator::NormalizeAxis(Yaw)*Aim,0);
    const double Hinge=AquilaHulls::Layout(bGlacier).StudyHinges[int32(Gun.Weapon)];
    return FTransform(Rotation,FVector(0,0,Hinge-68.*(1.-GunRise(Travel))))*Gun.MountedPose(bGlacier);
}

FTransform FAquilaRigPose::HatchPose(double Travel)
{
    const double Open=EaseTravel(Travel/.28);
    return FTransform(FQuat::Identity,FVector(-59.*Open,0,-12.*Open),FVector(FMath::Max(.0001,1.-Open)));
}

FVector FAquilaRigPose::SlideOffset(EAquilaWeapon Weapon,double Age)
{
    return FVector(-Motion[int32(Weapon)].Recoil(Age),0,0);
}

FTransform FAquilaRigPose::ShortenedBarrel(double RootX)
{
    // Older local fittings can lack the damaged mesh. Shorten their tube about its seated end.
    return FTransform(FQuat::Identity,FVector(.55*RootX,0,0),FVector(.45,1,1));
}

UStaticMeshComponent* UAquilaGunRig::ClosedHatch(AActor* Owner,USceneComponent* Parent,int32 Mount,
    bool bGlacier,const FTransform& Seat,bool bBoarding)
{
    auto* Piece=HatchPart(Owner,Parent,Seat,bGlacier,bBoarding,TEXT("Panels"),TEXT("Hatch"),Mount);
    Piece->SetCastShadow(bBoarding); // Match the surface this panel closes.
    Piece->ComponentTags.Add(TEXT("TurretHatch"));
    Piece->ComponentTags.Add(AquilaHulls::GunSocket(Mount));
    return Piece;
}

UAquilaGunRig* UAquilaGunRig::Create(AActor* Owner,USceneComponent* Parent,const FAquilaTurret& Item,
    bool bGlacier,const FTransform& Seat,bool bBoarding)
{
    auto* Rig=NewObject<UAquilaGunRig>(Owner);
    Rig->Gun=Item;
    Rig->bGlacierShip=bGlacier;
    Rig->bBoardingCollision=bBoarding;
    auto Install=[&](UStaticMeshComponent* Part,USceneComponent* Anchor,const FString& Name,const TCHAR* Kit=TEXT("Flush"))
    {
        Part->SetupAttachment(Anchor);
        Part->SetMobility(EComponentMobility::Movable);
        auto* Mesh=AquilaHulls::LoadRigPart(bGlacier,Name,Kit);
        checkf(Mesh,TEXT("Missing articulated carrier part %s"),*Name);
        Part->SetStaticMesh(Mesh);
        Part->SetCollisionProfileName(bBoarding ? TEXT("BlockAll") : TEXT("NoCollision"));
        Part->SetGenerateOverlapEvents(false);
        Part->RegisterComponent();
    };
    Install(Rig,Parent,TEXT("InsetRace"));
    Rig->SetRelativeTransform(Seat);
    Rig->Swivel=NewObject<UStaticMeshComponent>(Owner);
    const uint8 Finish=AquilaHulls::Layout(bGlacier).DeckFinish[Item.Mount];
    const FString Suffix=Finish ? FString::FromInt(Finish) : FString();
    const auto& Layout=AquilaHulls::Layout(bGlacier);
    const bool bStudy=Layout.bStudyGun[int32(Item.Weapon)];
    Install(Rig->Swivel,Rig,TEXT("DeckSaddle")+Suffix,bStudy ? TEXT("StudyDeck") : TEXT("Flush"));
    auto Cover=[&](bool bForward)
    {
        auto* Piece=NewObject<UStaticMeshComponent>(Owner);
        Install(Piece,Rig->Swivel,TEXT("DeckCover")+Suffix,bStudy ? TEXT("StudyDeck") : TEXT("Flush"));
        Piece->SetRelativeLocationAndRotation(FVector(bForward ? LeafLength : -LeafLength,0,0),FRotator(0,bForward ? 0 : 180,0));
        return Piece;
    };
    Rig->ForwardCover=Cover(true);
    Rig->AftCover=Cover(false);
    Rig->Head=NewObject<UStaticMeshComponent>(Owner);
    const FString Family=AquilaWeapons::Models[int32(Item.Weapon)].Asset;
    const bool bTwin=Item.Weapon==EAquilaWeapon::TwinTurrets;
    const auto& Study=AquilaHulls::StudyKits[int32(Item.Weapon)];
    const double Hinge=bStudy ? Layout.StudyHinges[int32(Item.Weapon)] : FAquilaRigPose::HingeHeight;
    const bool bSliding=AquilaHulls::Layout(bGlacier).bSlidingBarrels && (bTwin || Item.Weapon==EAquilaWeapon::KineticCannon);
    const bool bEnergy=FAquilaTurret::IsPlasma(Item.Weapon);
    const bool bEmitterSlide=bEnergy && AquilaHulls::Layout(bGlacier).bSlidingEmitters;
    Install(Rig->Head,Rig->Swivel,TEXT("Head")+Family.RightChop(3),
        bStudy ? Study.Folder : bEmitterSlide ? TEXT("Emitters") : bSliding ? TEXT("Volley") : TEXT("Flush"));
    if (bStudy)
    {
        Rig->DeckRing=NewObject<UStaticMeshComponent>(Owner);
        Install(Rig->DeckRing,Rig->Swivel,Study.Ring,Study.Folder);
        Rig->DeckRing->SetRelativeLocation(FVector(0,0,Hinge));
    }
    Rig->Head->SetRelativeLocation(FVector(0,0,Hinge));
    if (bEmitterSlide)
    {
        Rig->EmitterSlide=NewObject<UStaticMeshComponent>(Owner);
        Install(Rig->EmitterSlide,Rig->Head,Study.Slide,bStudy ? Study.Folder : TEXT("Emitters"));
    }
    auto* Surface=AquilaEnergy::Material();
    auto* Sphere=Surface ? LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")) : nullptr;
    auto MakeFlare=[&](USceneComponent* Anchor,bool bFire,int32 Index)
    {
        auto* Flare=NewObject<UStaticMeshComponent>(Owner);
        Flare->SetupAttachment(Anchor);
        Flare->SetMobility(EComponentMobility::Movable);
        Flare->SetStaticMesh(Sphere);
        Flare->SetMaterial(0,Surface);
        Flare->SetVisibility(false);
        Flare->SetCastShadow(false);
        Flare->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Flare->SetGenerateOverlapEvents(false);
        AquilaEnergy::Style(*Flare,Item.Weapon,false,bGlacier);
        if (bFire)
        {
            Flare->SetCustomPrimitiveDataFloat(4,4.f+int32(Item.Weapon));
            Flare->SetCustomPrimitiveDataFloat(7,float(Item.Mount*.71+Index*1.3));
        }
        Flare->RegisterComponent();
        return Flare;
    };
    if (bEnergy && Sphere)
    {
        auto* Slide=Rig->EmitterSlide ? Rig->EmitterSlide.Get() : Rig->Head.Get();
        const int32 Ports=Item.Weapon==EAquilaWeapon::PulseRepeater ? 3 : 1;
        const auto Mouth=Rig->Head->GetSocketTransform(TEXT("TipB"),RTS_Component).GetLocation();
        for (int32 I=0;I<Ports;++I)
        {
            Rig->Flashes.Add(MakeFlare(Slide,false,I));
            const FName Marker(*FString::Printf(TEXT("Port%d"),I+1));
            Rig->EmitterStarts.Add(Rig->Head->DoesSocketExist(Marker) ? Rig->Head->GetSocketTransform(Marker,RTS_Component).GetLocation() :
                AquilaEnergy::Emitter(Item.Weapon,Mouth,I));
        }
        Rig->MuzzleFire.Add(MakeFlare(Slide,true,0));
    }
    if (bSliding)
    {
        for (int32 I=0;I<(bTwin ? 2 : 1);++I)
        {
            auto* Tube=NewObject<UStaticMeshComponent>(Owner);
            Install(Tube,Rig->Head,bTwin && I ? TEXT("BurstBarrelA") : Study.Slide,bStudy ? Study.Folder : TEXT("Volley"));
            Rig->Barrels.Add(Tube);
            if (bTwin) Rig->IntactBarrels.Add(Tube->GetStaticMesh());
            auto* Flare=NewObject<UStaticMeshComponent>(Owner);
            Flare->SetVisibility(false);
            Flare->SetCastShadow(false);
            Install(Flare,Tube,TEXT("MuzzleFlash"),TEXT("Volley"));
            Flare->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Flare->SetRelativeLocation(Rig->Head->GetSocketTransform(I ? TEXT("TipA") : TEXT("TipB"),RTS_Component).GetLocation());
            Rig->Flashes.Add(Flare);
            if (Sphere) Rig->MuzzleFire.Add(MakeFlare(Tube,true,I));
        }
    }
    if (AquilaHulls::Layout(bGlacier).bRetractable)
    {
        Rig->Hatch=ClosedHatch(Owner,Rig,Item.Mount,bGlacier,FTransform::Identity,bBoarding);
        Rig->Well=HatchPart(Owner,Rig,FTransform::Identity,bGlacier,bBoarding,TEXT("Wells"),TEXT("Well"),Item.Mount);
    }
    Rig->SetOperationalPose({0,0},0.);
    return Rig;
}

FAquilaRigPose UAquilaGunRig::DisplayPose(double Seconds) const
{
    const double Phase=Seconds*2.*PI/16.;
    const auto& Seat=AquilaHulls::Layout(bGlacierShip).Guns[Gun.Mount];
    const double Yaw=-152.*FMath::Sin(Phase)-Seat.Rotator().Yaw;
    return {Yaw,24.*FMath::Sin(Phase)*FMath::Cos(((Gun.Mount/2)%5-2)*.13)};
}

void UAquilaGunRig::SetPose(const FAquilaRigPose& Pose)
{
    Swivel->SetRelativeRotation(FRotator(0,Pose.Yaw,0));
    Head->SetRelativeRotation(FRotator(Pose.Pitch,0,0));
    const int32 Family=int32(Gun.Weapon);
    const auto& Layout=AquilaHulls::Layout(bGlacierShip);
    const FVector2D Width=CoverScales(Gun.Weapon,Pose.Pitch,Head->GetRelativeLocation().Z,
        Layout.bStudyGun[Family] ? &Layout.StudyMovingBounds[Family] : nullptr);
    ForwardCover->SetRelativeScale3D(FVector(Width.X,1,1));
    AftCover->SetRelativeScale3D(FVector(Width.Y,1,1));
}

void UAquilaGunRig::SetOperationalPose(const FAquilaRigPose& Pose,double Travel)
{
    if (!Hatch) { SetPose(Pose); return; }
    if (Travel==0. && LastTravel==0.) return;
    const double Open=EaseTravel(Travel/.28);
    const double Rise=GunRise(Travel);
    const double Aim=GunAim(Travel);
    if (Travel!=LastTravel)
    {
        const bool bShowWell=Travel>0.;
        const bool bShowHead=Rise>0.;
        const bool bShowPanel=Open<1.;
        auto Show=[&](UStaticMeshComponent* Part,bool Visible)
        {
            if (Part->GetVisibleFlag()!=Visible) Part->SetVisibility(Visible,false);
            if (bBoardingCollision)
            {
                auto Mode=Visible ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision;
                if (Part->GetCollisionEnabled()!=Mode) Part->SetCollisionEnabled(Mode);
            }
        };
        Show(Hatch,bShowPanel);
        Show(this,bShowWell);
        Show(Well,bShowWell);
        for (auto* Part:{Swivel.Get(),Head.Get(),ForwardCover.Get(),AftCover.Get()}) Show(Part,bShowHead);
        for (auto& Tube : Barrels) Show(Tube,bShowHead);
        if (EmitterSlide) Show(EmitterSlide,bShowHead);
        if (DeckRing) Show(DeckRing,bShowHead);
        if (bShowPanel)
        {
            Hatch->SetRelativeTransform(FAquilaRigPose::HatchPose(Travel));
        }
        Swivel->SetRelativeLocation(FVector(0,0,-68.*(1.-Rise)));
        LastTravel=Travel;
    }
    SetPose({FRotator::NormalizeAxis(Pose.Yaw)*Aim,FRotator::NormalizeAxis(Pose.Pitch)*Aim});
}

namespace
{
constexpr double FragmentLife=1.50;
constexpr int32 FragmentCount=5;
}

void UAquilaGunRig::ReleaseFragments(int32 Barrel,double When)
{
    FlyingMetal.SetNum(2*FragmentCount);
    ReleaseTime[Barrel]=When;
    ReleasePose[Barrel]=Head->GetRelativeTransform()*Swivel->GetRelativeTransform();
    for (int32 Part=0;Part<FragmentCount;++Part)
    {
        const FString Name=FString::Printf(TEXT("%s%c%d"),Part<3 ? TEXT("Shard") : TEXT("Chip"),
            Barrel ? TEXT('A') : TEXT('B'),Part<3 ? Part : Part-3);
        if (auto* Mesh=AquilaHulls::LoadRigPart(bGlacierShip,Name,TEXT("Fracture")))
        {
            auto* Piece=NewObject<UStaticMeshComponent>(GetOwner());
            Piece->SetupAttachment(this);
            Piece->SetMobility(EComponentMobility::Movable);
            Piece->SetStaticMesh(Mesh);
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->SetGenerateOverlapEvents(false);
            Piece->RegisterComponent();
            FlyingMetal[Barrel*FragmentCount+Part]=Piece;
        }
    }
}

void UAquilaGunRig::MoveFragments(int32 Barrel,double Age)
{
    // Pieces move in the frame at release. A turning head cannot drag them back around the fitting.
    static const FVector Velocity[]={{34,52,22},{63,-24,34},{44,13,67},{-8,47,42},{12,-36,58}};
    static const FVector Axes[]={{.3,.8,.5},{.6,-.4,.7},{-.7,.4,.3},{.8,.2,-.5},{-.3,.7,.8}};
    const double Side=Barrel ? 1. : -1.;
    const bool Expired=Age<0. || Age>=FragmentLife;
    for (int32 Part=0;Part<FragmentCount;++Part)
    {
        auto& Piece=FlyingMetal[Barrel*FragmentCount+Part];
        if (!Piece) continue;
        if (Expired) { Piece->DestroyComponent(); Piece=nullptr; continue; }
        const FVector Center=Piece->GetStaticMesh()->GetBoundingBox().GetCenter();
        const FQuat Spin(Axes[Part].GetSafeNormal(),Side*Age*(3.4+Part*.97));
        const FVector Travel=Velocity[Part]*FVector(1,Side,1)*Age;
        // Over the last quarter-second the small fragments fade below visible size at their own centers.
        const double Scale=FMath::Clamp((FragmentLife-Age)*4.,0.,1.);
        const FVector Origin=Center+Travel-Spin.RotateVector(Center)*Scale;
        Piece->SetRelativeTransform(FTransform(Spin,Origin,FVector(Scale))*ReleasePose[Barrel]);
    }
    if (Expired) ReleaseTime[Barrel]=-1.;
}

void UAquilaGunRig::UpdateFractures(const FAquilaCampaign& Campaign,bool bEnemy,bool bLive,uint8 Broken)
{
    for (int32 I=0;I<IntactBarrels.Num();++I)
    {
        const uint8 Bit=1<<I;
        if ((LastBroken^Broken)&Bit)
        {
            auto* Tube=Barrels[I].Get();
            UStaticMesh* Remnant=nullptr;
            if ((Broken&Bit) && AquilaHulls::Layout(bGlacierShip).bStudyGun[int32(Gun.Weapon)])
                Remnant=AquilaHulls::LoadRigPart(bGlacierShip,I ? TEXT("StumpA") : TEXT("StumpB"),TEXT("Fracture"));
            Tube->SetStaticMesh(Remnant ? Remnant : IntactBarrels[I].Get());
            Tube->SetRelativeTransform(FTransform::Identity);
            if ((Broken&Bit) && !Remnant)
            {
                const double Root=IntactBarrels[I]->GetBoundingBox().Min.X;
                Tube->SetRelativeTransform(FAquilaRigPose::ShortenedBarrel(Root));
            }
            if (Remnant && bLive && Head->GetVisibleFlag())
            {
                const auto* Impact=Campaign.Impacts.FindByPredicate([&](const auto& Hit){
                    return Hit.bTargetEnemy==bEnemy && Hit.StruckMount==Gun.Mount && Hit.StruckBarrel==I && Hit.Age<FragmentLife;
                });
                if (Impact || Campaign.TrialSupply)
                    ReleaseFragments(I,Campaign.BattleTime-(Impact ? Impact->Age : 0.));
            }
        }
        if (ReleaseTime[I]>=0.)
            MoveFragments(I,bLive && (Broken&Bit) ? Campaign.BattleTime-ReleaseTime[I] : FragmentLife);
    }
}

void UAquilaGunRig::ShowBarrelDamage(int32 I,double Age)
{
    auto& Tube=*Barrels[I];
    auto& Vent=BarrelVents[I];
    auto& Slot=HotSlots[I];
    if (Age<0. || Age>=AquilaDamageEffects::CoolingSeconds)
    {
        if (Slot!=INDEX_NONE) { Tube.SetMaterial(Slot,nullptr); Slot=INDEX_NONE; }
        if (Vent) { Vent->DestroyComponent(); Vent=nullptr; }
        return;
    }
    const FBox Original=IntactBarrels[I]->GetBoundingBox();
    FVector Mouth=Original.GetCenter();
    // The fitted tubes tear around the middle of their exposed length; each tooth has a different reach.
    Mouth.X=FMath::Lerp(Original.Min.X,Original.Max.X,.545);
    const double Radius=Original.GetExtent().Z/1.17;
    if (!Vent && Age<AquilaDamageEffects::VentSeconds)
        Vent=AquilaDamageEffects::CreateVent(Head,Mouth,FVector(.48,I ? .24 : -.24,1.),
            8.3*Radius,5.3*Radius,float(.77*Gun.Mount+I*5.6+(bGlacierShip ? .8 : 0.)),false);
    AquilaDamageEffects::ShowVent(Vent,Age);

    if (Slot==INDEX_NONE)
    {
        const int32 Surface=Tube.GetStaticMesh()->GetStaticMaterials().IndexOfByPredicate([](const FStaticMaterial& M){
            return M.MaterialInterface && M.MaterialInterface->GetFName()==FName(TEXT("Freshly_torn_alloy"));
        });
        if (Surface!=INDEX_NONE)
            if (auto* Hot=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_TornMetalHeat.M_TornMetalHeat")))
            {
                Tube.SetMaterial(Surface,Hot);
                Slot=Surface;
            }
    }
    if (Slot!=INDEX_NONE)
    {
        const float Heat=float(FMath::Pow(FMath::Max(0.,1.-Age/AquilaDamageEffects::CoolingSeconds),1.65));
        Tube.SetCustomPrimitiveDataVector4f(0,FVector4f(Heat,float(Mouth.X),float(Mouth.Y),0.f));
    }
}

void UAquilaGunRig::ShowReceiverDamage(const FAquilaReceiverDamage* Damage,double BattleTime,bool bLive)
{
    if (!Damage && !PowerCell) return;
    if (!PowerCell)
    {
        OpenReceiver=AquilaHulls::LoadRigPart(bGlacierShip,TEXT("DamagedReceiver"),TEXT("Study"));
        if (!OpenReceiver) return;
        IntactReceiver=Head->GetStaticMesh();
        PowerCell=NewObject<UStaticMeshComponent>(GetOwner());
        PowerCell->SetupAttachment(Head);
        PowerCell->SetMobility(EComponentMobility::Movable);
        PowerCell->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
        PowerCell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        PowerCell->SetGenerateOverlapEvents(false);
        PowerCell->SetRelativeScale3D(AquilaReceiver::PowerSize/100.);
        auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundation/M_Glow.M_Glow"));
        CellFinish=UMaterialInstanceDynamic::Create(Glow,this);
        CellFinish->SetScalarParameterValue(TEXT("Glow"),1.45f);
        PowerCell->SetMaterial(0,CellFinish);
        PowerCell->RegisterComponent();
        auto* Wire=UMaterialInstanceDynamic::Create(Glow,this);
        Wire->SetVectorParameterValue(TEXT("Color"),FLinearColor(.27f,.66f,1.f));
        Wire->SetScalarParameterValue(TEXT("Glow"),6.f);
        AquilaDamageEffects::CreatePowerArcs(Head,Wire,PowerArcs);
    }
    auto* Shell=Damage ? OpenReceiver.Get() : IntactReceiver.Get();
    if (Head->GetStaticMesh()!=Shell) Head->SetStaticMesh(Shell);
    const bool Visible=Damage && Head->GetVisibleFlag();
    if (PowerCell->GetVisibleFlag()!=Visible) PowerCell->SetVisibility(Visible);
    const bool Failed=Damage && Damage->PowerLostAt>=0.;
    if (LastCellState!=int8(Failed))
    {
        CellFinish->SetVectorParameterValue(TEXT("Color"),Failed ? FLinearColor(.045f,.055f,.065f) : FLinearColor(.06f,.78f,.91f));
        PowerCell->SetRelativeLocationAndRotation(AquilaReceiver::PowerAt+(Failed ? FVector(-1,1,-2) : FVector::ZeroVector),
            Failed ? FRotator(24,0,19) : FRotator::ZeroRotator);
        LastCellState=int8(Failed);
    }
    AquilaDamageEffects::ShowPowerDamage(Head,PowerCell,PowerVent,PowerArcs,Visible && Failed && bLive ? BattleTime-Damage->PowerLostAt : -1.);
}

void UAquilaGunRig::ShowShots(const FAquilaCampaign& Campaign,bool bEnemy,bool bLive)
{
    if (Flashes.IsEmpty()) return;
    uint8 Broken=0;
    if (!IntactBarrels.IsEmpty())
    {
        const auto& Supply=Campaign.TrialSupply;
        const FVector2D* BreakTimes=nullptr;
        const FAquilaReceiverDamage* Receiver=nullptr;
        if (Supply && !bEnemy && Supply->Mount==Gun.Mount)
        {
            Broken=uint8(!Supply->BarrelWorks[0]) | (uint8(!Supply->BarrelWorks[1])<<1);
            BreakTimes=&Supply->BarrelBreakTimes;
        }
        else if (Campaign.DuelStats && Campaign.DuelStats->bSpatialTwins)
        {
            const auto& Rack=Campaign.Loadout.ForShip(bEnemy).Rack;
            const int32 Item=Rack ? Rack->At(Gun.Mount) : INDEX_NONE;
            if (Item!=INDEX_NONE)
            {
                const auto& Battery=Campaign.Guns[int32(bEnemy)];
                Broken=Battery.BrokenBarrels[Item];
                BreakTimes=Battery.BarrelBreakTimes.Find(Item);
                Receiver=Battery.Receivers.Find(Item);
            }
        }
        ShowReceiverDamage(Receiver,Campaign.BattleTime,bLive);
        if (Broken!=LastBroken || ReleaseTime[0]>=0. || ReleaseTime[1]>=0.) UpdateFractures(Campaign,bEnemy,bLive,Broken);
        if (Broken || LastBroken)
            for (int32 I=0;I<IntactBarrels.Num();++I)
                ShowBarrelDamage(I,bLive && Head->GetVisibleFlag() && (Broken&(1<<I)) && BreakTimes && (*BreakTimes)[I]>=0.
                    ? Campaign.BattleTime-(*BreakTimes)[I] : -1.);
    }
    const FVector2D* Times=bLive && Campaign.bBattle ? Campaign.Guns[int32(bEnemy)].LastMuzzleTime.Find(Gun.Mount) : nullptr;
    const FShotMotion& Shot=Motion[int32(Gun.Weapon)];
    if (Broken==LastBroken && !bShotVisible && (!Times || Campaign.BattleTime-FMath::Max(Times->X,Times->Y)>=Shot.ReturnTime)) return;
    LastBroken=Broken;
    const bool Show=Head->GetVisibleFlag();
    if (FAquilaTurret::IsPlasma(Gun.Weapon))
    {
        const double Duration=AquilaEnergy::FlashSeconds(Gun.Weapon);
        const double Age=Times && Times->X>=0. ? Campaign.BattleTime-Times->X : Shot.ReturnTime;
        const bool Active=Age>=0. && Age<Duration && Show;
        if (EmitterSlide) EmitterSlide->SetRelativeLocation(FAquilaRigPose::SlideOffset(Gun.Weapon,Age));
        const FVector Mouth=Head->GetSocketTransform(TEXT("TipB"),RTS_Component).GetLocation();
        for (int32 I=0;I<Flashes.Num();++I)
        {
            auto& Flare=*Flashes[I];
            if (Active)
            {
                const double Phase=Age/Duration;
                Flare.SetRelativeTransform(AquilaEnergy::MuzzlePose(Gun.Weapon,Mouth,EmitterStarts[I],Phase));
                Flare.SetCustomPrimitiveDataFloat(5,float(Phase));
            }
            if (Active!=Flare.GetVisibleFlag()) Flare.SetVisibility(Active);
        }
        // The three repeater strokes meet ahead of the ports; keep their separate roots visible.
        const double Offset=Gun.Weapon==EAquilaWeapon::PulseRepeater ? 30. : 6.;
        if (MuzzleFire.Num()) ShowMuzzleFire(*MuzzleFire[0],Shot,Mouth+FVector(Offset,0,0),Age,Show);
        bShotVisible=Age>=0. && Age<Shot.ReturnTime;
        return;
    }
    const bool bHeavy=Gun.Weapon==EAquilaWeapon::KineticCannon;
    bShotVisible=false;
    for (int32 I=0;I<Barrels.Num();++I)
    {
        const bool bBroken=(Broken & (1<<I))!=0;
        const double Age=!bBroken && Times && (*Times)[I]>=0. ? Campaign.BattleTime-(*Times)[I] : Shot.ReturnTime;
        const bool Active=Age>=0. && Age<Shot.ReturnTime;
        bShotVisible|=Active;
        if (!bBroken) Barrels[I]->SetRelativeLocation(FAquilaRigPose::SlideOffset(Gun.Weapon,Age));
        const double FlashTime=bHeavy ? .14 : .085;
        const bool Lit=Active && Age<FlashTime && Head->GetVisibleFlag();
        auto* Flare=Flashes[I].Get();
        if (MuzzleFire.IsValidIndex(I)) ShowMuzzleFire(*MuzzleFire[I],Shot,Flare->GetRelativeLocation(),Age,Show);
        if (Lit)
        {
            const double Fade=1.-Age/FlashTime;
            const double Core=MuzzleFire.IsEmpty() ? (bHeavy ? 91. : 62.) : (bHeavy ? 60. : 42.);
            const double Length=Core*(.22+.78*Fade);
            Flare->SetRelativeScale3D(FVector(Length,Length*(bHeavy ? 1.35 : 1.),Length*(bHeavy ? 1.35 : 1.)));
        }
        if (Flare->GetVisibleFlag()!=Lit) Flare->SetVisibility(Lit);
    }
}

void UAquilaGunRig::OnComponentDestroyed(bool bDestroyingHierarchy)
{
    if (!bDestroyingHierarchy)
    {
        // Runtime refits remove the whole fitting. Each mesh stays individually registered for rendering.
        for (auto& Flare : Flashes) if (IsValid(Flare)) Flare->DestroyComponent();
        for (auto& Cloud : MuzzleFire) if (IsValid(Cloud)) Cloud->DestroyComponent();
        for (auto& Piece : FlyingMetal) if (IsValid(Piece)) Piece->DestroyComponent();
        for (auto& Vent : BarrelVents) if (IsValid(Vent)) Vent->DestroyComponent();
        for (auto& Arc : PowerArcs) if (IsValid(Arc)) Arc->DestroyComponent();
        if (IsValid(PowerVent)) PowerVent->DestroyComponent();
        if (IsValid(PowerCell)) PowerCell->DestroyComponent();
        if (IsValid(EmitterSlide)) EmitterSlide->DestroyComponent();
        for (auto& Tube : Barrels) if (IsValid(Tube)) Tube->DestroyComponent();
        for (auto* Piece : {Head.Get(),ForwardCover.Get(),AftCover.Get(),Hatch.Get(),Well.Get()})
            if (IsValid(Piece)) Piece->DestroyComponent();
        if (IsValid(DeckRing)) DeckRing->DestroyComponent();
        if (IsValid(Swivel)) Swivel->DestroyComponent();
    }
    Super::OnComponentDestroyed(bDestroyingHierarchy);
}
