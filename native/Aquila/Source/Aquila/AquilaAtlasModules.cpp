#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "AquilaGameMode.h"
#include "AquilaOrbitStage.h"

namespace DockArt=AquilaDockArt;

void AAquilaAtlas::DrawDockLights(FVector At,double R,int32 Material,double Phase)
{
    if (AquilaInspection::ReducedMotion()) Phase=0.;
    auto Edge=[&](double A){return At+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,0.);};
    for (int32 I=0; I<24; ++I)
    {
        const double Angle=Phase+I*UE_DOUBLE_PI/12.;
        if (I%6<4) Stage->Segment(Material,Edge(Angle),Edge(Angle+.253),R*.046);
    }
}

void AAquilaAtlas::DockSeal(int32 Key,FVector At,double Width,const FString& Tip,double Yaw,double Pitch)
{
    // At is the face of a cast socket. Sink the back into the hull or mounting rail.
    const FQuat Face=FRotator(Pitch,Yaw,0.).Quaternion();
    Metal(AquilaOrbitArt::Dark,At-Face.GetForwardVector()*(Width*.29),Width*FVector(.58,1.15,1.15),Face);
    Etch(Key,At,Face,Width,Tip);
}

void AAquilaAtlas::DockTarget(int32 Key,FVector At,double Radius,const FString& Hint)
{
    Nodes.Add({Key,At,Radius,Radius,Hint});
    if (Focus==Key && Course<=0.f)
        DrawDockLights(At-FVector(0.,0.,Radius*.54),Radius*1.07,AquilaOrbitArt::Amber,-Time);
    if (Deck!=ApproachView && Key!=HullInfo) return;
    if (Key==Visit+Industry || Key==Visit+Logistics)
        DockSeal(Key,{-774.,At.Y,-43.},46.,Hint);
    else if (Key==Visit+Concourse) DockSeal(Key,{-219.,0.,-26.},44.,Hint);
    else if (Key==Visit+Construction || Key==Visit+Navigation)
        DockSeal(Key,{-11.,At.Y,-67.},44.,Hint);
    else if (Key==Visit+Pier) DockSeal(Key,{-855.,-104.,-13.},13.,Hint);
    else if (Key==Visit+Outfitting || Key==HullInfo)
    {
        const int32 Tier=Yard.Bases.FindChecked(Region).Fit.Tier;
        const double Length=DockArt::HullLength(Tier);
        const auto Pose=DockArt::Attitude(Tier);
        const double Hand=Tier==3 ? -1. : 1.;
        DockSeal(Key,At+Pose.Quaternion().GetRightVector()*Hand*Length*.14,Length*.081,Hint,
            Pose.Yaw+Hand*90.,14.);
    }
}

void AAquilaAtlas::DockProp(int32 Key,int32 Kind,FVector At,double Radius,const FString& Hint,bool Lit)
{
    const bool Still=AquilaInspection::ReducedMotion();
    const double Open=Still ? 1. : FMath::SmoothStep(0.,1.,double(OpenTime));
    if (Open<.01) return;
    At.Z-=Radius*1.2*(1.-Open);
    if (!Still) At.Z+=Radius*.045*FMath::Sin(Time*1.7+Key);
    const bool Hover=Focus==Key;
    const double R=Radius*Open;
    const double Spin=Still || Kind==DockArt::Add || Kind==DockArt::Minus || Kind==DockArt::Return ? 0. :
        FMath::Sin(Time*.74+Key)*12.;
    Stage->Prop(Kind,At,R,Spin,Lit || Hover);
    // The tool and its control shoe share the same pose. Highlighting never moves the target.
    if (Open>.78)
    {
        const FQuat Turn=FRotator(0.,Spin,0.).Quaternion();
        const bool Flat=Kind==DockArt::Add || Kind==DockArt::Minus || Kind==DockArt::Return;
        const double Depth=Flat ? .22 : Kind==DockArt::Mill ? .845 : Kind==DockArt::Crate ? .55 : .68;
        const FVector Foot=At+Turn.RotateVector(FVector(-Depth,0.,Flat ? -.24 : -.31)*R);
        // End the brace inside the socket. Its upper edge must stay behind the tilted inscription.
        constexpr double Setback=.14;
        Metal(AquilaOrbitArt::Steel,Foot+Turn.GetForwardVector()*((Depth+Setback)*R*.5),
            FVector(Depth-Setback,.394,.23)*R,Turn);
        const FString Info=Notice>0.f && Key==LastDockOrder ? Hint+TEXT("\n")+Feedback : Hint;
        DockSeal(Key,Foot,(Flat ? .57 : .455)*R,Info,180.+Spin,21.);
    }
    DrawDockLights(At-FVector(0,0,R*.84),R*.84,Lit ? AquilaOrbitArt::Mint : AquilaOrbitArt::Ice,Time+Key);
    if (Open>.78) DockTarget(Key,At,Radius,Hint);
}

