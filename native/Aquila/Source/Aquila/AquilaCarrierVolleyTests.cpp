#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaGunRig.h"
#include "AquilaEnergyVisuals.h"
#include "AquilaHullLayout.h"
#include "Engine/StaticMesh.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

// Capture the normal observer viewport. Each output frame advances exactly five 120 Hz simulation steps.
class FAquilaCarrierVolleyFrames : public IAutomationLatentCommand
{
    struct FTake
    {
        const TCHAR* Name;
        int32 Side, DeltaMount, GlacierMount;
        double Start;
        int32 Frames;
        bool bFull;
        EAquilaBurst Contact=EAquilaBurst::Shield;
    };
    static constexpr int32 EnergyStart=6;
    static constexpr int32 ContactStart=12;
    static constexpr FTake Takes[]={
        {TEXT("delta-twin"),0,6,14,2.125,36,false}, {TEXT("glacier-kinetic"),1,6,14,2.75,40,false},
        {TEXT("delta-kinetic"),0,9,6,2.75,40,false}, {TEXT("glacier-twin"),1,9,6,2.125,36,false},
        {TEXT("crossfire"),-1,6,14,2.125,151,false}, {TEXT("fleet"),-1,6,14,1.625,138,true},
        {TEXT("delta-plasma"),0,4,30,2.75,52,false}, {TEXT("glacier-pulse"),1,4,30,2.75,52,false},
        {TEXT("delta-pulse"),0,7,31,2.75,52,false}, {TEXT("glacier-plasma"),1,7,31,2.75,52,false},
        {TEXT("energy-duel"),-1,4,30,2.75,252,false}, {TEXT("energy-fleet"),-1,4,30,1.625,138,true},
        {TEXT("delta-shield"),0,9,14,0.,34,false}, {TEXT("delta-armor"),0,9,14,0.,34,false,EAquilaBurst::Armor},
        {TEXT("delta-hull"),0,9,14,0.,34,false,EAquilaBurst::Hull},
        {TEXT("glacier-shield"),1,9,14,0.,34,false}, {TEXT("glacier-armor"),1,9,14,0.,34,false,EAquilaBurst::Armor},
        {TEXT("glacier-hull"),1,9,14,0.,34,false,EAquilaBurst::Hull},
    };
    FAutomationTestBase& Test;
    AAquilaGameMode* Game;
    AAquilaFlightPawn* Pawn;
    APlayerController* PC;
    FString Directory, Pending, Only;
    int32 Take=0, Stop=EnergyStart, Frame=0;
    double RequestedAt=0., WarmUntil=0., MaximumKick=0.;
    bool Lit[2]={}, Recovered=false, ShieldHit[2]={};
    uint64 Tracked[2]={};
    bool EnergyPaths[4]={}, WasGlowing=false;
    int32 Discharges=0, LitFrames=0;
    double CaptureStart=0., BeforeShield=0., BeforeHull=0.;
    int32 ContactFrame=INDEX_NONE;
    bool SawMuzzleFire=false;
    bool bColorControls=false, bWideContacts=false, bVolumeHidden=false;
    FVector2D ContactPixel=FVector2D::ZeroVector;
    FVector FixedEye, FixedHinge;
    UAquilaGunRig* Focus=nullptr;

    bool IsContact() const { return Take>=ContactStart; }

    bool HasVisibleDeck(const FString& Path) const
    {
        FImage Image;
        if (!FImageUtils::LoadImage(*Path,Image)) return false;
        // Use the actual viewport capture. On a cold start the scene proxy can exist under a black loading frame.
        int32 Bright=0;
        for (int32 Y=3;Y<8;++Y)
            for (int32 X=3;X<8;++X)
                if (Image.GetOnePixelLinear(Image.SizeX*X/10,Image.SizeY*Y/10).GetLuminance()>.025f) ++Bright;
        return Bright>=(IsContact() ? 2 : 8);
    }

