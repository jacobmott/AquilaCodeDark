#pragma once

#include "AquilaOrbitBattle.h"

// Detached from both campaign journals. Only the dock can pay for an installation.
struct FAquilaRefitTrial
{
    struct FResult
    {
        int32 DockTick=0,ShotTick=0,Damage=0,Shield=0,Shuttle=0;
        bool bComplete=false,bSaved=false;
    };
    FAquilaOrbitBattle Battle;
    FResult Results[2][3];
    int32 Serial=0,Tick=0,DockTick=0,ShotTick=0;
    double Remainder=0.;
    bool bGuard=false,bQuote=false;
    static constexpr int32 JumpTick=270;

    bool Done() const { return Battle.bExtracted || Battle.bLost; }
    void Start(EAquilaCutterKit Design);
    void Advance(float Seconds);
};
