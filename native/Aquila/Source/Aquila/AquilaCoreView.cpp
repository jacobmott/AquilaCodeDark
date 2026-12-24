#include "AquilaAtlas.h"
#include "AquilaTune.h"
#include "AquilaGameMode.h"
#include "AquilaInspection.h"
#include "AquilaRobotPress.h"
#include "Components/TextRenderComponent.h"

namespace
{
constexpr double BuildSeconds=5.;
}

void AAquilaAtlas::UpdatePresses()
{
    // Only a completed assembly consumes its preloaded kit. Leaving the game
    // mid-build leaves that kit intact. Both arms may finish on the same tick.
    for (int32 I=0; I<FAquilaCargo::RobotCount; ++I)
    {
        if (Assembling[I]<0. || Time-Assembling[I]<BuildSeconds) continue;
        Assembling[I]=-1.;
        if (!Mode->bCargoFault && !Mode->Cargo.HasRobot(I))
            Mode->bCargoFault=!Mode->Cargo.FinishRobot(I);
    }
}

void AAquilaAtlas::CoreLight(FVector Center,double Radius,FQuat Face)
{
    using namespace AquilaOrbitArt;
    const double T=AquilaInspection::ReducedMotion() ? 0. : Time;
    const auto Block=[&](int32 Paint,FVector P,FVector Size,FQuat Q)
    {
        Metal(Paint,Center+Face.RotateVector(P*Radius),Size*Radius,Face*Q);
    };
    // Three tilted gimbals, each with its own drive wheel and indexing teeth.
    // Local X points out of the stand. Keep the open centres clear of the pulse.
    for (int32 J=0;J<3;++J)
    {
        const FQuat Axis=FQuat(FVector::ForwardVector,J*2.0944+T*.19)*
            FQuat(FVector::UpVector,J==0 ? .19 : .87+.12*FMath::Sin(T+J));
        const double R=1.-J*.116;
        for (int32 I=0;I<36;++I)
        {
            const double Angle=I*UE_DOUBLE_PI/18.+T*(J==1 ? -.31 : .21);
            const FQuat Q=Axis*FQuat(FVector::ForwardVector,Angle);
            FVector At=Q.GetUpVector()*R;
            Block(I%9==0 ? Alloy : Steel,At,{.091,R*.164,.072},Q);
            if (I%9!=8)
                Block(J==1 ? Amber : Ice,At+Q.GetForwardVector()*.048,{.013,R*.148,.02},Q);
            if (I%9==0)
            {
                Block(Dark,At,{.177,.102,.161},Q);
                Block(Alloy,At+Q.GetForwardVector()*.088,{.044,.123,.078},Q);
                Block(Mint,At+Q.GetForwardVector()*.115,{.013,.081,.03},Q);
            }
        }
    }
    // Conductive cage around a bright crystal. Sparks travel between junctions.
    const FQuat Turn=FRotator(12.,T*22.,-13.+T*13.).Quaternion();
    auto Point=[&](int32 I,int32 Side)
    {
        const double A=I*UE_DOUBLE_PI/4.+Side*.19635;
        return Turn.RotateVector(FVector(.44*FMath::Cos(A),.44*FMath::Sin(A),Side*.255));
    };
    for (int32 I=0;I<8;++I) for (int32 S:{-1,1})
    {
        const FVector A=Point(I,S);
        Block(White,A,FVector(.052),Turn);
        for (const FVector& B:{Point(I+1,S),Point(I,-S),Turn.RotateVector({0.,0.,S*.58})})
        {
            if (S<0 && B.Equals(Point(I,-S))) continue;
            Block(I%2 ? Blue : Ice,(A+B)*.5,{(B-A).Size(),.012,.012},(B-A).ToOrientationQuat());
        }
        const FVector B=Point(I+1,S);
        Block(Mint,FMath::Lerp(A,B,FMath::Frac(T*.62+I*.25)),FVector(.025),Turn);
    }
    const double Pulse=.304+.017*AquilaTune::Scale(AquilaTune::PortPulse)*FMath::Sin(T*2.1);
    for (int32 I=0;I<3;++I)
        Block(I==0 ? White : Ice,{},FVector(Pulse*(I==0 ? .97 : 1.)),Turn*FRotator(0.,I*45.,I*30.).Quaternion());
}

