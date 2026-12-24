#pragma once

#include "CoreMinimal.h"

// A standing timber contract includes its own dropship, one logger, one guard and one roof mount.
// Flight is reconstructed from the sealed plan and its clock. No draft or camera state in saves.
struct FAquilaKestrelRun
{
    static constexpr double Duration=16.;
    FGuid Receipt;
    int32 Port=INDEX_NONE,Star=0,Planet=0,Site=INDEX_NONE,Gear=INDEX_NONE,Job=INDEX_NONE;
    double Seconds=0.;
    bool Active() const { return Receipt.IsValid(); }
    bool Lost() const { return Site==1 && Gear==1 && Job==0; }
    bool Blocked() const { return !Job && !Gear; }
    int32 Logs() const { return Lost() ? 0 : Job ? 2 : Gear ? 5 : 3; }
    int32 Aboard() const
    {
        if (Seconds<1.22 || (Lost() && Seconds>=6.45)) return 0;
        if (Seconds<12. || Job) return 2;
        return FMath::Min(Logs(),3+int32(Seconds>=12.38)+int32(Seconds>=12.75));
    }
    bool Valid() const;
};

struct FAquilaKestrelDeck
{
    enum EStep { Closed,Routes,Fitting,Flying,Recovered };
    EStep Step=Closed;
    int32 Site=INDEX_NONE,Gear=INDEX_NONE,Job=INDEX_NONE,Hover=INDEX_NONE,Pressed=INDEX_NONE;
    bool Held=false,Afield=false,Wreck=false,Orbiting=false;
    int32 Load=0;
    double Clock=0.,GuardTime=4.,Fit[2]={},Expand[2]={},Pull=0.,Yaw=0.,Pitch=27.,Elapsed=0.;
    FVector ShipOffset=FVector::ZeroVector,LoggerOffset=FVector::ZeroVector,Aim=FVector::ZeroVector;
    FVector Drone=FVector(-3.31,0.,1.89),From=Drone;
    FVector2D PressAt=FVector2D::ZeroVector,Previous=PressAt;
    bool Ready() const { return Site>=0 && Gear>=0 && Job>=0 && !Held; }
};