    bool Start(const FTake& T)
    {
        auto Fit=FAquilaDuelLoadout::Carriers();
        for (int32 Side=0;Side<2;++Side)
        {
            auto& Bank=Fit.ForShip(Side!=0);
            if (!Bank.Rack || Bank.Rack->Installed()!=60)
            {
                Test.AddError(TEXT("The review requires both complete carrier batteries."));
                return false;
            }
            if (!T.bFull)
                for (auto& Item : Bank.Rack->Stock)
                    if (Item.Mount!=(Side ? T.GlacierMount : T.DeltaMount)) Item.Mount=INDEX_NONE;
            Bank.bShield=true;
            if (IsContact() && Side==T.Side)
            {
                for (auto& Item : Bank.Rack->Stock) Item.Mount=INDEX_NONE;
                Bank.bShield=T.Contact==EAquilaBurst::Shield;
                Bank.Armor=T.Contact==EAquilaBurst::Armor ? EAquilaArmor::Reinforced : EAquilaArmor::BareHull;
            }
        }
        Game->StartDuel(Fit);
        Game->bFastDuel=false;
        CaptureStart=T.Start;
        FAquilaImpact Opening;
        if (IsContact())
        {
            // Locate the first real impact, then replay with a short lead-in at the identical fitting.
            for (int32 Step=0;Step<24*18 && Game->Campaign.Impacts.IsEmpty();++Step) Game->Tick(1.f/24);
            if (!Test.TestTrue(TEXT("A fitted cannon reaches the selected carrier"),!Game->Campaign.Impacts.IsEmpty())) return false;
            Opening=Game->Campaign.Impacts[0];
            CaptureStart=Game->Campaign.BattleTime-9./24.;
            Game->StartDuel(Fit);
            Game->bFastDuel=false;
        }
        Pawn->ResetSessionView();
        Pawn->Tick(0);
        // Advance directly to the lead-in. Only the numbered frames below enter the film.
        for (int32 I=0;I<FMath::RoundToInt(CaptureStart*24);++I) Game->Tick(1.f/24);
        Pawn->Tick(0);
        const auto& C=Game->Campaign;
        if (T.bFull && FParse::Param(FCommandLine::Get(),TEXT("AquilaVerifyStudyFittings")))
        {
            for (int32 Side=0;Side<2;++Side)
            {
                int32 Families[4]={};
                for (const auto& Rig : Pawn->MountedRigs[Side])
                {
                    if (!Rig.IsValid() || !Rig->Head) continue;
                    const int32 Family=int32(Rig->Gun.Weapon);
                    const FString Kit=FString(Side ? TEXT("Glacier") : TEXT("Delta"))+AquilaHulls::StudyKits[Family].Folder+TEXT("/StaticMeshes/");
                    if (Rig->Head->GetStaticMesh()->GetPathName().Contains(Kit)) ++Families[Family];
                }
                if (!Test.TestTrue(TEXT("All 60 firing fittings use the four matching ship-specific meshes"),
                    Families[0]==20 && Families[1]==20 && Families[2]==10 && Families[3]==10)) return false;
            }
        }
        const FRotator Line=(C.EnemyPosition-C.ShipPosition).Rotation();
        FVector Point=(C.ShipPosition+C.EnemyPosition)*.5;
        Pawn->OrbitYaw=Line.Yaw+106.;
        // Delta's incoming strike can fall between raised deck ribs. Use an elevated observer view into that recess.
        Pawn->OrbitPitch=bWideContacts && T.Side==0 ? 60. : 22.;
        Pawn->OrbitDistance=4650.;
        Focus=nullptr;
        if (IsContact() && !bWideContacts)
        {
            FVector Normal;
            const FVector Ray=Opening.LocalContact*Pawn->ExteriorScale;
            FVector Spot=Pawn->HullContact(T.Side,Ray,Opening.LocalDirection,Normal,!bColorControls && T.Contact==EAquilaBurst::Shield,true);
            if (bColorControls)
            {
                // Frame the same space on both passes, including the gap from plating to shield.
                FVector FieldNormal;
                const FVector Field=Pawn->HullContact(T.Side,Ray,Opening.LocalDirection,FieldNormal,true,true);
                Spot=(Spot+Field)*.5;
                Normal=(Normal+FieldNormal).GetSafeNormal();
            }
            const FRotator Facing(0,T.Side ? 180. : FMath::RadiansToDegrees(C.Heading),0);
            Point=(T.Side ? C.EnemyPosition : C.ShipPosition)+Facing.RotateVector(Spot)/Pawn->ExteriorScale;
            // Look in from the struck side of the bow. The same bare-plate ray frames all three mesh outcomes.
            const FRotator View=Facing.RotateVector(Opening.LocalDirection-Normal*.85-FVector::UpVector*.45).Rotation();
            Pawn->OrbitYaw=View.Yaw;
            Pawn->OrbitPitch=-View.Pitch;
            Pawn->OrbitDistance=590.;
        }
        else if (!IsContact() && T.Side>=0)
        {
            for (const auto& Part:Pawn->MountedRigs[T.Side])
                if (Part.IsValid() && Part->Gun.Mount==(T.Side ? T.GlacierMount : T.DeltaMount)) Focus=Part.Get();
            if (!Test.TestTrue(TEXT("Selected carrier has the mounted firing rig"),Focus && !Focus->Flashes.IsEmpty())) return false;
            const auto& Gun=Focus->Gun;
            if (Take>=EnergyStart)
            {
                const bool Pulse=FString(T.Name).EndsWith(TEXT("-pulse"));
                if (!Test.TestTrue(TEXT("Close view has the named energy head and its actual emitter count"),
                    Gun.Weapon==(Pulse ? EAquilaWeapon::PulseRepeater : EAquilaWeapon::PlasmaCaster) &&
                    Focus->Flashes.Num()==(Pulse ? 3 : 1) && Focus->EmitterSlide && Focus->Barrels.IsEmpty())) return false;
            }
            const FRotator ShipFacing(0,T.Side ? 180. : FMath::RadiansToDegrees(C.Heading),0);
            const auto Seat=Gun.MountedPose(T.Side!=0);
            Point=(T.Side ? C.EnemyPosition : C.ShipPosition)+ShipFacing.RotateVector(
                Seat.TransformPosition(FVector(6,0,Focus->Head->GetRelativeLocation().Z)))/Pawn->ExteriorScale;
            Pawn->OrbitYaw=Line.Yaw+(Take>=EnergyStart ? 133. : 90.)+(T.Side ? 180. : 0.);
            Pawn->OrbitPitch=27.;
            Pawn->OrbitDistance=72.;
        }
        bool Framed=false;
        for (int32 Attempt=0;Attempt<8 && !Framed;++Attempt)
        {
            Pawn->FrameFreeView(Point);
            Pawn->UpdateCamera();
            Pawn->RenderCampaign(0);
            PC->PlayerCameraManager->UpdateCamera(0);
            Framed=true;
            if (Focus || (IsContact() && !bWideContacts)) break;
            int32 Width,Height;
            PC->GetViewportSize(Width,Height);
            FBox2D Projected(ForceInit);
            for (const auto& Body : Pawn->HullBodies)
            {
                const FBox Hull=Body->Bounds.GetBox();
                for (int32 Corner=0;Corner<8;++Corner)
                {
                    const FVector P(Corner&1 ? Hull.Max.X : Hull.Min.X,Corner&2 ? Hull.Max.Y : Hull.Min.Y,Corner&4 ? Hull.Max.Z : Hull.Min.Z);
                    FVector2D Pixel;
                    const bool InFront=PC->ProjectWorldLocationToScreen(P,Pixel);
                    if (InFront) Projected+=Pixel;
                    Framed&=InFront && Pixel.X>=Width*.04 &&
                        Pixel.X<=Width*.96 && Pixel.Y>=Height*.04 && Pixel.Y<=Height*.96;
                }
            }
            UE_LOG(LogTemp,Display,TEXT("Wide framing %.0f at %d x %d: %s to %s"),Pawn->OrbitDistance,Width,Height,
                *Projected.Min.ToString(),*Projected.Max.ToString());
            if (!Framed) Pawn->OrbitDistance*=1.10;
        }
        if (!Test.TestTrue(TEXT("Both hulls fit within the fixed wide frame"),Framed)) return false;
        FixedEye=Pawn->ObserverOrigin;
        if (Focus) FixedHinge=Focus->Head->GetComponentLocation();
        MaximumKick=0.; Lit[0]=Lit[1]=Recovered=false;
        Discharges=LitFrames=0; WasGlowing=false;
        SawMuzzleFire=false; ContactFrame=INDEX_NONE;
        BeforeShield=T.Side==1 ? C.EnemyShield : C.Shield;
        BeforeHull=T.Side==1 ? C.EnemyHull : C.Hull;
        for (bool& Path : EnergyPaths) Path=false;
        Tracked[0]=Tracked[1]=0; ShieldHit[0]=ShieldHit[1]=false;
        WarmUntil=FPlatformTime::Seconds()+.75;
        UE_LOG(LogTemp,Display,TEXT("Volley review %s starts at %.4f, normal speed"),T.Name,C.BattleTime);
        return true;
    }