void AAquilaAtlas::DrawPort()
{
    if (!Stage) return;
    const FAquilaBase* Base=Yard.Bases.Find(Region);
    Stage->YardEye=Eye;
    if (Base && Deck==Construction && (HullPass>=0. || (Course<=0.f && bAutoFrame)) && !bPortFault && !Mode->bCargoFault)
    {
        // Keep one uninterrupted planetary horizon from the open floor to the berth.
        const auto World=AquilaAtlas::Describe(Region,Star,Planet);
        Stage->StartFrame(World,Time,Eye);
        Stage->DrawHorizon(Eye,World);
        DrawConstruction(*Base);
        Stage->FinishFrame();
        return;
    }
    Stage->RenderYard(AquilaAtlas::Describe(Region,Star,Planet),Base,Time);
    if (Base) DrawTank(*Base,FDateTime::UtcNow().ToUnixTimestamp());
    if (bPortFault || Mode->bCargoFault)
    {
        DockProp(Menu,DockArt::Vault,{-620.,0.,129.},92.,TEXT("Menu / Save blocked. Reopen extraction."),false);
        return;
    }
    if (Base && Deck==Muster) { DrawMuster(); return; }
    if (Base && Deck==Construction) { DrawConstruction(*Base); return; }
    // Keep the other districts reachable when a spectator flies away from a close camera.
    if (Deck==ApproachView || (!bAutoFrame && Base && Deck!=Concourse))
    {
        if (!Base)
        {
            DockProp(FoundBase,DockArt::Tower,{0.,0.,236.},161.,TEXT("Found base  /  Cutter + 15"));
            Nodes.Add({FoundBase,{0.,0.,14.},208.,208.,TEXT("Found base")});
            DockProp(Visit+Navigation,DockArt::Orrery,{0.,671.,138.},109.,TEXT("Charts"));
            return;
        }
        const int32 Tier=Base->Fit.Tier;
        const bool Ready=Base->Fleet[Tier]>0;
        // Select the actual hull, district, central deck or module, without an icon covering it.
        DockTarget(Visit+Concourse,{0.,0.,-22.},228.,TEXT("Station"));
        if (Ready && Deck!=Outfitting)
        {
            const FString Tip=FString::Printf(TEXT("Fit %s  %d"),FAquilaRaidFit::Name(Tier),Base->Berths[Tier][0]);
            const FVector Centre=DockArt::Anchor(Tier);
            const FRotator Pose=DockArt::Attitude(Tier);
            const double Length=DockArt::HullLength(Tier);
            DockTarget(Visit+Outfitting,Centre,Length*.21,Tip);
            for (double S : {-1.,1.})
            {
                const FVector Offset=Pose.Vector()*(S*Length*.324);
                Nodes.Add({Visit+Outfitting,Centre+Offset,Length*.165,Length*.165,Tip});
            }
        }
        if (Deck!=Pier) DockTarget(Visit+Pier,{-828.,-106.,5.},55.,TEXT("Service pier"));
        if (Deck!=Industry)
        {
            DockTarget(Visit+Industry,{-676.,-411.,40.},126.,TEXT("Recycler"));
            Nodes.Add({Visit+Industry,{-767.,-260.,89.},85.,85.,TEXT("Recycler")});
        }
        if (Deck!=Logistics) DockTarget(Visit+Logistics,{-676.,411.,40.},126.,TEXT("Freight"));
        if (Deck!=Construction) DockTarget(Visit+Construction,{97.,-655.,107.},183.,TEXT("Shipyard"));
        if (Deck==ApproachView)
        {
            DockProp(TimberDeck,DockArt::SurveyRobot,{-734.,278.,214.},73.,TEXT("K   /   Dropship Kestrel\nTimber missions"));
            // A stamped K on the stand, with the normal inspection seal for the contract name.
            if (OpenTime>.78f)
            {
                Stage->Shape(AquilaOrbitArt::Slate,{-780.,277.,139.},{11.,65.,51.});
                Stage->Segment(AquilaOrbitArt::Mint,{-787.,266.,123.},{-787.,266.,155.},5.);
                for (double Side : {-1.,1.})
                    Stage->Segment(AquilaOrbitArt::Mint,{-787.,266.,139.},{-787.,290.,139.+16.*Side},5.);
            }
        }
        if (Deck!=Navigation) DockTarget(Visit+Navigation,{97.,655.,107.},183.,TEXT("Charts"));
        for (int32 I=0; I<16; ++I)
        {
            const double Angle=UE_TWO_PI*I/16.;
            Nodes.Add({Visit+Concourse,{577.*FMath::Cos(Angle),577.*FMath::Sin(Angle),-93.},115.,115.,TEXT("Station")});
        }
        if (!Ready && Deck==ApproachView) DockProp(Visit+Construction,DockArt::Wrench,{0.,0.,309.},130.,TEXT("Rebuild"));
        if (Deck==ApproachView && (Base->Recovered&~Base->Installed))
        {
            for (int32 I=0; I<2; ++I)
                if ((Base->Recovered&~Base->Installed)&(1<<I))
                    DrawDockLights({-676.,I ? 411. : -411.,108.},91.+9.*FMath::Sin(Time*3.),AquilaOrbitArt::Amber,Time);
        }
        // The last ship sends sealed cases down to a receiving pallet. A broken red light
        // marks an empty berth after a loss. These visuals never create new inventory.
        if (!Outcome.IsEmpty() && Deck==ApproachView)
        {
            using namespace AquilaOrbitArt;
            const FVector Ramp(-644.,0.,-4.);
            Stage->Shape(Dark,Ramp,{96.,264.,28.});
            for (double Side : {-1.,1.})
                Stage->Shape(ReturnedCases<0 ? Scarlet : Mint,Ramp+FVector(-52.,79.*Side,0.),{8.,99.,8.});
            if (ReturnedCases<0)
            {
                for (double S : {-1.,1.})
                    Stage->Segment(Scarlet,Ramp+FVector(0.,-41.*S,17.),Ramp+FVector(0.,41.*S,85.),9.);
            }
            for (int32 I=0; I<FMath::Min(10,ReturnedCases); ++I)
            {
                const double T=FMath::SmoothStep(0.,1.,(Time-ArrivalTime-I*.14)/1.07);
                const FVector Dock=Ramp+FVector(0.,47.*(I%5-2),37.+41.*(I/5));
                const FVector P=FMath::Lerp(DockArt::Anchor(Tier)-FVector(0.,0.,DockArt::HullLength(Tier)*.08),Dock,T);
                if (T>.01) Stage->Prop(DockArt::Crate,P,36.,90.*(1.-T),true);
            }
            // Click through to the starboard observatory for the route out to the vault.
            const FVector Receipt=Ramp+FVector(0.,0.,46.);
            Nodes.Add({Manifest,Receipt,93.,93.,Outcome});
            DockSeal(Manifest,Ramp+FVector(-57.,0.,0.),32.,Outcome);
        }
        if (Deck==ApproachView) return;
    }
    if (Deck==Concourse || Deck==Navigation) DrawServices(Base);
    else if (Base)
    {
        if (Deck==Industry || Deck==Logistics) DrawModules(*Base);
        if (Deck==Outfitting) DrawFitting(*Base);
    }
}

