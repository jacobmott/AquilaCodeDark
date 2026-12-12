#include "AquilaSimulation.h"

namespace
{
constexpr double DuelRange=35000.;

void Choose(FAquilaHelmDecision& Helm, EAquilaHelmIntent Intent, double Now,
    EAquilaHullSide Side=EAquilaHullSide::None, int32 Mount=INDEX_NONE, EAquilaHullSide Presented=EAquilaHullSide::None)
{
    if (Helm.Intent!=Intent || Helm.Side!=Side || Helm.Mount!=Mount || Helm.PresentedSide!=Presented) Helm.Since=Now;
    Helm.Intent=Intent;
    Helm.Side=Side;
    Helm.Mount=Mount;
    Helm.PresentedSide=Presented;
}

void Review(FAquilaHelmDecision& Helm,const FAquilaCampaign& C,bool Glacier,const FVector& To,double Range)
{
    using enum EAquilaHelmIntent;
    const double Now=C.BattleTime;
    const auto& Own=C.DuelStats->HelmReports[int32(Glacier)];
    const auto& Other=C.DuelStats->HelmReports[int32(!Glacier)];
    const auto& Battery=C.Guns[int32(Glacier)];
    const auto& Fit=C.Loadout.ForShip(Glacier);
    int32 Working=0, CoveredPort=0, CoveredStarboard=0;
    bool CanPassShield=false;
    Helm.Clear=Helm.Sampled=0;
    const int32 Count=Fit.Rack ? Fit.Rack->Stock.Num() : Fit.StarterCount();
    for (int32 I=0; I<Count; ++I)
    {
        const auto Gun=Fit.Rack ? Fit.Rack->Stock[I] : Fit.Starter(I);
        const auto* Receiver=Battery.Receivers.Find(I);
        if (Gun.Mount==INDEX_NONE || Battery.BrokenBarrels[I]==3 || (Receiver && Receiver->PowerLostAt>=0.)) continue;
        ++Working;
        CanPassShield|=Gun.Ammo==EAquilaAmmo::Phase && !FAquilaTurret::IsPlasma(Gun.Weapon);
        const auto& Sight=Own.Guns[Gun.Mount];
        if (Sight.At<0. || Now-Sight.At>3.) continue;
        ++Helm.Sampled;
        if (Sight.bClear) ++Helm.Clear;
        else if (Gun.MountedPose(Glacier).GetLocation().Y<0.) ++CoveredPort;
        else ++CoveredStarboard;
    }
    if (!Working) { Choose(Helm,Withdraw,Now); return; }
    if (Range<DuelRange*(Helm.Intent==GiveRoom ? .79 : .67))
    { Choose(Helm,GiveRoom,Now); return; }

    const auto Facing=C.HullFacing(Glacier);
    const auto& Plates=C.DuelStats->Flight->Protection[int32(Glacier)];
    auto NeedsShelter=[&](const FAquilaHelmMark& Mark,double Lifetime) {
        if (!Mark.Recent(Now,Lifetime)) return false;
        const bool Maintaining=Helm.Intent==Shelter && Helm.Side==Mark.Side && Helm.Mount==Mark.Mount;
        const double Exposure=Facing.RotateVector(AquilaArmorSections::Axis(Mark.Side))|To;
        return Exposure>(Maintaining ? -.70 : .10);
    };
    // A breached working twin matters longer than the last patch of hull that took a hit.
    for (const auto* Mark : {&Own.ExposedTurret,&Own.HullHit})
    {
        // Give a heavy turn time to finish. An exposed working turret can still supersede it.
        if (Mark==&Own.HullHit && Helm.PresentedSide!=EAquilaHullSide::None && Now-Helm.Since<14. &&
            Plates.PlateLeft(Fit,Helm.PresentedSide)>0.) return;
        if (NeedsShelter(*Mark,Mark->Mount==INDEX_NONE ? 6. : 18.))
        {
            // An open turret casing needs cover immediately. Turning toward the belt may expose it first.
            if (Mark->Mount!=INDEX_NONE)
            {
                Choose(Helm,Shelter,Now,Mark->Side,Mark->Mount);
                return;
            }
            const auto Cover=Plates.CoverFor(Fit,Mark->Side,Facing.UnrotateVector(To));
            if (Cover!=EAquilaHullSide::None && Plates.PlateLeft(Fit,Cover)<=Plates.PlateLeft(Fit,Mark->Side)) continue;
            Choose(Helm,Shelter,Now,Mark->Side,INDEX_NONE,Cover);
            return;
        }
    }

    const bool Clearing=Helm.Intent==ClearView;
    if (Helm.Sampled>0 && (Clearing ? Helm.Clear*3<Helm.Sampled*2 : Helm.Clear*2<Helm.Sampled))
    {
        auto Bank=Clearing ? Helm.Side : CoveredPort>CoveredStarboard ? EAquilaHullSide::Port : EAquilaHullSide::Starboard;
        // Try the other broadside if this one has actually come around and still has no working view.
        if (Clearing && Now-Helm.Since>6. && (Facing.RotateVector(AquilaArmorSections::Axis(Bank))|To)>.82)
            Bank=Bank==EAquilaHullSide::Port ? EAquilaHullSide::Starboard : EAquilaHullSide::Port;
        Choose(Helm,ClearView,Now,Bank);
        return;
    }
    const bool ShieldDown=(Glacier ? C.Shield : C.EnemyShield)<=0.;
    if ((ShieldDown || CanPassShield) && Other.ExposedTurret.Recent(Now,15.))
    { Choose(Helm,SeekOpening,Now,Other.ExposedTurret.Side,Other.ExposedTurret.Mount); return; }
    if (ShieldDown && Other.HullHit.Recent(Now,6.))
    { Choose(Helm,SeekOpening,Now,Other.HullHit.Side); return; }
    Choose(Helm,KeepRange,Now);
}
}

