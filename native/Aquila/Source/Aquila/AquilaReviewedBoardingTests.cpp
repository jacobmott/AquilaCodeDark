#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS

#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
void MeasureBerth(FAutomationTestBase& Test, AAquilaBoardingWalker& Walker, AAquilaBoardingBay& Bay)
{
    UWorld* World=Bay.GetWorld();
    const bool Delta=Bay.IsDeltaTree();
    auto* Hull=FindObjectFast<UStaticMeshComponent>(&Bay,Delta ? TEXT("DeltaTreeStudy") : TEXT("GlacierTongueStudy"));
    if (!Test.TestTrue(TEXT("Reviewed hull and boarding socket loaded"),
        Bay.UsesReviewedExterior() && Hull && Hull->DoesSocketExist(TEXT("BoardingDock")))) return;
    UStaticMesh* Mesh=Hull->GetStaticMesh();
    const FTransform Dock=Hull->GetSocketTransform(TEXT("BoardingDock"));
    Test.TestTrue(TEXT("Reviewed opening faces out along the berth"),Dock.GetLocation().Equals({0,Delta?-5000.:0.,0},1.)
        && Dock.GetUnitAxis(EAxis::Y).Equals(FVector::RightVector,.001));
    const double Length=Mesh->GetBoundingBox().GetSize().X*Hull->GetComponentScale().X/100.;
    Test.TestTrue(TEXT("Reviewed hull kept its full length"),FMath::IsNearlyEqual(Length,1280.,.32));
    const int32 ExpectedSlots=Delta ? 103 : 95;
    Test.TestEqual(TEXT("Reviewed material slots"),Hull->GetNumMaterials(),ExpectedSlots);
    Test.TestTrue(TEXT("Cooked sections have materials"),!Mesh->GetStaticMaterials().ContainsByPredicate(
        [](const FStaticMaterial& M) {return M.MaterialInterface==nullptr;}));
    FCollisionQueryParams Query(NAME_None,false,&Walker);
    auto* Shuttle=FindObjectFast<USceneComponent>(&Bay,TEXT("Peregrine"));
    if (!Test.TestNotNull(TEXT("Peregrine is present"),Shuttle)) return;
    for (USceneComponent* Part : Shuttle->GetAttachChildren())
        if (auto* Solid=Cast<UPrimitiveComponent>(Part)) Query.AddIgnoredComponent(Solid);

    const auto Craft=FCollisionShape::MakeBox(FVector(3200,3400,800));
    FHitResult Hit;
    const auto SweepCraft=[&](FVector A,FVector B)
    {
        return World->SweepSingleByChannel(Hit,A,B,FQuat::Identity,ECC_Visibility,Craft,Query);
    };
    for (const double X : {-100.,0.,100.})
    {
        Test.TestFalse(TEXT("Full shuttle clears the approach"),SweepCraft({X,24000,808},{X,6100,808}));
        Test.TestFalse(TEXT("Full shuttle clears departure"),SweepCraft({X,6100,808},{X,24000,808}));
    }
    Test.TestTrue(TEXT("Lowering the same shuttle finds the landing surface"),
        SweepCraft({0,6100,840},{0,6100,770}) && FMath::Abs(Hit.ImpactPoint.Z)<2);
    // The authored port floor must participate in the same simple-query channel as the walker and craft.
    Test.TestTrue(TEXT("A downward trace strikes reviewed port geometry"),
        Hull->LineTraceComponent(Hit,{0,Delta?-6800.:-1100.,-100},{0,Delta?-6800.:-1100.,-4000},FCollisionQueryParams(NAME_None,false)));
    // Test the entire room up to its walls and roof. A centreline walk misses protrusions around the edges.
    const FVector Min = Delta ? FVector(-20.4,-78.8,.01) : FVector(-4.8,-19.4,.01);
    const FVector Max = Delta ? FVector(20.4,-65.2,6.10) : FVector(4.8,-5.4,4.75);
    const FVector Center = (Min+Max)*50.;
    Test.TestFalse(TEXT("Reviewed ship geometry clears the occupied destination room"),
        Hull->SweepComponent(Hit,Center,Center+FVector(0,1,0),FQuat::Identity,FCollisionShape::MakeBox((Max-Min)*50.),true));
    auto Ray=[&](FVector From,FVector To,FHitResult& Result)
        { return World->LineTraceSingleByChannel(Result,From*100,To*100,ECC_Visibility,Query); };
    FHitResult PortEdge,StarboardEdge;
    const bool BothEdges=Ray({-100,62,-.4},{-25,62,-.4},PortEdge) && Ray({100,62,-.4},{25,62,-.4},StarboardEdge);
    const double PortMargin=-PortEdge.ImpactPoint.X/100.-32., StarboardMargin=StarboardEdge.ImpactPoint.X/100.-32.;
    Test.TestTrue(TEXT("Landing deck extends beyond both parked wings"),BothEdges && PortMargin>1 && StarboardMargin>1);
    Test.AddInfo(FString::Printf(TEXT("%s parked wing margins: %.2f and %.2f m."),Delta?TEXT("Delta"):TEXT("Glacier"),PortMargin,StarboardMargin));
    for (double Y : {Delta ? -39.4 : 2.6,Delta ? -45.4 : -4.9})
    {
        FHitResult Left,Right,Lintel;
        FVector Eye(0,Y,1.6);
        const bool Framed=Ray(Eye,{-5,Y,1.6},Left) && Ray(Eye,{5,Y,1.6},Right) && Ray(Eye,{0,Y,6},Lintel);
        const double Width=(Right.ImpactPoint.X-Left.ImpactPoint.X)/100., Height=Lintel.ImpactPoint.Z/100.;
        Test.TestTrue(TEXT("Both jambs and lintel bound the clear opening"),
            Framed && FMath::IsNearlyEqual(Width,2.8,.02) && FMath::IsNearlyEqual(Height,3.,.02));
        Test.AddInfo(FString::Printf(TEXT("%s airlock at %.2f m: %.3f m wide, %.3f m high."),Delta?TEXT("Delta"):TEXT("Glacier"),Y,Width,Height));
    }
    const auto Crew=FCollisionShape::MakeCapsule(Walker.GetCapsuleComponent()->GetScaledCapsuleRadius(),
        Walker.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const double End=Delta ? -7320. : -1850.;
    for (const double X : {-85.,0.,85.})
        Test.TestFalse(TEXT("Standing capsule clears both airlock frames across three lanes"),
            World->SweepSingleByChannel(Hit,{X,1350,102},{X,End,102},FQuat::Identity,ECC_Pawn,Crew,Query));
    const double Side=Delta ? 1850. : 245.;
    Test.TestFalse(TEXT("Capsule can reach both junction arms or both lift doors"),
        World->SweepSingleByChannel(Hit,{-Side,End,102},{Side,End,102},FQuat::Identity,ECC_Pawn,Crew,Query));
    Test.AddInfo(FString::Printf(TEXT("%s loaded %s, %.2f m, %d material slots; three full-shuttle approach and departure lanes."),
        Delta?TEXT("Delta"):TEXT("Glacier"),*Mesh->GetPathName(),Length,Hull->GetNumMaterials()));
}
}

