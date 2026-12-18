#include "AquilaGameMode.h"
#include "Misc/Crc.h"

namespace
{
int32 BattleTick(const AAquilaGameMode& G)
{
    return FMath::RoundToInt((G.Arena ? G.Arena->Time : G.Campaign.BattleTime)*120.);
}

// Hash individual simulation fields at the last recorded step. No object padding,
// camera state, frame deltas, cosmetic effects or persistent campaign identifiers.
uint32 Outcome(const AAquilaGameMode& G)
{
    uint32 Hash=0;
    auto Include=[&Hash](auto V){ Hash=FCrc::MemCrc32(&V,sizeof(V),Hash); };
    auto Fighter=[&Include](const FAquilaFighter& F){
        Include(F.Leg); Include(F.Position); Include(F.Velocity);
        Include(F.Shield); Include(F.Hull); Include(F.ShotsLeft); Include(F.SeekersLeft);
        Include(F.GunShots); Include(F.Sorties); Include(F.Dockings);
    };
    Include(BattleTick(G));
    for (int32 S=0; S<2; ++S)
    {
        if (G.Arena)
        {
            const auto& A=G.Arena.GetValue();
            Fighter(A.Pilot(S));
            Include(A.Armor[S]); Include(A.Passes[S]); Include(A.ShieldHits[S]);
            Include(A.ArmorHits[S]); Include(A.HullHits[S]);
            for (const auto& M : A.Mounts[S]) { Include(M.Shots); Include(M.Hits); Include(M.DisabledAt); }
        }
        else
        {
            const auto& C=G.Campaign;
            Include(S ? C.EnemyPosition : C.ShipPosition);
            Include(S ? C.EnemyHull : C.Hull); Include(S ? C.EnemyShield : C.Shield);
            Include(C.LastImpactSerial); Include(C.DuelStats->NextRoundId);
            const auto& T=C.DuelStats->Shots[S];
            Include(T.Hits); Include(T.Blocked); Include(T.Misses); Include(T.Intercepted);
            for (const auto& F : C.DuelStats->Flight->Stores[S].Fighters) Fighter(F);
        }
    }
    return Hash;
}
}

void AAquilaGameMode::NewHistory(bool Enabled)
{
    ReplayIndex=INDEX_NONE;
    bReplayFinished=false;
    HistoryStatus.Reset();
    Recording.Reset();
    if (!Enabled || HistoryDirectory.IsEmpty()) return;
    auto& R=Recording.Emplace();
    R.Id=FGuid::NewGuid();
    R.Date=FDateTime::UtcNow();
    for (auto& Ship : R.Ship) Ship=FGuid::NewGuid();
    R.bArena=Arena.IsSet();
    if (Arena) { R.Fighters=Arena->Loadout; R.bSwap=Arena->bSwap; }
}

void AAquilaGameMode::ChangedBattle()
{
    if (!Recording || Recording->Ticks) return;
    // A changed engine order or live refit would need a timed input log.
    HistoryStatus=TEXT("Edited duel · no replay");
    // Keep hull identities for Next duel, even though this encounter cannot be replayed.
    Recording->Id.Invalidate();
}

double AAquilaGameMode::ReplayStep(double Seconds) const
{
    if (!InReplay()) return Seconds;
    // Never step past the verification tick, even at 8x or after a hitch.
    return FMath::Min(Seconds,FMath::Max(0,History[ReplayIndex].Ticks-BattleTick(*this))/120.);
}

void AAquilaGameMode::CheckBattle()
{
    if (!InReplay() && (!Recording || Recording->Ticks || !Recording->Id.IsValid())) return;
    const int32 Ticks=BattleTick(*this);
    const uint8 Lost=Arena ? uint8(!Arena->Pilot(0).Flying()) | (uint8(!Arena->Pilot(1).Flying())<<1) :
        uint8(Campaign.Hull<=0.) | (uint8(Campaign.EnemyHull<=0.)<<1);
    if (InReplay())
    {
        const auto& R=History[ReplayIndex];
        if (Ticks<R.Ticks && !(Arena && Arena->FinishedAt>=0. && Arena->Time>=Arena->FinishedAt+1.5)) return;
        bReplayFinished=true;
        const bool Match=Ticks==R.Ticks && R.Lost==Lost && Outcome(*this)==R.Checksum;
        HistoryStatus=Match ? TEXT("Replay complete · result verified") : TEXT("Replay stopped · result differs");
        UE_LOG(LogTemp,Display,TEXT("Ship history | %s | %d ticks | %08x"),*HistoryStatus,Ticks,R.Checksum);
        return;
    }
    if (!Ticks) return;
    if (Arena)
    {
        if (Arena->FinishedAt<0.) return;
    }
    else if (!Lost || Campaign.CoreFailing(false) || Campaign.CoreFailing(true) ||
        !Campaign.Rounds.IsEmpty() || !Campaign.DuelStats->ScreenShots.IsEmpty()) return;

    auto& R=Recording.GetValue();
    R.Lost=Lost;
    R.Ticks=Ticks;
    R.Checksum=Outcome(*this);
    const bool Saved=R.Append(HistoryDirectory);
    HistoryStatus=Saved ? TEXT("Saved to Ship History") : TEXT("Replay could not be saved");
    UE_LOG(LogTemp,Display,TEXT("Ship history | %s | %s | %d ticks | lost %d | %08x"),
        *HistoryStatus,*R.Id.ToString(EGuidFormats::Digits),Ticks,int32(Lost),R.Checksum);
}

void AAquilaGameMode::ListHistory()
{
    if (ActiveSession!=EAquilaSession::Menu) return;
    FAquilaBattleRecord::List(HistoryDirectory,History,UnreadableBattles);
}

bool AAquilaGameMode::PlayHistory(int32 Index)
{
    if (ActiveSession!=EAquilaSession::Menu || !History.IsValidIndex(Index)) return false;
    const auto& R=History[Index];
    if (R.bArena) StartFighterArena(R.bSwap,R.Fighters);
    else
    {
        StartDuel(R.Carriers,true);
        R.Begin(Campaign);
    }
    Recording.Reset();
    ReplayIndex=Index;
    HistoryStatus=TEXT("Ship History · replay");
    return true;
}
