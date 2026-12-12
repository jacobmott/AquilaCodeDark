#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "SAquilaMouseLook.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "Input/HittestGrid.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

class FSurveyCameraPlaytest : public IAutomationLatentCommand
{
    using EView=AAquilaBoardingWalker::ESurveyView;
    using ELeg=AAquilaBoardingBay::ESurveyLeg;
    enum class EStep { Start, Side, Aft, PastAft, Clearance, ClearRoof, RideOut, TurnWide, ResumeDeparture, FlightZoom, PreviousRange, FullRange, RideHome,
        Detached, ClickShuttle, Land, Gallery, Carrier, Below, DepartOnDeck, Wide, Close, Roof, Invert, Keel, FinishLoop, CompareKeel, FinishComparison, TurnComplete, Return, Room,
        FreeCarrier, ClickCarrier, FreeBerth, ClickBerth, Next };
    FAutomationTestBase& Test;
    FString Frames,Pending;
    EStep Step=EStep::Start;
    bool bDelta=false,bSwitchedCarrier=false,bRequested=false,bSawInbound=false;
    TWeakObjectPtr<AWorldSettings> Settings;
    float OldSpeed=1.;
    uint64 AfterFrame=0;
    double Deadline=0.,WideRadius=0.,CloseRadius=0.,Clearance=0.,SeatTurn=0.,GalleryTurn=0.;
    FVector Feet=FVector::ZeroVector;
    FMinimalViewInfo Forward,Gallery;
    FMinimalViewInfo PreviousRangeView;
    FVector FlightZoomStart,ComparisonCraft;
    bool bTrackedWide=false;
    int32 WideTrackingSamples=0;
    FVector WideOffset,BeforeTurnOffset;
    FMinimalViewInfo BeforeTurn;
    double WallYaw=0.,WallRange=0.;
    FString TurnPath;
    double BeforeTurnYaw=0.,WorstTurnAngle=0.,WorstTurnOffset=0.,WorstTurnRange=0.;
    double WorstScreenError=0.;
    int32 FramingSamples=0;
    bool bSawMidTurn=false;
    int32 TurnSamples=0;
    int32 Berth=0;
    FMinimalViewInfo DetachView;
    FVector ReleaseCraft;