void AAquilaAtlas::DrawTank(const FAquilaBase& Base,int64 Now)
{
    // Six physical sight glasses on the feed pipe. Each collar means one complete unit.
    using namespace AquilaOrbitArt;
    const FVector Foot(-767.,-260.,-31.);
    const int32 Held=Base.Production(Now);
    const int32 Ready=Held/AquilaShipyard::SecondsPerSupply;
    const bool Online=Base.Installed&AquilaShipyard::Recycler;
    Stage->Segment(Dark,Foot,{-700.,-410.,-45.},37.);
    Stage->Shape(Dark,Foot,{112.,106.,57.});
    Stage->Shape(Alloy,Foot+FVector(0.,0.,31.),{96.,88.,13.});
    for (int32 I=0; I<6; ++I)
    {
        const FVector P=Foot+FVector(0.,0.,43.+26.*I);
        const double Part=FMath::Clamp(double(Held)/AquilaShipyard::SecondsPerSupply-I,0.,1.);
        // Opaque metal behind, exposed fill on the outside. Visible all around the tank.
        for (int32 J=0; J<12; ++J)
        {
            const FQuat Turn(FVector::UpVector,J*UE_TWO_PI/12.);
            const FVector Out=Turn.GetForwardVector();
            Stage->Shape(Dark,P+Out*29.+FVector(0.,0.,10.),{9.,17.,26.},Turn);
            Stage->Shape(Alloy,P+Out*35.,{8.,21.,3.5},Turn);
            if (Part>0.) Stage->Shape(Part>=1. ? Mint : Amber,P+Out*34.+FVector(0.,0.,2.+11.*Part),
                {4.,18.1,22.*Part},Turn);
        }
        Stage->Shape(Part>=1. ? White : Online ? Ice : Alloy,P+FVector(-39.,0.,0.),{6.,14.,3.});
    }
    for (double Side : {-1.,1.})
        Stage->Segment(Dark,Foot+FVector(0.,39.*Side,32.),Foot+FVector(0.,39.*Side,204.),8.);
    Stage->Shape(Alloy,Foot+FVector(0.,0.,201.),{79.,85.,11.});
    Stage->Shape(Ready ? Mint : Dark,Foot+FVector(0.,0.,210.),{62.,63.,6.});
    if (Ready)
    {
        const double Motion=AquilaInspection::ReducedMotion() ? 0. : Time;
        const FVector Cargo=Foot+FVector(0.,0.,247.+6.*FMath::Sin(Motion*2.));
        Stage->Prop(DockArt::Crate,Cargo,40.,Motion*37.,true);
        if (Deck==Industry && !bPortFault && !Mode->bCargoFault) Nodes.Add({CashSupply,Cargo,40.,40.,TEXT("Collect")});
    }
    if (Discharge>0.f && !AquilaInspection::ReducedMotion())
    {
        const double U=FMath::SmoothStep(0.,1.,1.-Discharge);
        const FVector Load=FMath::Lerp(Foot+FVector(0,0,247),FVector(-160.,-30.,-30.),U);
        Stage->Prop(DockArt::Crate,Load+FVector(0.,0.,FMath::Sin(U*UE_DOUBLE_PI)*163.),31.,Time*60.,true);
    }
}

