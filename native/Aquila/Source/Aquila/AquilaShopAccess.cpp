#include "AquilaBoardingBay.h"
#include "AquilaShopRoute.h"
#include "AquilaCrewArt.h"
#include "Components/BoxComponent.h"

// Out of the existing rear airlock, around Peregrine's port wing and up to the shop.
void AAquilaBoardingBay::BuildShopAccess()
{
    const FAquilaShopRoute Plan{bDeltaTree};
    const auto Stops=Plan.Stops();
    const auto Accent=bDeltaTree ? Amber : Ice;
    const FVector Up=FVector::UpVector;
    const auto A=Stops[4],B=Stops[5],C=Plan.At(Plan.OriginX+32.,Plan.Lane(),Plan.Elevation);
    const auto Normal=FRotationMatrix::MakeFromYZ(B-A,Up).GetUnitAxis(EAxis::Z);
    if (AquilaCrewArt::Installed(!bDeltaTree))
    {
        // The finished landing is a single visual mesh in the shop frame.
        // Keep simple, continuous walk surfaces and guards in the same space as the hangar.
        auto GuardedRun=[&](FVector Start,FVector End)
        {
            const auto Rot=FRotationMatrix::MakeFromYZ(End-Start,Up);
            auto Box=[&](FVector Offset,double Width,double Height)
            {
                auto* PartBox=NewObject<UBoxComponent>(this);
                PartBox->SetupAttachment(RootComponent);
                PartBox->SetRelativeLocationAndRotation(((Start+End)*.5+Offset)*100.,Rot.Rotator());
                PartBox->SetBoxExtent(FVector(Width,(End-Start).Size(),Height)*50.);
                PartBox->SetCollisionProfileName(TEXT("BlockAll"));
                PartBox->SetGenerateOverlapEvents(false);
                PartBox->RegisterComponent();
            };
            Box(-Rot.GetUnitAxis(EAxis::Z)*.18,5.,.36);
            for (double S : {-1.,1.}) Box({0.,2.39*S,.55},.12,1.12);
        };
        GuardedRun(A,B);
        GuardedRun(B,C);
        return;
    }
    Beam(A-Normal*.18,B-Normal*.18,5.,.36,Deck,true);
    Beam(B-Up*.18,C-Up*.18,5.,.36,Deck,true);
    // Continuous side rails and exposed supports show the change in floor height.
    for (double Side : {-1.,1.})
    {
        const FVector Edge(0.,2.39*Side,0.);
        for (double Z : {.13,.76,1.13})
        {
            const FVector Offset=Edge+Up*Z;
            const EFinish Finish=Z>1. ? Accent : Trim;
            Beam(A+Offset,B+Offset,.13,.14,Finish,Z>1.);
            Beam(B+Offset,C+Offset,.13,.14,Finish,Z>1.);
        }
        Beam(A+Edge*.78+Normal*.018,B+Edge*.78+Normal*.018,.08,.028,Accent,false);
        for (int32 I=0; I<=14; ++I)
        {
            const auto Foot=FMath::Lerp(A,B,I/14.)+Edge;
            Part(Foot+Up*.56,{.13,.13,1.12},Rib);
            if (I>0 && I%2==0)
                Part({Foot.X,Foot.Y,Foot.Z*.5},{.56,.44,Foot.Z},Rib);
        }
        // Solid kick plates keep the capsule on the ramp between visible rails.
        Beam(A+Edge+Up*.35,B+Edge+Up*.35,.09,.62,Trim,true);
        Beam(B+Edge+Up*.35,C+Edge+Up*.35,.09,.62,Trim,true);
    }
    for (int32 I=1; I<4; ++I)
    {
        const auto From=Stops[I],To=Stops[I+1];
        const FVector Axis=(To-From).GetSafeNormal();
        const FVector Cross(-Axis.Y,Axis.X,0.);
        const double Run=FVector::Distance(From,To);
        for (double S : {-1.,1.})
        {
            const auto Shift=Cross*S*1.8+Up*.078;
            Beam(From+Shift,To+Shift,.095,.035,Accent,false);
        }
        for (double Dist=3.;Dist<Run-1.;Dist+=4.)
        {
            const auto P=From+Axis*Dist+Up*.085;
            for (double S : {-1.,1.}) Beam(P+Cross*S*.44,P+Axis*.55,.11,.036,Marking,false);
        }
    }
}
