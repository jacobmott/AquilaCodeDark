#include "AquilaFlightPawn.h"
#include "AquilaConsole.h"
#include "AquilaGameMode.h"
#include "AquilaMemoryRoom.h"
#include "AquilaOrbitStage.h"

namespace
{
const TCHAR* WingSocket(int32 Side,int32 Slot)
{
    if (Slot==2) return TEXT("Belly");
    if (Side) return Slot ? TEXT("Rear") : TEXT("Front");
    return Slot ? TEXT("Right wing") : TEXT("Left wing");
}

const TCHAR* WingWeapon(EAquilaArenaTurret Type)
{
    if (Type==EAquilaArenaTurret::Echo) return TEXT("Echo missile");
    return Type==EAquilaArenaTurret::Pulse ? TEXT("Pulse") : TEXT("Empty");
}

int32 WingPart(EAquilaArenaTurret Type)
{
    if (Type==EAquilaArenaTurret::Empty) return AquilaDockArt::Add;
    return Type==EAquilaArenaTurret::Pulse ? AquilaConsoleArt::Gun : AquilaConsoleArt::Missile;
}

EAquilaArenaTurret NextWingPart(EAquilaArenaTurret Type)
{
    using enum EAquilaArenaTurret;
    return Type==Empty ? Pulse : Type==Pulse ? Echo : Empty;
}
}