void AAquilaAtlas::DrawModules(const FAquilaBase& Base)
{
    const bool Relay=Deck==Logistics;
    const int32 Bit=Relay ? AquilaShipyard::Relay : AquilaShipyard::Recycler;
    const bool Owned=Base.Recovered&Bit, On=Base.Installed&Bit;
    const FVector Mount(-676.,Relay ? 411. : -411.,62.);
    const int32 Key=Owned ? (Relay ? FitRelay : FitRecycler) : EmptySocket;
    FString Tip= !Owned ? (Relay ? TEXT("Needs blue cargo") : TEXT("Needs green cargo")) :
        On ? (Relay ? TEXT("Store relay") : TEXT("Store recycler")) : (Relay ? TEXT("Install relay") : TEXT("Install recycler"));
    if (Owned) Tip+=Relay ? (On ? TEXT("\nFuture trips take 2 shifts") : TEXT("\nFuture trips take 1 shift")) :
        (On ? TEXT("\nPauses production / keeps stock") : TEXT("\n1 supply per minute"));
    if (On)
    {
        DockTarget(Key,Mount,103.,Tip);
        DockSeal(Key,{-774.,Mount.Y,-43.},36.,Tip);
    }
    else Nodes.Add({Key,Mount,98.,98.,Tip});
    // A loose part rises beside the socket. Once fitted, click the real machine to remove it.
    const FVector Rack(-765.,Relay ? 592. : -601.,124.);
    if (!On) DockProp(Key,Owned ? (Relay ? DockArt::Dish : DockArt::Mill) : DockArt::Crate,Rack,63.,Tip,Owned);
    if (!Owned) DrawDockLights(Rack,66.,Relay ? AquilaOrbitArt::Blue : AquilaOrbitArt::Mint,Time);
    if (!Relay)
    {
        const int32 Seconds=Base.Production(FDateTime::UtcNow().ToUnixTimestamp());
        const int32 Count=Seconds/AquilaShipyard::SecondsPerSupply;
        const int32 Period=AquilaShipyard::SecondsPerSupply;
        FString Meter=Count ? FString::Printf(TEXT("Collect %d  /  %d after"),Count,Base.Stock+Count) :
            FString::Printf(TEXT("Stock %d"),Base.Stock);
        if (Base.Stock>AquilaShipyard::MaxStock-Count) Meter=TEXT("Make room in local stock");
        if (Seconds>=AquilaShipyard::BufferSeconds) Meter+=TEXT("\nTank full / production stopped");
        else if (On) Meter+=FString::Printf(TEXT("\nNext supply in %d s"),Period-Seconds%Period);
        else Meter+=TEXT("\nProduction paused");
        DockTarget(Count ? CashSupply : Tank,{-767.,-260.,89.},77.,Meter);
        DockSeal(Count ? CashSupply : Tank,{-813.,-276.,89.},24.,Meter,203.,14.);
        for (double Z : {27.,150.}) Nodes.Add({Count ? CashSupply : Tank,{-767.,-260.,Z},50.,50.,Meter});
        if (Count) DrawDockLights({-767.,-260.,196.},48.,AquilaOrbitArt::Mint,Time);
        DockProp(ExitDeck,DockArt::Return,{-848.,-587.,16.},35.,TEXT("Station"));
    }
    else
    {
        if (Yard.Days)
        {
            DockProp(FreightInfo,DockArt::Tug,{-823.,192.,81.},75.,
                FString::Printf(TEXT("%s  /  %d shifts"),*AquilaAtlas::Region(Yard.To),Yard.Days));
        }
        else if (FreightTarget!=INDEX_NONE)
        {
            const auto& Target=Yard.Bases.FindChecked(FreightTarget);
            DockProp(PortNext,DockArt::Planetary,{-781.,188.,143.},55.,
                AquilaAtlas::Region(FreightTarget)+TEXT("\n")+Target.FleetBrief());
            DockProp(Freight,DockArt::Tug,{-868.,234.,44.},66.,
                FString::Printf(TEXT("Send 4 / 2 fuel / %d shift%s\nHere / %s\n%s / %d to %d"),Base.FreightShifts(),
                    On ? TEXT("") : TEXT("s"),*Base.StockAfter(6),*AquilaAtlas::Region(FreightTarget),Target.Stock,Target.Stock+4),
                Base.Stock>=6 && Target.Stock<=AquilaShipyard::MaxStock-4);
        }
        else DockProp(FreightInfo,DockArt::Tug,{-823.,178.,81.},75.,TEXT("Needs another base"),false);
        DockProp(ExitDeck,DockArt::Return,{-915.,525.,17.},40.,TEXT("Station"));
    }
}
