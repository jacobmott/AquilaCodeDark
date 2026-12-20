#include "AquilaFlightPawn.h"
#include "AquilaBoarding.h"
#include "AquilaGameMode.h"
#include "AquilaMachineShop.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

void AAquilaFlightPawn::AimShopWalk(APlayerController* PC,const FRotator& Target,float Seconds)
{
    if (ShopVisitor && ShopVisitor->LookingAtPilot())
    {
        // Absorb the last bit of cart tracking in the reference, never in the visitor's heading.
        ShopFocus=Target;
        return;
    }
    // Retain the visitor's own look offset while the path turns underneath.
    const auto Offset=(PC->GetControlRotation()-ShopFocus).GetNormalized();
    ShopFocus=FMath::RInterpTo(ShopFocus,Target,Seconds,4.);
    auto View=(ShopFocus+Offset).GetNormalized();
    View.Pitch=FMath::Clamp(View.Pitch,-84.,84.);
    PC->SetControlRotation(View);
}

void AAquilaFlightPawn::ReturnFromShop()
{
    if (!ShopVisitor || (ShopLeg!=EShopLeg::Delivery && ShopLeg!=EShopLeg::Counter)) return;
    ShopLeg=EShopLeg::Return;
    ShopStop=ShopStops.Num()-1;
    bWalkAssigned=true;
    bFollowCart=false;
    TourWait=0.;
}

void AAquilaFlightPawn::TickShopRoute(float Seconds,APlayerController* PC)
{
    const auto Here=ShopVisitor->GetActorLocation();
    auto* Move=ShopVisitor->GetCharacterMovement();
    const auto& W=Game()->Servicing.GetValue();
    const bool Manual=PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::A) ||
        PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::D);
    if (Manual)
    {
        bWalkAssigned=false;
        bShopTour=false;
    }
    else if (PC->WasInputKeyJustPressed(EKeys::R)) ReturnFromShop();
    else if (PC->WasInputKeyJustPressed(EKeys::F))
    {
        bWalkAssigned=true;
        ShopFocus=PC->GetControlRotation();
    }
    if (!bWalkAssigned)
    {
        // Keep corners so rejoining the route never cuts a straight line through a wall.
        if (ShopFootsteps.IsEmpty() || FVector::DistSquared(Here,ShopFootsteps.Last())>FMath::Square(65.))
            ShopFootsteps.Add(Here);
        return;
    }
    if (Game()->bPaused || Seconds<=0 || !Move->IsMovingOnGround()) return;
    auto WalkTo=[&](FVector Goal,bool LookAhead)
    {
        const FVector Difference=Goal-Here;
        const double Length=Difference.Size2D();
        if (Length<26.) return true;
        if (LookAhead)
            AimShopWalk(PC,(Difference+FVector(0,0,92)).Rotation(),Seconds);
        Move->RequestDirectMove(Difference.GetSafeNormal2D()*FMath::Min(350.,Length/Seconds),false);
        return false;
    };
    if (ShopFootsteps.Num())
    {
        if (WalkTo(ShopFootsteps.Last()-FVector(0,0,92),true)) ShopFootsteps.Pop();
        return;
    }
    if (ShopLeg==EShopLeg::Outward || ShopLeg==EShopLeg::Return)
    {
        if (!WalkTo(ShopStops[ShopStop],true)) return;
        const auto P=Workshop->Local(Here);
        UE_LOG(LogTemp,Display,TEXT("Crew %s | %s | stop %d | shop %.2f %.2f %.2f"),
            ShopLeg==EShopLeg::Return ? TEXT("return") : TEXT("out"),W.Carrier(),ShopStop,P.X,P.Y,P.Z);
        if (ShopLeg==EShopLeg::Return)
        {
            if (ShopStop>0) --ShopStop;
            else
            {
                ShopLeg=EShopLeg::Home;
                Move->StopMovementImmediately();
            }
        }
        else if (ShopStop<ShopStops.Num()-1) ++ShopStop;
        else
        {
            ShopLeg=W.HasOrder() ? EShopLeg::Delivery : EShopLeg::Counter;
            Move->StopMovementImmediately();
        }
        return;
    }
    if (ShopLeg==EShopLeg::Home) return;
    const auto Target=Workshop->FollowPoint();
    AimShopWalk(PC,(Target-Here-FVector(0,0,62)).Rotation(),Seconds);
    if (ShopLeg==EShopLeg::Counter)
    {
        if (bShopTour && (TourWait+=Seconds)>=2.)
        {
            TourWait=0.;
            if (!OrderShop()) bShopTour=false;
        }
        return;
    }
    const double Goal=FMath::Min(Workshop->Dock,Workshop->Travel+9.);
    if (!WalkTo(Workshop->Point(Goal,Workshop->WalkY,Workshop->WalkZ),false)) return;
    if (!W.InProgress() && bShopTour && (TourWait+=Seconds)>=6.5) ReturnFromShop();
}