class FReviewedBoardingWalk : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    FString Frames, Pending;
    double Deadline=0, Next=0;
    bool bDelta=true;
    enum EStage { Start, Ramp, Whole, Berth, Walking, AtDoor, Inside, AtGoal, Returning, ChangeShip } Stage=Start;
    FVector RouteStart;
    int32 Steps=0;

    void Capture(const TCHAR* Name)
    {
        Pending=Frames/(FString(bDelta?TEXT("delta-"):TEXT("glacier-"))+Name+TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(Pending,true,false);
        Next=FPlatformTime::Seconds()+.35;
    }

public:
    FReviewedBoardingWalk(FAutomationTestBase& InTest,FString Directory)
        : Test(InTest), Frames(MoveTemp(Directory)), Deadline(FPlatformTime::Seconds()+180) {}
    virtual bool Update() override
    {
        const double Now=FPlatformTime::Seconds();
        UGameViewportClient* View=GEngine->GameViewport;
        auto* PC=View && View->GetWorld() ? View->GetWorld()->GetFirstPlayerController() : nullptr;
        auto* Walk=PC ? Cast<AAquilaBoardingWalker>(PC->GetPawn()) : nullptr;
        if (Now>Deadline)
        {
            Test.AddError(FString::Printf(TEXT("Reviewed boarding stage %d timed out at %s"),int32(Stage),
                Walk ? *Walk->GetActorLocation().ToString() : TEXT("no walker")));
            return true;
        }
        if (!Walk || !Walk->Bay || Now<Next) return false;
        if (!Pending.IsEmpty())
        {
            if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0) return false;
            Pending.Reset();
        }
        auto* Move=Walk->GetCharacterMovement();
        const FVector P=Walk->GetActorLocation();
        switch (Stage)
        {
        case Start:
            if (!Move->IsMovingOnGround()) return false;
            if (!Test.TestTrue(TEXT("Selected reviewed boarding ship"),Walk->UsesReviewedExterior() && Walk->IsDeltaTree()==bDelta)) return true;
            MeasureBerth(Test,*Walk,*Walk->Bay);
            RouteStart=P; Steps=0;
            Capture(TEXT("ramp")); Stage=Ramp; break;
        case Ramp:
            Walk->ToggleExterior(); Next=Now+.6; Stage=Whole; break;
        case Whole:
            Capture(TEXT("exterior")); Stage=Berth; break;
        case Berth:
            if (!Walk->bDockFocus) { Walk->FocusExterior(); Next=Now+.6; break; }
            Capture(TEXT("berth")); Stage=Walking; break;
        case Walking:
        case AtDoor:
        case Inside:
        case Returning:
            if (Walk->IsOutside()) { Walk->ToggleExterior(); Next=Now+.35; break; }
            if (Stage==Walking && P.Y<(bDelta?-3100.:890.))
            {
                Move->StopMovementImmediately(); Capture(TEXT("airlock")); Stage=AtDoor; break;
            }
            if (Stage==AtDoor && P.Y<(bDelta?-6820.:-1130.))
            {
                Move->StopMovementImmediately(); Capture(TEXT("destination")); Stage=Inside; break;
            }
            if (Stage==Inside && P.Y<(bDelta?-7200.:-1770.))
            {
                Move->StopMovementImmediately();
                Test.TestTrue(TEXT("Native boarding route completed on foot"),Walk->CompletedBoardingRoute() && Move->IsMovingOnGround());
                Test.AddInfo(FString::Printf(TEXT("%s walked %.2f m to %s."),bDelta?TEXT("Delta"):TEXT("Glacier"),
                    (RouteStart.Y-P.Y)/100.,*Walk->LocationName()));
                Stage=AtGoal; break;
            }
            if (Stage==Returning && P.Y>=RouteStart.Y-12.)
            {
                Move->StopMovementImmediately();
                Test.TestTrue(TEXT("Walker returned to supported shuttle sill"),Move->IsMovingOnGround() && FMath::Abs(P.Z-RouteStart.Z)<12.);
                Test.AddInfo(FString::Printf(TEXT("%s returned to the ramp in %d movement updates."),bDelta?TEXT("Delta"):TEXT("Glacier"),Steps));
                if (!bDelta) return true;
                Stage=ChangeShip; break;
            }
            // Use Unreal path-following velocity. No keyboard, pointer, controller events or position teleports.
            Move->RequestDirectMove(FVector(0,Stage==Returning?600.:-600.,0),false);
            ++Steps;
            break;
        case AtGoal:
            Stage=Returning; break;
        case ChangeShip:
            Walk->SwitchShip();
            bDelta=false; Deadline=Now+180; Next=Now+.8; Stage=Start; break;
        }
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaReviewedBoardingTest,"Aquila.Boarding.ReviewedFit",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaReviewedBoardingTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    FString Frames,Save,Mode,Ship;
    const auto* Args=FCommandLine::Get();
    if (FParse::Param(Args,TEXT("AquilaReviewedBoarding")) && FParse::Value(Args,TEXT("AquilaMode="),Mode) && Mode==TEXT("Boarding")
        && FParse::Value(Args,TEXT("AquilaSaveDir="),Save) && FParse::Value(Args,TEXT("AquilaBoardingShip="),Ship) && Ship==TEXT("DeltaTree")
        && FParse::Value(Args,TEXT("AquilaReviewFrames="),Frames))
    {
        Names.Add(TEXT("DeltaThenGlacier")); Commands.Add(Frames);
    }
}
bool FAquilaReviewedBoardingTest::RunTest(const FString& Frames)
{
    IFileManager::Get().MakeDirectory(*Frames,true);
    ADD_LATENT_AUTOMATION_COMMAND(FReviewedBoardingWalk(*this,Frames));
    return true;
}
#endif