void FAquilaHelmReports::ObserveHit(const FAquilaCampaign& C,const FAquilaImpact& Hit)
{
    if (Hit.StruckMount==INDEX_NONE)
    {
        const auto Side=AquilaArmorSections::FromContact(Hit.LocalContact);
        if (Side!=EAquilaHullSide::None && (Side==HullHit.Side || !HullHit.Recent(C.BattleTime,2.)))
            HullHit={Side,INDEX_NONE,C.BattleTime};
        return;
    }
    const int32 Defender=int32(Hit.bTargetEnemy);
    const int32 Item=C.DuelStats->TwinItem[Defender];
    const auto* Gun=C.DuelTwin(Hit.bTargetEnemy);
    if (!Gun || Gun->Mount!=Hit.StruckMount) return;
    const auto& Battery=C.Guns[Defender];
    const auto* Receiver=Battery.Receivers.Find(Item);
    if (Battery.BrokenBarrels[Item]==3 || (Receiver && Receiver->PowerLostAt>=0.))
    {
        ExposedTurret={};
        return;
    }
    ExposedTurret={AquilaArmorSections::FromContact(Gun->MountedPose(Hit.bTargetEnemy).GetLocation()),Gun->Mount,C.BattleTime};
}

FString FAquilaHelmDecision::Description() const
{
    using enum EAquilaHelmIntent;
    const TCHAR* Part=Mount==INDEX_NONE ? TEXT("hull") : TEXT("turret");
    switch (Intent)
    {
    case ClearView: return FString::Printf(TEXT("Clearing blocked guns (%d/%d clear)"),Clear,Sampled);
    case Shelter:
        if (PresentedSide!=EAquilaHullSide::None)
            return FString::Printf(TEXT("Presenting %s armor · covering %s %s"),AquilaArmorSections::Name(PresentedSide),AquilaArmorSections::Name(Side),Part);
        return FString::Printf(TEXT("Sheltering damaged %s %s"),AquilaArmorSections::Name(Side),Part);
    case SeekOpening: return FString::Printf(TEXT("Circling toward enemy’s exposed %s %s"),AquilaArmorSections::Name(Side),Part);
    case GiveRoom: return TEXT("Opening space between hulls");
    case Hold: return TEXT("Braking to hold position");
    case Withdraw: return TEXT("Withdrawing");
    case Coast: return TEXT("Coasting");
    default: return TEXT("Keeping duel range");
    }
}

