#include "AquilaCargo.h"

namespace
{
    // Iron, copper and silica, in the same order as the hold.
    struct FRecipe { int32 Need[3]; double Seconds; };
    constexpr FRecipe Recipes[]={{{2,0,1},5.},{{4,2,0},5.},{{2,0,0},12.}};
}

int32 FAquilaCargo::Units(int32 Type) const
{
    int32 N=0;
    if (Type>=0 && Type<Types) for (const auto& Row:Stock) N+=Row[Type];
    return N;
}

FString FAquilaCargo::Recipe(int32 Part) const
{
    FString Result;
    if (Part<0 || Part>MagazineJob) return Result;
    for (int32 I=0;I<3;++I)
    {
        const int32 Cost=Recipes[Part].Need[I];
        if (!Cost) continue;
        const int32 Left=Units(I)-Cost;
        Result+=Left>=0 ? FString::Printf(TEXT("\n%s  %d used / %d left"),Resource(I),Cost,Left) :
            FString::Printf(TEXT("\n%s  %d held / need %d more"),Resource(I),Units(I),-Left);
    }
    return Result;
}

bool FAquilaCargo::WorkshopValid() const
{
    if ((Lost|Robots)>3 || (Lost&Robots) || Rack>Deployed ||
        (Rack!=Empty)!=Magazine.IsValid() || (Rack!=Empty && (Robots!=3 || Recovered.Contains(Magazine)))) return false;
    if (Work==INDEX_NONE) return Elapsed==0.;
    if (Work<0 || Work>MagazineJob || Rack!=Empty || !(Elapsed>=0. && Elapsed<Recipes[Work].Seconds)) return false;
    return Work==MagazineJob ? Robots==3 : NeedsReplacement(Work);
}

bool FAquilaCargo::CanMake(int32 Part) const
{
    if (Work!=INDEX_NONE || Rack!=Empty || Part<0 || Part>MagazineJob) return false;
    if (Part==MagazineJob ? (Robots!=3 || Job!=INDEX_NONE) : !NeedsReplacement(Part)) return false;
    for (int32 I=0;I<3;++I) if (Units(I)<Recipes[Part].Need[I]) return false;
    return true;
}

bool FAquilaCargo::StartWork(int32 Part)
{
    if (!CanMake(Part)) return false;
    FAquilaCargo Next=*this;
    // Reserve exact stacks in the same write as the order. Low grades first.
    for (int32 I=0;I<3;++I)
    {
        int32 Left=Recipes[Part].Need[I];
        for (auto& Row:Next.Stock)
        {
            const int32 Take=FMath::Min(Left,Row[I]);
            Row[I]-=Take;
            Left-=Take;
        }
    }
    Next.Work=Part;
    return Commit(Next);
}

double FAquilaCargo::WorkRemaining() const
{
    return Work==INDEX_NONE ? 0. : FMath::Max(0.,Recipes[Work].Seconds-Elapsed);
}

double FAquilaCargo::Progress() const
{
    return Work==INDEX_NONE ? 0. : Elapsed/Recipes[Work].Seconds;
}

bool FAquilaCargo::AdvanceWork(double Seconds)
{
    if (Work==INDEX_NONE) return true;
    if (!FMath::IsFinite(Seconds) || Seconds<0.) return false;
    const double End=Elapsed+Seconds;
    if (End<Recipes[Work].Seconds)
    {
        // Checkpoint each whole second. A crash can replay motion, never the charge.
        if (int32(End)==int32(Elapsed)) { Elapsed=End; return true; }
        FAquilaCargo Next=*this;
        Next.Elapsed=End;
        return Commit(Next);
    }
    FAquilaCargo Next=*this;
    Next.Work=INDEX_NONE;
    Next.Elapsed=0.;
    if (Work==MagazineJob)
    {
        Next.Magazine=FGuid::NewGuid();
        Next.Rack=Parked;
    }
    else
    {
        Next.Lost&=~(1u<<Work);
        Next.Robots|=1u<<Work;
    }
    return Commit(Next);
}

bool FAquilaCargo::ToggleEscort()
{
    if ((Rack!=Parked && Rack!=Armed) || (Rack==Parked && Job!=INDEX_NONE)) return false;
    FAquilaCargo Next=*this;
    Next.Rack=Rack==Parked ? Armed : Parked;
    return Commit(Next);
}

bool FAquilaCargo::Board(FGuid Ticket)
{
    if (!Ticket.IsValid() || Ticket!=Magazine) return false;
    if (Rack==Deployed) return true;
    if (Rack!=Armed) return false;
    FAquilaCargo Next=*this;
    Next.Rack=Deployed;
    return Commit(Next);
}

bool FAquilaCargo::ReturnCrew(FGuid Ticket,bool ScoutLost,bool ShipLost,const int32 (&Delivered)[Tiers],
    int32 Iron,int32 Wood,int32 WoodKind,int32 ForestDanger)
{
    if (!Ticket.IsValid()) return false;
    if (Recovered.Contains(Ticket)) return true;
    if (Rack!=Deployed || Magazine!=Ticket) return false;
    FAquilaCargo Next=*this;
    Next.Rack=Empty;
    Next.Magazine.Invalidate();
    Next.Lost=ShipLost ? 3 : ScoutLost ? 1 : 0;
    Next.Robots&=~Next.Lost;
    Next.Recovered.Add(Ticket);
    return Next.AddManifest(Delivered,Ticket,Iron,Wood,WoodKind,ForestDanger,true,ShipLost) && Commit(Next);
}
