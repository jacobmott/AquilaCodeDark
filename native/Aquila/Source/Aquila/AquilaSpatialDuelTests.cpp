#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaDamageEffects.h"
#include "AquilaDuelContact.h"
#include "AquilaGameMode.h"
#include "AquilaGunRig.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

class FAquilaSpatialDuelFrames : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& Game;
    AAquilaFlightPawn& Pawn;
    APlayerController& Player;
    FString Folder, Pending;
    int32 Side=0, Frame=0, EndFrame=0;
    int32 SightFrame=0, FirstShotFrame=INDEX_NONE;
    double WarmUntil=0., Requested=0.;
    int32 AngleShot=INDEX_NONE;
    bool bCapturedAngles=false, bSawDeckHit=false;
    int32 DetailStage=0, DetailView=INDEX_NONE;
    double FirstBreak=-1.;
    FVector DetailFocus, FirstShard;
    TWeakObjectPtr<UAquilaGunRig> Watched;
    float StartYaw=0., StartPitch=0.;
    double StartDistance=0.;
    FVector StartEye, ContactFocus;
    FTransform VolumeOnShip;
    int32 VolumeIndex=INDEX_NONE;

    void Screenshot(const FString& Path)
    {
        Pending=Path;
        Requested=FPlatformTime::Seconds();
        FScreenshotRequest::RequestScreenshot(Pending,false,false);
    }

    void CaptureSightline()
    {
        const bool Glacier=Side!=0;
        if (!SightFrame) Pawn.WatchTwinDuel(!Glacier);
        auto& C=Game.Campaign;
        const auto& Gun=C.Loadout.ForShip(Glacier).Rack->Stock[0];
        const FVector Ship=Glacier ? C.EnemyPosition : C.ShipPosition;
        auto& Target=Glacier ? C.ShipPosition : C.EnemyPosition;
        const FVector Along=Glacier ? FVector(-35000,-12000,0) : FVector(35000,12000,0);
        // Recreate the reported review angle, then move only the target across the edge of the deck.
        Target=Ship+Along+FVector(0,0,FMath::Lerp(-14500.,20000.,FMath::Clamp((SightFrame-24)/32.,0.,1.)));
        if (!SightFrame)
        {
            C.Guns[1-Side].Clock[0]=120.;
            for (int32 I=0;I<60;++I) Game.Tick(1.f/24);
            const FRotator Facing(0,Glacier ? 180. : FMath::RadiansToDegrees(C.Heading),0);
            const FVector Hinge=FAquilaRigPose::Tracking(C,Gun,Glacier).HeadToShip(Gun,Glacier,1.).GetLocation();
            Pawn.OrbitYaw=Along.Rotation().Yaw+62.;
            Pawn.OrbitPitch=24.;
            Pawn.OrbitDistance=92.;
            Pawn.FrameFreeView(Ship+Facing.RotateVector(Hinge)/Pawn.ExteriorScale);
            Player.PlayerCameraManager->SetGameCameraCutThisFrame();
            FirstShotFrame=INDEX_NONE;
        }
        Game.Tick(1.f/24);
        Pawn.Tick(1.f/24);
        Player.PlayerCameraManager->UpdateCamera(0);
        const auto* Rig=Pawn.MountedRigs[Side].FindByPredicate([&](const auto& P){ return P.IsValid() && P->Gun.Mount==Gun.Mount; });
        if (!Rig || (*Rig)->MuzzleFire.IsEmpty()) { Test.AddError(TEXT("Missing visible cannon for deck clearance")); Side=2; return; }
        const bool Fired=C.Guns[Side].LastMuzzleTime.Contains(Gun.Mount);
        const bool Flash=(*Rig)->MuzzleFire[0]->GetVisibleFlag();
        if (SightFrame<=24)
            Test.TestTrue(TEXT("The deployed cannon holds behind its own deck without a projectile, flash or recoil"),
                C.Guns[Side].Deployment==1. && !Fired && !Flash && C.Rounds.IsEmpty() && (*Rig)->Barrels[0]->GetRelativeLocation().IsNearlyZero());
        if (Fired && FirstShotFrame==INDEX_NONE)
        {
            Test.TestTrue(TEXT("The first clear shot leaves the visible barrel with a flash and a live projectile"),
                SightFrame>24 && Flash && C.Rounds.ContainsByPredicate([&](const auto& R){return R.bEnemy==Glacier && R.Weapon==Gun.Weapon;}));
            FirstShotFrame=SightFrame;
        }
        if (SightFrame==79)
        {
            Test.TestTrue(TEXT("The same cannon opens fire once the target clears its carrier"),FirstShotFrame>24);
            Test.AddInfo(FString::Printf(TEXT("Carrier sightline %s | mount %d | covered frames 25 | first shot frame %d | captured frames 80"),
                Glacier ? TEXT("Glacier") : TEXT("Delta"),Gun.Mount,FirstShotFrame));
        }
        Screenshot(Folder/TEXT("clearance")/FString::Printf(TEXT("%s-%03d.png"),Glacier ? TEXT("glacier") : TEXT("delta"),SightFrame++));
    }

    void BeginAngles(const FAquilaVisualBurst& Burst)
    {
        const auto& C=Game.Campaign;
        const auto* Ship=Side ? Pawn.EnemyRoot.Get() : Pawn.ShipRoot.Get();
        const FVector Contact=Ship->GetRelativeRotation().RotateVector(Burst.Point);
        ContactFocus=(Side ? C.EnemyPosition : C.ShipPosition)+Contact/Pawn.ExteriorScale;
        StartEye=Pawn.ObserverOrigin; StartPitch=Pawn.OrbitPitch; StartYaw=Pawn.OrbitYaw; StartDistance=Pawn.OrbitDistance;
        double Nearest=TNumericLimits<double>::Max();
        for (int32 I=0;I<Pawn.ImpactVolumes->GetInstanceCount();++I)
        {
            FTransform Pose;
            Pawn.ImpactVolumes->GetInstanceTransform(I,Pose);
            Pose.AddToTranslation(-Ship->GetRelativeLocation());
            const double Distance=FVector::Distance(Pose.GetLocation(),Contact);
            if (Distance<Nearest) { VolumeOnShip=Pose; VolumeIndex=I; Nearest=Distance; }
        }
        if (!Test.TestTrue(TEXT("The struck barrel has a nearby three-dimensional impact volume"),
            VolumeIndex!=INDEX_NONE && Nearest<VolumeOnShip.GetScale3D().GetMax()*50. &&
            Pawn.ImpactVolumes->GetStaticMesh()->GetBounds().BoxExtent.GetMin()>45.)) return;
        Test.TestTrue(TEXT("A barrel impact draws no destruction card"),Pawn.DestructionFlares->GetInstanceCount()==0);
        Test.AddInfo(FString::Printf(TEXT("Frozen impact %s | serial %llu | age %.4f s | movie frame %d"),
            Side ? TEXT("Glacier") : TEXT("Delta"),Burst.Serial,Burst.Age,Frame));
        AngleShot=0;
        bCapturedAngles=true;
    }

    void CaptureAngles()
    {
        struct FView { const TCHAR* Label; float YawOffset, Pitch; bool bHideCarrier=false; };
        constexpr FView Views[]={{TEXT("quarter"),0.,42.},{TEXT("side"),-50.,15.},{TEXT("above"),56.,74.},
            {TEXT("behind-hull"),0.,-89.},{TEXT("without-hull"),0.,-89.,true}};
        if (AngleShot==2*UE_ARRAY_COUNT(Views))
        {
            Pawn.OrbitYaw=StartYaw; Pawn.OrbitPitch=StartPitch; Pawn.OrbitDistance=StartDistance;
            Pawn.ObserverOrigin=StartEye;
            Pawn.UpdateCamera(); Pawn.RenderCampaign(0);
            Player.PlayerCameraManager->UpdateCamera(0);
            Player.PlayerCameraManager->SetGameCameraCutThisFrame();
            AngleShot=INDEX_NONE;
            return;
        }
        const auto& View=Views[AngleShot/2];
        const bool bLit=(AngleShot%2)==0;
        Pawn.OrbitYaw=StartYaw+View.YawOffset;
        Pawn.OrbitPitch=View.Pitch;
        Pawn.OrbitDistance=View.Pitch<0. ? 360. : StartDistance*.61;
        Pawn.FrameFreeView(ContactFocus);
        Pawn.UpdateCamera(); Pawn.RenderCampaign(0);
        Player.PlayerCameraManager->UpdateCamera(0);
        Player.PlayerCameraManager->SetGameCameraCutThisFrame();
        FTransform Pose;
        Pawn.ImpactVolumes->GetInstanceTransform(VolumeIndex,Pose);
        Pose.AddToTranslation(-(Side ? Pawn.EnemyRoot : Pawn.ShipRoot)->GetRelativeLocation());
        Test.TestTrue(TEXT("Orbiting the frozen hit preserves its position, orientation and size on the ship"),Pose.Equals(VolumeOnShip,.01));
        // The underside can be completely unlit. Remove the carrier in the last control pair to prove occlusion.
        if (View.bHideCarrier) (Side ? Pawn.EnemyRoot : Pawn.ShipRoot)->SetHiddenInGame(true,true);
        Pawn.ImpactVolumes->SetVisibility(bLit);
        Screenshot(Folder/TEXT("angles")/FString::Printf(TEXT("%s-%s%s.png"),Side ? TEXT("glacier") : TEXT("delta"),
            View.Label,bLit ? TEXT("") : TEXT("-control")));
        ++AngleShot;
    }

    void CaptureDetail()
    {
        const int32 End=DetailStage>=2 ? 4 : 2;
        if (DetailView==End)
        {
            Pawn.OrbitYaw=StartYaw; Pawn.OrbitPitch=StartPitch; Pawn.OrbitDistance=StartDistance;
            Pawn.ObserverOrigin=StartEye;
        }
        else
        {
            Pawn.OrbitYaw=StartYaw+(DetailView==1 ? -32. : 0.);
            Pawn.OrbitPitch=DetailView==1 ? 23. : 42.;
            Pawn.OrbitDistance=StartDistance*(DetailStage==1 ? .53 : .36);
            Pawn.FrameFreeView(DetailFocus);
        }
        Pawn.UpdateCamera(); Pawn.RenderCampaign(0);
        Player.PlayerCameraManager->UpdateCamera(0);
        Player.PlayerCameraManager->SetGameCameraCutThisFrame();
        if (DetailView==End) { DetailView=INDEX_NONE; ++DetailStage; return; }
        // Freeze the ordinary hit and remove one effect at a time at the same camera and simulation instant.
        if (DetailView==2 && Watched->BarrelVents[0]) Watched->BarrelVents[0]->SetVisibility(false);
        if (DetailView==3) Watched->Barrels[0]->SetCustomPrimitiveDataFloat(0,0.f);
        const TCHAR* Stage[]={TEXT("before"),TEXT("pieces"),TEXT("venting"),TEXT("after")};
        const TCHAR* View[]={TEXT("0"),TEXT("1"),TEXT("vent-off"),TEXT("heat-off")};
        Screenshot(Folder/TEXT("angles")/FString::Printf(TEXT("%s-%s-%s.png"),
            Side ? TEXT("glacier") : TEXT("delta"),Stage[DetailStage],View[DetailView++]));
    }

    void Controls(const FAquilaCampaign& Launch,const FAquilaRound& Round)
    {
        auto Deck=Launch;
        auto& DeckBattery=Deck.Guns[Side];
        DeckBattery.LastMuzzleTime.Reset();
        const auto& Gun=*Deck.DuelTwin(Side!=0);
        const auto Head=FAquilaRigPose::Tracking(Deck,Gun,Side!=0).HeadToShip(Gun,Side!=0,1.);
        const auto& Tips=AquilaHulls::Layout(Side!=0).StudyMuzzles[int32(EAquilaWeapon::TwinTurrets)];
        for (int32 I=0;I<3;++I)
        {
            FVector P=(I<2 ? Tips[I] : (Tips[0]+Tips[1])*.5)*FVector(.88,1,1);
            const FVector Above=Head.TransformPosition(P+FVector(0,0,7));
            const FVector Below=Head.TransformPosition(P-FVector(0,0,7));
            AquilaDuelContact::FSurface Surface;
            const bool Hit=AquilaDuelContact::Sweep(Deck,Side!=0,Above,Below,Surface);
            if (I<2) Test.TestTrue(TEXT("Mirrored paths distinguish the two fitted barrel meshes"),Hit && Surface.Barrel==I);
            else Test.TestTrue(TEXT("A path between the neighboring barrels leaves both intact"),Surface.Barrel==INDEX_NONE);
            if (I==0)
            {
                auto& Mask=DeckBattery.BrokenBarrels[Deck.DuelStats->TwinItem[Side]];
                Mask=1;
                AquilaDuelContact::FSurface Gap;
                Test.TestFalse(TEXT("The missing tip leaves open space"),
                    AquilaDuelContact::Sweep(Deck,Side!=0,Above,Below,Gap));
                const auto Back=Head.TransformVector(FVector((Side ? 28. : 32.)-P.X,0,0));
                AquilaDuelContact::FSurface Stump;
                Test.TestTrue(TEXT("The remaining metal still stops a crossing without breaking another barrel"),
                    AquilaDuelContact::Sweep(Deck,Side!=0,Above+Back,Below+Back,Stump) && Stump.Barrel==INDEX_NONE);
                Mask=0;
                AquilaDuelContact::FSurface Hull;
                Test.TestTrue(TEXT("Intervening deck blocks a path from beneath the ship"),
                    AquilaDuelContact::Sweep(Deck,Side!=0,Below-FVector(0,0,2000),Above,Hull) && Hull.Barrel==INDEX_NONE);
            }
        }
        DeckBattery.Deployment=0.;
        AquilaDuelContact::FSurface Closed;
        const FVector Seat=Gun.MountedPose(Side!=0).GetLocation();
        Test.TestTrue(TEXT("The stowed gun is covered by a solid surface"),
            AquilaDuelContact::Sweep(Deck,Side!=0,Seat+FVector(0,0,50),Seat-FVector(0,0,50),Closed) && Closed.Barrel==INDEX_NONE);
        // Replay this naturally fired projectile in isolation. Change one condition at a time.
        for (int32 Case=0;Case<5;++Case)
        {
            auto C=Launch;
            C.Rounds={Round};
            for (auto& Battery:C.Guns) for (double& Clock:Battery.Clock) Clock=60.;
            if (Case==1) C.Rounds[0].Ammo=EAquilaAmmo::Standard;
            if (Case==2) C.Loadout.ForShip(Side!=0).Armor=EAquilaArmor::Reinforced;
            if (Case==3) C.Rounds[0].Velocity+=FVector(0,0,6000);
            if (Case==4)
                C.EditDuelShip(Side!=0,[](FAquilaShipLoadout& Ship){ Ship.Rack->Stock[0].Mount=INDEX_NONE; });
            const double ShieldBefore=Side ? C.EnemyShield : C.Shield;
            FAquilaImpact Contact;
            for (int32 Step=0;Step<2401 && !C.Rounds.IsEmpty();++Step)
            {
                C.Step(1./120);
                if (const auto* Hit=C.Impacts.FindByPredicate([&](const auto& H){return H.RoundId==Round.Id;})) Contact=*Hit;
            }
            const uint8 Broken=C.Guns[Side].BrokenBarrels[0];
            switch (Case)
            {
            case 0: Test.TestTrue(TEXT("Unchanged flight without a scripted hit selects the first barrel"),Contact.StruckBarrel==0 && Broken==1); break;
            case 1: Test.TestTrue(TEXT("A shield stops the same line before either barrel fails"),Contact.bShield && !Contact.bHull && Broken==0 &&
                (Side ? C.EnemyShield : C.Shield)<ShieldBefore); break;
            case 2: Test.TestTrue(TEXT("Incompatible plating blocks the phase round at contact"),Contact.bBlocked && !Contact.bHull && Broken==0); break;
            case 3: Test.TestTrue(TEXT("A deflected shot misses both the ship and the gun"),!Contact.Serial && Broken==0 && C.DuelStats->Shots[1-Side].Misses>0); break;
            case 4: Test.TestTrue(TEXT("An incoming round cannot damage a fitting removed after launch"),Broken==0 && Contact.StruckBarrel==INDEX_NONE); break;
            }
        }
    }

    bool Measure(double& First,double& Second)
    {
        auto C=Game.Campaign;
        const auto* Twin=C.DuelTwin(Side!=0);
        if (!Test.TestTrue(TEXT("The ordinary duel owns the fitted twin outside the cutaway"),Twin && !C.TrialSupply && C.DuelStats->bSpatialTwins)) return false;
        const int32 Item=C.DuelStats->TwinItem[Side], Mount=Twin->Mount;
        TSet<uint64> Flights;
        uint64 Seen=0;
        bool Replayed=false;
        int32 SurvivorShots=0;
        FVector2D LastTimes(-1,-1), AtFirst(-1,-1), AtSecond(-1,-1);
        FVector Contacts[2]={};
        for (int32 Step=0;Step<120*28;++Step)
        {
            C.Step(1./120);
            for (const auto& Round:C.Rounds)
                if (int32(Round.bEnemy)!=Side && Round.Ammo==EAquilaAmmo::Phase)
                {
                    Flights.Add(Round.Id);
                    if (!Replayed && Round.bMeshFlight) { Controls(C,Round); Replayed=true; }
                }
            const auto* Times=C.Guns[Side].LastMuzzleTime.Find(Mount);
            if (First>0. && Second<0. && Times && Times->Y>LastTimes.Y) ++SurvivorShots;
            if (Times) LastTimes=*Times;
            for (const auto& Hit:C.Impacts)
            {
                if (Hit.Serial<=Seen || int32(Hit.bTargetEnemy)!=Side || Hit.StruckBarrel==INDEX_NONE) continue;
                Seen=Hit.Serial;
                Test.TestTrue(TEXT("Contact belongs to an observed incoming flight"),Flights.Contains(Hit.RoundId) && Hit.StruckMount==Mount);
                Test.TestTrue(TEXT("Phase contact has a measured surface normal and leaves the shield charged"),
                    Hit.SurfaceNormal.IsUnit() && Hit.bHull && !Hit.bShield && (Side ? C.EnemyShield : C.Shield)==100.);
                if (Hit.StruckBarrel==0 && First<0.) { First=C.BattleTime; AtFirst=LastTimes; Contacts[0]=Hit.LocalContact; }
                if (Hit.StruckBarrel==1 && Second<0.) { Second=C.BattleTime; AtSecond=LastTimes; Contacts[1]=Hit.LocalContact; }
            }
            if (First>0. && Second<0.) Test.TestTrue(TEXT("A broken first barrel stays silent"),LastTimes.X==AtFirst.X);
            if (Second>0. && C.BattleTime>Second+2.)
            {
                Test.TestTrue(TEXT("Two broken barrels stay silent beyond the next burst"),LastTimes==AtSecond && C.Guns[Side].BrokenBarrels[Item]==3);
                break;
            }
        }
        Test.AddInfo(FString::Printf(TEXT("Duel %s | first %.4f | sibling shots %d | second %.4f | different surface points %.2f m | flights %d"),
            Side ? TEXT("Glacier") : TEXT("Delta"),First,SurvivorShots,Second,FVector::Distance(Contacts[0],Contacts[1]),Flights.Num()));
        const bool HitBoth=First>0. && Second>First && SurvivorShots>0 && !Contacts[0].Equals(Contacts[1],.1);
        Test.TestTrue(TEXT("The surviving barrel fires between distinct contacts"),HitBoth);
        if (HitBoth)
        {
            C.EditDuelShip(Side!=0,[](auto& Ship){ Ship.Rack->Stock[0].Ammo=EAquilaAmmo::Piercing; });
            Test.TestTrue(TEXT("Changing ammunition keeps the damage"),C.Guns[Side].BrokenBarrels[Item]==3);
            C.EditDuelShip(Side!=0,[](auto& Ship){ Ship.Rack->Stock[0].Weapon=EAquilaWeapon::PlasmaCaster; });
            Test.TestTrue(TEXT("A replacement gun does not inherit the outgoing gun's damage"),C.Guns[Side].BrokenBarrels[Item]==0);
        }
        return HitBoth && Replayed;
    }

