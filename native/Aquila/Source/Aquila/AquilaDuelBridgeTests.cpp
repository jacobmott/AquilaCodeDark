#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaBoarding.h"
#include "AquilaGunRig.h"
#include "AquilaBoardingBay.h"
#include "AquilaBridgeLayout.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaUITest.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

class FAquilaDuelBridgeWalk : public IAutomationLatentCommand
{
    enum class EStage { Fit, FitGlacier, ShowGlacier, Start, Walk, Volley, Leave, Contact, BoardAgain, Window,
        BatteryVolley, BatteryDelta, BatteryGlacier, BatteryEnd, CruiseDelta, CruiseGlacier, BatteryFinish, InspectDelta, InspectGlacier, ReturnAboard, Finish, Replay };
    EStage Stage=EStage::Fit;
    FAutomationTestBase& Test;
    FString Frames, Pending, Battle;
    TWeakObjectPtr<AAquilaFlightPawn> Arena;
    double Deadline=FPlatformTime::Seconds()+80., WalkStarted=0, ShieldBefore=0, PausedAt=0, ShieldAfter=0;
    uint64 RoundId=0, ImpactSerial=0;
    TSet<int32> Fired[2];
    FVector Start,Footing;
    FRotator Look;

    void Capture(const TCHAR* Name)
    {
        Pending=Frames/Name;
        FScreenshotRequest::RequestScreenshot(Pending,true,false);
    }
    bool PlatingReady(int32 Side) const
    {
        auto* Body=Arena->HullBodies[Side].Get();
        if (Body->IsPSOPrecaching() || !Body->IsMipStreamingForced()) return false;
        auto* Plating=Body->GetMaterial(Body->GetMaterialIndex(TEXT("Armor")));
        if (!Plating) return false;
        const bool bReviewed=AquilaHulls::Layout(Side!=0).bReviewed;
        for (const FName Channel : {FName(bReviewed ? TEXT("BaseColorTexture") : TEXT("BaseMap")),
            FName(bReviewed ? TEXT("NormalTexture") : TEXT("NormalMap")),
            FName(bReviewed ? TEXT("MetallicRoughnessTexture") : TEXT("SurfaceMap"))})
        {
            UTexture* Map=nullptr;
            if (!Plating->GetTextureParameterValue(Channel,Map) || !Map || !Map->IsFullyStreamedIn()) return false;
        }
        return true;
    }
    static void Key(APlayerController* PC,FKey Which,bool bDown)
    {
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(Which,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f));
        PC->PlayerTick(1.f/60);
    }
    bool CheckSeats()
    {
        double WorstGap=-100.;
        int32 Seated=0, Probes=0;
        for (int32 Side=0; Side<2; ++Side)
        {
            auto* Body=Arena->HullBodies[Side].Get();
            const bool bReviewed=AquilaHulls::Layout(Side!=0).bReviewed;
            const bool bRequireReviewed=FParse::Param(FCommandLine::Get(),TEXT("AquilaCheckCarrierGuns"));
            if (bRequireReviewed && !Test.TestTrue(TEXT("Current carrier art has cooked combat mounts"),bReviewed)) return false;
            const FName Expected=bReviewed ? FName(Side ? TEXT("SM_GlacierReview") : TEXT("SM_DeltaReview")) :
                FName(Side ? TEXT("SM_GlacierBoardingHull") : TEXT("SM_DeltaBoardingHull"));
            if (!Test.TestTrue(TEXT("Flight loads the actual boarding study"),Body && Body->GetStaticMesh()->GetFName()==Expected)) return false;
            TMap<int32,UAquilaGunRig*> Rigs;
            const auto& Ship=Body->GetAttachParent()->GetComponentTransform();
            if (bReviewed)
            {
                const auto& Fit=Arena->GetWorld()->GetAuthGameMode<AAquilaGameMode>()->Campaign.Loadout.ForShip(Side!=0);
                const int32 Count=Fit.Rack ? Fit.Rack->Stock.Num() : Fit.StarterCount();
                for (int32 Index=0; Index<Count; ++Index)
                {
                    const auto Gun=Fit.Rack ? Fit.Rack->Stock[Index] : Fit.Starter(Index);
                    if (Gun.Mount==INDEX_NONE) continue;
                    const FName Socket=AquilaHulls::GunSocket(Gun.Mount);
                    const auto* Fitted=Body->GetAttachParent()->GetAttachChildren().FindByPredicate([&](const auto& Part) {
                        return Part->ComponentHasTag(Socket) && Part->ComponentHasTag(TEXT("FittedTurret"));
                    });
                    auto* Part=Fitted ? Cast<UStaticMeshComponent>((*Fitted).Get()) : nullptr;
                    if (!Test.TestTrue(TEXT("Fitting is seated on the authored socket"),Part && Part->GetStaticMesh() &&
                        Part->GetRelativeTransform().Equals(Gun.MountedPose(Side!=0),.001))) return false;
                    if (auto* Rig=Cast<UAquilaGunRig>(Part))
                    {
                        const bool Glacier=Side!=0;
                        const FString Family=AquilaWeapons::Models[int32(Gun.Weapon)].Asset;
                        const int32 Type=int32(Gun.Weapon);
                        const bool Study=AquilaHulls::Layout(Glacier).bStudyGun[Type];
                        const TCHAR* ShipName=Glacier ? TEXT("Glacier") : TEXT("Delta");
                        const TCHAR* Paint=Gun.Weapon==EAquilaWeapon::TwinTurrets ? TEXT("shell-color") : TEXT("clean-color");
                        const FString StudyTexture=FString::Printf(TEXT("/Game/Foundation/CarrierRig/%s/%s%s/Textures/%s.%s"),
                            ShipName,ShipName,AquilaHulls::StudyKits[Type].Folder,Paint,Paint);
                        UTexture* Plating=nullptr;
                        if (!Test.TestTrue(TEXT("Correct swappable head and ship plating"),Rig->Gun.Weapon==Gun.Weapon &&
                            Rig->Head->GetStaticMesh()->GetName()==TEXT("Head")+Family.RightChop(3) &&
                            Rig->Head->GetMaterial(0)->GetTextureParameterValue(TEXT("BaseColorTexture"),Plating) &&
                            Plating && (Study ? Plating->GetPathName()==StudyTexture :
                                Plating->GetName()==(Glacier ? TEXT("GlacierPlating") : TEXT("DeltaPlating"))))) return false;
                        Rigs.Add(Gun.Mount,Rig);
                        if (AquilaHulls::Layout(Glacier).bRetractable)
                        {
                            Rig->SetOperationalPose({0,0},0.);
                            if (!Test.TestTrue(TEXT("Cruise closes the painted panel and hides the entire mount"),
                                Rig->Hatch && Rig->Well && Rig->Hatch->GetVisibleFlag() && !Rig->GetVisibleFlag() &&
                                !Rig->Head->GetVisibleFlag() && !Rig->Well->GetVisibleFlag() &&
                                Rig->Hatch->GetRelativeTransform().Equals(FTransform::Identity,.001))) return false;
                            const FVector Below=Rig->Head->GetComponentLocation();
                            Rig->SetOperationalPose({0,0},.18);
                            if (!Test.TestTrue(TEXT("The hatch opens before the gun rises"),
                                Rig->Hatch->GetVisibleFlag() && !Rig->Head->GetVisibleFlag() && Rig->Head->GetComponentLocation().Equals(Below,.001))) return false;
                            Rig->SetOperationalPose({0,0},.58);
                            if (!Test.TestTrue(TEXT("Rising gun is clear of its open hatch"),!Rig->Hatch->GetVisibleFlag() &&
                                Rig->Head->GetVisibleFlag() && !Rig->Head->GetComponentLocation().Equals(Below,.01))) return false;
                            Rig->SetOperationalPose({0,0},1.);
                            if (Study)
                            {
                                int32 ClosedLeaves=0;
                                for (const auto& Child : Rig->Head->GetAttachParent()->GetAttachChildren())
                                {
                                    const auto* Leaf=Cast<UStaticMeshComponent>(Child.Get());
                                    if (Leaf && Leaf->GetStaticMesh() && Leaf->GetStaticMesh()->GetName().StartsWith(TEXT("DeckCover")) &&
                                        FMath::IsNearlyEqual(Leaf->GetRelativeScale3D().X,1.,.001)) ++ClosedLeaves;
                                }
                                if (!Test.TestEqual(TEXT("A level turret keeps both painted leaves across its deck opening"),ClosedLeaves,2)) return false;
                            }
                        }
                        const FVector FixedHinge=Rig->Head->GetComponentLocation();
                        for (int32 Step=0; Step<=16; ++Step)
                        {
                            const double Yaw=FMath::Min(Step,8)*45.,Pitch=FMath::Max(Step-8,0)*45.;
                            const FAquilaRigPose Pose{Yaw,Pitch};
                            Rig->SetPose(Pose);
                            const FVector Tip=Ship.InverseTransformPosition(Rig->Head->GetSocketLocation(TEXT("TipB")));
                            const FVector Facing=Rig->GetComponentTransform().InverseTransformVectorNoScale(Rig->Head->GetForwardVector());
                            if (!Test.TestTrue(TEXT("Deck hinge stays fixed through both turns and muzzle remains on its model"),
                                FixedHinge.Equals(Rig->Head->GetComponentLocation(),.001) &&
                                Facing.Equals(FRotator(Pitch,Yaw,0).Vector(),.002) && Tip.Equals(Pose.Muzzle(Gun,Glacier,0),.08))) return false;
                        }
                        Rig->SetPose(Rig->DisplayPose(Arena->GetWorld()->GetTimeSeconds()));
                    }
                    else if (!Test.TestTrue(TEXT("Legacy fitting matches its inventory item"),!AquilaHulls::Layout(Side!=0).bArticulated &&
                             Part->GetStaticMesh()->GetName()==AquilaWeapons::Models[int32(Gun.Weapon)].Asset)) return false;
                    const auto P=Body->GetSocketTransform(Socket,RTS_Component).GetLocation()/100.;
                    Test.AddInfo(FString::Printf(TEXT("Carrier gun | %s | %s | %.4f %.4f %.4f"),
                        Side ? TEXT("Glacier") : TEXT("Delta"),*Socket.ToString(),P.X,-P.Y,P.Z));
                }
            }
            for (int32 Mount=0; Mount<AquilaHulls::Layout(Side!=0).NumGuns; ++Mount)
            {
                const FTransform Pose=FAquilaTurret{Mount}.MountedPose(Side!=0)*Ship;
                const FVector Up=Pose.GetUnitAxis(EAxis::Z);
                const FName Socket=AquilaHulls::GunSocket(Mount);
                if (!Test.TestTrue(TEXT("Numbered port exists on the cooked hull"),Body->DoesSocketExist(Socket))) return false;
                const bool bFlush=AquilaHulls::Layout(Side!=0).bArticulated;
                const bool bStow=AquilaHulls::Layout(Side!=0).bRetractable;
                UStaticMeshComponent* Support=Body;
                if (bStow)
                {
                    auto* Rig=Rigs.FindRef(Mount);
                    if (!Rig)
                    {
                        const auto* Closed=Body->GetAttachParent()->GetAttachChildren().FindByPredicate([&](const auto& Child){
                            return Child->ComponentHasTag(Socket) && Child->ComponentHasTag(TEXT("TurretHatch")) && Child->GetVisibleFlag();
                        });
                        if (!Test.TestTrue(TEXT("An empty slot keeps its hull plating"),Closed!=nullptr)) return false;
                        ++Seated;
                        continue;
                    }
                    Support=Rig->Well;
                    Support->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                }
                const FVector Face=bFlush ? Pose.TransformPosition(FVector(0,0,bStow ? -78. : -46.)) : Body->GetSocketLocation(Socket);
                FHitResult Center;
                if (!Test.TestTrue(TEXT("Cooked deck socket has a solid floor"),Support->LineTraceComponent(Center,Face+Up*2.,Face-Up*2.,
                    FCollisionQueryParams(NAME_None,true)) && Center.ImpactPoint.Equals(Face,.08))) return false;
                const int32 Samples=bReviewed ? 32 : 8;
                for (int32 K=0; K<Samples; ++K)
                {
                    const double Angle=UE_TWO_PI*K/Samples;
                    const FVector Contact=bFlush ? FVector(61.5*FMath::Cos(Angle),61.5*FMath::Sin(Angle),-2.05)
                        : FVector(-9.+25.*FMath::Cos(Angle),25.*FMath::Sin(Angle),-8.);
                    const FVector Foot=Pose.TransformPosition(Contact);
                    FHitResult Hit;
                    if (!Test.TestTrue(FString::Printf(TEXT("The deck supports mount %d on side %d at rim sample %d"),Mount+1,Side,K),Support->LineTraceComponent(Hit,Foot+Up*(bFlush ? .20 : 16.),Foot-Up*(bFlush ? .20 : 16.),
                        FCollisionQueryParams(NAME_None,true)))) return false;
                    WorstGap=FMath::Max(WorstGap,FVector::DotProduct(Foot-Hit.ImpactPoint,Up));
                    ++Probes;
                }
                if (bStow) Support->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                ++Seated;
            }
        }
        if (AquilaHulls::Layout(false).bArticulated && AquilaHulls::Layout(true).bArticulated)
            Test.AddInfo(TEXT("Both carrier liveries, fixed mount centers, independent full turns and muzzle sockets checked on all 120 fittings."));
        if (AquilaHulls::Layout(false).bRetractable && AquilaHulls::Layout(true).bRetractable)
            Test.AddInfo(TEXT("Both carriers stow all 60 heads, open their original painted hatches and raise before turning."));
        Test.AddInfo(FString::Printf(TEXT("Delta and Glacier hulls: %d seats, %d rim probes, largest signed foot gap %.3f arena units."),
            Seated,Probes,WorstGap));
        return Test.TestTrue(TEXT("No gun foot floats above its support"),WorstGap<=.10);
    }
    void FrameMountedGun(AAquilaGameMode* Game,APlayerController* PC,bool bEnemy)
    {
        const auto& C=Game->Campaign;
        const auto& Rack=C.Loadout.ForShip(bEnemy).Rack.GetValue();
        const auto& Gun=Rack.Stock[Rack.At(bEnemy ? 14 : 6)];
        const FRotator Heading(0,bEnemy ? 180. : FMath::RadiansToDegrees(C.Heading),0);
        const FVector Focus=Gun.MountedPose(bEnemy).TransformPosition(FVector(-3,0,7));
        Arena->OrbitYaw=Heading.Yaw+(bEnemy ? 104. : 116.);
        Arena->OrbitPitch=19.;
        Arena->OrbitDistance=125.;
        Arena->FrameFreeView((bEnemy ? C.EnemyPosition : C.ShipPosition)+Heading.RotateVector(Focus)/Arena->ExteriorScale);
        Arena->UpdateCamera();
        Arena->RenderCampaign(0);
        PC->PlayerCameraManager->UpdateCamera(0);
    }
