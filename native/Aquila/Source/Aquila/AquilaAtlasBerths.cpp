#include "AquilaAtlas.h"
#include "AquilaGameMode.h"
#include "AquilaOrbitStage.h"

namespace DockModels=AquilaDockArt;

void AAquilaAtlas::DrawServices(const FAquilaBase* Base)
{
    const auto World=AquilaAtlas::Describe(Region,Star,Planet);
    if (Deck==Concourse && Base)
    {
        // A travelling arc of miniature services rises from the inner ring.
        // Keep the models apart as they drift.
        const int32 Kinds[]={DockModels::Tower,DockModels::Mill,DockModels::Hull0+Base->Fit.Tier,
            DockModels::Dish,DockModels::Orrery};
        const int32 Views[]={Construction,Industry,Outfitting,Logistics,Navigation};
        const TCHAR* Names[]={TEXT("Shipyard"),TEXT("Recycler"),TEXT("Fit ship"),TEXT("Freight"),TEXT("Charts")};
        for (int32 I=0; I<5; ++I)
        {
            const double A=(I-2)*.456+.089*FMath::Sin(Time*.59);
            const FVector At(-925.*FMath::Cos(A),925.*FMath::Sin(A),136.+47.*FMath::Cos(2.*A+Time*.91));
            DockProp(Visit+Views[I],Kinds[I],At,106.,Names[I]);
        }
        DockProp(ExitDeck,DockModels::Return,{-919.,0.,-94.},54.,TEXT("Station"));
        return;
    }
    // Observatory. Planets and stars turn on different radii above the city.
    const FVector C(-311.,832.,214.), Right(.521,.854,0.);
    auto Site=[&](double X,double Y){return C+Right*X+FVector(.854,-.521,0.)*(X*X*.00076)+FVector(0,0,Y);};
    DockProp(Bread,DockModels::Spiral,Site(-375.,21.),116.,TEXT("Universe"));
    DockProp(Chart,DockModels::Orrery,Site(-132.,121.),96.,AquilaAtlas::Region(Region));
    DockProp(Bread+System,DockModels::Planetary,Site(108.,89.),94.,World.Name);
    DockProp(Menu,DockModels::Vault,Site(341.,1.),100.,TEXT("Menu  /  Treasure Room"));
    if (Yard.Bases.Num()>(Base ? 1 : 0))
        DockProp(NextPort,DockModels::Beacon,Site(87.,-112.),73.,TEXT("Next base"));
    DockProp(ExitDeck,DockModels::Return,Site(-142.,-102.),68.,TEXT("Station"));
}