    static FMinimalViewInfo Camera(AAquilaBoardingWalker& Walk)
    {
        FMinimalViewInfo View;
        Walk.CalcCamera(0,View);
        return View;
    }
    static void Key(APlayerController& PC,FKey Key,bool Down)
    {
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
        PC.PlayerTick(1.f/60);
    }
    static void Tap(APlayerController& PC,FKey Button)
    {
        Key(PC,Button,true);
        Key(PC,Button,false);
    }
    static void Scroll(APlayerController& PC,FKey Direction,int32 Notches)
    {
        for (int32 I=0; I<Notches; ++I) Tap(PC,Direction);
    }
    static void Hold(APlayerController& PC,AAquilaBoardingWalker& Walk,FKey Button,double Seconds)
    {
        Key(PC,Button,true);
        Walk.Tick(Seconds);
        Key(PC,Button,false);
    }
    static void DriveLook(APlayerController& PC,AAquilaBoardingWalker& Walk,FKey Button,double Seconds)
    {
        Key(PC,Button,true);
        Walk.ReadSurveyTurn(PC,Seconds,0.,0.);
        Key(PC,Button,false);
    }
    FVector2D Mouse(APlayerController& PC,AAquilaBoardingWalker& Walk,double X,double Y,float WorldStep=1.f/60)
    {
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,X));
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY,IE_Axis,Y));
        PC.PlayerTick(1.f/60);
        float DX=0,DY=0;
        PC.GetInputMouseDelta(DX,DY);
        Test.TestTrue(TEXT("Viewport processed the requested relative mouse axes"),
            (X==0. || FMath::Abs(DX)>.1) && (Y==0. || FMath::Abs(DY)>.1));
        Walk.Tick(WorldStep);
        PC.PlayerTick(1.f/60);
        return FVector2D(DX,DY);
    }
    void Photo(const TCHAR* Name,EStep Next)
    {
        Pending=Frames/(FString(bDelta?TEXT("delta-"):TEXT("glacier-"))+Name+TEXT(".png"));
        AfterFrame=GFrameCounter+3;
        bRequested=false;
        Step=Next;
    }
    static FVector ShuttleFocus(const AAquilaBoardingBay& Bay,const USceneComponent* Target=nullptr)
    {
        // Read the longest rendered oval on this craft, independently of its camera and navigation data.
        const auto* Frame=Target ? Target : Bay.ActiveSurveyCraft();
        FVector Center=FVector::ZeroVector;
        double Length=0.;
        for (const USceneComponent* Child : Frame->GetAttachChildren())
        {
            const auto* Parts=Cast<UInstancedStaticMeshComponent>(Child);
            if (!Parts || Parts->GetStaticMesh()!=Bay.Sphere) continue;
            for (int32 I=0; I<Parts->GetInstanceCount(); ++I)
            {
                FTransform Instance;
                Parts->GetInstanceTransform(I,Instance,true);
                const double Span=Instance.GetScale3D().Y;
                if (Span<=Length) continue;
                Length=Span;
                Center=Instance.TransformPosition(Parts->GetStaticMesh()->GetBoundingBox().GetCenter());
            }
        }
        return Center;
    }
    static double ShuttleRange(const FMinimalViewInfo& View,const AAquilaBoardingBay& Bay)
    {
        return FVector::Dist(View.Location,ShuttleFocus(Bay))/100.;
    }
    static bool AimedAtCraft(const FMinimalViewInfo& View,const AAquilaBoardingBay& Bay)
    {
        return FVector::DotProduct((ShuttleFocus(Bay)-View.Location).GetSafeNormal(),View.Rotation.Vector())>.999;
    }
    static FMinimalViewInfo PlayerView(APlayerController& PC)
    {
        PC.PlayerCameraManager->UpdateCamera(0.f);
        return PC.PlayerCameraManager->GetCameraCacheView();
    }

    void CheckPassengerOrbitPath(APlayerController& PC,AAquilaBoardingWalker& Walk,AAquilaBoardingBay& Bay)
    {
        // V, wheel and mouse enter through the controller. Flight and input advance together in the normal pawn tick.
        FString Rows=TEXT("trip,step,leg,focus_depth,selected,range,eye_x,eye_y,eye_z,fwd_x,fwd_y,fwd_z,right_x,right_y,right_z,up_x,up_y,up_z,near,half_width,half_height\n");
        const FTransform Hull=Bay.ExteriorMesh->GetComponentTransform();
        int32 Width,Height;
        PC.GetViewportSize(Width,Height);
        for (int32 Trip=0; Trip<3; ++Trip)
        {
            Tap(PC,EKeys::R);
            bool Attached=false,OutsideSeen=false,InboundSeen=false,SamplingSeen=false;
            int32 Count=0;
            for (int32 I=0; I<1250 && Bay.SurveyTrips==0; ++I)
            {
                const double Off=Bay.Craft.Y-Bay.HangarDoorY();
                if (!Attached && (Trip!=2 || Off>80.))
                {
                    Tap(PC,EKeys::V);
                    Scroll(PC,EKeys::MouseScrollDown,Trip==0 ? 9 : Trip==1 ? 14 : 12);
                    Tap(PC,EKeys::C);
                    Attached=true;
                }
                if (Attached)
                {
                    // Alternating diagonal and vertical drags cross the flank, roof, keel and far side.
                    const double Horizontal=Trip==1 ? 3. : (I/96)%2 ? -22. : 22.;
                    const double Vertical=Trip==0 ? 0. : Trip==1 ? ((I/118)%2 ? -21. : 21.) : ((I/48)%2 ? -4. : 4.);
                    PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,Horizontal));
                    PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY,IE_Axis,Vertical));
                }
                PC.PlayerTick(1.f/60);
                Walk.Tick(1.f/12);
                const auto View=PlayerView(PC);
                if (!Attached || Bay.SurveyLeg==ELeg::Boarding) continue;
                const FVector Eye=Hull.InverseTransformPosition(View.Location)/100.;
                const FQuat Q=View.Rotation.Quaternion();
                const FVector F=Hull.InverseTransformVector(Q.GetForwardVector());
                const FVector R=Hull.InverseTransformVector(Q.GetRightVector());
                const FVector U=Hull.InverseTransformVector(Q.GetUpVector());
                const double Near=View.GetFinalPerspectiveNearClipPlane()/100.;
                const double Half=Near*FMath::Tan(FMath::DegreesToRadians(View.FOV*.5));
                Rows+=FString::Printf(TEXT("%d,%d,%d,%.5f,%.5f,%.5f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.6f,%.6f,%.6f\n"),
                    Trip,I,int32(Bay.SurveyLeg),Off,Walk.FollowRange,ShuttleRange(View,Bay),Eye.X,Eye.Y,Eye.Z,
                    F.X,F.Y,F.Z,R.X,R.Y,R.Z,U.X,U.Y,U.Z,Near,Half,Half*Height/Width);
                OutsideSeen |= Off>100.;
                InboundSeen |= Bay.SurveyLeg==ELeg::Inbound;
                SamplingSeen |= Bay.SurveyLeg==ELeg::Sampling;
                ++Count;
            }
            Test.TestTrue(TEXT("Uninterrupted passenger mouse and wheel ride covers departure, survey, return and parking"),
                Count>250 && Bay.SurveyTrips==1 && OutsideSeen && SamplingSeen && InboundSeen && Walk.IsAboardShuttle());
        }
        const FString File=FPaths::GetPath(Frames)/(bDelta?TEXT("delta-passenger-orbit.csv"):TEXT("glacier-passenger-orbit.csv"));
        Test.TestTrue(TEXT("Saved camera-manager views throughout three passenger trips"),FFileHelper::SaveStringToFile(Rows,*File));
        Tap(PC,EKeys::R);
    }

    void CheckCarrierArc(APlayerController& PC,AAquilaBoardingWalker& Walk,AAquilaBoardingBay& Bay,const TCHAR* Stage)
    {
        if (!Walk.UsesFullShuttleOrbit()) return;
        const FVector Focus=ShuttleFocus(Bay);
        const FRotator SavedLook=Walk.FullOrbitLook;
        const double SavedRange=Walk.FollowRange;
        const FCollisionQueryParams Query(NAME_None,false,Bay.GetOwner());
        int32 Width,Height;
        PC.GetViewportSize(Width,Height);
        FString Rows=TEXT("range,yaw,pitch,request_x,request_depth,request_z,eye_x,eye_depth,eye_z,near_m,half_width,half_height\n");
        int32 Count=0,Contacts=0;
        bool bClear=true,bFramed=true;
        for (double Range : {48.,100.,225.,480.,1200.,3000.})
        for (int32 Arc=0; Arc<3; ++Arc)
        for (int32 Angle=-180; Angle<180; Angle+=10)
        {
            const double Yaw=Arc==2 ? double(Angle) : Arc==1 ? 90. : 32.;
            const int32 Pitch=Arc==2 ? -18 : Angle;
            Walk.LastOutsideEye.Reset(); // Independent pose probes, each entered as a fresh view.
            Walk.LastHangarEye.Reset();
            Walk.FullOrbitLook=FRotator(Pitch,Yaw,0.);
            Walk.FollowRange=Range;
            const FVector Wanted=Focus/100.-Walk.FullOrbitLook.Vector()*Range;
            const auto View=PlayerView(PC);
            const FVector Eye=View.Location/100.;
            Contacts+=!Wanted.Equals(Eye,.02);
            bClear &= !Bay.GetWorld()->OverlapBlockingTestByChannel(View.Location,FQuat::Identity,ECC_Camera,
                FCollisionShape::MakeSphere(80.f),Query);
            bFramed &= FVector::DotProduct((Focus-View.Location).GetSafeNormal(),View.Rotation.Vector())>.99999
                && View.Rotation.Equals(Walk.FullOrbitLook,.001) && Walk.FollowRange==Range;
            const double Near=View.GetFinalPerspectiveNearClipPlane()/100.;
            const double HalfWidth=Near*FMath::Tan(FMath::DegreesToRadians(View.FOV*.5));
            Rows+=FString::Printf(TEXT("%.0f,%.0f,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.6f,%.6f,%.6f\n"),Range,Yaw,Pitch,
                Wanted.X,Bay.HangarDoorY()-Wanted.Y,Wanted.Z,Eye.X,Bay.HangarDoorY()-Eye.Y,Eye.Z,Near,HalfWidth,HalfWidth*Height/Width);
            ++Count;
        }
        const FString File=FPaths::GetPath(Frames)/FString::Printf(TEXT("%s-%s-orbits.csv"),bDelta?TEXT("delta"):TEXT("glacier"),Stage);
        Test.TestTrue(TEXT("Saved requested and rendered eye positions for comparison against the authored hull"),FFileHelper::SaveStringToFile(Rows,*File));
        Test.TestTrue(TEXT("Every sampled eye clears its near plane and preserves the chosen target and angle"),bClear && bFramed);
        Test.AddInfo(FString::Printf(TEXT("Carrier orbit sweep | %s | %s | %d samples | %d adjusted"),
            bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Stage,Count,Contacts));
        Walk.LastOutsideEye.Reset();
        Walk.LastHangarEye.Reset();
        Walk.FullOrbitLook=SavedLook;
        Walk.FollowRange=SavedRange;
    }

    void CheckOrbitObstacles(APlayerController& PC,AAquilaBoardingWalker& Walk,AAquilaBoardingBay& Bay)
    {
        const auto Chosen=PlayerView(PC);
        const double Range=Walk.FollowRange;
        const FVector Focus=ShuttleFocus(Bay);
        const FVector Outward=(Chosen.Location-Focus).GetSafeNormal();
        const FVector Midway=(Focus+Chosen.Location)*.5;
        const FVector Across=Chosen.Rotation.Quaternion().GetRightVector();
        const auto Query=Bay.FlightQuery();
        const FTransform BuoyPose=Bay.SurveyBuoy->GetComponentTransform();
        double Drift=0.;
        int32 Occluded=0;
        for (int32 I=-4; I<=4; ++I)
        {
            Bay.SurveyBuoy->SetWorldLocation(Midway+Across*(I*1200.));
            FHitResult Hit;
            if (Bay.GetWorld()->LineTraceSingleByChannel(Hit,Focus,Chosen.Location,ECC_Visibility,Query)
                && Hit.GetComponent() && Hit.GetComponent()->IsAttachedTo(Bay.SurveyBuoy)) ++Occluded;
            Drift=FMath::Max(Drift,FVector::Dist(PlayerView(PC).Location,Chosen.Location));
        }
        Test.TestTrue(TEXT("A real buoy crossing the sightline leaves the eye at the selected distance"),
            Occluded>0 && Occluded<9 && Drift<.1 && Walk.FollowRange==Range);

        Bay.SurveyBuoy->SetWorldLocation(Midway);
        Tap(PC,EKeys::MouseScrollUp);
        Test.TestTrue(TEXT("Wheel zoom still works through a foreground ship or buoy"),
            FMath::IsNearlyEqual(ShuttleRange(PlayerView(PC),Bay),Range/1.15,.02));
        Tap(PC,EKeys::MouseScrollDown);

        // A solid panel at the eye exercises actual near-plane contact with the buoy still halfway along the ray.
        auto* Panel=NewObject<UBoxComponent>(&Bay);
        Panel->SetupAttachment(Bay.GetRootComponent());
        Panel->SetMobility(EComponentMobility::Movable);
        Panel->SetBoxExtent(FVector(100.,500.,500.));
        Panel->SetCollisionProfileName(TEXT("BlockAll"));
        Panel->SetGenerateOverlapEvents(false);
        Panel->RegisterComponent();
        double Correction[2];
        for (int32 I=0; I<2; ++I)
        {
            const double Side=I==0 ? 1. : -1.;
            Panel->SetWorldLocationAndRotation(Chosen.Location+Outward*(Side*80.),Outward.Rotation());
            const auto View=PlayerView(PC);
            Correction[I]=FVector::DotProduct(View.Location-Chosen.Location,Outward);
            const double Expected=I==0 ? -100. : Range>=2999.99 ? -260. : 100.;
            const bool Clear=!Bay.GetWorld()->OverlapBlockingTestByChannel(View.Location,FQuat::Identity,ECC_Visibility,
                FCollisionShape::MakeSphere(80.f),Query);
            Test.TestTrue(TEXT("An occupied eye clears the nearby face and preserves focus, orientation, lens and chosen zoom"),
                Clear && FMath::IsNearlyEqual(Correction[I],Expected,5.) && AimedAtCraft(View,Bay)
                && View.Rotation.Equals(Chosen.Rotation,.01) && View.FOV==Chosen.FOV && FMath::IsNearlyEqual(Walk.FollowRange,Range,.001));
        }
        Panel->DestroyComponent();
        Test.TestTrue(TEXT("Removing eye contact restores the exact eye while the target remains occluded"),
            PlayerView(PC).Location.Equals(Chosen.Location,.1));
        Bay.SurveyBuoy->SetWorldTransform(BuoyPose);
        Test.AddInfo(FString::Printf(TEXT("Orbit obstruction | %s | %.0f m selected | %d/9 occluded | %.5f cm eye drift | %.2f and %.2f cm contact shifts"),
            bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Range,Occluded,Drift,Correction[0],Correction[1]));
    }

    void CheckHangarEntry(APlayerController& PC,AAquilaBoardingWalker& Walk,AAquilaBoardingBay& Bay)
    {
        const double Door=Bay.DoorOpening, Range=Walk.FollowRange;
        auto& Look=Walk.UsesFullShuttleOrbit() ? Walk.FullOrbitLook : Walk.FollowLook;
        const FRotator SavedLook=Look;
        const FVector Focus=ShuttleFocus(Bay);
        const auto EyeError=[&](double X,double Depth)
        {
            const FVector Point=FVector(X,Bay.HangarDoorY()-Depth,15.5)*100.;
            Walk.LastOutsideEye.Reset();
            Walk.LastHangarEye.Reset();
            Walk.FollowRange=FVector::Dist(Point,Focus)/100.;
            Look=(Focus-Point).Rotation();
            return FVector::Dist(PlayerView(PC).Location,Point)/100.;
        };
        Bay.DoorOpening=1.; Bay.PoseDoor();
        const double Open=EyeError(0.,78.);
        const double Side=EyeError(-230.,160.);
        Bay.DoorOpening=0.; Bay.PoseDoor();
        const double Closed=EyeError(0.,78.);
        Test.TestTrue(TEXT("Following an outside shuttle keeps the eye outside even at the open gate"),Open>1.);
        Test.TestTrue(TEXT("The same outside orbit cannot enter through the closed gate or a carrier side wall"),Closed>1. && Side>1.);
        Test.AddInfo(FString::Printf(TEXT("Hangar camera access | %s | open gate error %.4f m | closed gate correction %.2f m | side wall correction %.2f m"),
            bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Open,Closed,Side));
        Bay.DoorOpening=Door; Bay.PoseDoor();
        Walk.LastOutsideEye.Reset();
        Walk.LastHangarEye.Reset();
        Walk.FollowRange=Range; Look=SavedLook;
    }

    static void AimLevelSeaward(APlayerController& PC,AAquilaBoardingWalker& Walk,double Heading=-90.)
    {
        const FRotator At=PlayerView(PC).Rotation;
        const double Yaw=FMath::FindDeltaAngleDegrees(At.Yaw,Heading);
        DriveLook(PC,Walk,Yaw>0. ? EKeys::Left : EKeys::Right,FMath::Abs(Yaw)/120.);
        DriveLook(PC,Walk,At.Pitch>0. ? EKeys::Up : EKeys::Down,FMath::Abs(At.Pitch)/120.);
    }

    void RecordTurn(const TCHAR* Action,APlayerController& PC,const AAquilaBoardingBay& Bay)
    {
        const auto View=PlayerView(PC);
        const FVector Eye=View.Location/100.,Focus=ShuttleFocus(Bay)/100.;
        TurnPath+=FString::Printf(TEXT("%s,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n"),Action,
            Eye.X,Bay.HangarDoorY()-Eye.Y,Eye.Z,Focus.X,Bay.HangarDoorY()-Focus.Y,Focus.Z,View.Rotation.Yaw,View.Rotation.Pitch,ShuttleRange(View,Bay));
    }

    void CheckTurningContact(APlayerController& PC,AAquilaBoardingWalker& Walk,AAquilaBoardingBay& Bay)
    {
        // Use the player's actual zoom and orbit controls during the automatic outbound leg.
        AimLevelSeaward(PC,Walk);
        Scroll(PC,EKeys::MouseScrollUp,24);
        Scroll(PC,EKeys::MouseScrollDown,10);
        WallRange=ShuttleRange(PlayerView(PC),Bay);
        const FVector StartFocus=ShuttleFocus(Bay);
        TurnPath=TEXT("action,eye_x,eye_depth,eye_z,focus_x,focus_depth,focus_z,yaw,pitch,range\n");
        RecordTurn(TEXT("start"),PC,Bay);
        auto Previous=PlayerView(PC);
        double Drift=0.;
        bool bStopped=false,bClear=true;
        FHitResult Carrier;
        const FCollisionQueryParams Query(NAME_None,false,Bay.GetOwner());
        const auto Probe=FCollisionShape::MakeSphere(30.);
        int32 Steps=0;
        for (; Steps<112 && !bStopped; ++Steps)
        {
            Bay.FlySurveyCourse(1./150.);
            Walk.SyncHangarPilot();
            DriveLook(PC,Walk,EKeys::Left,2./120.);
            const auto View=PlayerView(PC);
            Drift=FMath::Max(Drift,FMath::Abs(ShuttleRange(View,Bay)-WallRange));
            bClear &= !Bay.GetWorld()->SweepTestByChannel(Previous.Location,View.Location,FQuat::Identity,ECC_Camera,Probe,Query);
            RecordTurn(TEXT("turn"),PC,Bay);
            bStopped=FMath::FindDeltaAngleDegrees(Previous.Rotation.Yaw,View.Rotation.Yaw)<1.98;
            Previous=View;
        }
        const FVector Focus=ShuttleFocus(Bay);
        const FRotator Next(Previous.Rotation.Pitch,Previous.Rotation.Yaw+5.,0.);
        Bay.GetWorld()->SweepSingleByChannel(Carrier,Previous.Location,Focus-Next.Vector()*WallRange*100.,FQuat::Identity,
            ECC_Camera,FCollisionShape::MakeSphere(82.),Query);
        Test.TestTrue(TEXT("Turning with a departing shuttle stops on the carrier side at the selected radius"),
            bStopped && bClear && Drift<.03 && FVector::Dist(Focus,StartFocus)>500.);
        WallYaw=Previous.Rotation.Yaw;
        for (int32 I=0; I<8; ++I)
        {
            DriveLook(PC,Walk,EKeys::Left,.25);
            RecordTurn(TEXT("hold"),PC,Bay);
        }
        // One mouse event requests an entire revolution, with a clear endpoint behind the blocker.
        Walk.ReadSurveyTurn(PC,0.,-90.,0.);
        RecordTurn(TEXT("mouse360"),PC,Bay);
        const auto Held=PlayerView(PC);
        Test.TestTrue(TEXT("Holding turn and a single full mouse revolution cannot cross the wall or change zoom"),
            Held.Location.Equals(Previous.Location,4.) && AimedAtCraft(Held,Bay) && FMath::Abs(ShuttleRange(Held,Bay)-WallRange)<.03);
        DriveLook(PC,Walk,EKeys::Right,3./120.);
        const auto Back=PlayerView(PC);
        RecordTurn(TEXT("reverse"),PC,Bay);
        Test.TestTrue(TEXT("First reverse input immediately leaves contact without repaying blocked rotation"),
            FMath::IsNearlyEqual(FMath::FindDeltaAngleDegrees(Held.Rotation.Yaw,Back.Rotation.Yaw),-3.,.03));
        Walk.ReadSurveyTurn(PC,0.,-90.,0.);
        RecordTurn(TEXT("contact"),PC,Bay);
        const auto Recontact=PlayerView(PC);
        Test.TestTrue(TEXT("A single fast mouse turn from clear space stops at the first wall before its clear endpoint"),
            Recontact.Location.Equals(Previous.Location,4.) && FVector::Dist(Recontact.Location,Back.Location)>100.);

        Test.AddInfo(FString::Printf(TEXT("Turning contact | %s | %.3f m radius | %.3f deg yaw | %.4f m radial drift | %.2f m flight | %d steps | clear %d | stopped %d | %s"),
            bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),WallRange,WallYaw,Drift,FVector::Dist(Focus,StartFocus)/100.,Steps,int32(bClear),int32(bStopped),*GetNameSafe(Carrier.GetComponent())));
    }

    void CheckWiderTurn(APlayerController& PC,AAquilaBoardingWalker& Walk,AAquilaBoardingBay& Bay)
    {
        for (int32 I=0; I<32; ++I)
        {
            Tap(PC,EKeys::MouseScrollDown);
            RecordTurn(TEXT("zoom_out"),PC,Bay);
        }
        const auto Wide=PlayerView(PC);
        const double Angle=FMath::Fmod(WallYaw+45.-Wide.Rotation.Yaw+360.,360.);
        DriveLook(PC,Walk,EKeys::Left,Angle/120.);
        RecordTurn(TEXT("past"),PC,Bay);
        const auto Past=PlayerView(PC);
        Test.TestTrue(TEXT("Explicit wheel-out from contact lets the same turn pass the formerly blocked bearing at three kilometres"),
            FMath::IsNearlyEqual(ShuttleRange(Past,Bay),3000.,.05) && AimedAtCraft(Past,Bay)
            && FMath::IsNearlyEqual(FMath::FindDeltaAngleDegrees(WallYaw,Past.Rotation.Yaw),45.,.05));
        Test.AddInfo(FString::Printf(TEXT("Turning past carrier | %s | %.3f m at the wall | %.3f m after wheel | %.3f deg past contact"),
            bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),WallRange,ShuttleRange(Wide,Bay),FMath::FindDeltaAngleDegrees(WallYaw,Past.Rotation.Yaw)));
        const FString File=FPaths::GetPath(Frames)/(bDelta?TEXT("delta-turn.csv"):TEXT("glacier-turn.csv"));
        Test.TestTrue(TEXT("Saved the unbroken control sequence and displayed camera path"),FFileHelper::SaveStringToFile(TurnPath,*File));
    }

    void MeasureFraming(APlayerController& PC,FVector Center)
    {
        int32 W,H;
        PC.GetViewportSize(W,H);
        FVector2D Pixel;
        const bool bVisible=PC.ProjectWorldLocationToScreen(Center,Pixel);
        WorstScreenError=FMath::Max(WorstScreenError,bVisible ? FVector2D::Distance(Pixel,FVector2D(W*.5,H*.5)) : double(W+H));
        ++FramingSamples;
    }

    void CheckPassengerWindows(const AAquilaBoardingBay& Bay,FVector Eye)
    {
        // Read the rendered boxes and ovals. Furniture has no collision, so a physics trace would miss it.
        TArray<USceneComponent*> Children;
        Bay.ActiveSurveyCraft()->GetChildrenComponents(true,Children);
        auto Clear=[&](FVector End)
        {
            for (const auto* Child : Children)
            {
                const auto* Parts=Cast<UInstancedStaticMeshComponent>(Child);
                if (!Parts || !Parts->IsVisible()) continue;
                const FBox Bounds=Parts->GetStaticMesh()->GetBoundingBox();
                for (int32 I=0; I<Parts->GetInstanceCount(); ++I)
                {
                    FTransform Instance;
                    Parts->GetInstanceTransform(I,Instance,true);
                    const FVector A=Instance.InverseTransformPosition(Eye),B=Instance.InverseTransformPosition(End);
                    if (Parts->GetStaticMesh()==Bay.Sphere)
                    {
                        if (FMath::PointDistToSegmentSquared(Bounds.GetCenter(),A,B)<=FMath::Square(Bounds.GetExtent().GetMin())) return false;
                    }
                    else if (FMath::LineBoxIntersection(Bounds,A,B,B-A)) return false;
                }
            }
            return true;
        };
        int32 Apertures=0,Horizons=0,Downward=0;
        for (const double Side : {0.,90.,180.,270.})
            for (const double Azimuth : {-18.,-9.,0.,9.,18.})
                for (const double Pitch : {-12.,-6.,0.,8.})
                {
                    const FVector Ray=Bay.ActiveSurveyCraft()->GetComponentQuat().RotateVector(FRotator(Pitch,Side+Azimuth,0).Vector());
                    if (Pitch!=-6. && Clear(Eye+Ray*400.)) ++Apertures;
                    if (Pitch==0. && Clear(Eye+Ray*8500.)) ++Horizons;
                    if (Pitch==-6. && Clear(Eye+Ray*8500.)) ++Downward;
                }
        Test.TestTrue(TEXT("All four windows clear the seat and fittings above, across and below eye level"),Apertures==60);
        Test.TestTrue(TEXT("All four horizon views clear the entire shuttle, including the aft glazing"),Horizons==20);
        Test.TestTrue(TEXT("The windows also see six degrees below the horizon beyond the hull"),Downward==20);
        Test.AddInfo(FString::Printf(TEXT("Passenger windows | %s | %d/60 aperture rays | %d/20 horizon rays | %d/20 downward rays"),
            bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Apertures,Horizons,Downward));
    }

    void CheckCraftAttitude(APlayerController& PC,AAquilaBoardingBay& Bay)
    {
        const FTransform Original=Bay.ShuttleFrame->GetComponentTransform();
        const FVector Center=ShuttleFocus(Bay);
        const FVector CenterInModel=Original.InverseTransformPosition(Center);
        const auto Chosen=PlayerView(PC);
        // Rotate the hull about its real center without advancing the flight or sending camera input.
        for (const FRotator& Attitude : {FRotator(37.,91.,64.),FRotator(-46.,-133.,-78.)})
        {
            FTransform Pose=Original;
            Pose.SetRotation(Attitude.Quaternion());
            Pose.SetLocation(Center-Pose.TransformVector(CenterInModel));
            Bay.ShuttleFrame->SetWorldTransform(Pose);
            const auto View=PlayerView(PC);
            MeasureFraming(PC,ShuttleFocus(Bay));
            Test.TestTrue(TEXT("Pitch, yaw and bank at a fixed hull center leave the rendered orbit and lens fixed"),
                View.Location.Equals(Chosen.Location,.1) && View.Rotation.Equals(Chosen.Rotation,.01) && View.FOV==Chosen.FOV);
        }
        Bay.ShuttleFrame->SetWorldTransform(Original);
    }
    // Route an Unreal virtual pointer through the painted viewport. No OS pointer events.
    bool Pointer(AAquilaBoardingWalker& Walk,FVector2D UV,FVector2D Drag=FVector2D::ZeroVector,float Wheel=0.f)
    {
        auto* VP=Walk.GetWorld()->GetGameViewport();
        auto& Slate=FSlateApplication::Get();
        const auto User=Slate.FindOrCreateVirtualUser(0);
        const int32 Id=User->GetUserIndex();
        const uint32 Cursor=FSlateApplication::CursorPointerIndex;
        const auto& Geometry=Walk.SpectatorLook->GetCachedGeometry();
        const FVector2D P=Geometry.LocalToAbsolute(UV*Geometry.GetLocalSize());
        const FWidgetPath Path(VP->GetWindow()->GetHittestGrid().GetBubblePath(P,0,false,Id));
        if (!Test.TestTrue(TEXT("A real click at this pixel reaches the free-camera widget"),
            Path.IsValid() && Path.GetLastWidget()==Walk.SpectatorLook.ToSharedRef())) return false;
        const bool Move=!Drag.IsNearlyZero();
        const FKey Button=Move ? EKeys::RightMouseButton : EKeys::LeftMouseButton;
        const TSet<FKey> Held{Button},Empty;
        if (Wheel!=0.f)
        {
            Slate.RouteMouseWheelOrGestureEvent(Path,FPointerEvent(Id,Cursor,P,P,Empty,EKeys::MouseWheelAxis,Wheel,FModifierKeysState()),nullptr);
            return true;
        }
        Slate.RoutePointerDownEvent(Path,FPointerEvent(Id,Cursor,P,P,Held,Button,0,FModifierKeysState()));
        if (Move) Slate.RoutePointerMoveEvent(Path,FPointerEvent(Id,Cursor,P,P,Drag,Held,FModifierKeysState()),false);
        Slate.RoutePointerUpEvent(Path,FPointerEvent(Id,Cursor,P,P,Empty,Button,0,FModifierKeysState()));
        return true;
    }
    bool ClickAt(APlayerController& PC,AAquilaBoardingWalker& Walk,FVector WorldPoint)
    {
        PlayerView(PC);
        int32 W,H;
        PC.GetViewportSize(W,H);
        FVector2D Pixel;
        if (!Test.TestTrue(TEXT("Target projects into the player view"),PC.ProjectWorldLocationToScreen(WorldPoint,Pixel))) return false;
        const FVector2D UV=Pixel/FVector2D(W,H);
        return Test.TestTrue(TEXT("Selected ship is visible away from screen center"),
            UV.X>.02 && UV.X<.98 && UV.Y>.02 && UV.Y<.98 && FMath::Abs(UV.X-.5)>.035) && Pointer(Walk,UV);
    }
    bool ClickCarrierHull(APlayerController& PC,AAquilaBoardingWalker& Walk)
    {
        // The center of Glacier's bounds can project into a gap in the arch.
        PlayerView(PC);
        int32 W,H;
        PC.GetViewportSize(W,H);
        FVector2D Center;
        auto& Bay=*Walk.Bay;
        if (!Test.TestTrue(TEXT("Carrier is in the free camera's view"),PC.ProjectWorldLocationToScreen(Bay.HullViewCenter(),Center))) return false;
        for (int Y : {0,1,-1,2,-2,3,-3})
            for (int X : {0,1,-1,2,-2,3,-3,4,-4})
            {
                const FVector2D Pixel=Center+FVector2D(X*.018*W,Y*.012*H);
                if (FMath::Abs(Pixel.X/W-.5)<.04) continue;
                FVector Start,Ray;
                FHitResult Hit;
                if (PC.DeprojectScreenPositionToWorld(Pixel.X,Pixel.Y,Start,Ray) &&
                    Bay.ExteriorMesh->LineTraceComponent(Hit,Start,Start+Ray*600000.,FCollisionQueryParams(NAME_None,true)))
                    return ClickAt(PC,Walk,Hit.ImpactPoint);
            }
        Test.AddError(TEXT("No visible hull surface under the sampled pixels"));
        return false;
    }
    void CheckFreeFlight(APlayerController& PC,AAquilaBoardingWalker& Walk)
    {
        const auto Start=PlayerView(PC);
        const FVector Ahead=Start.Rotation.Vector(),Right=Start.Rotation.RotateVector(FVector::RightVector);
        Hold(PC,Walk,EKeys::W,.1);
        Test.TestTrue(TEXT("W flies along the pitched view"),PlayerView(PC).Location.Equals(Start.Location+Ahead*600.,1.));
        Hold(PC,Walk,EKeys::S,.1);
        Hold(PC,Walk,EKeys::D,.1);
        Test.TestTrue(TEXT("D strafes to screen right"),PlayerView(PC).Location.Equals(Start.Location+Right*600.,1.));
        Hold(PC,Walk,EKeys::A,.1);
        Hold(PC,Walk,EKeys::R,.1);
        Test.TestTrue(TEXT("R raises only the eye"),PlayerView(PC).Location.Equals(Start.Location+FVector::UpVector*600.,1.));
        Hold(PC,Walk,EKeys::F,.1);
        Test.TestTrue(TEXT("Opposite keys cancel travel without disembarking"),PlayerView(PC).Location.Equals(Start.Location,1.) && Walk.IsAboardShuttle());
        Key(PC,EKeys::LeftShift,true);
        Hold(PC,Walk,EKeys::D,.1);
        Test.TestTrue(TEXT("Shift gives four times the travel"),PlayerView(PC).Location.Equals(Start.Location+Right*2400.,1.));
        Hold(PC,Walk,EKeys::A,.1);
        Key(PC,EKeys::W,true);
        for (int I=0; I<160; ++I) Walk.ReadSurveyTurn(PC,.1,0.,0.);
        Key(PC,EKeys::W,false);
        Key(PC,EKeys::LeftShift,false);
        const double Travel=FVector::Dist(Start.Location,PlayerView(PC).Location)/100.;
        Test.TestTrue(TEXT("Free eye passes the 3 km orbit limit without collision or a tether"),FMath::IsNearlyEqual(Travel,3840.,.02));
        Walk.Bay->Tick(0.f);
        Test.TestTrue(TEXT("The distant stars stay behind the fleet after travelling kilometres"),
            Walk.Bay->SurveyStars->GetComponentLocation().Equals(PlayerView(PC).Location,1.) &&
            Walk.Bay->SurveyStars->GetComponentScale().X*145000.>FVector::Dist(PlayerView(PC).Location,Walk.Bay->HullViewCenter()));
        const FVector2D Corner(.13,.18);
        Pointer(Walk,Corner,FVector2D(60.,-24.));
        const auto Turn=PlayerView(PC).Rotation;
        Test.TestTrue(TEXT("Right drag turns and tilts the free eye with a level horizon"),
            FMath::IsNearlyEqual(FMath::FindDeltaAngleDegrees(Start.Rotation.Yaw,Turn.Yaw),22.5,.02) &&
            FMath::IsNearlyEqual(Turn.Pitch,Start.Rotation.Pitch+7.2,.02) && FMath::IsNearlyZero(Turn.Roll,.01));
        Pointer(Walk,Corner,FVector2D::ZeroVector,1.);
        Test.TestTrue(TEXT("Wheel changes free flight speed"),FMath::IsNearlyEqual(Walk.SpectatorSpeed,78.,.001));
        Pointer(Walk,Corner,FVector2D::ZeroVector,-1.);
        // The long free flight can end inside the carrier. Rise into open sky before testing an empty click.
        Key(PC,EKeys::R,true);
        Walk.ReadSurveyTurn(PC,30.,0.,0.);
        Key(PC,EKeys::R,false);
        Walk.SpectatorRotation=FRotator(80.,0.,0.);
        const auto Sky=PlayerView(PC);
        Test.TestTrue(TEXT("The empty-sky click starts above the carrier"),Sky.Location.Z>Walk.Bay->HullViewCenter().Z+50000.);
        Pointer(Walk,Corner);
        Test.TestTrue(TEXT("Picking empty sky leaves the camera detached"),Walk.SpectatorLook.IsValid());
        Test.AddInfo(FString::Printf(TEXT("Spectator flight | %s | free travel %.2f m | shuttle travel %.2f m | fixed eye drift %.3f cm"),
            bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Travel,FVector::Dist(Walk.Bay->Craft,ReleaseCraft),
            FVector::Dist(DetachView.Location,Start.Location)));
    }
    void CheckMouseCircles(AAquilaBoardingWalker& Walk,APlayerController& PC)
    {
        double LeastTravel=10000.,WorstError=0.;
        for (const int32 Sign : {-1,1})
        {
            Tap(PC,EKeys::C);
            auto Expected=PlayerView(PC).Rotation;
            double Travel=0.;
            for (int32 Part=0; Part<60 && Travel<370.; ++Part)
            {
                const auto Previous=PlayerView(PC).Rotation;
                const auto Input=Mouse(PC,Walk,100.*Sign,35.*Sign);
                Expected.Yaw=FRotator::NormalizeAxis(Expected.Yaw+Input.X*4.);
                Expected.Pitch=FMath::Clamp(Expected.Pitch+Input.Y*4.,-85.,85.);
                const auto Now=PlayerView(PC).Rotation;
                Travel+=Sign*FMath::FindDeltaAngleDegrees(Previous.Yaw,Now.Yaw);
                WorstError=FMath::Max(WorstError,FMath::RadiansToDegrees(Now.Quaternion().AngularDistance(Expected.Quaternion())));
            }
            Test.TestTrue(TEXT("Diagonal mouse drag reaches the tilt limit and keeps turning horizontally"),
                FMath::IsNearlyEqual(PlayerView(PC).Rotation.Pitch,Sign*85.,.1));
            Mouse(PC,Walk,0.,-Sign*40.);
            Test.TestTrue(TEXT("Reversing the mouse leaves the vertical stop immediately"),Sign*PlayerView(PC).Rotation.Pitch<84.);
            LeastTravel=FMath::Min(LeastTravel,Travel);
        }
        Tap(PC,EKeys::C);
        Test.TestTrue(TEXT("Both mouse drags go past a full turn with an upright horizon"),LeastTravel>=370. && WorstError<.1);
        Test.AddInfo(FString::Printf(TEXT("Mouse proof | %s | least travel %.2f deg | max error %.3f deg"),
            bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),LeastTravel,WorstError));
    }

    static void FrameSternQuarter(AAquilaBoardingWalker& Walk,APlayerController& PC,AAquilaBoardingBay& Bay)
    {
        Tap(PC,EKeys::C);
        const auto Look=PlayerView(PC).Rotation;
        const double Heading=Bay.ActiveSurveyCraft()->GetRightVector().Rotation().Yaw-30.;
        const double Turn=FMath::FindDeltaAngleDegrees(Look.Yaw,Heading);
        DriveLook(PC,Walk,Turn>0. ? EKeys::Left : EKeys::Right,FMath::Abs(Turn)/120.);
        DriveLook(PC,Walk,Look.Pitch>0. ? EKeys::Up : EKeys::Down,FMath::Abs(Look.Pitch)/120.);
    }

    void CheckFullVerticalOrbit(AAquilaBoardingWalker& Walk,APlayerController& PC,AAquilaBoardingBay& Bay)
    {
        const double Range=Walk.FollowRange;
        const double SurveyClock=Bay.SurveyClock;
        double WorstAngle=0.,WorstStep=0.,WorstRadius=0.,LeastTravel=10000.;
        int32 Samples=0;
        bool Framed=true;
        for (const int32 Sign : {1,-1})
        {
            Tap(PC,EKeys::C);
            const auto Stern=PlayerView(PC);
            const FVector Bow=Bay.ActiveSurveyCraft()->GetRightVector().GetSafeNormal2D();
            Test.TestTrue(TEXT("C faces along the bow from a level stern at the chosen distance"),
                Stern.Rotation.Vector().Equals(Bow,.001) && Stern.Rotation.Quaternion().GetUpVector().Equals(FVector::UpVector,.001)
                && Walk.FollowRange==Range);
            // A stern quarter keeps this full circle clear of the solid buoy in front of the shuttle.
            DriveLook(PC,Walk,EKeys::Right,.25);
            const auto Start=PlayerView(PC);
            const FQuat Basis=Start.Rotation.Quaternion();
            FQuat Last=Basis;
            double Travel=0.;
            for (int32 I=0; I<512 && FMath::Abs(Travel)<720.; ++I)
            {
                const double Delta=Mouse(PC,Walk,0.,Sign*16.,0.f).Y*4.;
                Travel+=Delta;
                const FQuat Expected=FQuat(Basis.GetRightVector(),FMath::DegreesToRadians(Travel))*Basis;
                const auto Now=PlayerView(PC);
                MeasureFraming(PC,ShuttleFocus(Bay));
                const FQuat Actual=Now.Rotation.Quaternion();
                WorstAngle=FMath::Max(WorstAngle,FMath::RadiansToDegrees(Actual.AngularDistance(Expected)));
                WorstStep=FMath::Max(WorstStep,FMath::Abs(FMath::RadiansToDegrees(Last.AngularDistance(Actual))-FMath::Abs(Delta)));
                WorstRadius=FMath::Max(WorstRadius,FMath::Abs(ShuttleRange(Now,Bay)-Range));
                Framed &= AimedAtCraft(Now,Bay) && Now.FOV==Start.FOV;
                Last=Actual;
                ++Samples;
            }
            LeastTravel=FMath::Min(LeastTravel,Travel*Sign);
        }
        Test.TestTrue(TEXT("Real mouse strokes cross both poles repeatedly, with continuous orientation, target and radius"),
            LeastTravel>=720. && WorstAngle<.02 && WorstStep<.02 && WorstRadius<.02 && Framed);
        Tap(PC,EKeys::C);
        DriveLook(PC,Walk,EKeys::Up,.75);
        const auto Roof=PlayerView(PC);
        const double Yaw=Mouse(PC,Walk,50.,0.,0.f).X*4.;
        const FQuat Expected=FQuat(FVector::UpVector,FMath::DegreesToRadians(-Yaw))*Roof.Rotation.Quaternion();
        const auto Swivel=PlayerView(PC);
        Test.TestTrue(TEXT("At the pole horizontal input changes the next meridian without moving the eye"),
            FMath::Abs(Yaw)>1. && Swivel.Location.Equals(Roof.Location,.1) && Expected.Equals(Swivel.Rotation.Quaternion(),.0001));
        for (const double Advance : {0.,.4})
        {
            if (Advance>0.) DriveLook(PC,Walk,EKeys::Up,Advance);
            const auto Chosen=PlayerView(PC);
            Tap(PC,EKeys::G);
            Walk.ReadSurveyTurn(PC,1.,0.,0.);
            const auto Free=PlayerView(PC);
            Tap(PC,EKeys::G);
            const auto Back=PlayerView(PC);
            Test.TestTrue(TEXT("G preserves the actual eye and full orientation at the pole and while inverted"),
                Free.Location.Equals(Chosen.Location,.1) && Free.Rotation.Quaternion().Equals(Chosen.Rotation.Quaternion(),.0001)
                && Free.FOV==Chosen.FOV && Back.Location.Equals(Chosen.Location,.1)
                && Back.Rotation.Quaternion().Equals(Chosen.Rotation.Quaternion(),.0001) && Walk.FollowRange==Range);
        }
        Test.TestTrue(TEXT("Controlled mouse samples keep the subject in one pose before its real turn"),
            FMath::IsNearlyEqual(Bay.SurveyClock,SurveyClock,.001));
        const auto Inverted=PlayerView(PC);
        Tap(PC,EKeys::MouseScrollUp);
        const auto Closer=PlayerView(PC);
        Test.TestTrue(TEXT("Wheel changes only the range from an inverted view"),
            FMath::IsNearlyEqual(ShuttleRange(Closer,Bay),Range/1.15,.02)
            && Closer.Rotation.Quaternion().Equals(Inverted.Rotation.Quaternion(),.0001));
        Tap(PC,EKeys::MouseScrollDown);
        Tap(PC,EKeys::C);
        DriveLook(PC,Walk,EKeys::Right,.25);
        Test.AddInfo(FString::Printf(TEXT("Full vertical orbit | %s | %.2f deg each way | %d mouse samples | orientation %.6f deg | step %.6f deg | radius %.6f m"),
            bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),LeastTravel,Samples,WorstAngle,WorstStep,WorstRadius));
    }

    void WatchTurn(APlayerController& PC,AAquilaBoardingBay& Bay)
    {
        BeforeTurn=PlayerView(PC);
        BeforeTurnOffset=BeforeTurn.Location-ShuttleFocus(Bay);
        BeforeTurnYaw=Bay.CraftYaw;
        WorstTurnAngle=WorstTurnOffset=WorstTurnRange=0.;
        bSawMidTurn=false;
        TurnSamples=0;
        Photo(TEXT("follow-close"),EStep::TurnComplete);
    }

    void CheckTurns(AAquilaBoardingWalker& Walk,APlayerController& PC,const TCHAR* Name,bool Orbit=false,bool Follow=false)
    {
        // Sample the actual player camera between world ticks to keep the ship in one pose.
        const auto Start=PlayerView(PC);
        const FKey Up=Orbit?EKeys::Down:EKeys::Up;
        const FKey Down=Orbit?EKeys::Up:EKeys::Down;
        const auto Drive=[&](const FKey& Button,double Seconds) { DriveLook(PC,Walk,Button,Seconds); };
        double WorstYawStepError=0.,WorstPitchError=0.,WorstRoll=0.,EyeDrift=0.;
        bool Framed=true,NoDrift=true;
        for (const int32 Elevation : {0,1,-1})
        {
            if (Elevation) Drive(Elevation>0?Up:Down,4.);
            const auto Ring=PlayerView(PC);
            const double Pitch=Elevation?85.*Elevation:Start.Rotation.Pitch;
            for (const int32 Sign : {1,-1})
            {
                const FKey Button=Sign>0?EKeys::Right:EKeys::Left;
                Key(PC,Button,true);
                double LastYaw=Ring.Rotation.Yaw;
                for (int32 Part=1; Part<=48; ++Part)
                {
                    Walk.ReadSurveyTurn(PC,.125,0.,0.);
                    const auto Now=PlayerView(PC);
                    const double YawStep=FMath::FindDeltaAngleDegrees(LastYaw,Now.Rotation.Yaw);
                    WorstYawStepError=FMath::Max(WorstYawStepError,FMath::Abs(YawStep-Sign*(Orbit?-15.:15.)));
                    WorstPitchError=FMath::Max(WorstPitchError,FMath::Abs(Now.Rotation.Pitch-Pitch));
                    WorstRoll=FMath::Max(WorstRoll,FMath::Abs(FRotator::NormalizeAxis(Now.Rotation.Roll)));
                    if (!Orbit || Part%24==0) EyeDrift=FMath::Max(EyeDrift,FVector::Dist(Now.Location,Ring.Location));
                    if (Follow) Framed &= AimedAtCraft(Now,*Walk.Bay);
                    LastYaw=Now.Rotation.Yaw;
                }
                Key(PC,Button,false);
            }
            if (Elevation)
            {
                Drive(Elevation>0?Up:Down,3.);
                Drive(Elevation>0?Down:Up,.125);
                WorstPitchError=FMath::Max(WorstPitchError,FMath::Abs(PlayerView(PC).Rotation.Pitch-Elevation*70.));
            }
            const auto Released=PlayerView(PC);
            Drive(EKeys::Q,.5);
            Drive(EKeys::E,.25);
            Walk.ReadSurveyTurn(PC,1.,0.,0.);
            const auto Still=PlayerView(PC);
            NoDrift &= Released.Rotation.Equals(Still.Rotation,.01) && Released.Location.Equals(Still.Location,.1);
        }
        const double Restore=Start.Rotation.Pitch-PlayerView(PC).Rotation.Pitch;
        Drive(Restore>=0.?Up:Down,FMath::Abs(Restore)/120.);
        const auto Restored=PlayerView(PC);
        Test.TestTrue(FString::Printf(TEXT("%s holds an upright horizon across repeated yaw turns and both tilt limits"),Name),
            WorstYawStepError<.1 && WorstPitchError<.1 && WorstRoll<.01 && EyeDrift<1. && Framed && NoDrift
            && Start.Rotation.Equals(Restored.Rotation,.05) && Start.Location.Equals(Restored.Location,1.));
        Test.AddInfo(FString::Printf(TEXT("Upright proof | %s | %s | 720 degrees each way at three tilts | 288 samples | max yaw step error %.3f deg | max pitch error %.3f deg | max roll %.3f deg | eye drift %.3f cm"),
            bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Name,WorstYawStepError,WorstPitchError,WorstRoll,EyeDrift));
    }

