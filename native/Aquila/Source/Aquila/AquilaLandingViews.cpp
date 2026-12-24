#include "AquilaAtlas.h"
#include "AquilaTune.h"
#include "AquilaGameMode.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"
#include "AquilaWood.h"
#include "GameFramework/PlayerController.h"

void AAquilaAtlas::ToggleSurface()
{
    if (Plane!=Raid || !Yard.bActive || !Yard.Battle.Landing.Tick) return;
    ResetInspection();
    SurveyRay=FVector::ZeroVector;
    Focus=INDEX_NONE;
    bTurning=false;
    bGround=!bGround;
    if (Stage) Stage->SetActorHiddenInGame(bGround);
    if (!bGround)
    {
        Eye=OrbitEye;
        Look=OrbitLook;
        return;
    }
    OrbitEye=Eye;
    OrbitLook=Look;
    Watched=0;
    ForestSide=0;
    if (Yard.Battle.Landing.Fleet())
    {
        SetLens(EGroundLens::Lander);
        return;
    }
    const int32 T=Yard.Battle.Landing.PickupTick();
    SetLens(T<245 || (T>=890 && T<FAquilaLanding::End) ? EGroundLens::Lander : EGroundLens::Field);
}

bool AAquilaAtlas::FollowForester(bool Larger)
{
    auto& Battle=Yard.Battle;
    if (!bGround || bVisiting || !Yard.bActive || bPortFault || Battle.Landing.Tick>=Battle.Landing.FinishTick()) return false;
    if (!Battle.bLogging)
    {
        if (!(Larger ? Battle.StartConvoy() : Battle.StartLogging())) return false;
        SaveRun();
        if (bPortFault) return false;
    }
    SetLens(GroundLens==EGroundLens::Miner ? EGroundLens::Cutter : EGroundLens::Miner);
    return true;
}

bool AAquilaAtlas::FollowFleet()
{
    auto& Battle=Yard.Battle;
    if (Plane!=Raid || !bGround || bVisiting || !Yard.bActive || bPortFault || Mode->bCargoFault) return false;
    if (!Battle.Landing.Fleet())
    {
        if (!Battle.StartFleet()) return false;
        SaveRun();
        if (bPortFault) return false;
        ForestSide=0;
        SetLens(EGroundLens::Lander);
        return true;
    }
    // The camera is local. It never changes the ship addressed by J or N.
    if (Battle.Landing.Tick>=Battle.Landing.FinishTick()) return false;
    if (GroundLens==EGroundLens::Miner || GroundLens==EGroundLens::Cutter) ForestSide^=1;
    else ForestSide=Battle.Landing.LiftRecovered(0) || Battle.Landing.bTransportLost ? 1 : 0;
    SetLens(EGroundLens::Miner);
    return true;
}

bool AAquilaAtlas::GuardCover()
{
    if (Plane!=Raid || !bGround || bVisiting || !Yard.bActive || bPortFault || Mode->bCargoFault) return false;
    auto& Battle=Yard.Battle;
    const auto& L=Battle.Landing;
    if (L.CoverTick)
    {
        // A second order inspects the wall. Never replace broken logs mid-fight.
        if (L.Tick>=L.FinishTick() || (L.bTransportLost && !L.Fleet())) return false;
        Watched=GroundLens==EGroundLens::Cover && Watched==1 ? 0 : 1;
        SetLens(EGroundLens::Cover);
        return true;
    }
    if (!Battle.CanDeployCover()) return false;
    auto& Hold=Mode->Cargo;
    if (!Hold.HasCover())
    {
        if (Hold.Timber<Hold.CoverCost) return false;
        // Commit the reusable kit first. If saving this sortie fails, the
        // next visit still owns the kit and cannot be charged a second time.
        if (!Hold.BuildCover()) { Mode->bCargoFault=true; return false; }
    }
    if (!Battle.DeployCover()) return false;
    SaveRun();
    return !bPortFault;
}

bool AAquilaAtlas::RecallDropship(int32 Side)
{
    if (Plane!=Raid || bVisiting || !Yard.bActive || bPortFault || !Yard.Battle.RecallConvoy(Side)) return false;
    SaveRun();
    // Addressing one crew must never steal the other crew's camera.
    // The current lens will follow its own ship if that ship departs.
    if (bGround && !bPortFault && !Yard.Battle.Landing.Fleet()) SetLens(EGroundLens::Lander);
    return !bPortFault;
}