public:
    FAquilaDuelBridgeWalk(FAutomationTestBase& T,FString Path):Test(T),Frames(MoveTemp(Path)) {}
    virtual bool Update() override
    {
        if (FPlatformTime::Seconds()>Deadline)
        {
            Test.AddError(FString::Printf(TEXT("Duel bridge timed out at stage %d"),int32(Stage)));
            return true;
        }
        if (!Pending.IsEmpty() && (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0)) return false;
        Pending.Reset();
        UGameViewportClient* Viewport=GEngine->GameViewport;
        auto* World=Viewport ? Viewport->GetWorld() : nullptr;
        auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
        auto* PC=World ? World->GetFirstPlayerController() : nullptr;
        if (!Game || !PC || !Viewport->GetWindow()) return false;
        auto& C=Game->Campaign;
        auto* Visitor=Cast<AAquilaBoardingWalker>(PC->GetPawn());
        auto Click=[&](const TCHAR* Text)
        {
            const auto Window=Viewport->GetWindow().ToSharedRef();
            auto& Slate=FSlateApplication::Get();
            if (Arena.IsValid() && PC->GetPawn()==Arena.Get()) Arena->Tick(0);
            PC->PlayerCameraManager->UpdateCamera(0);
            Slate.ForceRedrawWindow(Window);
            Slate.ForceRedrawWindow(Window);
            return AquilaUITest::ClickText(Test,Window,Text);
        };
        const bool bBattery=AquilaHulls::Layout(false).NumGuns==AquilaHulls::GunCount;
        auto RefitAndRestore=[&](bool Enemy) {
            const auto& Rack=C.Loadout.ForShip(Enemy).Rack.GetValue();
            const auto& Layout=AquilaHulls::Layout(Enemy);
            for (const int32 Slot : {Enemy ? 18 : 26,Enemy ? 14 : 6})
            {
                const auto Original=Rack.Stock[Rack.At(Slot)].Weapon;
                const auto Change=Original==EAquilaWeapon::PulseRepeater ? EAquilaWeapon::KineticCannon : EAquilaWeapon::PulseRepeater;
                const FString Pin=FString::Printf(TEXT("Mount %02d"),Slot+1);
                for (const auto Type : {Change,Original})
                {
                    if (!Click(AquilaWeapons::Models[int32(Type)].Name) || !Click(TEXT("Choose mount")) || !Click(*Pin)) return false;
                    if (!Test.TestTrue(TEXT("Bow swap replaces only one mounted weapon"),Rack.Installed()==Layout.NumGuns &&
                        Rack.Stock[Rack.At(Slot)].Weapon==Type &&
                        !Rack.Stock.ContainsByPredicate([&](const FAquilaTurret& T) {
                            return T.Mount>=0 && T.Mount!=Slot && T.Weapon!=Layout.DefaultWeapon[T.Mount];
                        }))) return false;
                }
                Test.AddInfo(FString::Printf(TEXT("%s bow %s swapped and restored independently."),Enemy ? TEXT("Glacier") : TEXT("Delta"),*Pin));
            }
            return Click(TEXT("Done placing"));
        };
        switch (Stage)
        {
        case EStage::Fit:
            Arena=Cast<AAquilaFlightPawn>(PC->GetPawn());
            if (!Arena.IsValid()) return false;
            if (!Test.TestTrue(TEXT("Direct playtest waits in fitting with no elapsed fight"),
                Game->Session()==EAquilaSession::Simulator && Game->bFittingOpen && C.BattleTime==0)) return true;
            if (!PlatingReady(0)) return false;
            if (!CheckSeats() || (bBattery && !RefitAndRestore(false))) return true;
            Capture(TEXT("delta-fitting.png"));
            Stage=EStage::FitGlacier;
            break;
        case EStage::FitGlacier:
            if (!Click(TEXT("Glacier Tongue")) || (bBattery && !RefitAndRestore(true)) || !Click(TEXT("Piercing"))) return true;
            Stage=EStage::ShowGlacier;
            break;
        case EStage::ShowGlacier:
            if (!PlatingReady(1)) return false;
            Test.AddInfo(TEXT("Both fitting hulls streamed full color, normal and surface maps before close inspection."));
            Capture(TEXT("fitting.png"));
            Stage=EStage::Start;
            break;
        case EStage::Start:
            if (!Click(TEXT("Start duel aboard"))) return true;
            if (!Test.TestTrue(TEXT("Real launch opens the bridge and uses both fittings"),
                PC->GetPawn()==Arena->DuelVisitor && Arena->DuelVisitor && !Game->bFittingOpen && !Game->bFastDuel &&
                C.Loadout.Sentinel.Rack->Stock[C.Loadout.Sentinel.Rack->At(14)].Ammo==EAquilaAmmo::Piercing &&
                C.Loadout.Resolute.Rack->Installed()==(bBattery ? 60 : 2))) return true;
            Battle=C.CampaignId;
            Stage=bBattery ? EStage::BatteryVolley : EStage::Walk;
            break;
        case EStage::BatteryVolley:
            for (const auto& R : C.Rounds) Fired[R.bEnemy ? 1 : 0].Add(R.Turret);
            if (Fired[0].Num()!=60 || Fired[1].Num()!=60 || C.Impacts.IsEmpty()) break;
            Test.AddInfo(TEXT("Both ships fired from all 60 distinct mounted turrets. The full duel reached a visible impact."));
            Game->Command(8);
            Key(PC,EKeys::Tab,true);
            Key(PC,EKeys::Tab,false);
            Stage=EStage::BatteryDelta;
            break;
        case EStage::BatteryDelta:
            FrameMountedGun(Game,PC,false);
            Capture(TEXT("delta-mount.png"));
            Stage=EStage::BatteryGlacier;
            break;
        case EStage::BatteryGlacier:
            FrameMountedGun(Game,PC,true);
            Capture(TEXT("glacier-mount.png"));
            Stage=EStage::BatteryEnd;
            break;
        case EStage::BatteryEnd:
            if (!AquilaHulls::Layout(false).bRetractable || !AquilaHulls::Layout(true).bRetractable) return true;
            C.EnemyPosition=C.ShipPosition+FVector(150000,0,0);
            Game->Command(8);
            Stage=EStage::CruiseDelta;
            break;
        case EStage::CruiseDelta:
            if (C.Guns[0].Deployment>0. || C.Guns[1].Deployment>0.) break;
            Arena->RenderCampaign(0);
            for (int32 Side=0; Side<2; ++Side)
            {
                int32 Closed=0;
                for (const auto& Child : Arena->HullBodies[Side]->GetAttachParent()->GetAttachChildren())
                    if (auto* Rig=Cast<UAquilaGunRig>(Child.Get()))
                        if (Rig->Hatch && Rig->Hatch->IsVisible() && !Rig->Head->IsVisible() && !Rig->Well->IsVisible()) ++Closed;
                if (!Test.TestEqual(TEXT("Leaving combat restores all sixty painted exterior hatches"),Closed,60)) return true;
            }
            for (int32 Side=0; Side<2; ++Side)
            {
                const auto* Shell=Arena->HullShieldRoots[Side].Get();
                auto* Skin=Shell ? Cast<UStaticMeshComponent>(Shell->GetChildComponent(0)) : nullptr;
                auto* Query=Arena->ClosedShieldHulls[Side].Get();
                if (!Test.TestTrue(TEXT("Each force field spans the closed deck as one continuous skin"),
                    Skin && Query && Skin->GetStaticMesh()==Query->GetStaticMesh() && Skin->GetNumMaterials()==1 &&
                    Query->GetStaticMesh()!=Arena->HullBodies[Side]->GetStaticMesh())) return true;
            }
            Test.AddInfo(TEXT("After the duel left firing range, all 120 turrets disappeared beneath the original decks."));
            Game->Command(8);
            FrameMountedGun(Game,PC,false);
            Capture(TEXT("delta-cruise.png"));
            Stage=EStage::CruiseGlacier;
            break;
        case EStage::CruiseGlacier:
            FrameMountedGun(Game,PC,true);
            Capture(TEXT("glacier-cruise.png"));
            Stage=EStage::BatteryFinish;
            break;
        case EStage::BatteryFinish:
            return true;
        case EStage::Walk:
            if (!Visitor || !Visitor->GetCharacterMovement()->IsMovingOnGround()) break;
            Test.TestTrue(TEXT("Bridge uses physical floor and hides the arena overlay"),Arena->DuelDecks[0] &&
                !Arena->Overlay->GetVisibility().IsVisible() && !PC->bShowMouseCursor);
            {
                const bool bReviewed=AquilaHulls::Layout(false).bReviewed;
                const FName Socket=bReviewed ? TEXT("CarrierBridge") : TEXT("BoardingDock");
                const FVector Datum=bReviewed ? AquilaBridge::Center*100. : FVector(0,-1700,0);
                Test.TestTrue(TEXT("The occupied command deck shares the carrier's bridge datum"),
                    Arena->HullBodies[0]->GetSocketLocation(Socket).Equals(
                        Arena->DuelDecks[0]->GetActorTransform().TransformPosition(Datum),2.));
            }
            Test.TestFalse(TEXT("Visitor has no weapon input"),Visitor->InputComponent->KeyBindings.ContainsByPredicate(
                [](const FInputKeyBinding& B){return B.Chord.Key==EKeys::T || B.Chord.Key==EKeys::SpaceBar;}));
            Start=Visitor->GetActorLocation();
            WalkStarted=World->GetTimeSeconds();
            Key(PC,EKeys::A,true);
            Stage=EStage::Volley;
            break;
        case EStage::Volley:
        {
            if (!Visitor) { Test.AddError(TEXT("Lost bridge visitor before volley")); return true; }
            if (World->GetTimeSeconds()-WalkStarted<.15) break;
            if (PC->IsInputKeyDown(EKeys::A)) Key(PC,EKeys::A,false);
            const auto* Shot=C.Rounds.FindByPredicate([](const FAquilaRound& R){return R.bEnemy && R.Age<1.2;});
            if (!Shot || Visitor->GetVelocity().Size()>1. || !C.Rounds.ContainsByPredicate([](const FAquilaRound& R){return !R.bEnemy;})) break;
            if (!Test.TestTrue(TEXT("Both fitted batteries fire while the visitor walks"),
                Shot->Ammo==EAquilaAmmo::Piercing && FVector::Dist(Start,Visitor->GetActorLocation())>40.)) return true;
            Footing=Visitor->GetActorLocation();
            Look=PC->GetControlRotation();
            RoundId=Shot->Id;
            ShieldBefore=C.Shield;
            Capture(TEXT("bridge-volley.png"));
            Stage=EStage::Leave;
            break;
        }
        case EStage::Leave:
        {
            const auto* R=C.Rounds.FindByPredicate([this](const FAquilaRound& Shot){return Shot.Id==RoundId;});
            if (!Test.TestNotNull(TEXT("Selected incoming round is still in flight"),R)) return true;
            const FVector Where=R->Position;
            const double When=C.BattleTime;
            Key(PC,EKeys::Tab,true);
            Key(PC,EKeys::Tab,false);
            const auto* Same=C.Rounds.FindByPredicate([this](const FAquilaRound& Shot){return Shot.Id==RoundId;});
            if (!Test.TestTrue(TEXT("Tab changes the observer without restarting or moving the projectile"),
                PC->GetPawn()==Arena.Get() && !Arena->DuelVisitor && Same && Same->Position==Where && C.CampaignId==Battle &&
                C.BattleTime==When && C.Shield==ShieldBefore && !Game->bPaused)) return true;
            Stage=EStage::Contact;
            break;
        }
        case EStage::Contact:
        {
            const auto* Hit=C.Impacts.FindByPredicate([this](const FAquilaImpact& H){return H.RoundId==RoundId;});
            if (!Hit || Hit->Age<.14) break;
            if (!Test.TestTrue(TEXT("Tracked enemy round hits Delta Tree's shield in the arena"),
                !Hit->bTargetEnemy && Hit->bShield && C.Shield<ShieldBefore)) return true;
            Game->Command(8);
            PausedAt=C.BattleTime;
            ShieldAfter=C.Shield;
            ImpactSerial=Hit->Serial;
            Capture(TEXT("arena-shield.png"));
            Stage=EStage::BoardAgain;
            break;
        }
        case EStage::BoardAgain:
            if (!Click(TEXT("Watch from bridge"))) return true;
            Stage=EStage::Window;
            break;
        case EStage::Window:
        {
            if (!Test.TestTrue(TEXT("Returning preserves paused clock, shield charge, free look and footing"),
                Visitor && C.CampaignId==Battle && C.BattleTime==PausedAt && Game->bPaused && C.Shield==ShieldAfter &&
                PC->GetControlRotation().Equals(Look,.04) && Visitor->GetActorLocation().Equals(Footing,4.))) return true;
            const auto* Burst=Arena->Bursts.FindByPredicate([this](const FAquilaVisualBurst& B){
                return B.Serial==ImpactSerial && !B.bEnemy && B.Kind==EAquilaBurst::Shield;
            });
            if (!Test.TestNotNull(TEXT("The same impact powers the bridge flare"),Burst)) return true;
            const FVector Hit=Arena->ShipRoot->GetComponentTransform().TransformPosition(Burst->Point);
            FVector2D Screen;
            int32 W,H;
            PC->GetViewportSize(W,H);
            Test.TestTrue(TEXT("Actual own-shield contact projects through the forward windows"),
                PC->ProjectWorldLocationToScreen(Hit,Screen) && Screen.X>0 && Screen.X<W && Screen.Y>0 && Screen.Y<H);
            Test.AddInfo(FString::Printf(TEXT("Delta duel bridge: incoming round %llu, contact %llu, shield %.3f to %.3f, paused %.3f s, window %.1f %.1f in %d by %d."),
                RoundId,ImpactSerial,ShieldBefore,ShieldAfter,PausedAt,Screen.X,Screen.Y,W,H));
            Capture(TEXT("bridge-shield.png"));
            Stage=EStage::InspectDelta;
            break;
        }
        case EStage::InspectDelta:
            Key(PC,EKeys::Tab,true);
            Key(PC,EKeys::Tab,false);
            if (!Test.TestTrue(TEXT("The exterior inspector keeps the paused duel"),PC->GetPawn()==Arena.Get() && Game->bPaused)) return true;
            FrameMountedGun(Game,PC,false);
            Capture(TEXT("delta-mount.png"));
            Stage=EStage::InspectGlacier;
            break;
        case EStage::InspectGlacier:
            FrameMountedGun(Game,PC,true);
            Capture(TEXT("glacier-mount.png"));
            Stage=EStage::ReturnAboard;
            break;
        case EStage::ReturnAboard:
            if (!Click(TEXT("Watch from bridge"))) return true;
            Stage=EStage::Finish;
            break;
        case EStage::Finish:
            Game->Command(8);
            for (int32 Step=0; Step<30000 && C.Hull>0; ++Step) Game->Tick(.125f);
            if (!Test.TestTrue(TEXT("Opponent's fitted battery defeats the visitor's ship"),C.Hull==0)) return true;
            Stage=EStage::Replay;
            break;
        case EStage::Replay:
            if (PC->GetPawn()!=Arena.Get()) break;
            Test.TestTrue(TEXT("Defeat returns the visitor to the same finished fight"),!Arena->DuelVisitor && C.CampaignId==Battle &&
                Arena->Overlay->GetVisibility().IsVisible() && Arena->GetActorScale3D().Equals(FVector::OneVector));
            if (!Click(TEXT("Replay aboard"))) return true;
            Test.TestTrue(TEXT("Replay creates a fresh duel using the fitted ammunition"),PC->GetPawn()==Arena->DuelVisitor &&
                C.CampaignId!=Battle && C.Hull==100 && C.Shield==100 && C.Loadout.Sentinel.Rack->Stock[0].Ammo==EAquilaAmmo::Piercing);
            return true;
        }
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaDuelBridgeTest,"Aquila.Input.DuelBridge",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaDuelBridgeTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    FString Frames,Dir;
    if (!FParse::Value(FCommandLine::Get(),TEXT("AquilaSaveDir="),Dir)) return;
    if (FParse::Param(FCommandLine::Get(),TEXT("AquilaDuelAboard")))
    { Names.Add(TEXT("Direct")); Commands.Add(TEXT("Direct")); }
    if (FParse::Param(FCommandLine::Get(),TEXT("AquilaDuelSetup")) &&
        FParse::Value(FCommandLine::Get(),TEXT("AquilaDuelBridgeFrames="),Frames))
    { Names.Add(TEXT("Window")); Commands.Add(Frames); }
}
bool FAquilaDuelBridgeTest::RunTest(const FString& Frames)
{
    if (Frames==TEXT("Direct"))
    {
        const auto* World=GEngine->GameViewport->GetWorld();
        const auto* Game=World->GetAuthGameMode<AAquilaGameMode>();
        return TestTrue(TEXT("Launch reaches the walkable duel at normal speed without a menu or input"),
            Game && Game->Session()==EAquilaSession::Simulator && !Game->bFittingOpen && !Game->bFastDuel &&
            Cast<AAquilaBoardingWalker>(World->GetFirstPlayerController()->GetPawn()) && Game->Campaign.BattleTime>0);
    }
    IFileManager::Get().MakeDirectory(*Frames,true);
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaDuelBridgeWalk(*this,Frames));
    return true;
}
#endif
