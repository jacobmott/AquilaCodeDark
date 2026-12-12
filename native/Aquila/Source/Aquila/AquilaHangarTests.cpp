#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "AquilaCarrierLayout.h"
#include "AquilaGameMode.h"
#include "AquilaGunRig.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

class FHangarPlaytest : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    FString Frames,Pending;
    double Deadline,Next=0.;
    enum EStage { Start, Whole, Approach, Open, Doorway, IntoHold, Berth, Land, Deck, Overview, OnFoot, Walking, Return, Lift, Departure, Change } Stage=Start;
    bool Delta=true;
    int32 Waypoint=0;
    TArray<FVector2D> Route;

    void Capture(const TCHAR* Name)
    {
        Pending=Frames/(FString(Delta?TEXT("delta-"):TEXT("glacier-"))+Name+TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(Pending,true,false);
        Next=FPlatformTime::Seconds()+.45;
    }
    bool Sweep(AAquilaBoardingBay& Bay,double X,double A,double B,FHitResult& Hit)
    {
        const double Y=Bay.HangarDoorY(),Z=13.56;
        return Bay.GetWorld()->SweepSingleByChannel(Hit,FVector(X,Y+A,Z)*100.,FVector(X,Y+B,Z)*100.,
            FQuat::Identity,ECC_Visibility,FCollisionShape::MakeBox(FVector(3200,3400,800)),Bay.FlightQuery());
    }
    void Drive(AAquilaBoardingWalker& Walker,double Forward,double Right,int Steps=5)
    {
        for (int I=0; I<Steps; ++I) Walker.Bay->UpdateHangar(.05,Forward,Right,Walker.GetActorLocation());
        Walker.SyncHangarPilot();
    }
    void HitInfo(const TCHAR* Label,const FHitResult& Hit)
    {
        Test.AddInfo(FString::Printf(TEXT("%s: %s at %s"),Label,*GetNameSafe(Hit.GetComponent()),*Hit.ImpactPoint.ToString()));
    }

public:
    FHangarPlaytest(FAutomationTestBase& InTest,FString Directory)
        :Test(InTest),Frames(MoveTemp(Directory)),Deadline(FPlatformTime::Seconds()+180.) {}
    virtual bool Update() override
    {
        const double Now=FPlatformTime::Seconds();
        UGameViewportClient* View=GEngine->GameViewport;
        auto* PC=View && View->GetWorld() ? View->GetWorld()->GetFirstPlayerController() : nullptr;
        auto* Walk=PC ? Cast<AAquilaBoardingWalker>(PC->GetPawn()) : nullptr;
        if (Now>Deadline)
        {
            Test.AddError(FString::Printf(TEXT("Hangar stage %d waypoint %d timed out: craft %s, walker %s"),int32(Stage),Waypoint,
                Walk && Walk->Bay?*Walk->Bay->Craft.ToString():TEXT("missing"),Walk?*Walk->GetActorLocation().ToString():TEXT("missing")));
            return true;
        }
        if (!Walk || !Walk->Bay || Now<Next) return false;
        if (!Pending.IsEmpty())
        {
            if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0) return false;
            Pending.Reset();
        }
        auto& Bay=*Walk->Bay;
        auto* Move=Walk->GetCharacterMovement();
        const double Y=Bay.HangarDoorY(), Stand=Y-137.;
        FHitResult Hit;
        switch (Stage)
        {
        case Start:
        {
            if (!Test.TestTrue(TEXT("Correct cutaway hull and pilot loaded"),Walk->HasHangar() && Walk->UsesReviewedExterior()
                && Walk->IsFlyingShuttle() && Delta==Walk->IsDeltaTree())) return true;
            Test.TestEqual(TEXT("Five stored survey, escort and support craft"),Bay.StoredShips.Num(),5);
            Test.TestTrue(TEXT("No exterior landing structure"),Bay.BerthStructure->GetAttachChildren().IsEmpty());
            Test.TestEqual(TEXT("Assigned material slots"),Bay.ExteriorMesh->GetNumMaterials(),AquilaHulls::Layout(!Delta).NumGuns==60 ? (Delta?104:97) : (Delta?102:95));
            Test.TestTrue(TEXT("Port sill on reviewed hull"),Bay.ExteriorMesh->GetSocketLocation(TEXT("BoardingDock")).Equals({0,Y*100.,0},1.));
            if (AquilaHulls::Layout(!Delta).bReviewed)
            {
                const auto& Fit=Bay.GetWorld()->GetAuthGameMode<AAquilaGameMode>()->Campaign.Loadout.ForShip(!Delta);
                const auto& Layout=AquilaHulls::Layout(!Delta);
                int32 Mounted=0;
                for (const USceneComponent* Child : Bay.ExteriorMesh->GetAttachChildren())
                {
                    if (!Child->ComponentHasTag(TEXT("FittedTurret"))) continue;
                    if (Layout.bRetractable)
                    {
                        const auto* Rig=Cast<UAquilaGunRig>(Child);
                        Test.TestTrue(TEXT("Cruising hangar carrier shows the deck paint and hides its guns"),
                            Rig && Rig->Hatch->IsVisible() && !Rig->Head->IsVisible() && !Rig->Well->IsVisible() &&
                            Rig->Hatch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision &&
                            Rig->Head->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
                    }
                    ++Mounted;
                }
                const int32 Count=Fit.Rack ? Fit.Rack->Stock.Num() : Fit.StarterCount();
                Test.TestEqual(TEXT("Boarding shows the entire equipped battery"),Mounted,Count);
                for (int32 I=0; I<Count; ++I)
                {
                    const auto Gun=Fit.Rack ? Fit.Rack->Stock[I] : Fit.Starter(I);
                    const auto* Child=Bay.ExteriorMesh->GetAttachChildren().FindByPredicate([&](const auto& Part) {
                        return Part->ComponentHasTag(AquilaHulls::GunSocket(Gun.Mount));
                    });
                    Test.TestTrue(TEXT("Boarding uses the identical fitting and combat pose"),Child &&
                        ((*Child)->GetRelativeTransform()*Layout.MeshToShip).Equals(Gun.MountedPose(!Delta),.001));
                }
            }
            Test.AddInfo(FString::Printf(TEXT("Reviewed hull has %d triangles. World origin %s and bounds %s, visible %d."),
                Bay.ExteriorMesh->GetStaticMesh()->GetNumTriangles(0),*Bay.ExteriorMesh->GetComponentLocation().ToString(),
                *Bay.ExteriorMesh->Bounds.BoxExtent.ToString(),int32(Bay.ExteriorMesh->IsVisible())));
            for (double Side : {-1.,1.})
            {
                const FVector From(Side*60.,Y+145.,10.),To(Side*60.,Y-115.,10.);
                const bool HitSkin=Bay.ExteriorMesh->LineTraceComponent(Hit,From*100.,To*100.,FCollisionQueryParams(NAME_None,true));
                const double Expected=Delta ? (Side<0?-10.8:-1.2) : (Side<0?2.3:4.9);
                const double Depth=Hit.ImpactPoint.Y/100.-Y;
                Test.AddInfo(FString::Printf(TEXT("%s outside skin sampled at x %.0f: hit %d depth %.2f m"),Delta?TEXT("Delta"):TEXT("Glacier"),Side*60.,int32(HitSkin),Depth));
                Test.TestTrue(TEXT("Both sides of the door are surrounded by the reviewed hull"),HitSkin && FMath::Abs(Depth-Expected)<.5);
            }
            const auto Query=Bay.FlightQuery();
            const auto Rows=AquilaCarrier::Profile(Delta);
            for (const auto& S : Rows)
            {
                const double X=FMath::Clamp(S.X,Rows[0].X+1.,Rows.Last().X-1.);
                const auto Row=AquilaCarrier::Section(Rows,X);
                const double Depth=FMath::Lerp(Row.Outboard,Row.Inboard,.40);
                const FVector Floor(X,Y-Depth,0.);
                // Trace only the liner, independently of lights, deck paint and stored craft.
                auto* Liner=FindObject<UPrimitiveComponent>(&Bay,TEXT("CarrierDeckLiner"));
                if (!Test.TestNotNull(TEXT("Carrier liner registered"),Liner)) return true;
                const bool HasFloor=Liner->LineTraceComponent(Hit,(Floor+FVector(0,0,3))*100.,
                    (Floor-FVector(0,0,2))*100.,Query);
                Test.TestTrue(TEXT("Floor follows every hull station"),HasFloor && FMath::Abs(Hit.ImpactPoint.Z)<2.);
                const bool HasRoof=Liner->LineTraceComponent(Hit,(Floor+FVector(0,0,8))*100.,
                    (Floor+FVector(0,0,45))*100.,Query);
                Test.TestTrue(TEXT("Sloping roof encloses every hull station"),HasRoof && Hit.ImpactPoint.Z>2100. && Hit.ImpactPoint.Z<3600.);
            }
            Test.TestFalse(TEXT("Free space below approach"),Bay.GetWorld()->LineTraceSingleByChannel(Hit,
                FVector(0,Y+57.,3.)*100.,FVector(0,Y+57.,-6.)*100.,ECC_Visibility,Query));
            const bool Blocked=Sweep(Bay,0,105.,-48.,Hit);
            if (Blocked) HitInfo(TEXT("Closed door"),Hit);
            Test.TestTrue(TEXT("Closed physical door stops the full shuttle"),Blocked && Hit.Component.IsValid()
                && Bay.DoorSlats.Contains(Hit.Component->GetAttachParent()));
            Capture(TEXT("approach")); Stage=Whole; break;
        }
        case Whole:
            if (!Walk->IsOutside()) { Walk->ToggleExterior(); Next=Now+.7; break; }
            Capture(TEXT("exterior")); Stage=Approach; break;
        case Approach:
            if (Walk->IsOutside()) { Walk->ToggleExterior(); Next=Now+.45; break; }
            Stage=Open; break;
        case Open:
            Walk->UseLift();
            Drive(*Walk,0,0,55);
            Test.TestEqual(TEXT("Door rolls fully overhead"),Bay.DoorOpening,1.);
            for (double X : {-8.,0.,8.})
            {
                const bool Blocked=Sweep(Bay,X,100.,-137.,Hit);
                if (Blocked) HitInfo(TEXT("Unexpected inward obstruction"),Hit);
                Test.TestFalse(TEXT("Wings clear open side entrance and center berth"),Blocked);
                Test.TestFalse(TEXT("Wings clear the same doorway outbound"),Sweep(Bay,X,-137.,100.,Hit));
            }
            Test.TestTrue(TEXT("Misaligned wing meets side wall"),Sweep(Bay,15.,100.,-70.,Hit));
            Drive(*Walk,1,0,51);
            Capture(TEXT("open")); Stage=Doorway; break;
        case Doorway:
            Drive(*Walk,1,0);
            if (Bay.Craft.Y>Y+3.) break;
            Drive(*Walk,0,0,100);
            Test.TestEqual(TEXT("Door stays open while craft spans sill"),Bay.DoorOpening,1.);
            Stage=IntoHold; break;
        case IntoHold:
            Drive(*Walk,1,0);
            if (Bay.Craft.Y>Y-76.) break;
            Walk->FocusExterior();
            Capture(TEXT("hangar")); Stage=Berth; break;
        case Berth:
            Drive(*Walk,1,0);
            if (!Bay.AtStand() || Bay.Craft.Y>Stand+.1) break;
            Drive(*Walk,0,0,100);
            Test.TestEqual(TEXT("Door seals after the tail clears"),Bay.DoorOpening,0.);
            Test.TestTrue(TEXT("Sealed door blocks outbound craft"),Sweep(Bay,0,-60.,60.,Hit));
            // Taxi away from the landing mark through the real open hall, then come back to land.
            Drive(*Walk,0,-1,41);
            Drive(*Walk,Delta ? -1. : 1.,0,Delta ? 7 : 11);
            Drive(*Walk,0,-1,155);
            Test.TestTrue(TEXT("Full shuttle taxis 280 metres into the forward wing"),Bay.Craft.X < -280.);
            Drive(*Walk,0,1,155);
            Drive(*Walk,Delta ? 1. : -1.,0,Delta ? 7 : 11);
            Drive(*Walk,0,1,41);
            Test.TestTrue(TEXT("Taxi lane returns to the landing stand"),Bay.AtStand());
            Capture(TEXT("berth")); Walk->UseLift(); Stage=Land; break;
        case Land:
            Drive(*Walk,0,0);
            if (Bay.IsPiloting()) break;
            Test.TestTrue(TEXT("Shuttle landed on center mark"),Bay.Craft.Equals({0,Stand,0},.03));
            Test.TestTrue(TEXT("Ramp deployed for walking"),Bay.ShuttleRamp->GetRelativeLocation().IsNearlyZero());
            for (double X : {-78.,0.,78.})
                Test.TestTrue(TEXT("All three berths have deck contact"),Bay.GetWorld()->LineTraceSingleByChannel(Hit,
                    FVector(X+18.,Stand-27.,.3)*100.,FVector(X+18.,Stand-27.,-.7)*100.,ECC_Pawn,Bay.FlightQuery())
                    && FMath::Abs(Hit.ImpactPoint.Z)<3.);
            Route={{0,Stand+50.},{38.,Stand+50.},{38.,Y-186.},{0,Y-186.},{0,Delta?-72.:-18.}};
            Waypoint=0; Stage=Deck; break;
        case Deck:
            if (!Move->IsMovingOnGround()) break;
            Test.TestTrue(TEXT("Player on real shuttle sill"),Walk->GetActorEnableCollision() && !Walk->IsFlyingShuttle());
            Capture(TEXT("ramp")); Stage=Overview; break;
        case Overview:
            Walk->FocusExterior();
            if (!Test.TestTrue(TEXT("Deck overview available on foot"),Walk->bHangarOverview)) return true;
            Stage=OnFoot; Next=Now+.45; break;
        case OnFoot:
            Capture(TEXT("storage")); Stage=Walking; break;
        case Walking:
        case Return:
        {
            if (Walk->bHangarOverview) Walk->FocusExterior();
            const auto P=Walk->GetActorLocation()/100.;
            const FVector2D Offset=Route[Waypoint]-FVector2D(P.X,P.Y);
            if (Offset.Size()<.78)
            {
                Move->StopMovementImmediately();
                if (Stage==Walking && Waypoint==Route.Num()-1)
                {
                    Test.TestTrue(TEXT("Crew can walk from the landed shuttle to the original interior"),Walk->CompletedBoardingRoute()
                        && Move->IsMovingOnGround());
                    Test.AddInfo(FString::Printf(TEXT("%s entered %s through the rear airlock."),Delta?TEXT("Delta"):TEXT("Glacier"),*Walk->LocationName()));
                    Capture(TEXT("crew")); Stage=Return; --Waypoint; break;
                }
                if (Stage==Return && Waypoint==0)
                {
                    Route[0]={0,Stand+44.}; Waypoint=0; Stage=Lift; break;
                }
                Waypoint+=Stage==Walking ? 1 : -1;
                break;
            }
            const FVector Velocity(Offset.GetSafeNormal().X,Offset.GetSafeNormal().Y,0.);
            PC->SetControlRotation(Velocity.Rotation());
            Move->RequestDirectMove(Velocity*1100.,false);
            break;
        }
        case Lift:
            if (Walk->GetActorLocation().Y/100.>Stand+44.5)
            {
                Move->RequestDirectMove({0,-450.,0},false); break;
            }
            Move->StopMovementImmediately();
            Walk->UseLift();
            if (!Test.TestTrue(TEXT("Crew can reboard at ramp"),Bay.IsPiloting() && Walk->IsFlyingShuttle())) return true;
            Drive(*Walk,0,0,55);
            Test.TestTrue(TEXT("Ship lifted and turned outbound"),Bay.bOutbound && FMath::IsNearlyEqual(Bay.Craft.Z,5.5,.01));
            Stage=Departure; break;
        case Departure:
            Drive(*Walk,1,0);
            if (Bay.Craft.Y<Y+110.) break;
            Drive(*Walk,0,0,100);
            Test.TestEqual(TEXT("Door seals after departure"),Bay.DoorOpening,0.);
            Test.AddInfo(FString::Printf(TEXT("%s cleared both ways, landed at %.1f m inside, %d stored ships."),Delta?TEXT("Delta"):TEXT("Glacier"),Y-Stand,Bay.StoredShips.Num()));
            if (!Delta) return true;
            Stage=Change; break;
        case Change:
            Walk->SwitchShip(); Delta=false; Next=Now+1.; Deadline=Now+180.; Stage=Start; break;
        }
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaHangarTest,"Aquila.Boarding.LowerHangar",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaHangarTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    FString Save,Frames,Mode;
    const auto* Args=FCommandLine::Get();
    if (FParse::Param(Args,TEXT("AquilaHangar")) && FParse::Param(Args,TEXT("AquilaManualHangar"))
        && FParse::Value(Args,TEXT("AquilaMode="),Mode) && Mode==TEXT("Boarding")
        && FParse::Value(Args,TEXT("AquilaSaveDir="),Save) && FParse::Value(Args,TEXT("AquilaReviewFrames="),Frames))
    { Names.Add(TEXT("BothShips")); Commands.Add(Frames); }
}
bool FAquilaHangarTest::RunTest(const FString& Frames)
{
    IFileManager::Get().MakeDirectory(*Frames,true);
    ADD_LATENT_AUTOMATION_COMMAND(FHangarPlaytest(*this,Frames));
    return true;
}
#endif