    void Measure(const FTake& T)
    {
        const auto& C=Game->Campaign;
        if (Focus)
        {
            Test.TestTrue(TEXT("The filmed hinge and camera stay fixed"),Focus->Head->GetComponentLocation().Equals(FixedHinge,.001) &&
                Pawn->ObserverOrigin.Equals(FixedEye,.001));
            const FVector2D* Times=C.Guns[T.Side].LastMuzzleTime.Find(Focus->Gun.Mount);
            for (const auto& Cloud : Focus->MuzzleFire)
                if (Cloud->GetVisibleFlag())
                {
                    SawMuzzleFire=true;
                    Test.TestTrue(TEXT("The muzzle blast has volume and cannot obstruct the camera"),Times &&
                        Cloud->GetRelativeScale3D().Y>.10 && Cloud->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
                }
            if (FAquilaTurret::IsPlasma(Focus->Gun.Weapon))
            {
                const double Span=AquilaEnergy::FlashSeconds(Focus->Gun.Weapon);
                const double Age=Times ? C.BattleTime-Times->X : Span;
                const bool Active=Times && Times->X>=0. && Age>=0. && Age<Span;
                const auto Mouth=Focus->Head->GetSocketTransform(TEXT("TipB"),RTS_Component).GetLocation();
                for (int32 I=0; I<Focus->Flashes.Num(); ++I)
                {
                    const auto& Flare=Focus->Flashes[I];
                    Test.TestTrue(TEXT("Energy flash follows the firing clock"),Flare->GetVisibleFlag()==Active);
                    if (!Active) continue;
                    Test.TestTrue(TEXT("Flash rides its sliding emitter without a collision body"),Flare->GetAttachParent()==Focus->EmitterSlide &&
                        Flare->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
                    if (Focus->Gun.Weapon==EAquilaWeapon::PulseRepeater)
                    {
                        const FName Marker(*FString::Printf(TEXT("Port%d"),I+1));
                        const auto Start=Focus->Head->DoesSocketExist(Marker) ? Focus->Head->GetSocketTransform(Marker,RTS_Component).GetLocation() :
                            AquilaEnergy::Emitter(Focus->Gun.Weapon,Mouth,I);
                        Test.TestTrue(TEXT("Each green stroke starts on its emitter face"),
                            Flare->GetRelativeTransform().TransformPosition(FVector(-50,0,0)).Equals(Start,.002));
                    }
                    else Test.TestTrue(TEXT("Violet ring stays centered across the fork"),
                        FVector::VectorPlaneProject(Flare->GetRelativeLocation()-Mouth,FVector::ForwardVector).IsNearlyZero(.002));
                }
                if (Active && !WasGlowing) ++Discharges;
                LitFrames+=int32(Active);
                WasGlowing=Active;
                MaximumKick=FMath::Max(MaximumKick,-Focus->EmitterSlide->GetRelativeLocation().X);
            }
            for (int32 I=0;I<Focus->Barrels.Num();++I)
            {
                const double Kick=-Focus->Barrels[I]->GetRelativeLocation().X;
                const bool On=Focus->Flashes[I]->GetVisibleFlag();
                const bool Fired=Times && (*Times)[I]>=0.;
                if (!Fired) Test.TestTrue(TEXT("Unfired barrel stays still and dark"),!On && FMath::IsNearlyZero(Kick));
                if (On)
                {
                    Lit[I]=true;
                    const FVector Muzzle=Focus->Head->GetSocketTransform(I ? TEXT("TipA") : TEXT("TipB"),RTS_Component).GetLocation();
                    Test.TestTrue(TEXT("Flash stays attached to its sliding tip"),Fired &&
                        Focus->Flashes[I]->GetComponentLocation().Equals(Focus->Barrels[I]->GetComponentTransform().TransformPosition(Muzzle),.002));
                }
                MaximumKick=FMath::Max(Kick,MaximumKick);
            }
            if (MaximumKick>0. && (!Focus->EmitterSlide || Focus->EmitterSlide->GetRelativeLocation().IsNearlyZero()) &&
                !Focus->Flashes.ContainsByPredicate([](const auto& F){ return F->GetVisibleFlag(); }) &&
                !Focus->Barrels.ContainsByPredicate([](const auto& B){ return !B->GetRelativeLocation().IsNearlyZero(); })) Recovered=true;
        }
        for (const auto& R : C.Rounds)
            if (!Tracked[int32(R.bEnemy)]) Tracked[int32(R.bEnemy)]=R.Id;
        for (int32 I=0;I<4;++I)
            EnergyPaths[I]|=Pawn->EnergyRounds[I] && Pawn->EnergyRounds[I]->GetInstanceCount()>0;
        for (const auto& Hit : C.Impacts)
            if (Hit.bShield && Hit.RoundId && Hit.RoundId==Tracked[int32(!Hit.bTargetEnemy)]) ShieldHit[int32(!Hit.bTargetEnemy)]=true;
        if (IsContact() && ContactFrame==INDEX_NONE)
            for (const auto& Burst : Pawn->Bursts)
            {
                if (Burst.Kind!=T.Contact || int32(Burst.bEnemy)!=T.Side || Burst.Age>0.) continue;
                const auto* Impact=C.Impacts.FindByPredicate([&](const auto& Hit){ return Hit.Serial==Burst.Serial; });
                Test.TestTrue(TEXT("Contact belongs to the first tracked projectile"),Impact && Impact->RoundId && Impact->RoundId==Tracked[1-T.Side]);
                auto* Root=(T.Side ? Pawn->EnemyRoot : Pawn->ShipRoot).Get();
                const FVector P=Root->GetComponentTransform().TransformPosition(Burst.Point);
                int32 W,H; PC->GetViewportSize(W,H);
                Test.TestTrue(TEXT("Actual contact lies inside the fixed shot"),PC->ProjectWorldLocationToScreen(P,ContactPixel) &&
                    ContactPixel.X>W*.04 && ContactPixel.X<W*.96 && ContactPixel.Y>H*.04 && ContactPixel.Y<H*.96);
                if (T.Contact==EAquilaBurst::Shield) Test.TestTrue(TEXT("First strike ignites the shield surface"),Burst.bContactFlame);
                if (bColorControls)
                {
                    const auto* Chips=Pawn->HullChips[T.Side].Get();
                    Test.TestTrue(TEXT("Only penetrating the metal ejects painted chips"), Chips &&
                        Chips->GetInstanceCount()==(T.Contact==EAquilaBurst::Hull ? 3 : 0));
                    if (Chips && T.Contact==EAquilaBurst::Hull)
                        for (int32 Slot=0;Slot<Chips->GetNumMaterials();++Slot)
                        {
                            auto* Paint=Chips->GetMaterial(Slot);
                            Test.TestTrue(TEXT("Ejected metal keeps its cooked ship finish"),Paint && Paint->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes));
                        }
                    Test.TestTrue(TEXT("A shield stop releases no hot metal"), T.Contact!=EAquilaBurst::Shield || Pawn->HotFragments->GetInstanceCount()==0);
                }
                ContactFrame=Frame; break;
            }
    }

    void End(const FTake& T)
    {
        Test.TestTrue(TEXT("Capture clock matches real playback"),!Game->bFastDuel &&
            FMath::IsNearlyEqual(Game->Campaign.BattleTime,CaptureStart+(T.Frames-1)/24.,.001));
        if (IsContact())
        {
            const auto& C=Game->Campaign;
            const double Shield=T.Side ? C.EnemyShield : C.Shield, Hull=T.Side ? C.EnemyHull : C.Hull;
            Test.TestTrue(TEXT("Shield absorbs, armor deflects, and penetrating fire damages the plate"),
                ContactFrame>0 && Pawn->ObserverOrigin.Equals(FixedEye,.001) &&
                (T.Contact==EAquilaBurst::Shield ? Shield<BeforeShield : Shield==BeforeShield) &&
                (T.Contact==EAquilaBurst::Hull ? Hull<BeforeHull : Hull==BeforeHull));
            Test.AddInfo(FString::Printf(TEXT("Impact %s | frame %d | pixel %.1f %.1f | shield %.4f to %.4f | hull %.4f to %.4f"),
                T.Name,ContactFrame,ContactPixel.X,ContactPixel.Y,BeforeShield,Shield,BeforeHull,Hull));
            return;
        }
        if (Focus) Test.TestTrue(TEXT("The mounted gun produces a real muzzle blast"),SawMuzzleFire);
        if (Focus && FAquilaTurret::IsPlasma(Focus->Gun.Weapon))
        {
            const bool Pulse=Focus->Gun.Weapon==EAquilaWeapon::PulseRepeater;
            Test.TestTrue(TEXT("Captured distinct live discharges and moving rounds"),Discharges>=(Pulse ? 3 : 1) &&
                LitFrames>0 && LitFrames<T.Frames/2 && EnergyPaths[T.Side*2+int32(Pulse)] && MaximumKick>8. && Recovered);
            Test.AddInfo(FString::Printf(TEXT("Energy %s | emitters %d | discharges %d | glowing frames %d"),
                T.Name,Focus->Flashes.Num(),Discharges,LitFrames));
        }
        else if (Focus)
        {
            const bool Twin=Focus->Barrels.Num()==2;
            Test.TestTrue(TEXT("Each barrel flashes, recoils and returns to rest"),Lit[0] && (!Twin || Lit[1]) && Recovered &&
                MaximumKick>(Twin ? 11. : 21.));
        }
        if (T.Side<0 && (Take<EnergyStart || !T.bFull)) Test.TestTrue(TEXT("First visible round from each ship reaches the other shield"),
            Tracked[0] && Tracked[1] && ShieldHit[0] && ShieldHit[1]);
        if (T.Side<0 && Take>=EnergyStart)
            Test.TestTrue(TEXT("Both energy families travel through the duel"),EnergyPaths[0] && EnergyPaths[3] &&
                (!T.bFull || (EnergyPaths[1] && EnergyPaths[2])));
        Test.AddInfo(FString::Printf(TEXT("Volley %s | frames %d | peak stroke %.2f | flashes %d %d | shield hits %d %d"),
            T.Name,T.Frames,MaximumKick,Lit[0],Lit[1],ShieldHit[0],ShieldHit[1]));
    }
public:
    FAquilaCarrierVolleyFrames(FAutomationTestBase& T,AAquilaGameMode* G,AAquilaFlightPawn* P,APlayerController* Controller,FString Out,const FString& Suite)
        :Test(T),Game(G),Pawn(P),PC(Controller),Directory(MoveTemp(Out))
    {
        FParse::Value(FCommandLine::Get(),TEXT("AquilaVolleyTake="),Only);
        bColorControls=Suite==TEXT("Impacts") && FParse::Param(FCommandLine::Get(),TEXT("AquilaImpactColorReview"));
        bWideContacts=bColorControls && FParse::Param(FCommandLine::Get(),TEXT("AquilaWideImpacts"));
        if (Suite==TEXT("Energy")) { Take=EnergyStart; Stop=ContactStart; }
        if (Suite==TEXT("Impacts")) { Take=ContactStart; Stop=UE_ARRAY_COUNT(Takes); }
        Game->SetActorTickEnabled(false);
        Pawn->SetActorTickEnabled(false);
    }
    virtual bool Update() override
    {
        if (!Pending.IsEmpty() && (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0))
        {
            if (FPlatformTime::Seconds()-RequestedAt<10.) return false;
            Test.AddError(TEXT("Viewport capture timed out.")); Take=Stop;
        }
        if (!Pending.IsEmpty() && Take<Stop && (Focus || (IsContact() && !bWideContacts)) && Frame==1 && !HasVisibleDeck(Pending))
        {
            if (FPlatformTime::Seconds()-WarmUntil>18.) { Test.AddError(TEXT("The close camera did not draw the deck.")); Take=Stop; }
            Frame=0; // Retry the same instant without advancing the game or starting the film.
        }
        Pending.Reset();
        if (Take<Stop && Frame==Takes[Take].Frames) { End(Takes[Take]); ++Take; Frame=0; WarmUntil=0.; }
        while (Take<Stop && !Only.IsEmpty() && Only!=Takes[Take].Name) ++Take;
        if (Take==Stop)
        {
            Game->SetActorTickEnabled(true);
            Pawn->SetActorTickEnabled(true);
            return true;
        }
        const auto& T=Takes[Take];
        if (WarmUntil==0.)
        {
            if (!Start(T)) Take=Stop;
            return false;
        }
        if (FPlatformTime::Seconds()<WarmUntil) return false;
        if (bVolumeHidden)
        {
            Pawn->ImpactVolumes->SetVisibility(true);
            bVolumeHidden=false;
        }
        else if (bColorControls && ContactFrame!=INDEX_NONE && Frame==ContactFrame+3)
        {
            // Same camera, field, metal and instant. Isolate the color contributed by the 3D flash.
            Pawn->ImpactVolumes->SetVisibility(false);
            bVolumeHidden=true;
            Pending=Directory/FString::Printf(TEXT("%s-volume-off.png"),T.Name);
            RequestedAt=FPlatformTime::Seconds();
            FScreenshotRequest::RequestScreenshot(Pending,false,false);
            return false;
        }
        if (Frame) { Game->Tick(1.f/24); Pawn->Tick(1.f/24); PC->PlayerCameraManager->UpdateCamera(0); }
        Measure(T);
        Pending=Directory/FString::Printf(TEXT("%s-%03d.png"),T.Name,Frame++);
        RequestedAt=FPlatformTime::Seconds();
        FScreenshotRequest::RequestScreenshot(Pending,false,false);
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaCarrierVolleyTest,"Aquila.Input.CarrierVolley",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaCarrierVolleyTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    FString Folder;
    if (FParse::Value(FCommandLine::Get(),TEXT("AquilaVolleyFrames="),Folder) &&
        FParse::Value(FCommandLine::Get(),TEXT("AquilaSaveDir="),Folder))
    {
        Names.Add(TEXT("BothShips")); Commands.Add(TEXT("BothShips"));
        Names.Add(TEXT("Energy")); Commands.Add(TEXT("Energy"));
        Names.Add(TEXT("Impacts")); Commands.Add(TEXT("Impacts"));
    }
}
bool FAquilaCarrierVolleyTest::RunTest(const FString& TestCase)
{
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    if (!TestTrue(TEXT("Isolated simulator with a real viewport"),Game && Pawn && Game->Session()==EAquilaSession::Simulator)) return false;
    FString Folder;
    FParse::Value(FCommandLine::Get(),TEXT("AquilaVolleyFrames="),Folder);
    IFileManager::Get().MakeDirectory(*Folder,true);
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaCarrierVolleyFrames(*this,Game,Pawn,PC,Folder,TestCase));
    return true;
}
#endif
