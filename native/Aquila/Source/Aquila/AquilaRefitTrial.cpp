#include "AquilaRefitTrial.h"

void FAquilaRefitTrial::Start(EAquilaCutterKit Design)
{
    // Same ocean, same first wave, same partially depleted shield on every reset.
    Battle.BeginRaid(AquilaAtlas::Describe(1433,0x108,1),FAquilaRaidFit{});
    Battle.Kit=Design;
    Battle.Shield=15.f;
    Battle.bMiner=Battle.bHarvesting=Battle.bSalvaging=false;
    Battle.Recovery=FAquilaOrbitBattle::ERecovery::Ready;
    Battle.RecoveryGrade=1;
    if (bGuard) Battle.Defend();
    else Battle.Hunt();
    Battle.OrderRecovery();
    ShotTick=DockTick=Tick=0;
    Remainder=0.;
    bQuote=false;
}

void FAquilaRefitTrial::Advance(float Seconds)
{
    if (Done() || !FMath::IsFinite(Seconds) || Seconds<=0.f) return;
    Remainder+=FMath::Min(Seconds,1.f);
    while (Remainder>=1./30. && !Done())
    {
        Remainder-=1./30.;
        const int32 Before=Battle.Ammo;
        Battle.Tick(1.f/30.f);
        ++Tick;
        if (!ShotTick && Battle.Ammo<Before) ShotTick=Tick;
        if (!DockTick && Battle.Recovery==FAquilaOrbitBattle::ERecovery::Aboard) DockTick=Tick;
        if (Tick==JumpTick && !Done()) Battle.Extract();
        if (Done())
        {
            auto& Score=Results[int32(bGuard)][int32(Battle.Kit)];
            Score.DockTick=DockTick;
            Score.ShotTick=ShotTick;
            Score.Shuttle=FMath::RoundToInt(Battle.ShuttleHull);
            Score.Damage=FMath::RoundToInt(100.f-Battle.Hull);
            Score.Shield=FMath::RoundToInt(Battle.Shield);
            Score.bSaved=Battle.bExtracted && DockTick>0 && Battle.Landed==1;
            Score.bComplete=true;
        }
    }
}