void AAquilaAtlas::SetLens(EGroundLens Lens)
{
    GroundLens=Lens;
    Pan=ChaseTilt=0.;
    Arm=11.;
    bTurning=false;
    UpdateLens();
}

void AAquilaAtlas::FlySurface(FVector Motion,double Yaw,double Pitch,double Wheel)
{
    if (!Motion.IsNearlyZero()) GroundLens=EGroundLens::Free;
    if (GroundLens==EGroundLens::Chase && Motion.IsNearlyZero())
    {
        Pan=FRotator::NormalizeAxis(Pan+Yaw);
        ChaseTilt=FMath::Clamp(ChaseTilt+Pitch,-56.,12.);
        Arm=FMath::Clamp(Arm-Wheel*1.6,5.,30.);
        return;
    }
    if (GroundLens!=EGroundLens::Free && (Wheel || Yaw || Pitch)) GroundLens=EGroundLens::Free;
    if (GroundLens!=EGroundLens::Free) return;
    Look.Pitch=FMath::Clamp(Look.Pitch+Pitch,-89.,89.);
    Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Yaw);
    Eye+=Look.RotateVector({Motion.X+Wheel*2.,Motion.Y,0.})+FVector(0.,0.,Motion.Z);
    if (BelowWater())
    {
        const FVector Origin(69.,-195.,Eye.Z);
        Eye=Origin+(Eye-Origin).GetClampedToMaxSize(26.);
        Eye.Z=FMath::Clamp(Eye.Z,-30.,-1.1);
        return;
    }
    Eye.X=FMath::Clamp(Eye.X,-200.,235.);
    Eye.Y=FMath::Clamp(Eye.Y,bVisiting ? -229. : -186.,186.);
    Eye.Z=FMath::Clamp(Eye.Z,1.1,224.);
}

void AAquilaAtlas::GroundInput(APlayerController& PC,float Seconds)
{
    const auto Press=[&](FKey Key){ return PC.WasInputKeyJustPressed(Key); };
    if (bVisiting)
    {
        if (Press(EKeys::Escape) || Press(EKeys::G)) { LiftOff(); return; }
        if (LiftTime>=0. || ShoreTime<8.) return;
        if (Press(EKeys::R)) { RideFerry(); return; }
        if (Press(EKeys::Six)) { ToggleObservatory(); return; }
        if (DiveAt>=0. && !BelowWater()) return;
        if (Passage==EPassage::Outbound || Passage==EPassage::Returning) return;
        if (Press(EKeys::B)) { SignalFerry(); return; }
        const FKey Views[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
        for (int32 I=0;I<UE_ARRAY_COUNT(Views);++I)
            if (Press(Views[I]))
            {
                if (Passage==EPassage::Exploring) VisitLookout(I+1);
                else if (I<4) ShoreView=static_cast<EShoreView>(I+1);
                bTurning=false;
                return;
            }
        if (Press(EKeys::F)) ShoreView=EShoreView::Free;
        PanSurface(PC,Seconds);
        return;
    }
    if (Press(EKeys::Escape) || Press(EKeys::G)) { ToggleSurface(); return; }
    if (Press(EKeys::X)) { ToggleSurface(); Choose(Extract); return; }
    if (Press(EKeys::Y)) { GuardCover(); return; }
    if (Press(EKeys::U)) { FollowFleet(); return; }
    if (Press(EKeys::M)) { FollowMiner(); return; }
    if (Press(EKeys::L)) { FollowForester(); return; }
    if (ReadRecallInput(PC)) return;
    if (Press(EKeys::J))
    {
        if (!Yard.Battle.bLogging) FollowForester(true);
        return;
    }
    if (Press(EKeys::N))
    {
        SendMinerBack();
        return;
    }
    auto& Battle=Yard.Battle;
    auto& L=Battle.Landing;
    if (L.bWalkers && (Press(EKeys::Seven) || Press(EKeys::Eight)))
    {
        Watched=Press(EKeys::Seven) ? 2 : 3;
        SetLens(EGroundLens::Chase);
        return;
    }
    if (L.bWalkers && !Battle.bLost && !Battle.bExtracted && Battle.EscapeLeft<=0.f && (GroundLens==EGroundLens::Chase || GroundLens==EGroundLens::Sensor))
    {
        const FKey Actions[]={EKeys::T,EKeys::Z,EKeys::C,EKeys::V,EKeys::R,EKeys::B,EKeys::K};
        for (int32 I=0;I<UE_ARRAY_COUNT(Actions);++I)
            if (Press(Actions[I]))
            {
                if (L.Command(Watched,EAquilaWalkerOrder(I))) SaveRun();
                return;
            }
    }
    if (Press(EKeys::Tab))
    {
        ++Watched;
        if (GroundLens!=EGroundLens::Sensor) SetLens(EGroundLens::Chase);
        return;
    }
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::F};
    for (int32 I=0;I<UE_ARRAY_COUNT(Keys);++I)
        if (Press(Keys[I])) { SetLens(static_cast<EGroundLens>(I)); return; }
    PanSurface(PC,Seconds);
}