void AAquilaAtlas::DrawFitting(const FAquilaBase& Base)
{
    using namespace AquilaOrbitArt;
    const auto& F=Base.Fit;
    const auto World=AquilaAtlas::Describe(Region,Star,Planet);
    if (World.HasColony())
    {
        const FString Brief=TEXT("Walker orders  [G]\n")+Draft.Summary()+
            (F.Gear[0] ? TEXT("\nDeployment affects trust.") : TEXT("\nPack fighter stores to deploy."))+
            TEXT("\n")+Yard.MineBrief(World);
        DockProp(Visit+Muster,DockModels::SurveyRobot,{-289.,-350.,556.},71.,Brief,Draft.Custom());
    }
    const bool Ready=Base.Fleet[F.Tier]>0;
    if (Ready && !F.Tier)
    {
        using Kit=EAquilaCutterKit;
        const auto Fitted=Base.Kit(Base.Berths[0][0]);
        const bool Silk=Base.CanFit(Kit::Silk,World.Tech), Ice=Base.CanFit(Kit::Ice,World.Tech);
        const FString Local=Fitted==Kit::Silk ? TEXT("Silk drive installed") : Fitted==Kit::Ice ? TEXT("Ice shield installed") :
            Silk && Ice ? TEXT("Silk drive and ice shield") : Silk ? TEXT("Silk drive") : Ice ? TEXT("Ice shield") : TEXT("Trials only");
        DockProp(OpenTrial,DockModels::Wrench,{-286.,330.,548.},69.,
            TEXT("Cutter trials  [T]\nFree wreck rescue\n")+Local,true);
    }
    constexpr int32 Kinds[]={DockModels::Fighter,DockModels::Magazine,DockModels::Shield,DockModels::Wrench,DockModels::Pod};
    const TCHAR* Names[]={TEXT("Fighters"),TEXT("Reloads"),TEXT("Shields"),TEXT("Repairs"),TEXT("Cargo")};
    for (int32 I=0; I<5; ++I)
    {
        const double A=(I-2)*.393;
        const FVector P(-500.*FMath::Cos(A),557.*FMath::Sin(A),256.+8.*FMath::Cos(A+Time*.72));
        const FString Name=F.Bays()==Base.Bays() ?
            FString::Printf(TEXT("%s  %d  /  Full"),Names[I],F.Gear[I]) :
            FString::Printf(TEXT("%s  %d  /  Costs %d"),Names[I],F.Gear[I],I ? 1 : 2);
        // Metal feet and coloured bay lamps keep each tool distinct against the truss.
        if (OpenTime>.5f) Stage->Shape(Dark,P-FVector(0.,0.,65.),{102.,106.,12.},FRotator(0.,45.,0.).Quaternion());
        DockProp(Pack+I,Kinds[I],P,74.,Name,true);
        if (F.Gear[I])
        {
            // Extend a pull handle in front of the shelf and cant it toward the aisle.
            const FVector Grip=P-FVector(98.*FMath::Cos(A),-98.*FMath::Sin(A),52.);
            DockProp(Unpack+I,DockModels::Minus,Grip,33.,FString(TEXT("Unload  "))+Names[I]);
            if (OpenTime>.7f)
            {
                for (double Side : {-1.,1.})
                    Stage->Segment(Dark,P+FVector(-29.,Side*31.,-62.),Grip+FVector(5.,Side*21.,0.),7.);
                for (int32 J=0; J<F.Gear[I]; ++J)
                    Stage->Shape(Mint,P+FVector(-58.,11.*(J-(F.Gear[I]-1)*.5),-44.),{11.,7.,12.});
            }
        }
    }
    for (int32 I=0; I<Base.Bays(); ++I)
    {
        const FVector Slot(-289.,34.*(I-(Base.Bays()-1)*.5),332.);
        Stage->Shape(Dark,Slot,{33.,31.,22.});
        Stage->Shape(I<F.Bays() ? (F.Cost()>Base.Stock ? Scarlet : Mint) : Ice,Slot+FVector(-10.,0.,8.),{16.,23.,18.});
    }
    if (Ready)
    {
        const int32 Id=Base.Berths[F.Tier][0];
        DockTarget(HullInfo,DockModels::Anchor(F.Tier),DockModels::HullLength(F.Tier)*.18,FString::Printf(TEXT("%s %d  /  %d bays  /  %d crates"),
            FAquilaRaidFit::Name(F.Tier),Id,Base.Bays(),F.Capacity())+
            (Base.Retrofitted.Contains(Id) ? Base.Kit(Id)==EAquilaCutterKit::Silk ? TEXT("\nSilk drive  /  Faster pursuit") : TEXT("\nIce shield  /  Hold to recharge") :
                !F.Tier ? TEXT("\nTry refits  [T]") : TEXT("")));
        const bool Missing=Draft.Custom() && !F.Gear[0];
        const bool Paid=F.Cost()<=Base.Stock && !Missing;
        const auto* W=Yard.WreckAt(World);
        DockProp(Paid ? Launch : ChartInfo,DockModels::Gate,{-161.,541.,480.},102.,
            Paid ? FString::Printf(TEXT("Launch  %s  /  %d of %d\nDanger %d  /  %d stay home"),*World.Name,
                F.Cost(),Base.Stock,World.Danger,Base.Stock-F.Cost())+
                (Mode->Cargo.NextEscort().IsValid() ? TEXT("\nScout and hauler at risk.") : TEXT(""))+
                (Draft.Custom() ? TEXT("\n")+Draft.Summary() : FString())+
                (W ? TEXT("\n")+W->Label()+TEXT("\nSend tug in orbit  [R]") : FString()) :
            Missing ? FString(TEXT("Pack fighter stores or set both walkers to Auto.  [G]")) :
            FString::Printf(TEXT("Need %d  /  Stock %d"),F.Cost(),Base.Stock),Paid);
    }
    else DockProp(Visit+Construction,DockModels::Tower,{0.,0.,412.},123.,TEXT("Build ship"));
    DockProp(ExitDeck,DockModels::Return,{-256.,-542.,581.},59.,TEXT("Station"));
}

void AAquilaAtlas::DrawConstruction(const FAquilaBase& Base)
{
    const FVector C(-297.,-823.,200.),Right(-.477,.879,0.);
    auto Site=[&](double X,double Z)
    {
        return C+Right*X+FVector(.879,.477,0.)*(X*X*.00085)+FVector(0.,0.,Z);
    };
    for (int32 I=0; I<4; ++I)
    {
        const double S=(I-1.5)*213.;
        const int32 Price=FAquilaRaidFit::Price(I);
        const bool Unlocked=I<=Base.Unlocked || (I==Base.Unlocked+1 && Base.Secured>=Price);
        const bool Docked=Base.Fleet[I]>0;
        const TCHAR* Hull=FAquilaRaidFit::Name(I);
        const FString Name=Docked ? FString::Printf(TEXT("%s  %d  /  x%d"),Hull,Base.Berths[I][0],Base.Fleet[I]) :
            Unlocked ? FString(Hull) : I>Base.Unlocked+1 ? FString(TEXT("Build previous class")) :
            FString::Printf(TEXT("%s  /  %d more crates"),Hull,Price-Base.Secured);
        DockProp(Docked ? SelectHull+I : Inspect+I,DockModels::Hull0+I,Site(S,13.),96.,Name,Docked && Base.Fit.Tier==I);
        if (Unlocked)
            DockProp(BuildHull+I,DockModels::Add,Site(S,-119.),44.,
                FString::Printf(TEXT("Build  %d  /  Stock %d"),Price,Base.Stock),Base.Stock>=Price);
    }
    if (Base.City<3) DockProp(Growth,DockModels::Tower,Site(-239.,213.),70.,
        FString::Printf(TEXT("Expand  10  /  Stock %d"),Base.Stock),Base.Stock>=10);
    DockProp(Shift,DockModels::Wrench,Site(5.,205.),65.,Base.Stock<8 ? TEXT("Work  +2") : TEXT("Work one shift"),Base.Stock<8 || Yard.Days);
    DockProp(ExitDeck,DockModels::Return,Site(256.,203.),62.,TEXT("Station"));
}