void AAquilaAtlas::CoreStand()
{
    using namespace AquilaOrbitArt;
    const FVector Center(-525.,0.,-65.);
    const FQuat Face=(FVector(-1220.,0.,270.)-Center).ToOrientationQuat();
    const FVector Up=Face.GetUpVector(), Forward=Face.GetForwardVector();
    const FVector Base=Center-Up*42.;
    const FString Hint=TEXT("You are the ship's AI core.\nBuild a scout and a cargo robot.\nSupply a fighter at the mill.");
    Nodes.Add({ShipCore,Center,55.,69.,Hint});
    Tools->Segment(Steel,Base,{Base.X,0.,-393.},35.);
    Metal(Dark,Base,{94.,97.,15.},Face);
    Metal(Alloy,Base+Up*5.,{98.,104.,5.},Face);
    Metal(Focus==ShipCore ? Amber : Ice,Base+Up*9.,{95.,92.,3.},Face);
    Metal(Slate,Base+Forward*38.-Up*7.,{22.,44.,37.},Face);
    Etch(ShipCore,Base+Forward*49.-Up*7.,Face,32.,Hint);
    CoreLight(Center+Up*8.,36.,Face);
}

void AAquilaAtlas::DrawCore()
{
    using namespace AquilaOrbitArt;
    Nodes.Reset();
    PrepareTools();
    TextCount=0;
    const bool Steady=AquilaInspection::ReducedMotion();
    const double T=Steady ? 0. : Time;
    Eye={-482.,17.*FMath::Sin(T*.25),126.+6.*FMath::Cos(T*.38)};
    Look=(FVector(0.,0.,65.)-Eye).Rotation();
    Tools->DrawHorizon(Eye,AquilaAtlas::Describe(0,0,0));
    const FVector Hub(32.,0.,107.);
    const FQuat Front=FRotator(0.,180.,0.).Quaternion();
    CoreLight(Hub,84.,Front);
    Metal(Slate,{80.,0.,-88.},{790.,860.,23.});
    for (int32 I=0; I<32; ++I)
    {
        const FQuat Turn(FVector::UpVector,I*UE_DOUBLE_PI/16.);
        const FVector Rim=FVector(32.,0.,-22.)+Turn.RotateVector({82.,0.,0.});
        Metal(Steel,Rim,{29.,15.,46.},Turn);
        Metal(I%4==0 ? Amber : Ice,Rim+FVector(0.,0.,24.),{15.,10.,2.},Turn);
    }
    Metal(Dark,{32.,0.,-40.},{156.,154.,68.});
    Metal(Steel,{32.,0.,-5.},{92.,92.,8.});
    Metal(Ice,{32.,0.,1.},{64.,64.,4.});
    // Return and cargo are physical instruments on the crossbar, clear of both presses.
    int64 Sealed=0;
    for (int32 Count : Mode->Cargo.Boxes) Sealed+=Count;
    const FString HoldHint=Mode->bCargoFault ? TEXT("Treasure Room\nCheck your cargo.") :
        FString::Printf(TEXT("Treasure Room\nSealed crates: %lld"),Sealed);
    for (double Side:{-1.,1.})
    {
        const FVector Post(-86.,Side*68.,-4.);
        Tools->Segment(Steel,Post,Post-FVector(0.,0.,74.),15.);
        const bool Back=Side<0.;
        Instrument(Back ? CoreBack : CargoHatch,Post,28.,Back ? AquilaDockArt::Return : AquilaDockArt::Vault,
            Back ? TEXT("Back to dispatch  [Esc]") : HoldHint,!Back && Sealed>0 && !Mode->bCargoFault,
            (Eye-Post).ToOrientationQuat());
    }
    const FVector Mill(-86.,0.,-4.);
    const auto& Hold=Mode->Cargo;
    Instrument(Workshop,Mill,29.,AquilaDockArt::Mill,
        TEXT("Fighter workshop\nMill a magazine. Assign the crew.\nLose robots? Rebuild here at the presses."),
        Hold.CanMake(FAquilaCargo::MagazineJob) || Hold.LoadState()!=FAquilaCargo::Empty,(Eye-Mill).ToOrientationQuat());
    for (int32 I=0; I<FAquilaCargo::RobotCount; ++I)
    {
        const bool Freight=I==FAquilaCargo::Hauler;
        const double Side=Freight ? 1. : -1.;
        const FVector Base(-11.,Side*191.,19.);
        const FQuat Face=FRotator(0.,180.+Side*19.,0.).Quaternion();
        const int32 Key=Freight ? FreightPress : ScoutPress;
        const int32 Hue=Freight ? Amber : Ice;
        const bool Built=Mode->Cargo.HasRobot(I);
        const bool Rebuilding=Hold.Order()==I;
        const bool Busy=Assembling[I]>=0. || Rebuilding;
        const double Progress=Rebuilding ? Hold.Progress() : Busy ? (Time-Assembling[I])/BuildSeconds : Built ? 1. : 0.;
        const bool OnJob=Mode->Cargo.Job!=INDEX_NONE;
        const bool Locked=Mode->bCargoFault || Hold.CrewBusy() ||
            (Built && (OnJob || (!Freight && (Assembling[1]>=0. || Hold.Order()==FAquilaCargo::Hauler))));
        const bool Away=Freight && Built && Mode->Cargo.Job==0;
        const double Trip=Away ? 1.-Mode->Cargo.Remaining/Mode->Cargo.Duration : 0.;
        const double Phase=Away ? Trip : Progress;
        const int32 Edge=Mode->bCargoFault ? Scarlet : Focus==Key ? White :
            (Built && !Locked) || Hold.CanMake(I) ? Mint : Hold.NeedsReplacement(I) && !Busy ? Scarlet : Hue;
        const FVector Center=Base+FVector(0.,0.,61.);
        FString Hint=Freight ? TEXT("Cargo robot") : TEXT("Scout");
        if (Mode->bCargoFault) Hint+=TEXT("\nStorage unavailable. Reopen the core.");
        else if (Rebuilding) Hint+=FString::Printf(TEXT("\nReplacement paid / %.1f s left"),Hold.WorkRemaining());
        else if (Hold.NeedsReplacement(I))
        {
            Hint+=TEXT(" lost.\nReplacement / 5 seconds.")+Hold.Recipe(I);
            Hint+=Hold.CanMake(I) ? TEXT("\nSelect press to rebuild.") :
                Hold.Order()!=INDEX_NONE ? TEXT("\nOther press in use.") : TEXT("\nOpen more crates.");
        }
        else if (Hold.CrewBusy()) Hint+=Hold.LoadState()==FAquilaCargo::Deployed ?
            TEXT("\nOn expedition. Return through the gate.") : TEXT("\nAssigned to fighter. Check the mill.");
        else if (Busy) Hint+=FString::Printf(TEXT("\nStarter kit / %.1f s left"),FMath::Max(0.,(1.-Progress)*BuildSeconds));
        else if (!Built) Hint+=Freight ? TEXT("\nBuild from the loaded kit.\nBrings a sealed crate from Vale.") :
            TEXT("\nBuild from the loaded kit.\nSee through its camera and drive.");
        else if (Away) Hint+=FString::Printf(TEXT("\nVale / 1 sealed crate\nDocking in %.1f s"),Hold.Remaining);
        else if (Locked) Hint+=OnJob ? FString::Printf(TEXT("\nCargo returns in %.1f s"),Hold.Remaining) :
            FString(TEXT("\nWaiting for the cargo robot."));
        else Hint+=Freight ? TEXT("\nSend to Vale. One crate in 9 seconds.\nOpen it in the Treasure Room.") :
            TEXT("\nLink to its eye. M takes control.\nWASD drives. P changes camera.");
        Nodes.Add({Key,Center,80.,97.,Hint});
        Metal(Dark,Base-FVector(0.,0.,48.),{126.,159.,61.},Face);
        Metal(Steel,Base-FVector(0.,0.,22.),{129.,164.,14.},Face);
        Metal(Edge,Base-FVector(0.,0.,14.),{126.,157.,3.},Face);
        const FVector Panel=Base+Face.GetForwardVector()*64.-FVector(0.,0.,39.);
        Etch(Key,Panel,Face,27.,Hint);
        for (int32 J=0; J<12; ++J)
        {
            const double Y=(J<6 ? -1. : 1.)*(23.+(J%6)*9.);
            const int32 Step=J%6;
            const double Fill=FMath::Clamp(Phase*6.-Step,0.,1.);
            const bool Active=(Busy || Away) && Fill>0. && Fill<1.;
            Metal(Fill>=1. ? Edge : Active ? White : Alloy,Panel+Face.GetRightVector()*Y,
                {3.,5.,(Active ? 6.+Fill*6. : 12.)*AquilaTune::Scale(AquilaTune::PortPress)},Face);
        }
        // The amber crate follows the shuttle timer. Only the hold can award it.
        AquilaRobotPress::Draw([&](int32 Paint,FVector P,FVector Size,FQuat Turn)
        {
            Metal(Paint,Base+Face.RotateVector(P*76.),Size*76.,Face*Turn);
        },Hold.CrewBusy() ? 0. : Progress,T,Freight,Steady);
        const FVector Outlet(32.,Side*73.,60.);
        const FVector End=Base+FVector(0.,-Side*55.,2.);
        Tools->Segment(Steel,Outlet,End,7.);
        Tools->Segment(Hue,Outlet-FVector(4.,0.,0.),End-FVector(4.,0.,0.),2.);
        if (!Steady && (Busy || Away))
            Metal(White,FMath::Lerp(Outlet,End,FMath::Frac(T*1.9)),FVector(6.));
        if (Away)
        {
            // The miniature tug carries the case to the loading fork. A short
            // illuminated rail takes it from there to the physical hold control.
            const FVector Grip=Base+Face.RotateVector({64.,0.,63.});
            const FVector Sill(-96.,68.,28.);
            const FVector ArrivalPoint=Grip+FVector(0.,54.,38.);
            const double Delivery=Steady ? 0. : FMath::SmoothStep(.76,.99,Trip);
            const double Dock=Steady ? 1. : FMath::SmoothStep(.01,.53,Trip);
            const double Release=Steady ? 0. : FMath::SmoothStep(.53,.68,Trip);
            const FVector Route=FMath::Lerp(FVector(128.,475.,238.),ArrivalPoint,Dock);
            const FVector Transfer=FMath::Lerp(Route,Grip,Release);
            const FVector Load=FMath::Lerp(Transfer,Sill,Delivery);
            const FVector RailOffset(0.,0.,-17.);
            Tools->Segment(Steel,Grip+RailOffset,Sill+RailOffset,5.);
            Tools->Segment(Amber,Grip+RailOffset+FVector(0.,0.,3.),Sill+RailOffset+FVector(0.,0.,3.),1.);
            const FVector Tow=Route+FVector(0.,0.,29.+110.*Release);
            if (!Steady && Trip<.68) Tools->Prop(AquilaDockArt::Tug,Tow,32.,0.,true,Face);
            Tools->Prop(AquilaDockArt::Crate,Load,29.,0.,true);
        }
    }
    ShowReading();
    Tools->FinishFrame();
    for (int32 I=TextCount;I<Words.Num();++I) Words[I]->SetVisibility(false);
}
