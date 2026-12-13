#include "AquilaBoardingBay.h"
#include "AquilaShopRoute.h"

// Out of the existing rear airlock, around Peregrine's port wing and up to the shop.
void AAquilaBoardingBay::BuildShopAccess()
{
    const FAquilaShopRoute Plan{bDeltaTree};
    const auto Stops=Plan.Stops();
    const auto Accent=bDeltaTree ? Amber : Ice;
    const FColor Ink=bDeltaTree ? FColor(255,192,91) : FColor(140,232,255);
    const FColor White(220,238,251);
    const FVector Up=FVector::UpVector;
    const auto A=Stops[4],B=Stops[5],C=Plan.At(Plan.OriginX+32.,Plan.Lane(),Plan.Elevation);
    const auto Normal=FRotationMatrix::MakeFromYZ(B-A,Up).GetUnitAxis(EAxis::Z);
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
    auto Portal=[&](FVector Foot,double Yaw,const TCHAR* Out,const TCHAR* Back)
    {
        const auto Face=FRotator(0,Yaw,0);
        const auto Across=Face.RotateVector({0,1,0});
        for (double Side : {-1.,1.})
        {
            const auto Base=Foot+Across*Side*2.6;
            Part(Base+Up*2.36,{.45,.43,4.72},Trim,true,Face);
            Part(Base+Up*2.26-Across*Side*.23,{.22,.06,3.84},Accent,false,Face);
        }
        Part(Foot+Up*4.26,{.48,6.,1.2},Spine,true,Face);
        Part(Foot+Up*3.65,{.51,5.8,.08},Accent,false,Face);
        Sign(Out,Foot+Up*4.26+Face.Vector()*.26,.53,White,Yaw);
        Sign(Back,Foot+Up*4.26-Face.Vector()*.26,.53,White,Yaw+180.);
        Lamp(Foot+Up*3.36,White,1600,12.);
    };
    Portal(Plan.At(-9.,Plan.Crossing),0.,TEXT("MACHINE SHOP"),TEXT("CREW  /  AIRLOCK"));
    Portal(Plan.At(Plan.AisleX,176.),-90.,TEXT("WORKSHOP"),TEXT("CREW RETURN"));
    Portal(A+FVector(1.6,0,0),0.,TEXT("SHOP  /  01"),TEXT("FLIGHT DECK"));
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
    for (double D=Plan.Lane()+5.;D<184.;D+=6.)
    {
        for (double Side : {-1.,1.})
        {
            const auto P=Plan.At(Plan.AisleX+Side*2.,D);
            Part(P+Up*.47,{.18,.24,.94},Rib);
            Part(P+Up*.94,{.19,.25,.10},Accent,false);
        }
    }
    // Direction boards face the arriving pedestrian, clear of both the ramp and the aisle.
    auto Board=[&](FVector At,double Yaw,const TCHAR* Label)
    {
        const auto Face=FRotator(0,Yaw,0);
        Part(At+Up*1.34,{.26,5.3,2.68},Spine,true,Face);
        Sign(Label,At+Face.Vector()*.145+Up*1.54,.52,Ink,Yaw);
        Part(At+Up*.45,{.31,5.36,.11},Accent,false,Face);
    };
    Board(Plan.At(-39.4,Plan.Crossing),0.,TEXT("<    SHOP"));
    Board(Plan.At(Plan.AisleX,Plan.Lane()-3.1),-90.,TEXT("SHOP    >"));
    const FVector BoardAt=Plan.Station()+FVector(0,3.25,3.25);
    Part(BoardAt,{4.,.12,.72},Spine,false);
    Sign(TEXT("MACHINE SHOP"),BoardAt-FVector(0,.08,0),.36,Ink,-90.);
}