void AAquilaAtlas::PanSurface(APlayerController& PC,float Seconds)
{
    const auto Press=[&](FKey Key){ return PC.WasInputKeyJustPressed(Key); };
    auto Axis=[&](FKey A,FKey B){ return int32(PC.IsInputKeyDown(A))-int32(PC.IsInputKeyDown(B)); };
    const FVector Delta(Axis(EKeys::W,EKeys::S),Axis(EKeys::D,EKeys::A),Axis(EKeys::E,EKeys::Q));
    const double Step=FMath::Min(.1f,Seconds)*(PC.IsInputKeyDown(EKeys::LeftShift) ? 68. : 16.);
    float X=0.f,Y=0.f;
    const bool Drag=PC.IsInputKeyDown(EKeys::RightMouseButton) && PC.GetMousePosition(X,Y);
    const FVector2D Mouse(X,Y);
    const FVector2D Turn=Drag && bTurning ? (Mouse-LastMouse)*(.21*AquilaTune::Scale(AquilaTune::GroundLook)) : FVector2D::ZeroVector;
    if (bVisiting && (!Delta.IsNearlyZero() || !Turn.IsNearlyZero() ||
        Press(EKeys::MouseScrollUp) || Press(EKeys::MouseScrollDown))) ShoreView=EShoreView::Free;
    FlySurface(Delta.GetClampedToMaxSize(1.)*Step,Turn.X,-Turn.Y,
        int32(Press(EKeys::MouseScrollUp))-int32(Press(EKeys::MouseScrollDown)));
    bTurning=Drag;
    LastMouse=Mouse;
}