public:
    FSurveyCameraPlaytest(FAutomationTestBase& InTest,FString Output):Test(InTest),Frames(MoveTemp(Output)),
        Deadline(FPlatformTime::Seconds()+145.)
    {
        FString StartShip;
        FParse::Value(FCommandLine::Get(),TEXT("AquilaBoardingShip="),StartShip);
        bDelta=StartShip.Equals(TEXT("DeltaTree"),ESearchCase::IgnoreCase);
    }
    virtual ~FSurveyCameraPlaytest()
    {
        if (AWorldSettings* S=Settings.Get()) S->SetTimeDilation(OldSpeed);
    }
    virtual bool Update() override
    {
        if (FPlatformTime::Seconds()>Deadline)
        {
            Test.AddError(FString::Printf(TEXT("Camera run timed out at step %d on %s"),int32(Step),bDelta?TEXT("Delta"):TEXT("Glacier")));
            return true;
        }
        if (GFrameCounter<AfterFrame) return false;
        if (!Pending.IsEmpty())
        {
            if (!bRequested) { FScreenshotRequest::RequestScreenshot(Pending,true,false); bRequested=true; return false; }
            if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Pending)<=0) return false;
            Pending.Reset();
        }
        UGameViewportClient* VP=GEngine->GameViewport;
        auto* PC=VP && VP->GetWorld() ? VP->GetWorld()->GetFirstPlayerController() : nullptr;
        auto* Walk=PC ? Cast<AAquilaBoardingWalker>(PC->GetPawn()) : nullptr;
        if (!Walk || !Walk->Bay) return false;
        auto& Bay=*Walk->Bay;
        switch (Step)
        {
        case EStep::Start:
        {
            if (!Test.TestTrue(TEXT("Camera keys use the packaged survey input path"),Walk->HasSurveyFlight() && Walk->bReviewCameraInput
                && Walk->IsDeltaTree()==bDelta && Walk->UsesReviewedExterior())) return true;
            Test.TestTrue(TEXT("Passenger enters in the physical seat"),Walk->IsAboardShuttle() && Walk->SurveyView==EView::Personal);
            if (!Walk->bUprightOrbitComparison) CheckPassengerOrbitPath(*PC,*Walk,Bay);
            Tap(*PC,EKeys::V);
            const bool bExpectFull=!FParse::Param(FCommandLine::Get(),TEXT("AquilaCompareVerticalOrbit"))
                || FParse::Param(FCommandLine::Get(),TEXT("AquilaFullVerticalOrbit"));
            Test.TestEqual(TEXT("First V selects the requested passenger orbit"),Walk->UsesFullShuttleOrbit(),bExpectFull);
            Tap(*PC,EKeys::C);
            DriveLook(*PC,*Walk,EKeys::Up,1.5);
            const auto Entry=PlayerView(*PC);
            const double CameraUpZ=Entry.Rotation.Quaternion().GetUpVector().Z;
            Test.TestTrue(TEXT("First passenger orbit responds to a half turn over the roof"),bExpectFull
                ? CameraUpZ<-.9999 : FMath::IsNearlyEqual(Entry.Rotation.Pitch,-85.,.01));
            Test.AddInfo(FString::Printf(TEXT("Passenger orbit entry | %s | %s | %s | camera up Z %.5f"),
                bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),bSwitchedCarrier?TEXT("carrier switch"):TEXT("cold start"),
                bExpectFull?TEXT("full"):TEXT("upright"),CameraUpZ));
            Tap(*PC,EKeys::V);
            if (!Settings.IsValid())
            {
                Settings=Walk->GetWorld()->GetWorldSettings();
                OldSpeed=Settings->TimeDilation;
                Settings->SetTimeDilation(3.);
            }
            Tap(*PC,EKeys::R);
            Forward=Camera(*Walk);
            WorstScreenError=0.;
            FramingSamples=0;
            CheckPassengerWindows(Bay,Forward.Location);
            Test.TestTrue(TEXT("Starts in an unzoomed physical window seat"),Walk->IsAboardShuttle()
                && Forward.Location.Equals(Bay.SurveySeatPosition(),1.) && Forward.FOV==78.);
            Tap(*PC,EKeys::G);
            Test.TestTrue(TEXT("G can detach directly from the window seat at its exact eye and lens"),
                Walk->SpectatorLook && PlayerView(*PC).Location.Equals(Forward.Location,.02) && PlayerView(*PC).FOV==Forward.FOV);
            Tap(*PC,EKeys::G);
            CheckTurns(*Walk,*PC,TEXT("Window seat"));
            CheckMouseCircles(*Walk,*PC);
            Photo(TEXT("seat-forward"),EStep::Side);
            break;
        }
        case EStep::Side:
        {
            const FVector2D Delta=Mouse(*PC,*Walk,100.,70.);
            const FRotator Turn=(Camera(*Walk).Rotation-Forward.Rotation).GetNormalized();
            Test.TestTrue(TEXT("Mouse turns and tilts the seated camera at the observer look sensitivity"),
                FMath::IsNearlyEqual(Turn.Yaw,Delta.X*4.,.02) && FMath::IsNearlyEqual(Turn.Pitch,Delta.Y*4.,.02));
            Hold(*PC,*Walk,EKeys::Right,.65);
            Tap(*PC,EKeys::MouseScrollUp);
            const auto Now=Camera(*Walk);
            SeatTurn=FMath::Abs(FMath::FindDeltaAngleDegrees(Forward.Rotation.Yaw,Now.Rotation.Yaw));
            Test.TestTrue(TEXT("Can look past the side window and zoom without moving the seat"),
                SeatTurn>85. && Now.FOV<Forward.FOV && Now.Location.Equals(Forward.Location,1.));
            Photo(TEXT("seat-side"),EStep::Aft);
            break;
        }
        case EStep::Aft:
        {
            Tap(*PC,EKeys::C);
            Hold(*PC,*Walk,EKeys::Left,1.5);
            const auto Aft=PlayerView(*PC);
            Test.TestTrue(TEXT("Passenger sees directly aft from the same physical seat"),
                FVector::DotProduct(Forward.Rotation.Vector(),Aft.Rotation.Vector())<-.9999 && Aft.Location.Equals(Forward.Location,1.));
            Photo(TEXT("seat-aft"),EStep::PastAft);
            break;
        }
        case EStep::PastAft:
        {
            Hold(*PC,*Walk,EKeys::Left,.375);
            const auto Now=PlayerView(*PC);
            Test.TestTrue(TEXT("Continuing left past aft turns 225 degrees around the same level seat"),
                FMath::IsNearlyEqual(FMath::FindDeltaAngleDegrees(Forward.Rotation.Yaw,Now.Rotation.Yaw),135.,.05)
                && FMath::IsNearlyZero(Now.Rotation.Roll,.01) && Now.Location.Equals(Forward.Location,1.));
            Photo(TEXT("seat-past-aft"),EStep::Clearance);
            break;
        }
        case EStep::Clearance:
        {
            Hold(*PC,*Walk,EKeys::Left,1.125);
            Test.TestTrue(TEXT("Continuing past aft completes a full turn in the normal pawn tick"),Camera(*Walk).Rotation.Equals(Forward.Rotation,.05));
            const double ChosenLens=Camera(*Walk).FOV;
            Tap(*PC,EKeys::C);
            const auto Reset=Camera(*Walk);
            Test.TestTrue(TEXT("Center faces forward and preserves the chosen passenger lens"),Reset.Rotation.Equals(Forward.Rotation,.05)
                && Reset.FOV==ChosenLens && Bay.SurveyClock>0.);
            Tap(*PC,EKeys::V);
            Test.TestTrue(TEXT("The first shuttle orbit opens at 100 m"),Walk->FollowRange==100.);
            CheckCarrierArc(*PC,*Walk,Bay,TEXT("berth"));
            auto& Look=Walk->UsesFullShuttleOrbit() ? Walk->FullOrbitLook : Walk->FollowLook;
            const FVector Focus=ShuttleFocus(Bay);
            const auto AimEye=[&](FVector Point)
            {
                Walk->LastOutsideEye.Reset();
                Walk->LastHangarEye.Reset();
                Walk->FollowRange=FVector::Dist(Point,Focus)/100.;
                Look=(Focus-Point).Rotation();
                return PlayerView(*PC);
            };
            // A clear berth-side eye is legitimate interior air for both carriers.
            const FVector HangarEye=FVector(-45.7,Bay.HangarDoorY()-146.1,15.5)*100.;
            Test.TestTrue(TEXT("Open space inside the hangar keeps its exact eye"),AimEye(HangarEye).Location.Equals(HangarEye,1.));
            if (!bDelta)
            {
                // Open port plating used to hide the enclosing pressure hull from the combined mesh query.
                const FVector Flank=FVector(-386.33043,Bay.HangarDoorY()-66.08032,17.88461)*100.;
                Test.TestTrue(TEXT("The solid Glacier port flank excludes the eye"),FVector::Dist(AimEye(Flank).Location,Flank)>100.);
            }
            // Both authored pressure hulls enclose this point well above the flight deck ceiling.
            const FVector Inside=FVector(12.4,Bay.HangarDoorY()-144.7,90.3)*100.;
            const auto Safe=AimEye(Inside);
            const bool WasSurfaceClear=!Bay.GetWorld()->OverlapBlockingTestByChannel(Inside,FQuat::Identity,ECC_Visibility,
                FCollisionShape::MakeSphere(80.f),Bay.FlightQuery());
            Test.TestTrue(TEXT("A deep point in the primary carrier body cannot hold the orbit eye"),
                WasSurfaceClear && FVector::Dist(Safe.Location,Inside)>1000. && AimedAtCraft(Safe,Bay));
            Test.AddInfo(FString::Printf(TEXT("Carrier body contact | %s | surface clear %d | requested %.3f m | rendered %.3f m | eye %.4f %.4f %.4f m"),
                bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),int32(WasSurfaceClear),Walk->FollowRange,ShuttleRange(Safe,Bay),
                Safe.Location.X/100.,Bay.HangarDoorY()-Safe.Location.Y/100.,Safe.Location.Z/100.));
            Photo(TEXT("hull-contact"),EStep::ClearRoof);
            break;
        }
        case EStep::ClearRoof:
        {
            // Start this independent occlusion check above the real roof, with the shuttle still at berth.
            Walk->LastOutsideEye.Reset();
            Walk->LastHangarEye.Reset();
            (Walk->UsesFullShuttleOrbit() ? Walk->FullOrbitLook : Walk->FollowLook)=FRotator(-83.,0.,0.);
            Walk->FollowRange=480.;
            const auto AboveRoof=PlayerView(*PC);
            Scroll(*PC,EKeys::MouseScrollDown,32);
            const auto Now=Camera(*Walk);
            const FVector Pivot=ShuttleFocus(Bay);
            FHitResult Obstacle;
            const bool Blocked=Bay.GetWorld()->SweepSingleByChannel(Obstacle,Pivot,Now.Location,FQuat::Identity,ECC_Visibility,
                FCollisionShape::MakeSphere(45.),Bay.FlightQuery());
            Clearance=FVector::Dist(Pivot,Now.Location)/100.;
            Test.TestTrue(TEXT("A clear eye stays at 3 km even with the real hangar ceiling between it and Peregrine"),
                Walk->FollowRange==3000. && FMath::IsNearlyEqual(Clearance,3000.,.02)
                && FMath::IsNearlyEqual(ShuttleRange(AboveRoof,Bay),480.,.02)
                && Blocked && Obstacle.Distance<10000. && AimedAtCraft(Now,Bay)
                && Now.Rotation.Equals(Walk->UsesFullShuttleOrbit() ? Walk->FullOrbitLook : Walk->FollowLook,.01));
            Test.AddInfo(FString::Printf(TEXT("Hangar occlusion | %s | first surface %.2f m | eye %.2f m"),
                bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Obstacle.Distance/100.,Clearance));
            Photo(TEXT("hangar-clearance"),EStep::RideOut);
            break;
        }
        case EStep::RideOut:
            if (Bay.SurveyLeg!=ELeg::Outbound || Bay.Craft.Y-Bay.HangarDoorY()<190.) break;
            Tap(*PC,EKeys::V);
            Test.TestTrue(TEXT("The in-flight passenger is at the window before selecting the exterior"),
                Camera(*Walk).Location.Equals(Bay.SurveySeatPosition(),2.));
            Tap(*PC,EKeys::V);
            Tap(*PC,EKeys::C);
            CheckCarrierArc(*PC,*Walk,Bay,TEXT("departure"));
            CheckHangarEntry(*PC,*Walk,Bay);
            Test.TestTrue(TEXT("Recentering the shuttle orbit keeps the distance chosen inside the hangar"),Walk->FollowRange==3000.);
            CheckTurningContact(*PC,*Walk,Bay);
            Settings->SetTimeDilation(.001f);
            Photo(TEXT("rotation-stop"),EStep::TurnWide);
            break;
        case EStep::TurnWide:
            CheckWiderTurn(*PC,*Walk,Bay);
            Photo(TEXT("rotation-wide"),EStep::ResumeDeparture);
            break;
        case EStep::ResumeDeparture:
            Settings->SetTimeDilation(3.);
            AimLevelSeaward(*PC,*Walk);
            Scroll(*PC,EKeys::MouseScrollUp,24);
            Hold(*PC,*Walk,EKeys::Right,1.30);
            if (Walk->UsesFullShuttleOrbit())
            {
                const auto Level=PlayerView(*PC);
                Hold(*PC,*Walk,EKeys::Up,1.);
                const auto Across=PlayerView(*PC);
                Test.TestTrue(TEXT("The window passenger can cross the roof in V while riding the flying shuttle"),
                    Across.Rotation.Quaternion().GetUpVector().Z<-.49 && AimedAtCraft(Across,Bay)
                    && Walk->IsAboardShuttle() && Walk->GetActorLocation().Equals(Bay.SurveySeatPosition(),3.));
                Hold(*PC,*Walk,EKeys::Down,1.);
                Test.TestTrue(TEXT("Reversing the passenger orbit restores the view selected in flight"),
                    PlayerView(*PC).Rotation.Quaternion().Equals(Level.Rotation.Quaternion(),.0001));
            }
            Test.TestTrue(TEXT("Seated spectator orbits the flying shuttle while the body stays aboard"),Walk->IsAboardShuttle()
                && Walk->SurveyView==EView::Shuttle && Walk->GetActorLocation().Equals(Bay.SurveySeatPosition(),3.)
                && AimedAtCraft(Camera(*Walk),Bay));
            Photo(TEXT("ride-orbit"),EStep::FlightZoom);
            break;
        case EStep::FlightZoom:
        {
            AimLevelSeaward(*PC,*Walk,-145.); // Measure open-space zoom clear of both the carrier and the buoy.
            const double StartRange=ShuttleRange(PlayerView(*PC),Bay);
            double LastRange=StartRange;
            bool Increasing=true;
            int32 Notches=0;
            while (LastRange<2999.99 && Notches<32)
            {
                Tap(*PC,EKeys::MouseScrollDown);
                const double Range=ShuttleRange(PlayerView(*PC),Bay);
                Increasing &= Range>LastRange+.01;
                LastRange=Range;
                ++Notches;
            }
            Tap(*PC,EKeys::MouseScrollDown);
            const double Maximum=ShuttleRange(PlayerView(*PC),Bay);
            Tap(*PC,EKeys::MouseScrollUp);
            const double Inward=ShuttleRange(PlayerView(*PC),Bay);
            Scroll(*PC,EKeys::MouseScrollUp,32);
            const double Minimum=ShuttleRange(PlayerView(*PC),Bay);
            MeasureFraming(*PC,ShuttleFocus(Bay));
            Tap(*PC,EKeys::C);
            const double Centered=ShuttleRange(PlayerView(*PC),Bay);
            Test.TestTrue(TEXT("Passenger wheel reaches 3000 m, reverses immediately, and retains 48 m on recenter"),
                Increasing && StartRange>95. && StartRange<110. && FMath::IsNearlyEqual(LastRange,3000.,.05)
                && FMath::IsNearlyEqual(Maximum,3000.,.05) && FMath::IsNearlyEqual(Inward,3000./1.15,.05)
                && FMath::IsNearlyEqual(Minimum,48.,.05) && FMath::IsNearlyEqual(Centered,Minimum,.05));
            Test.AddInfo(FString::Printf(TEXT("Shuttle zoom | %s | start %.2f m | maximum %.2f m | first inward %.2f m | closest %.2f m | center %.2f m | %d outward notches"),
                bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),StartRange,Maximum,Inward,Minimum,Centered,Notches));
            AimLevelSeaward(*PC,*Walk,-145.);
            Scroll(*PC,EKeys::MouseScrollDown,32);
            FlightZoomStart=Bay.Craft;
            WideOffset=PlayerView(*PC).Location-ShuttleFocus(Bay);
            bTrackedWide=true;
            WideTrackingSamples=0;
            Step=EStep::PreviousRange;
            break;
        }
        case EStep::PreviousRange:
        {
            if (Bay.SurveyLeg==ELeg::Outbound)
            {
                MeasureFraming(*PC,ShuttleFocus(Bay));
                const auto Moving=PlayerView(*PC);
                bTrackedWide &= FMath::IsNearlyEqual(ShuttleRange(Moving,Bay),3000.,.05) && AimedAtCraft(Moving,Bay)
                    && (Moving.Location-ShuttleFocus(Bay)).Equals(WideOffset,.1)
                    && Walk->IsAboardShuttle() && Walk->GetActorLocation().Equals(Bay.SurveySeatPosition(),3.);
                ++WideTrackingSamples;
                break;
            }
            if (Bay.SurveyLeg!=ELeg::Sampling || Bay.BuoyRange<=0.) break;
            Test.TestTrue(TEXT("Maximum zoom tracks the moving shuttle while the passenger stays aboard"),
                bTrackedWide && WideTrackingSamples>0 && FVector::Dist(Bay.Craft,FlightZoomStart)>100.);
            // Recreate the previous cap for a matched view at the survey buoy. Wheel input drives the new distance.
            Walk->FollowRange=1200.;
            PreviousRangeView=PlayerView(*PC);
            ComparisonCraft=Bay.Craft;
            Photo(TEXT("ride-1200m"),EStep::FullRange);
            break;
        }
        case EStep::FullRange:
        {
            CheckOrbitObstacles(*PC,*Walk,Bay);
            Scroll(*PC,EKeys::MouseScrollDown,16);
            const auto Far=PlayerView(*PC);
            const double Previous=ShuttleRange(PreviousRangeView,Bay);
            const double Current=ShuttleRange(Far,Bay);
            Test.TestTrue(TEXT("Measured eye distance is 2.5 times the previous limit at the same pose and lens"),
                Bay.Craft.Equals(ComparisonCraft,.01) && FMath::IsNearlyEqual(Previous,1200.,.05)
                && FMath::IsNearlyEqual(Current,Previous*2.5,.05) && Far.Rotation.Equals(PreviousRangeView.Rotation,.01)
                && Far.FOV==PreviousRangeView.FOV && AimedAtCraft(Far,Bay));
            Test.AddInfo(FString::Printf(TEXT("Shuttle framing | %s | prior %.2f m | new %.2f m | tracked flight %.2f m | %d moving samples | lens %.1f deg"),
                bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Previous,Current,FVector::Dist(Bay.Craft,FlightZoomStart),WideTrackingSamples,Far.FOV));
            CheckOrbitObstacles(*PC,*Walk,Bay);
            Photo(TEXT("ride-3000m"),EStep::RideHome);
            break;
        }
        case EStep::RideHome:
            if (Bay.SurveyLeg!=ELeg::Inbound) break;
            DetachView=PlayerView(*PC);
            ReleaseCraft=Bay.Craft;
            Tap(*PC,EKeys::G);
            Step=EStep::Detached;
            break;
        case EStep::Detached:
        {
            if (FVector::Dist(Bay.Craft,ReleaseCraft)<35.) break;
            const auto Now=PlayerView(*PC);
            if (!Test.TestTrue(TEXT("Detached eye keeps world location, heading and lens while the seated rider moves"),
                Walk->SpectatorLook && Now.Location.Equals(DetachView.Location,.02) && Now.Rotation.Equals(DetachView.Rotation,.01)
                && Now.FOV==DetachView.FOV && Walk->GetActorLocation().Equals(Bay.SurveySeatPosition(),3.))) return true;
            CheckFreeFlight(*PC,*Walk);
            Tap(*PC,EKeys::Home);
            Test.TestTrue(TEXT("Home immediately recovers the flying Peregrine at the saved 3 km distance"),
                !Walk->SpectatorLook && AimedAtCraft(PlayerView(*PC),Bay) && FMath::IsNearlyEqual(ShuttleRange(PlayerView(*PC),Bay),3000.,.05));
            Tap(*PC,EKeys::C);
            AimLevelSeaward(*PC,*Walk,-145.);
            Scroll(*PC,EKeys::MouseScrollUp,24);
            Tap(*PC,EKeys::G);
            Hold(*PC,*Walk,EKeys::Right,.085);
            Photo(TEXT("spectator-free"),EStep::ClickShuttle);
            break;
        }
        case EStep::ClickShuttle:
            if (!ClickAt(*PC,*Walk,ShuttleFocus(Bay))) return true;
            Test.TestTrue(TEXT("Off-center click follows the visible moving Peregrine"),
                !Walk->SpectatorLook && !Walk->ParkedCameraTarget && Walk->SurveyView==EView::Shuttle && AimedAtCraft(PlayerView(*PC),Bay));
            Tap(*PC,EKeys::V);
            Test.TestTrue(TEXT("Returning from orbit in flight restores the moving window seat"),
                Camera(*Walk).Location.Equals(Bay.SurveySeatPosition(),2.) && Walk->IsAboardShuttle());
            Step=EStep::Land;
            break;
        case EStep::Land:
            if (Bay.SurveyTrips!=1) break;
            Tap(*PC,EKeys::F);
            Tap(*PC,EKeys::M); // Keep this observer at the mark for the fixed deck-camera comparison.
            Feet=Walk->GetActorLocation();
            Test.TestTrue(TEXT("Passenger can step onto the actual deck after the orbit ride"),!Walk->IsAboardShuttle()
                && Walk->GetActorEnableCollision() && Bay.OnHangarDeck(Feet));
            Step=EStep::Gallery;
            break;
        case EStep::Gallery:
        {
            CheckTurns(*Walk,*PC,TEXT("Hangar deck"));
            const auto First=Camera(*Walk);
            Hold(*PC,*Walk,EKeys::Left,.45);
            Tap(*PC,EKeys::MouseScrollUp);
            Test.TestTrue(TEXT("The deck observer can turn and zoom from their own eye"),
                FMath::Abs(FMath::FindDeltaAngleDegrees(First.Rotation.Yaw,Camera(*Walk).Rotation.Yaw))>25.
                && Camera(*Walk).FOV<First.FOV);
            Tap(*PC,EKeys::C);
            Tap(*PC,EKeys::V);
            const auto Before=Camera(*Walk);
            CheckTurns(*Walk,*PC,TEXT("Hangar overlook"));
            Mouse(*PC,*Walk,22.,9.);
            Tap(*PC,EKeys::MouseScrollUp);
            Gallery=Camera(*Walk);
            GalleryTurn=FMath::Abs(FMath::FindDeltaAngleDegrees(Before.Rotation.Yaw,Gallery.Rotation.Yaw));
            Test.TestTrue(TEXT("Hangar overlook pans in place and has independent optical zoom"),Walk->SurveyView==EView::Hangar
                && Gallery.Location.Equals(Before.Location,.01) && GalleryTurn>1. && Gallery.FOV<Before.FOV);
            Photo(TEXT("deck-overlook"),EStep::Carrier);
            break;
        }
        case EStep::Carrier:
        {
            Tap(*PC,EKeys::Tab);
            const auto Before=Camera(*Walk);
            CheckTurns(*Walk,*PC,TEXT("Carrier exterior"),true);
            Hold(*PC,*Walk,EKeys::Right,.48);
            Tap(*PC,EKeys::MouseScrollUp);
            Test.TestTrue(TEXT("Whole carrier can orbit and zoom independently"),Walk->IsOutside()
                && !Camera(*Walk).Location.Equals(Before.Location,500.) && Walk->OrbitRadius<55000.);
            Tap(*PC,EKeys::V);
            Test.TestTrue(TEXT("Exterior focus includes the side doors"),Walk->bDockFocus);
            CheckTurns(*Walk,*PC,TEXT("Side doors"),true);
            Tap(*PC,EKeys::V);
            Tap(*PC,EKeys::C);
            Photo(TEXT("carrier"),EStep::Below);
            break;
        }
        case EStep::Below:
        {
            Hold(*PC,*Walk,EKeys::Down,.8);
            const auto Below=PlayerView(*PC);
            Test.TestTrue(TEXT("Observer can look up at the underside of the carrier"),
                Below.Rotation.Vector().Z>.90 && Below.Location.Z<Bay.HullViewCenter().Z);
            Photo(TEXT("carrier-below"),EStep::DepartOnDeck);
            break;
        }
        case EStep::DepartOnDeck:
            Tap(*PC,EKeys::Tab);
            Test.TestTrue(TEXT("Returning from the carrier restores the exact overlook angle and magnification"),
                Walk->SurveyView==EView::Hangar && Camera(*Walk).Rotation.Equals(Gallery.Rotation,.01) && Camera(*Walk).FOV==Gallery.FOV);
            Tap(*PC,EKeys::V);
            Tap(*PC,EKeys::C);
            Hold(*PC,*Walk,EKeys::Right,1.35);
            for (int I=0; I<3; ++I) Tap(*PC,EKeys::MouseScrollDown);
            Step=EStep::Wide;
            break;
        case EStep::Wide:
            if (Bay.SurveyLeg!=ELeg::Sampling || Bay.BuoyRange<=0.) break;
            Settings->SetTimeDilation(.05f);
            Test.AddInfo(FString::Printf(TEXT("Remote follow after departure | %s | chosen %.3f m | eye %.3f m"),
                bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Walk->FollowRange,ShuttleRange(PlayerView(*PC),Bay)));
            Test.TestTrue(TEXT("The departing shuttle brings the external camera out to the chosen survey range"),
                FMath::IsNearlyEqual(Walk->FollowRange,ShuttleRange(PlayerView(*PC),Bay),.05));
            if (Walk->UsesFullShuttleOrbit()) CheckFullVerticalOrbit(*Walk,*PC,Bay);
            else CheckTurns(*Walk,*PC,TEXT("Shuttle orbit"),true,true);
            WideRadius=ShuttleRange(PlayerView(*PC),Bay);
            Test.TestTrue(TEXT("Remote orbit follows Peregrine beyond the carrier while the observer remains on deck"),
                !Walk->IsAboardShuttle() && FVector::Dist2D(Walk->GetActorLocation(),Feet)<4.
                && AimedAtCraft(Camera(*Walk),Bay) && WideRadius>140.);
            Photo(TEXT("follow-wide"),EStep::Close);
            break;
        case EStep::Close:
            for (int I=0; I<5; ++I) Tap(*PC,EKeys::MouseScrollUp);
            CloseRadius=ShuttleRange(PlayerView(*PC),Bay);
            Test.TestTrue(TEXT("Scroll moves the orbit eye closer while keeping the shuttle framed"),
                CloseRadius<WideRadius*.6 && CloseRadius>45. && AimedAtCraft(Camera(*Walk),Bay));
            CheckCraftAttitude(*PC,Bay);
            if (Walk->UsesFullShuttleOrbit())
            {
                FrameSternQuarter(*Walk,*PC,Bay);
                Photo(TEXT("orbit-stern"),EStep::Roof);
            }
            else
            {
                FrameSternQuarter(*Walk,*PC,Bay);
                DriveLook(*PC,*Walk,EKeys::Up,1.5);
                Test.TestTrue(TEXT("The upright comparison stops a 180 degree roof request at 85"),
                    FMath::IsNearlyEqual(PlayerView(*PC).Rotation.Pitch,-85.,.01));
                Photo(TEXT("orbit-limit-roof"),EStep::CompareKeel);
            }
            break;
        case EStep::CompareKeel:
            FrameSternQuarter(*Walk,*PC,Bay);
            DriveLook(*PC,*Walk,EKeys::Down,1.5);
            Test.TestTrue(TEXT("The same downward request stops at the upright comparison's keel limit"),
                FMath::IsNearlyEqual(PlayerView(*PC).Rotation.Pitch,85.,.01));
            Photo(TEXT("orbit-limit-keel"),EStep::FinishComparison);
            break;
        case EStep::FinishComparison:
            FrameSternQuarter(*Walk,*PC,Bay);
            Settings->SetTimeDilation(3.);
            WatchTurn(*PC,Bay);
            break;
        case EStep::Roof:
            DriveLook(*PC,*Walk,EKeys::Up,.75);
            Test.TestTrue(TEXT("Camera looks straight down from above the roof"),PlayerView(*PC).Rotation.Vector().Z<-.9999);
            Photo(TEXT("orbit-roof"),EStep::Invert);
            break;
        case EStep::Invert:
            DriveLook(*PC,*Walk,EKeys::Up,.75);
            Test.TestTrue(TEXT("The far side stays inverted under continued vertical input"),
                PlayerView(*PC).Rotation.Quaternion().GetUpVector().Z<-.9999);
            Photo(TEXT("orbit-inverted"),EStep::Keel);
            break;
        case EStep::Keel:
            DriveLook(*PC,*Walk,EKeys::Up,.75);
            Test.TestTrue(TEXT("Camera looks straight up from beneath the keel"),PlayerView(*PC).Rotation.Vector().Z>.9999);
            Photo(TEXT("orbit-keel"),EStep::FinishLoop);
            break;
        case EStep::FinishLoop:
            DriveLook(*PC,*Walk,EKeys::Up,.75);
            Test.TestTrue(TEXT("Completing the loop brings the camera upright again"),
                PlayerView(*PC).Rotation.Quaternion().GetUpVector().Z>.9999);
            DriveLook(*PC,*Walk,EKeys::Up,1.125);
            Test.TestTrue(TEXT("The hands-off buoy turn starts beyond the pole"),
                PlayerView(*PC).Rotation.Quaternion().GetUpVector().Z<-.7);
            Settings->SetTimeDilation(3.);
            WatchTurn(*PC,Bay);
            break;
        case EStep::TurnComplete:
        {
            MeasureFraming(*PC,ShuttleFocus(Bay));
            const auto Now=PlayerView(*PC);
            const FVector Offset=Now.Location-ShuttleFocus(Bay);
            WorstTurnAngle=FMath::Max(WorstTurnAngle,FMath::RadiansToDegrees(
                BeforeTurn.Rotation.Quaternion().AngularDistance(Now.Rotation.Quaternion())));
            WorstTurnOffset=FMath::Max(WorstTurnOffset,FVector::Dist(Offset,BeforeTurnOffset));
            WorstTurnRange=FMath::Max(WorstTurnRange,FMath::Abs(Offset.Size()-BeforeTurnOffset.Size())/100.);
            const double HullTurn=FMath::Abs(FMath::FindDeltaAngleDegrees(BeforeTurnYaw,Bay.CraftYaw));
            bSawMidTurn |= HullTurn>45. && HullTurn<135.;
            ++TurnSamples;
            if (Bay.SurveyLeg!=ELeg::Inbound) break;
            Test.TestTrue(TEXT("A real buoy turnaround holds the player's world offset, angle, and zoom in every sampled frame"),
                bSawMidTurn && HullTurn>179. && WorstTurnAngle<.01 && WorstTurnOffset<.1 && WorstTurnRange<.001
                && Now.FOV==BeforeTurn.FOV && AimedAtCraft(Now,Bay));
            Test.AddInfo(FString::Printf(TEXT("Follow turnaround | %s | ship %.3f deg | camera %.6f deg | offset %.4f cm | range %.6f m | selected %.2f m | %d samples"),
                bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),HullTurn,WorstTurnAngle,WorstTurnOffset,WorstTurnRange,
                Walk->FollowRange,TurnSamples));
            Photo(TEXT("follow-turned"),EStep::Return);
            break;
        }
        case EStep::Return:
            if (Bay.SurveyLeg==ELeg::Inbound) bSawInbound|=AimedAtCraft(Camera(*Walk),Bay);
            if (Bay.SurveyTrips!=2) break;
            Test.TestTrue(TEXT("Orbit stayed with the returning shuttle while the deck observer remained behind"),
                bSawInbound && !Walk->IsAboardShuttle() && FVector::Dist2D(Feet,Walk->GetActorLocation())<4.);
            Tap(*PC,EKeys::V);
            Test.TestTrue(TEXT("Leaving remote orbit restores the observer's original deck position"),
                Walk->SurveyView==EView::Personal && FVector::Dist2D(Camera(*Walk).Location,Feet)<4.);
            Test.AddInfo(FString::Printf(TEXT("Camera proof | %s | seat turn %.1f deg | overlook pan %.1f deg | indoor camera %.1f m | outdoor orbit %.1f to %.1f m | 2 parked trips | deck displacement %.2f cm"),
                bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),SeatTurn,GalleryTurn,Clearance,WideRadius,CloseRadius,
                FVector::Dist2D(Feet,Walk->GetActorLocation())));
            Photo(TEXT("back-on-deck"),EStep::Room);
            break;
        case EStep::Room:
        {
            // Place this fixture at each carrier's existing crew station. The separate walking test covers the route.
            if (bDelta) Walk->StartAtBridgeWindow();
            else Walk->SetActorLocation(FVector(0,-1800,94),false,nullptr,ETeleportType::TeleportPhysics);
            const auto Inside=Camera(*Walk);
            CheckTurns(*Walk,*PC,TEXT("Crew station"));
            const bool AtStation=bDelta ? Walk->IsWatchingBridge() : Walk->LocationName()==TEXT("Lift lobby");
            Test.TestTrue(TEXT("Crew station lies outside the hangar floor"),AtStation && !Bay.OnHangarDeck(Walk->GetActorLocation()));
            Tap(*PC,EKeys::V);
            Test.TestTrue(TEXT("Crew can follow the shuttle directly from their ship station"),
                Walk->SurveyView==EView::Shuttle && AimedAtCraft(Camera(*Walk),Bay) && !Walk->IsAboardShuttle());
            Tap(*PC,EKeys::Tab);
            Test.TestTrue(TEXT("Tab frames the real carrier when viewing from a crew station"),Walk->IsOutside() && !Walk->IsDroneView());
            Tap(*PC,EKeys::Tab);
            Tap(*PC,EKeys::V);
            Test.TestTrue(TEXT("Camera restores the crew station's exact eye and heading"),
                Camera(*Walk).Location.Equals(Inside.Location,1.) && Camera(*Walk).Rotation.Equals(Inside.Rotation,.05));
            Test.AddInfo(bDelta?TEXT("Camera station | Delta Tree command bridge"):TEXT("Camera station | Glacier Tongue lift lobby"));
            Photo(TEXT("crew-station"),EStep::FreeCarrier);
            break;
        }
        case EStep::FreeCarrier:
            Tap(*PC,EKeys::G);
            Tap(*PC,EKeys::Tab);
            Test.TestTrue(TEXT("Tab attaches straight to the carrier from detached flight at a crew station"),
                !Walk->SpectatorLook && Walk->IsOutside());
            Tap(*PC,EKeys::C);
            Scroll(*PC,EKeys::MouseScrollDown,32);
            Test.TestTrue(TEXT("Whole carrier orbit also measures 3 km"),
                FMath::IsNearlyEqual(FVector::Dist(PlayerView(*PC).Location,Bay.HullViewCenter())/100.,3000.,.05));
            Tap(*PC,EKeys::G);
            Hold(*PC,*Walk,EKeys::Left,.06);
            AfterFrame=GFrameCounter+3;
            Step=EStep::ClickCarrier;
            break;
        case EStep::ClickCarrier:
            if (!ClickCarrierHull(*PC,*Walk)) return true;
            if (!Test.TestTrue(TEXT("Clicking the visible carrier attaches to its exterior"),!Walk->SpectatorLook && Walk->IsOutside())) return true;
            Berth=0;
            Step=EStep::FreeBerth;
            break;
        case EStep::FreeBerth:
        {
            Tap(*PC,EKeys::G);
            const FVector Focus=ShuttleFocus(Bay,Bay.StoredShips[Berth]);
            // Stage each named berth from the clear aisle, then select through the normal viewport.
            Walk->SpectatorEye=Focus+FVector(0,3100,870);
            Walk->SpectatorRotation=(Focus-Walk->SpectatorEye).Rotation();
            Walk->SpectatorRotation.Yaw+=10.;
            AfterFrame=GFrameCounter+3;
            Step=EStep::ClickBerth;
            break;
        }
        case EStep::ClickBerth:
        {
            auto* Target=Bay.StoredShips[Berth].Get();
            const FVector Focus=ShuttleFocus(Bay,Target);
            if (!ClickAt(*PC,*Walk,Focus) || !Test.TestTrue(TEXT("Click attaches to the named parked ship without moving the observer"),
                !Walk->SpectatorLook && Walk->ParkedCameraTarget==Target && !Walk->IsOutside() && !Walk->IsAboardShuttle()
                && Walk->LocationName().Contains(Bay.SurveyShipName(Target)) && Walk->BoardingHint().Contains(TEXT("Parked")))) return true;
            Test.TestTrue(TEXT("The hull or deck blocks selection of a stored ship through the floor"),
                Bay.PickSurveyShip(Focus-FVector(0,0,22000.),FVector::UpVector)!=Target);
            if (Berth==0)
            {
                Hold(*PC,*Walk,EKeys::Up,2.);
                const auto Tilted=PlayerView(*PC);
                const bool AtLimit=FMath::IsNearlyEqual(Tilted.Rotation.Pitch,-85.,.01);
                const FVector Next=Focus-FRotator(Tilted.Rotation.Pitch-1.,Tilted.Rotation.Yaw,0.).Vector()*FVector::Dist(Tilted.Location,Focus);
                Test.TestTrue(TEXT("Stored craft keep the upright orbit"),!Walk->UsesFullShuttleOrbit()
                    && FMath::Abs(Tilted.Rotation.Pitch)<=85.01
                    && (AtLimit || (Walk->LastOutsideEye.IsSet() && Bay.OrbitTravel(Tilted.Location,Next,Focus)<1.)));
                Tap(*PC,EKeys::C);
            }
            const auto Orbit=PlayerView(*PC);
            MeasureFraming(*PC,Focus);
            Tap(*PC,EKeys::G);
            Hold(*PC,*Walk,EKeys::W,.25);
            Tap(*PC,EKeys::G);
            Test.TestTrue(TEXT("G restores the same parked ship, angle and distance"),
                Walk->ParkedCameraTarget==Target && PlayerView(*PC).Location.Equals(Orbit.Location,1.) && PlayerView(*PC).Rotation.Equals(Orbit.Rotation,.02));
            if (++Berth<Bay.StoredShips.Num()) { Step=EStep::FreeBerth; break; }
            Test.TestTrue(TEXT("Selected rendered fuselage stays within half a pixel of screen center"),FramingSamples>10 && WorstScreenError<.5);
            Test.AddInfo(FString::Printf(TEXT("Fuselage projection | %s | %d samples | maximum %.5f px"),
                bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),FramingSamples,WorstScreenError));
            Test.AddInfo(FString::Printf(TEXT("Spectator picks | %s | moving Peregrine | actual carrier hull | %d parked craft | empty sky | Home and G"),bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Berth));
            Photo(TEXT("spectator-berth"),EStep::Next);
            break;
        }
        case EStep::Next:
            if (bSwitchedCarrier) return true;
            Tap(*PC,EKeys::G);
            Tap(*PC,EKeys::N);
            Test.TestTrue(TEXT("Switching carriers clears spectator input and the old follow target"),!Walk->SpectatorLook && !Walk->ParkedCameraTarget);
            bDelta=!bDelta;
            bSwitchedCarrier=true;
            bSawInbound=false;
            Deadline=FPlatformTime::Seconds()+145.;
            Step=EStep::Start;
            break;
        }
        return false;
    }
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FAquilaSurveyCameraTest,"Aquila.Boarding.SurveyCameras",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
void FAquilaSurveyCameraTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    const auto* Args=FCommandLine::Get();
    FString Frames,Mode,Save;
    if (FParse::Param(Args,TEXT("AquilaReviewCameraInput")) && FParse::Param(Args,TEXT("AquilaHangar"))
        && !FParse::Param(Args,TEXT("AquilaManualHangar")) && FParse::Value(Args,TEXT("AquilaMode="),Mode)
        && Mode==TEXT("Boarding") && FParse::Value(Args,TEXT("AquilaSaveDir="),Save)
        && FParse::Value(Args,TEXT("AquilaReviewFrames="),Frames))
    {
        Names.Add(FParse::Param(Args,TEXT("AquilaFullVerticalOrbit")) ? TEXT("FullVerticalOrbit") : TEXT("BothCarriers"));
        Commands.Add(Frames);
    }
}
bool FAquilaSurveyCameraTest::RunTest(const FString& Frames)
{
    IFileManager::Get().MakeDirectory(*Frames,true);
    ADD_LATENT_AUTOMATION_COMMAND(FSurveyCameraPlaytest(*this,Frames));
    return true;
}
#endif
