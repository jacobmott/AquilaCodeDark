#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaBoarding.h"
#include "AquilaBoardingBay.h"
#include "SAquilaMouseLook.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "Input/HittestGrid.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

class FSurveyCameraPlaytest : public IAutomationLatentCommand
{
    using EView=AAquilaBoardingWalker::ESurveyView;
    using ELeg=AAquilaBoardingBay::ESurveyLeg;
    enum class EStep { Start, Side, Aft, PastAft, Clearance, RideOut, FlightZoom, PreviousRange, FullRange, RideHome,
        Detached, ClickShuttle, Land, Gallery, Carrier, Below, DepartOnDeck, Wide, Close, Return, Room,
        FreeCarrier, ClickCarrier, FreeBerth, ClickBerth, Next };
    FAutomationTestBase& Test;
    FString Frames,Pending;
    EStep Step=EStep::Start;
    bool bDelta=true,bRequested=false,bSawInbound=false;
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
    FVector2D Mouse(APlayerController& PC,AAquilaBoardingWalker& Walk,double X,double Y)
    {
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,X));
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY,IE_Axis,Y));
        PC.PlayerTick(1.f/60);
        float DX=0,DY=0;
        PC.GetInputMouseDelta(DX,DY);
        Test.TestTrue(TEXT("Viewport processed the requested relative mouse axes"),
            (X==0. || FMath::Abs(DX)>.1) && (Y==0. || FMath::Abs(DY)>.1));
        Walk.Tick(1.f/60);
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
    static FVector ShuttleFocus(const AAquilaBoardingBay& Bay)
    {
        return (Bay.Craft+FVector(0,0,8.))*100.;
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
        Walk.SpectatorRotation=FRotator(80.,0.,0.);
        PlayerView(PC);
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

    void CheckTurns(AAquilaBoardingWalker& Walk,APlayerController& PC,const TCHAR* Name,bool Orbit=false,bool Follow=false)
    {
        // Sample the actual player camera between world ticks to keep the ship in one pose.
        const auto Start=PlayerView(PC);
        const FKey Up=Orbit?EKeys::Down:EKeys::Up;
        const FKey Down=Orbit?EKeys::Up:EKeys::Down;
        auto Drive=[&](const FKey& Button,double Seconds)
        {
            Key(PC,Button,true);
            Walk.ReadSurveyTurn(PC,Seconds,0.,0.);
            Key(PC,Button,false);
        };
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
        Deadline(FPlatformTime::Seconds()+145.) {}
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
            if (!Test.TestTrue(TEXT("Camera keys use the packaged survey input path"),Walk->HasSurveyFlight() && Walk->bReviewCameraInput
                && Walk->IsDeltaTree()==bDelta && Walk->UsesReviewedExterior())) return true;
            if (!Settings.IsValid())
            {
                Settings=Walk->GetWorld()->GetWorldSettings();
                OldSpeed=Settings->TimeDilation;
                Settings->SetTimeDilation(3.);
            }
            Tap(*PC,EKeys::R);
            Forward=Camera(*Walk);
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
            Tap(*PC,EKeys::C);
            const auto Reset=Camera(*Walk);
            Test.TestTrue(TEXT("Center restores forward framing without restarting the sortie"),Reset.Rotation.Equals(Forward.Rotation,.05)
                && Reset.FOV==Forward.FOV && Bay.SurveyClock>0.);
            Tap(*PC,EKeys::V);
            Hold(*PC,*Walk,EKeys::Up,.52);
            Scroll(*PC,EKeys::MouseScrollDown,32);
            const auto Now=Camera(*Walk);
            const FVector Pivot=(Bay.Craft+FVector(0,0,17.5))*100.;
            FHitResult Obstacle;
            const bool Blocked=Bay.GetWorld()->SweepSingleByChannel(Obstacle,Pivot,Now.Location,FQuat::Identity,ECC_Visibility,
                FCollisionShape::MakeSphere(45.),Bay.FlightQuery());
            Clearance=FVector::Dist(Pivot,Now.Location)/100.;
            Test.TestTrue(TEXT("Ceiling limits the orbit and the entire camera path clears solid geometry"),
                Walk->FollowRange==3000. && Clearance>3. && Clearance<Walk->FollowRange*.5
                && Now.Location.Z<3200. && !Blocked && AimedAtCraft(Now,Bay));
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
            Hold(*PC,*Walk,EKeys::Right,1.30);
            Test.TestTrue(TEXT("Seated spectator orbits the flying shuttle while the body stays aboard"),Walk->IsAboardShuttle()
                && Walk->SurveyView==EView::Shuttle && Walk->GetActorLocation().Equals(Bay.SurveySeatPosition(),3.)
                && AimedAtCraft(Camera(*Walk),Bay));
            Photo(TEXT("ride-orbit"),EStep::FlightZoom);
            break;
        case EStep::FlightZoom:
        {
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
            Tap(*PC,EKeys::C);
            const double Centered=ShuttleRange(PlayerView(*PC),Bay);
            Test.TestTrue(TEXT("Passenger wheel reaches and holds 3000 m, reverses immediately, and centers at 100 m"),
                Increasing && FMath::IsNearlyEqual(StartRange,100.,.05) && FMath::IsNearlyEqual(LastRange,3000.,.05)
                && FMath::IsNearlyEqual(Maximum,3000.,.05) && FMath::IsNearlyEqual(Inward,3000./1.15,.05)
                && FMath::IsNearlyEqual(Minimum,48.,.05) && FMath::IsNearlyEqual(Centered,100.,.05));
            Test.AddInfo(FString::Printf(TEXT("Shuttle zoom | %s | start %.2f m | maximum %.2f m | first inward %.2f m | closest %.2f m | center %.2f m | %d outward notches"),
                bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),StartRange,Maximum,Inward,Minimum,Centered,Notches));
            Hold(*PC,*Walk,EKeys::Right,1.30);
            Scroll(*PC,EKeys::MouseScrollDown,32);
            FlightZoomStart=Bay.Craft;
            bTrackedWide=true;
            WideTrackingSamples=0;
            Step=EStep::PreviousRange;
            break;
        }
        case EStep::PreviousRange:
        {
            if (Bay.SurveyLeg==ELeg::Outbound)
            {
                const auto Moving=PlayerView(*PC);
                bTrackedWide &= FMath::IsNearlyEqual(ShuttleRange(Moving,Bay),3000.,.05) && AimedAtCraft(Moving,Bay)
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
            CheckTurns(*Walk,*PC,TEXT("Shuttle orbit"),true,true);
            WideRadius=FVector::Distance(Camera(*Walk).Location,(Bay.Craft+FVector(0,0,17.5))*100.)/100.;
            Test.TestTrue(TEXT("Remote orbit follows Peregrine beyond the carrier while the observer remains on deck"),
                !Walk->IsAboardShuttle() && FVector::Dist2D(Walk->GetActorLocation(),Feet)<4.
                && AimedAtCraft(Camera(*Walk),Bay) && WideRadius>140.);
            Photo(TEXT("follow-wide"),EStep::Close);
            break;
        case EStep::Close:
            for (int I=0; I<5; ++I) Tap(*PC,EKeys::MouseScrollUp);
            CloseRadius=FVector::Distance(Camera(*Walk).Location,(Bay.Craft+FVector(0,0,17.5))*100.)/100.;
            Test.TestTrue(TEXT("Scroll moves the orbit eye closer while keeping the shuttle framed"),
                CloseRadius<WideRadius*.6 && CloseRadius>45. && AimedAtCraft(Camera(*Walk),Bay));
            Photo(TEXT("follow-close"),EStep::Return);
            break;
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
            const FVector Focus=Bay.StoredShips[Berth]->GetComponentTransform().TransformPosition(FVector(0,6500,840));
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
            const FVector Focus=Target->GetComponentTransform().TransformPosition(FVector(0,6500,840));
            if (!ClickAt(*PC,*Walk,Focus) || !Test.TestTrue(TEXT("Click attaches to the named parked ship without moving the observer"),
                !Walk->SpectatorLook && Walk->ParkedCameraTarget==Target && !Walk->IsOutside() && !Walk->IsAboardShuttle()
                && Walk->LocationName().Contains(Bay.SurveyShipName(Target)) && Walk->BoardingHint().Contains(TEXT("Parked")))) return true;
            Test.TestTrue(TEXT("The hull or deck blocks selection of a stored ship through the floor"),
                Bay.PickSurveyShip(Focus-FVector(0,0,22000.),FVector::UpVector)!=Target);
            const auto Orbit=PlayerView(*PC);
            Tap(*PC,EKeys::G);
            Hold(*PC,*Walk,EKeys::W,.25);
            Tap(*PC,EKeys::G);
            Test.TestTrue(TEXT("G restores the same parked ship, angle and distance"),
                Walk->ParkedCameraTarget==Target && PlayerView(*PC).Location.Equals(Orbit.Location,1.) && PlayerView(*PC).Rotation.Equals(Orbit.Rotation,.02));
            if (++Berth<Bay.StoredShips.Num()) { Step=EStep::FreeBerth; break; }
            Test.AddInfo(FString::Printf(TEXT("Spectator picks | %s | moving Peregrine | actual carrier hull | %d parked craft | empty sky | Home and G"),bDelta?TEXT("Delta Tree"):TEXT("Glacier Tongue"),Berth));
            Photo(TEXT("spectator-berth"),EStep::Next);
            break;
        }
        case EStep::Next:
            if (!bDelta) return true;
            Tap(*PC,EKeys::G);
            Tap(*PC,EKeys::N);
            Test.TestTrue(TEXT("Switching carriers clears spectator input and the old follow target"),!Walk->SpectatorLook && !Walk->ParkedCameraTarget);
            bDelta=bSawInbound=false;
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
    { Names.Add(TEXT("BothCarriers")); Commands.Add(Frames); }
}
bool FAquilaSurveyCameraTest::RunTest(const FString& Frames)
{
    IFileManager::Get().MakeDirectory(*Frames,true);
    ADD_LATENT_AUTOMATION_COMMAND(FSurveyCameraPlaytest(*this,Frames));
    return true;
}
#endif