void AAquilaAtlas::UpdateLens()
{
    if (!bGround || GroundLens==EGroundLens::Free) return;
    const auto& L=Yard.Battle.Landing;
    const auto AimFrom=[&](FVector At,FVector Target)
    {
        Eye=At;
        Look=(Target-At).Rotation();
    };
    // Use the lift clock so an early recall and a full hold frame alike.
    const auto LookAhead=[](double T)
    {
        const double Lead=AquilaInspection::ReducedMotion() ? 0. : FMath::SmoothStep(1060.,1130.,T);
        return FVector(7.,0.,2.5)*(Lead*AquilaTune::Scale(AquilaTune::GroundLift));
    };
    const auto LanderCamera=[&]()
    {
        if (L.Fleet())
        {
            // Look back from the road across both aprons. Let a climbing
            // ship leave the frame while the camera stays with the crew.
            const double Approach=1.-FMath::SmoothStep(16.,195.,double(L.Tick));
            const FVector Inbound=(L.Ship(0)-FVector(-48.,0.,0.))*Approach;
            AimFrom(FVector(14.,-8.,32.)+Inbound,FVector(-39.,-24.,3.)+Inbound);
            return;
        }
        if (L.bTransportLost)
        {
            AimFrom({-16.,30.,21.},{-47.,-4.*(L.Harvesters-1),6.});
            return;
        }
        const FVector Craft=L.Ship();
        const double Side=FMath::SmoothStep(100.,225.,double(L.Tick));
        if (L.TimberLoads)
        {
            // Frame the shoreline behind the ship, looking down the logging track.
            const double Lift=FMath::SmoothStep(1050.,1190.,double(L.PickupTick()));
            const FVector Boom=FMath::Lerp(FVector(-25.,61.,38.),FVector(27.,39.,19.),Side);
            // Widen the high view for larger headlands. Keep the original
            // ramp view and the entire first danger level unchanged.
            const double Span=Yard.Battle.bForestSurvey ? FMath::Sqrt(AquilaWood::Area(Yard.Battle.World.Danger))-1. : 0.;
            const double Arrival=1.-FMath::SmoothStep(16.,210.,double(L.Tick));
            const FVector Above=FVector(-54.,58.,108.)*Arrival+FVector(42.,68.,87.)*Lift;
            const FVector Inland=FVector(-33.,-70.,-17.)*Arrival+FVector(-27.,-65.,-20.)*Lift;
            AimFrom(Craft+Boom+FVector(0.,20.,17.)*Lift+Above*Span,
                Craft+FVector(19.-12.*Side,-28.+20.*Side,2.)+FVector(-19.,-28.,-20.)*Lift+Inland*Span+
                LookAhead(L.PickupTick()));
            return;
        }
        if (Yard.Battle.bDrilling || Yard.Battle.bLogging)
        {
            // Swing over the coastal battery. The old view from the negative
            // Y side now passes through the ridge as the lander drops.
            const FVector Boom=FMath::Lerp(FVector(-39.,35.,24.),FVector(28.,39.,20.),Side);
            const double Cargo=L.DefendedMine() ? 0. : FMath::SmoothStep(860.,952.,double(L.PickupTick()))*
                (1.-FMath::SmoothStep(969.,1046.,double(L.PickupTick())));
            AimFrom(Craft+Boom,Craft+FVector(9.*Side+16.*Cargo,-8.,4.)+LookAhead(L.PickupTick()));
            return;
        }
        const FVector Offset=FMath::Lerp(FVector(-25.,-19.,12.),FVector(22.,-21.,7.5),Side);
        const double Forward=FMath::SmoothStep(186.,255.,double(L.Tick))*8.;
        const double Cargo=FMath::SmoothStep(846.,892.,double(L.Tick))*(1.-FMath::SmoothStep(901.,1007.,double(L.Tick)));
        const double Scale=L.bWalkers ? 1.80 : 1.;
        AimFrom(Craft+Offset*Scale+FVector(9.,-2.,2.)*Cargo,
            Craft+FVector(Forward*Scale+29.*Cargo,-14.*Cargo,2.*Scale));
    };
    switch (GroundLens)
    {
        case EGroundLens::Lander: LanderCamera(); return;
        case EGroundLens::Miner:
        case EGroundLens::Cutter:
            if (L.Fleet())
            {
                // The pads view stays with the ground crew. A selected
                // ship keeps its own camera through the climb.
                if (GroundLens==EGroundLens::Miner && L.LiftExposed(ForestSide) &&
                    L.PickupTick(ForestSide)>=1045 && !AquilaInspection::ReducedMotion())
                {
                    const double T=L.PickupTick(ForestSide);
                    const FVector Hull=L.Ship(ForestSide)+FVector(0.,-4.,5.);
                    // Ease ahead along the departure arc, then let the ship
                    // clear the right of frame before cutting to the pads.
                    const double Clear=FMath::SmoothStep(1155.,1200.,T);
                    const FVector Rig=Hull-FVector(43.,0.,16.)*Clear;
                    AimFrom(Rig+FVector(-23.,38.,15.),Rig+LookAhead(T));
                    return;
                }
                if (L.Tick<310 || L.Lift(ForestSide).bTransportLost ||
                    L.Tick>=L.LiftEnd(ForestSide) || L.PickupTick(ForestSide)>=1045) LanderCamera();
                else ForesterCamera();
                return;
            }
            if (L.bTransportLost)
            {
                AimFrom({-16.,30.,21.},{-47.,-4.*(L.Harvesters-1),6.});
                return;
            }
            if (L.TimberLoads && L.Tick>=310 && L.PickupTick()<1045) ForesterCamera();
            else if (L.DefendedMine() && L.Tick>=310 && L.PickupTick()<1045) MinerCamera();
            else if (L.MinerTick()<310 || L.MinerTick()>=966) LanderCamera();
            else if (Yard.Battle.bLogging) ForesterCamera();
            else MinerCamera();
            return;
        case EGroundLens::Field:
            AimFrom({-37.,-57.,49.},L.Defended() ? FVector(13.,0.,9.) : FVector(7.,0.,2.));
            return;
        case EGroundLens::Cover:
        {
            const int32 Side=Watched==0 ? 0 : 1;
            if (!L.CoverTick || (L.bTransportLost && !L.Fleet()) || L.Tick>=L.FinishTick()) { LanderCamera(); return; }
            const FVector Wall=L.CoverBase(Side);
            const double Sign=Side ? 1. : -1.;
            AimFrom(Wall+FVector(-5.75,Sign*4.15,2.74),Wall+FVector(-.75,-Sign*.10,1.03));
            return;
        }
        case EGroundLens::Mine: AimFrom({-1.,-15.,4.},{9.,-9.,2.4}); return;
        case EGroundLens::City: AimFrom({47.,16.,9.},{14.,-3.,2.}); return;
        default: break;
    }
    // Stay on the chosen unit until it falls. Show the departing ramp while
    // waiting for the first sensor, or the battlefield if nobody survived.
    for (int32 I=0; I<L.Units.Num(); ++I)
    {
        const int32 Index=(Watched+I)%L.Units.Num();
        const auto& U=L.Units[Index];
        if (U.bEnemy || !U.bVisible || U.HP<=0) continue;
        Watched=Index;
        if (GroundLens==EGroundLens::Sensor)
        {
            Eye=U.Optic();
            Look=FRotator(U.Pitch-2.,U.Yaw,0.);
            // The gun keeps its ballistic elevation between shells. Leave
            // the optics on the road when the counterattack target drops.
            if (L.bSecondRun && U.bSiege && U.Target==INDEX_NONE)
                Look.Pitch=-7.;
            if (L.Units.IsValidIndex(U.Target))
            {
                const auto& Aim=L.Units[U.Target];
                Look=(Aim.At+FVector(0.,0.,Aim.CenterHeight())-Eye).Rotation();
            }
        }
        else
        {
            if (U.Heavy())
            {
                const FVector Pivot=U.At+FVector(0.,0.,U.CenterHeight()-.82);
                const FVector Back=FRotator(-13.+ChaseTilt,U.Yaw+Pan,0.).Vector();
                const FVector Side(8.,U.At.Y<0. ? -15. : 15.,1.);
                const double Blend=FMath::SmoothStep(-24.,-11.,U.At.X);
                AimFrom(Pivot+FMath::Lerp(Side,-Back*(Arm*1.72),Blend),Pivot+FRotator(0.,U.Yaw,0.).Vector()*(3.*Blend));
                return;
            }
            const bool Foot=U.Role==EAquilaGroundRole::Infantry;
            const bool Air=U.Role==EAquilaGroundRole::Drone;
            const FVector Pivot=U.At+FVector(0.,0.,Air ? 1.14 : 1.58);
            const FVector Back=FRotator((Foot ? -9. : -18.)+ChaseTilt,U.Yaw+Pan,0.).Vector();
            const FVector AimAt=Pivot+FRotator(0.,U.Yaw,0.).Vector()*3.;
            // Stay outside the cargo bay while the rover clears its doors.
            const double Blend=L.bWalkers ? FMath::SmoothStep(-30.,-16.,U.At.X) : FMath::SmoothStep(-36.,-22.,U.At.X);
            const double Sign=U.At.Y<0. ? -1. : 1.;
            const FVector Side=Foot ? FVector(3.5,Sign*5.2,1.) : FVector(3.,Sign*11.,5.);
            const FVector Over=FRotator(0.,U.Yaw+Pan,0.).RotateVector({0.,Foot ? Sign*1.75 : 0.,0.});
            const FVector Chase=Over-Back*Arm*(Foot ? .57 : Air ? .69 : 1.);
            AimFrom(Pivot+FMath::Lerp(Side,Chase,Blend),FMath::Lerp(Pivot,AimAt,Blend));
        }
        return;
    }
    if (L.Tick<300) LanderCamera(); else AimFrom({-37.,-57.,49.},{7.,0.,2.});
}