public:
    FAquilaSpatialDuelFrames(FAutomationTestBase& T,AAquilaGameMode& G,AAquilaFlightPawn& P,APlayerController& PC,FString Out)
        :Test(T),Game(G),Pawn(P),Player(PC),Folder(MoveTemp(Out))
    {
        Game.SetActorTickEnabled(false);
        Pawn.SetActorTickEnabled(false);
    }
    bool Update() override
    {
        if (!Pending.IsEmpty() && (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0))
        {
            if (FPlatformTime::Seconds()-Requested<12.) return false;
            Test.AddError(TEXT("The duel viewport did not finish its capture.")); Side=2;
        }
        Pending.Reset();
        if (Side<2 && AngleShot!=INDEX_NONE) { CaptureAngles(); return false; }
        if (Side<2 && DetailView!=INDEX_NONE) { CaptureDetail(); return false; }
        if (Side>=2)
        {
            Pawn.SetActorTickEnabled(true); Game.SetActorTickEnabled(true);
            return true;
        }
        if (SightFrame<80) { CaptureSightline(); return false; }
        if (Frame==0 && WarmUntil==0.)
        {
            bCapturedAngles=false;
            bSawDeckHit=false;
            VolumeIndex=INDEX_NONE;
            DetailStage=0; FirstBreak=-1.;
            Pawn.WatchTwinDuel(Side!=0);
            const auto Eye=Pawn.ObserverOrigin;
            Pawn.ZoomObserver(1.);
            Test.TestTrue(TEXT("Inspection zoom moves closer on its first notch"),Pawn.OrbitDistance<52.);
            Pawn.ZoomObserver(-1.);
            Test.TestTrue(TEXT("The opposite notch returns to the original close camera"),Pawn.ObserverOrigin.Equals(Eye,.01));
            double First=-1.,Second=-1.;
            if (!Measure(First,Second)) { ++Side; SightFrame=0; return false; }
            Test.TestTrue(TEXT("A fresh ordinary duel starts with both barrels intact"),Game.Campaign.Guns[Side].BrokenBarrels[0]==0);
            const int32 Lead=FMath::Max(0,FMath::FloorToInt((First-1.)*24));
            EndFrame=FMath::CeilToInt((Second+2.)*24)-Lead;
            for (int32 I=0;I<Lead;++I) Game.Tick(1.f/24);
            Pawn.Tick(0);
            Player.PlayerCameraManager->UpdateCamera(0);
            WarmUntil=FPlatformTime::Seconds()+1.;
            return false;
        }
        if (FPlatformTime::Seconds()<WarmUntil) return false;
        if (Frame==EndFrame)
        {
            Test.TestTrue(TEXT("Three orbital views captured the same ordinary barrel hit"),bCapturedAngles);
            Test.TestTrue(TEXT("The filmed exchange includes the next hit on the deck"),bSawDeckHit);
            Test.TestTrue(TEXT("Both cameras saw intact metal, fragments, the brief flame and the smoking rim"),DetailStage==4);
            ++Side; Frame=0; SightFrame=0; WarmUntil=0.; return false;
        }
        if (Frame) { Game.Tick(1.f/24); Pawn.Tick(1.f/24); Player.PlayerCameraManager->UpdateCamera(0); }
        const auto& C=Game.Campaign;
        const int32 Item=C.DuelStats->TwinItem[Side];
        const uint8 Broken=C.Guns[Side].BrokenBarrels[Item];
        for (const auto& Hit:C.Impacts)
        {
            if (int32(Hit.bTargetEnemy)==Side && Hit.StruckBarrel!=INDEX_NONE && Hit.Age<1./24.)
                Test.TestTrue(TEXT("The flash starts at the measured contact on the barrel"),
                    Pawn.Bursts.ContainsByPredicate([&](const auto& B){
                        return B.Serial==Hit.Serial && B.Kind==EAquilaBurst::Hull && B.Point.Equals(Hit.LocalContact*Pawn.ExteriorScale,.01);
                    }));
            if (int32(Hit.bTargetEnemy)==Side && Broken==3 && Hit.StruckMount==INDEX_NONE && Hit.bHull && Hit.Age<1./24. && !bSawDeckHit)
                if (const auto* Burst=Pawn.Bursts.FindByPredicate([&](const auto& B){return B.Kind==EAquilaBurst::Hull && B.Serial==Hit.Serial;}))
                {
                    const auto Seat=C.DuelTwin(Side!=0)->MountedPose(Side!=0);
                    Test.AddInfo(FString::Printf(TEXT("Adjacent deck %s | frame %d | mount-space distance %.2f | relative flash size %.4f"),
                        Side ? TEXT("Glacier") : TEXT("Delta"),Frame,Seat.InverseTransformPosition(Burst->Point).Size(),Burst->SizeScale));
                    Test.TestTrue(TEXT("The later deck strike near the twin stays localized"),Burst->SizeScale<.5);
                    bSawDeckHit=true;
                }
        }
        const auto* Rig=Pawn.MountedRigs[Side].FindByPredicate([&](const auto& P){return P.IsValid() && P->Gun.Mount==C.DuelTwin(Side!=0)->Mount;});
        if (!Rig || (*Rig)->Barrels.Num()!=2) { Test.AddError(TEXT("The fitted twin is missing from the viewport.")); Side=2; return false; }
        auto& Twin=*Rig->Get();
        Watched=&Twin;
        if (Broken==1 && FirstBreak<0.) FirstBreak=C.BattleTime;
        const double Age=C.BattleTime-FirstBreak;
        for (int32 I=0;I<2;++I)
        {
            const UStaticMesh* Mesh=Twin.Barrels[I]->GetStaticMesh();
            if (Broken&(1<<I))
                Test.TestTrue(TEXT("A shorter broken mesh stays on its hinge, with no firing flash"),Mesh->GetName()==(I ? TEXT("StumpA") : TEXT("StumpB")) &&
                    Mesh->GetBoundingBox().Max.X<40. && Twin.Barrels[I]->GetRelativeTransform().Equals(FTransform::Identity,.001) &&
                    !Twin.Flashes[I]->GetVisibleFlag() && !Twin.MuzzleFire[I]->GetVisibleFlag());
            else Test.TestTrue(TEXT("The undamaged barrel keeps its complete original mesh"),Mesh->GetName()==(I ? TEXT("BurstBarrelA") : TEXT("BurstBarrelB")));
            const auto* Times=C.Guns[Side].BarrelBreakTimes.Find(Item);
            const double Since=Times && (*Times)[I]>=0. ? C.BattleTime-(*Times)[I] : -1.;
            const bool Venting=Twin.BarrelVents[I] && Twin.BarrelVents[I]->GetVisibleFlag();
            Test.TestEqual(TEXT("Only a freshly broken barrel vents gas"),Venting,Since>=0. && Since<AquilaDamageEffects::VentSeconds);
            Test.TestEqual(TEXT("Each torn rim cools on its own clock"),Twin.HotSlots[I]!=INDEX_NONE,Since>=0. && Since<AquilaDamageEffects::CoolingSeconds);
        }
        if (Broken==1)
        {
            TSet<UStaticMesh*> Pieces;
            FVector Center=FVector::ZeroVector;
            for (USceneComponent* Child:Twin.GetAttachChildren())
                if (const auto* Part=Cast<UStaticMeshComponent>(Child); Part && Part->GetStaticMesh())
                {
                    const FString Name=Part->GetStaticMesh()->GetName();
                    if (Name.StartsWith(TEXT("ShardB")) || Name.StartsWith(TEXT("ChipB"))) Pieces.Add(Part->GetStaticMesh());
                    if (Name==TEXT("ShardB0")) Center=Part->GetRelativeTransform().TransformPosition(Part->GetStaticMesh()->GetBoundingBox().GetCenter());
                }
            if (Age<.05) FirstShard=Center;
            if (Age<1.40) Test.TestEqual(TEXT("Three tube fragments and two sleeve chips leave the struck barrel"),Pieces.Num(),5);
            if (Age>.40 && Age<1.) Test.TestTrue(TEXT("The released tube pieces move off their original surfaces"),FVector::Distance(Center,FirstShard)>10.);
            if (Age>1.55) Test.TestEqual(TEXT("Debris clears without respawning from the persistent damage"),Pieces.Num(),0);
        }
        if (!bCapturedAngles && Broken==1)
            if (const auto* Hit=Pawn.Bursts.FindByPredicate([&](const auto& B){
                return B.Kind==EAquilaBurst::Hull && int32(B.bEnemy)==Side && B.SizeScale<1. && B.Age>=.08f && B.Age<.16f;
            })) BeginAngles(*Hit);
        if (AngleShot==INDEX_NONE && ((DetailStage==0 && Frame==16) ||
            (DetailStage==1 && Broken==1 && Age>.36) ||
            ((DetailStage==2 || DetailStage==3) && Broken==1 && Age>(DetailStage==2 ? .79 : 1.58) && !Twin.MuzzleFire[1]->GetVisibleFlag() &&
                !Pawn.Bursts.ContainsByPredicate([&](const auto& B){return int32(B.bEnemy)==Side && B.Kind==EAquilaBurst::Hull;}))))
        {
            const auto* Ship=Side ? Pawn.EnemyRoot.Get() : Pawn.ShipRoot.Get();
            const auto Head=FAquilaRigPose::Tracking(C,Twin.Gun,Side!=0).HeadToShip(Twin.Gun,Side!=0,1.);
            const FVector Mid=Head.TransformPosition(FVector(Side ? 30. : 32.,0,0));
            DetailFocus=(Side ? C.EnemyPosition : C.ShipPosition)+Ship->GetRelativeRotation().RotateVector(Mid)/Pawn.ExteriorScale;
            StartEye=Pawn.ObserverOrigin; StartPitch=Pawn.OrbitPitch; StartYaw=Pawn.OrbitYaw; StartDistance=Pawn.OrbitDistance;
            Test.AddInfo(FString::Printf(TEXT("Fracture detail %s | stage %d | movie frame %d"),Side ? TEXT("Glacier") : TEXT("Delta"),DetailStage,Frame));
            DetailView=0;
        }
        Screenshot(Folder/FString::Printf(TEXT("%s-%03d.png"),Side ? TEXT("glacier") : TEXT("delta"),Frame++));
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaSpatialDuelTest,"Aquila.Input.SpatialTurretDuel",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaSpatialDuelTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    FString Path;
    if (!FParse::Value(FCommandLine::Get(),TEXT("AquilaSaveDir="),Path)) return;
    if (FParse::Value(FCommandLine::Get(),TEXT("AquilaWatchTurretDuel="),Path))
    {
        Names.Add(TEXT("DirectLaunch")); Commands.Add(TEXT("DirectLaunch"));
    }
    if (FParse::Value(FCommandLine::Get(),TEXT("AquilaSpatialFrames="),Path))
    {
        Names.Add(TEXT("BothShips")); Commands.Add(TEXT("BothShips"));
    }
}
bool FAquilaSpatialDuelTest::RunTest(const FString& Command)
{
    FString Folder;
    FParse::Value(FCommandLine::Get(),TEXT("AquilaSpatialFrames="),Folder);
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    if (!TestTrue(TEXT("Isolated ordinary Windows simulator"),Game && Pawn && Game->Session()==EAquilaSession::Simulator)) return false;
    if (Command==TEXT("DirectLaunch"))
    {
        FString Ship;
        FParse::Value(FCommandLine::Get(),TEXT("AquilaWatchTurretDuel="),Ship);
        const bool Glacier=Ship.Equals(TEXT("GlacierTongue"),ESearchCase::IgnoreCase);
        const bool bPassage=FParse::Param(FCommandLine::Get(),TEXT("AquilaFrameShieldPassage"));
        auto& C=Game->Campaign;
        auto CheckView=[&]()
        {
            return !Game->bFittingOpen && !Game->bPaused && !Game->bFastDuel && !C.TrialSupply &&
                C.DuelTwin(Glacier) && !C.DuelTwin(!Glacier) && Pawn->WatchedTwinOnGlacier.IsSet() &&
                Pawn->WatchedTwinOnGlacier.GetValue()==Glacier && Pawn->bObserverPlaced &&
                Pawn->bFrameShieldPassage==bPassage && (bPassage ? Pawn->OrbitDistance>100. :
                    FMath::IsNearlyEqual(Pawn->OrbitDistance,Glacier ? 40. : 52.));
        };
        if (!TestTrue(TEXT("The ordinary duel starts with the selected twin framed and the clock running"),CheckView() && C.BattleTime>0.)) return false;
        const FVector Eye=Pawn->ObserverOrigin;
        for (int32 I=0;I<120 && (C.Guns[0].LastMuzzleTime.IsEmpty() || C.Guns[1].LastMuzzleTime.IsEmpty());++I)
            Game->Tick(1.f/24);
        TestTrue(TEXT("Both ships fire automatically from a direct launch"),!C.Guns[0].LastMuzzleTime.IsEmpty() && !C.Guns[1].LastMuzzleTime.IsEmpty());
        Pawn->ReplayDuel();
        return TestTrue(TEXT("Replay restores the same turret view and restarts the exchange"),CheckView() &&
            C.BattleTime==0. && C.Guns[int32(Glacier)].BrokenBarrels[0]==0 && Pawn->ObserverOrigin.Equals(Eye,.01));
    }
    IFileManager::Get().MakeDirectory(*(Folder/TEXT("angles")),true);
    IFileManager::Get().MakeDirectory(*(Folder/TEXT("clearance")),true);
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaSpatialDuelFrames(*this,*Game,*Pawn,*PC,Folder));
    return true;
}
#endif