void AAquilaFlightPawn::FighterConsole(FAquilaConsole& C)
{
    namespace D=AquilaDockArt;
    namespace K=AquilaConsoleArt;
    auto* G=Game();
    if (!G || !G->Arena) return;
    const auto& A=G->Arena.GetValue();
    const bool Archive=G->InReplay();
    const bool Editing=G->ArenaDraft.IsSet() && !Archive;
    // Mirrored banks. The same socket always represents the same hardpoint on
    // that fighter. Editing draws fresh capacities, never spent ammunition.
    for (int32 Side=0;Side<2;++Side)
    {
        const int32 X=Side ? 5 : -5;
        const int32 Base=(Editing ? 2100 : 2020)+10*Side;
        const TCHAR* Team=Side ? TEXT("Glacier") : TEXT("Delta");
        if (Editing)
        {
            auto& Fit=G->ArenaDraft->Side[Side];
            C.Key(Base,X,3,D::Fighter,FString::Printf(TEXT("%s equipment\nForward gun stays fitted. Echo mounts share %d missiles. Each Pulse adds %d shots."),
                Team,FAquilaFighter::SeekerCapacity,FAquilaArenaMount::Pulses),true);
            if (C.Key(Base+1,X,2,D::Shield,FString::Printf(TEXT("%s shield %.0f\n%s\nRecharges in flight"),Team,Fit.Shield(),
                Fit.bShieldPlus ? TEXT("Remove boost") : TEXT("Add 6 points")),Fit.bShieldPlus,Fit.Shield()/(FAquilaFighter::FullShield+6.)))
                Fit.bShieldPlus=!Fit.bShieldPlus;
            if (C.Key(Base+2,X,1,K::Plates,FString::Printf(TEXT("%s armor %d\nSet to %d for one duel"),Team,Fit.Armor,(Fit.Armor+8)%24),
                Fit.Armor!=0,Fit.Armor/16.))
                Fit.Armor=(Fit.Armor+8)%24;
            if (C.Key(Base+3,X,0,D::Hull0,FString::Printf(TEXT("%s hull %.0f\n%s"),Team,Fit.Hull(),
                Fit.bHullPlus ? TEXT("Remove reinforcement") : TEXT("Add 10 points")),Fit.bHullPlus,Fit.Hull()/(FAquilaFighter::FullHull+10.)))
                Fit.bHullPlus=!Fit.bHullPlus;
            for (int32 Slot=0;Slot<FAquilaArenaFit::Slots;++Slot)
            {
                auto& Type=Fit.Mount[Slot];
                const auto Next=NextWingPart(Type);
                const FString Tip=FString::Printf(TEXT("%s · %s\n%s\n%s"),Team,WingSocket(Side,Slot),WingWeapon(Type),
                    Next==EAquilaArenaTurret::Empty ? TEXT("Remove turret") :
                    Next==EAquilaArenaTurret::Pulse ? TEXT("Fit Pulse turret") : TEXT("Fit Echo launcher"));
                if (C.Key(Base+4+Slot,X,-1-Slot,WingPart(Type),Tip,Type!=EAquilaArenaTurret::Empty)) Type=Next;
            }
            continue;
        }

        const auto& Wing=A.Wings[Side];
        const auto& Pilot=A.Pilot(Side);
        const auto& Fit=A.Loadout.Side[Side];
        const bool Followed=ArenaView==Side;
        FString Score=FString::Printf(TEXT("Follow %s  [%d]\n%d hits in %d shots\n%d nose rounds · %d missiles"),Team,Side+2,
            Wing.GunFighterHits+Wing.SeekerHits+A.PulseHits(Side),Pilot.GunShots+Wing.SeekersLaunched+A.PulseShots(Side),
            Pilot.ShotsLeft,Pilot.SeekersLeft);
        if (A.Engaged() && Pilot.SeekersLeft && Pilot.NextEcho>A.Time)
            Score+=FString::Printf(TEXT("\nEcho reload %.1f s"),FMath::CeilToInt((Pilot.NextEcho-A.Time)*10.)*.1);
        if (C.Key(Base,X,3,D::Fighter,Score,Followed))
        {
            StopMovieNight();
            WatchArena(Side);
            return;
        }
        auto Gauge=[&](int32 Id,int32 Kind,const TCHAR* Label,double Value,double Capacity)
        {
            const double Ratio=Capacity>0. ? FMath::Clamp(Value/Capacity,0.,1.) : 0.;
            FString Tip=Capacity>0. ?
                FString::Printf(TEXT("%s %s\n%.0f%% · %.1f of %.0f"),Team,Label,100.*Ratio,Ratio*Capacity,Capacity) :
                FString::Printf(TEXT("%s %s\nNone fitted"),Team,Label);
            if (Id==1 && A.Engaged() && Value<Capacity)
            {
                const double Quiet=Pilot.LastPressure+FAquilaFighter::RechargeDelay-A.Time;
                Tip+=Quiet>0. ? FString::Printf(TEXT("\nRecharge in %.1f s"),FMath::CeilToInt(Quiet*10.)*.1) :
                    FString(TEXT("\nRecharging"));
            }
            C.Key(Base+Id,X,3-Id,Kind,Tip,Followed,Ratio);
        };
        Gauge(1,D::Shield,TEXT("shield"),Pilot.Shield,Fit.Shield());
        Gauge(2,K::Plates,TEXT("armor"),A.Armor[Side],Fit.Armor);
        Gauge(3,D::Hull0,TEXT("hull"),Pilot.Hull,Fit.Hull());
        for (int32 Slot=0;Slot<FAquilaArenaFit::Slots;++Slot)
        {
            const auto Type=Fit.Mount[Slot];
            if (Type==EAquilaArenaTurret::Empty) continue;
            const auto& Mount=A.Mounts[Side][Slot];
            const bool Echo=Type==EAquilaArenaTurret::Echo;
            const int32 Capacity=Echo ? FAquilaFighter::SeekerCapacity : FAquilaArenaMount::Pulses;
            const int32 Remaining=Echo ? Pilot.SeekersLeft : Capacity-Mount.Shots;
            const bool Firing=Pilot.Flying() && Mount.Online() && A.Time-Mount.Last<.4;
            const bool Watching=Followed && ArenaLens==EAquilaArenaLens::Turret && ArenaSlot==Slot;
            // The nose and all Echo launchers spend the same magazine and share its lockout.
            const double Left=(Echo ? FMath::Max(Mount.Next,Pilot.NextEcho) : Mount.Next)-A.Time;
            FString State;
            if (!Pilot.Flying()) State=TEXT("Lost");
            else if (!Mount.Online()) State=TEXT("Offline");
            else if (!Remaining) State=TEXT("Empty");
            else if (!A.Engaged()) State=TEXT("Standing down");
            else if (Left>0.) State=FString::Printf(TEXT("Reload %.1f s"),FMath::CeilToInt(Left*10.)*.1);
            else if (FVector::Dist(Pilot.Position,A.Pilot(1-Side).Position)>A.PulseRange*A.Unit) State=TEXT("Out of range");
            else State=Mount.TrackedFighter==INDEX_NONE ? TEXT("Seeking aim") : TEXT("Ready");
            const FString Tip=FString::Printf(TEXT("%s · %s\n%s · %s\n%d %s%s"),Team,WingSocket(Side,Slot),WingWeapon(Type),*State,
                Remaining,Echo ? TEXT("shared") : TEXT("shots left"),Pilot.Flying() ? TEXT("\nTurret camera  [T]") : TEXT(""));
            if (C.Key(Base+4+Slot,X,-1-Slot,Mount.Online() ? WingPart(Type) : int32(K::Stop),Tip,Watching || Firing,
                Mount.Online() ? double(Remaining)/Capacity : 0.) && Pilot.Flying())
            {
                StopMovieNight();
                WatchArena(Side);
                SelectArenaLens(EAquilaArenaLens::Turret,Slot);
                return;
            }
        }
    }

    if (Editing)
    {
        // Keep both pilots and their exact simulation tick until an explicit launch.
        if (C.Key(2120,-2,-3,K::ReturnStock,TEXT("Original pair\nStock shields and hulls. No armor or turrets.")))
            G->ArenaDraft=FAquilaArenaLoadout::Original();
        if (C.Key(2121,-1,-3,D::Fighter,TEXT("Standard pair\nTwo Pulse turrets and 8 armor each.")))
            G->ArenaDraft=FAquilaArenaLoadout{};
        if (C.Key(2122,1,-3,D::Return,TEXT("Discard changes\nReturn to this fight")))
            G->ArenaDraft.Reset();
        if (C.Key(2123,2,-3,K::Play,TEXT("Start new duel\nUse this equipment on both fighters"),true))
            OpenArena(A.bSwap,true);
        return;
    }

    if (C.Key(2000,-4,-3,D::Return,ReplayRoom ? TEXT("Memory Room  [E]") : Archive ? TEXT("Ship History") : TEXT("Dispatch deck")))
    {
        if (Archive) OpenShipHistory();
        else if (G->ReturnToMenu()) ResetSessionView();
        return;
    }
    const FString Movie=bMovieNight ? FString(TEXT("Manual cameras  [M]\n"))+MovieNightCaption() : TEXT("Movie Night  [M]\nAutomatic camera cuts");
    if (C.Key(2001,-3,-3,K::Film,Movie,bMovieNight)) { ToggleMovieNight(); return; }
    const bool Wide=ArenaView==INDEX_NONE;
    if (C.Key(2002,-2,-3,D::Orrery,TEXT("Both fighters  [1]\nHide controls with H"),Wide))
    {
        StopMovieNight();
        WatchArena(INDEX_NONE);
        return;
    }
    const bool Below=ArenaLens==EAquilaArenaLens::Orbit && ArenaLook.Pitch>0.;
    if (C.Key(2003,-1,-3,K::Arrow,Wide ? (bArenaPaths ? TEXT("Hide paths") : TEXT("Show paths")) :
        Below ? TEXT("Look from above") : TEXT("Look from below"),Wide ? bArenaPaths : Below))
    {
        StopMovieNight();
        if (Wide) bArenaPaths=!bArenaPaths;
        else SetArenaOrbit(!Below);
        return;
    }
    const FString Result=G->bArenaReady ? A.Result() : FString(TEXT("Preparing fighters"));
    FString Clock=FString::Printf(TEXT("%s\n%s · %.1f s"),G->ReplayFinished() ? TEXT("Watch again") :
        G->bPaused ? TEXT("Resume") : TEXT("Pause"),*Result,A.FinishedAt<0. ? A.Time : A.FinishedAt);
    if (!G->HistoryStatus.IsEmpty()) Clock+=TEXT("\n")+G->HistoryStatus;
    if (C.Key(2004,0,-3,G->ReplayFinished() ? K::Repeat : G->bPaused ? K::Play : K::Pause,Clock,G->bPaused || G->ReplayFinished()))
    {
        if (G->ReplayFinished()) WatchHistory(INDEX_NONE);
        else G->Command(8);
        return;
    }
    if (C.Key(2005,1,-3,K::Fast,G->bSlowArena ? TEXT("Quarter speed\nReturn to normal") : TEXT("Normal speed\nSlow to quarter speed"),G->bSlowArena))
        G->bSlowArena=!G->bSlowArena;
    if (C.Key(2006,2,-3,K::Repeat,Archive ? TEXT("Restart replay") : TEXT("Replay duel\nKeep both loadouts")))
    {
        if (Archive) WatchHistory(INDEX_NONE);
        else OpenArena(A.bSwap);
        return;
    }
    if (!Archive)
    {
        if (C.Key(2007,3,-3,K::Swap,TEXT("Swap starts\nRestart with flight patterns and positions exchanged.")))
        {
            OpenArena(!A.bSwap);
            return;
        }
        if (C.Key(2008,4,-3,D::Wrench,TEXT("Fighter equipment\nPrepare both fighters for a new duel")))
        {
            G->ArenaDraft=A.Loadout;
            return;
        }
    }

    if (Wide) return;
    const bool PilotView=ArenaLens==EAquilaArenaLens::Pilot;
    const bool Orbit=ArenaLens==EAquilaArenaLens::Orbit;
    if (A.Pilot(ArenaView).Flying() && C.Key(2010,-4,-2,K::Eye,TEXT("Robot pilot  [P]\nDrag to look around. Press P to face forward."),PilotView))
    {
        StopMovieNight();
        SelectArenaLens(EAquilaArenaLens::Pilot);
        return;
    }
    FString OrbitTip=TEXT("Orbit  [O]\nDrag to orbit. Scroll to zoom.");
    if (Orbit) OrbitTip+=FString::Printf(TEXT("\n%.0f m"),ArenaRadius);
    if (C.Key(2011,-4,-1,K::Camera,OrbitTip,Orbit))
    {
        StopMovieNight();
        SelectArenaLens(EAquilaArenaLens::Orbit);
        return;
    }
    if (PilotView) return;
    const bool CanTrack=A.Engaged() && (Orbit || (HasArenaMount(ArenaSlot) && A.Mounts[ArenaView][ArenaSlot].Online()));
    FString LockTip=Orbit ? TEXT("Track target  [L]") : TEXT("Follow turret aim  [L]");
    if (bArenaTracking)
    {
        LockTip=TEXT("Unlock  [L]\n");
        LockTip+=ArenaTarget!=INDEX_NONE ? ArenaTargetName() :
            (Orbit ? FString(TEXT("No current target")) : FString(TEXT("Following aim · no lock")));
        if (Orbit) LockTip+=TEXT("\nDrag to release");
    }
    else if (!CanTrack) LockTip+=TEXT("\nUnavailable");
    if (C.Key(2012,4,-2,K::Anchor,LockTip,bArenaTracking) && (CanTrack || bArenaTracking))
    {
        StopMovieNight();
        ToggleArenaTracking();
        return;
    }
    if (bArenaTracking && Orbit && A.SpectatorTargets(ArenaView).Num()>1 && C.Key(2013,4,-1,K::Right,TEXT("Next target  [Tab]")))
    {
        StopMovieNight();
        NextArenaTarget();
    }
}