FAquilaHelmDemand FAquilaCarrierFlight::Steer(const FAquilaCampaign& C,bool Glacier,bool Maneuver)
{
    using enum EAquilaHelmIntent;
    const int32 Index=int32(Glacier);
    auto& Helm=Helms[Index];
    const auto& Drive=Drives[Index];
    const double Yaw=Glacier ? GlacierYaw : C.Heading;
    const FVector Separation=Glacier ? C.ShipPosition-C.EnemyPosition : C.EnemyPosition-C.ShipPosition;
    const double Range=Separation.Size2D();
    const FVector To=Range>UE_SMALL_NUMBER ? FVector(Separation.X,Separation.Y,0.)/Range :
        (Glacier ? -FVector::ForwardVector : FVector::ForwardVector);
    const double Now=C.BattleTime;
    if (!Maneuver || !Drive.bPowered || (Glacier ? C.EnemyHull : C.Hull)<=0.)
    { Choose(Helm,Coast,Now); Helm.NextReview=Now; return {}; }
    if (!Glacier && (C.Order==EAquilaOrder::Hold || C.Order==EAquilaOrder::Withdraw))
    {
        Choose(Helm,C.Order==EAquilaOrder::Hold ? Hold : Withdraw,Now);
        Helm.NextReview=Now;
    }
    else if (Now>=Helm.NextReview)
    {
        Review(Helm,C,Glacier,To,Range);
        Helm.NextReview=Now+.5;
    }

    const FVector Clockwise(To.Y,-To.X,0.);
    const double Cruise=Glacier ? 880. : 980.;
    const double Radial=FMath::Clamp((Range-DuelRange)/8000.,-1.,1.);
    FVector Course=Clockwise+Radial*To;
    double WantedYaw=Course.HeadingAngle();
    switch (Helm.Intent)
    {
    case ClearView:
        Course=(Helm.Side==EAquilaHullSide::Port ? -Clockwise : Clockwise)+Radial*To;
        WantedYaw=To.HeadingAngle()-AquilaArmorSections::Axis(Helm.Side).HeadingAngle();
        break;
    case Shelter:
        WantedYaw=Helm.PresentedSide==EAquilaHullSide::None ?
            To.HeadingAngle()+UE_DOUBLE_PI-AquilaArmorSections::Axis(Helm.Side).HeadingAngle() :
            To.HeadingAngle()-AquilaArmorSections::Axis(Helm.PresentedSide).HeadingAngle();
        Course=FVector(FMath::Cos(WantedYaw),FMath::Sin(WantedYaw),0.)*.65+Radial*To;
        break;
    case SeekOpening:
    {
        const auto Mark=C.HullFacing(!Glacier).RotateVector(AquilaArmorSections::Axis(Helm.Side));
        double Around=FMath::Clamp(2.*(Mark|Clockwise),-1.,1.);
        if ((Mark|To)>.7 && FMath::Abs(Around)<.2) Around=1.; // Either arc reaches a far-side mark.
        Course=Radial*To+Around*Clockwise;
        WantedYaw=To.HeadingAngle()-.65;
        break;
    }
    case Withdraw:
    case GiveRoom:
        Course=-To; WantedYaw=Course.HeadingAngle(); break;
    case Hold:
        Course=FVector::ZeroVector; WantedYaw=Yaw; break;
    default: break;
    }
    FVector DesiredVelocity=Course.GetClampedToMaxSize(1.)*Cruise;
    if (Helm.Intent==SeekOpening) DesiredVelocity+=Drives[1-Index].Velocity.GetClampedToMaxSize(Cruise);
    const FVector Error=DesiredVelocity-Drive.Velocity;
    const FVector Forward(FMath::Cos(Yaw),FMath::Sin(Yaw),0.), Right(-Forward.Y,Forward.X,0.);
    const double Angle=FMath::UnwindRadians(WantedYaw-Yaw);
    const double RateError=FMath::Clamp(.68*Angle,-.18,.18)-Drive.YawRate;
    auto Burn=[](double Error,double Deadband,double Full) {
        return FMath::Abs(Error)<=Deadband ? 0. : FMath::Clamp(Error/Full,-1.,1.);
    };
    return {Burn(Error|Forward,35.,180.),Burn(Error|Right,35.,220.),Burn(RateError,.009,.07)};
}
