#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"

namespace AquilaIron
{
using namespace AquilaOrbitArt;
using Draw=TFunctionRef<void(int32,FVector,FVector,FQuat)>;

// The machine follows the landing clock. The bay, quarter turn and drift make
// one continuous route. Back out in the same wheel tracks with the bin full.
struct Miner
{
    static constexpr double Bend=7., Arc=Bend*UE_DOUBLE_PI*.5;
    static constexpr double Distance=20.+Arc+37.75;
    FVector At;
    FQuat Face;
    double Travel,Reach,Spin;
    explicit Miner(int32 Tick,int32 Trip,bool Defended)
    {
        auto Progress=[](double U)
        {
            const double V=FMath::Clamp(U,0.,1.);
            return (V<.1 ? 5.*V*V : V>.9 ? .9-5.*(1.-V)*(1.-V) : V-.05)/.9;
        };
        Travel=Distance*(Progress((Tick-310.)/250.)-Progress((Tick-721.)/239.));
        const double Angle=FMath::Clamp((Travel-20.)/Bend,0.,UE_DOUBLE_HALF_PI);
        Face=FQuat(FVector::UpVector,-Angle);
        At={-43.+FMath::Min(20.,Travel)+Bend*FMath::Sin(Angle),
            -4.65-Bend*(1.-FMath::Cos(Angle))-FMath::Max(0.,Travel-20.-Arc),
            .12+.035*(1.-FMath::SmoothStep(11.,19.,Travel))};
        Reach=(1.+Trip*(Defended ? .45 : .59))*(FMath::SmoothStep(553.,589.,double(Tick))-FMath::SmoothStep(686.,716.,double(Tick)));
        Spin=FMath::Clamp(Tick-553.,0.,161.)*.39;
    }
    FVector Local(double X,double Y,double Z) const { return At+Face.RotateVector({X,Y,Z}); }
};

static void Brace(Draw Part,FVector A,FVector B,double Width,int32 Paint)
{
    const FVector Span=B-A;
    Part(Paint,(A+B)*.5,{Span.Size(),Width,Width},Span.ToOrientationQuat());
}

static void Lining(Draw Part)
{
    // Rock bolts, a pair of service pipes and an amber string of lamps run
    // through the mouth. The marker strip along the return side is blue.
    for (double S : {-1.,1.})
    {
        const double X=-16.+S*4.85;
        for (double Z : {.57,.88})
            Brace(Part,{X,-23.8,Z},{X,-52.,Z},.19,Steel);
        for (int32 I=0;I<5;++I)
        {
            const double Y=-24.-I*6.;
            const FVector Foot(X,Y,.12),Elbow(X,Y,4.33),Crown(-16.+S*2.85,Y,6.2);
            Brace(Part,Foot,Elbow,.39,Slate);
            Brace(Part,Elbow,Crown,.45,Steel);
            Brace(Part,Crown,{-16.,Y,6.2},.37,Steel);
            Brace(Part,Foot-FVector(S*.2,.18,0.),Elbow-FVector(S*.2,.18,0.),.096,Alloy);
            for (double H : {.31,1.34,4.21})
                Part(Steel,{X,Y,H},{.67,.64,.4},FQuat::Identity);
            Part(Slate,{X-.33*S,Y,3.54},{.34,.74,1.06},FQuat::Identity);
            Part(Lamp,{X-.49*S,Y,3.57},{.11,.57,.78},FQuat::Identity);
            for (int32 J=0;J<3;++J)
                Part(Steel,{X-.56*S,Y,3.31+J*.26},{.06,.68,.047},FQuat::Identity);
            Part(S==1 ? Ice : Amber,{X-.36*S,Y,1.32},{.055,.56,.13},FQuat::Identity);
        }
        for (int32 K=0;K<13;++K)
        {
            Part(Slate,{-16.+S*2.03,-21.-K*2.42,.134},{.21,2.39,.025},FQuat::Identity);
            Part(Amber,{-16.+S*2.03,-21.-K*2.42,.157},{.08,.59,.025},FQuat::Identity);
        }
    }
    // Oversize split chevron and hanging safety beam at the entrance.
    Part(Slate,{-16.,-23.83,6.28},{6.53,.72,1.05},FQuat::Identity);
    for (int32 K=-5;K<=5;++K)
        Part(Amber,{-16.+.54*K,-23.46,6.26},{.21,.04,.74},FQuat(FVector::RightVector,K>0 ? -.48 : .48));
    Part(Pearl,{-16.,-23.65,5.69},{2.7,.23,.14},FQuat::Identity);
}

static void IronFace(Draw Part,int32 Tick,bool Quiet,int32 Trip,bool Defended,bool Lost)
{
    // The seam ends at Y=-54. Leave enough stone behind each socket for
    // three strokes without putting the final contact behind the terrain.
    const double Cut=FMath::SmoothStep(586.,683.,double(Tick));
    const double Depth=Trip+Cut;
    const double Contact=-52.67-Trip*(Defended ? .45 : .57);
    FRandomStream Scatter(1809);
    for (int32 K=0;K<86;++K)
    {
        const double X=Scatter.FRandRange(-4.f,4.f);
        const double Z=Scatter.FRandRange(.4f,5.4f);
        const double Thickness=Scatter.FRandRange(.57f,1.12f);
        const bool Vein=FMath::Abs(Z-1.89-.51*X)<.8;
        const double Bite=Depth*
            (1.-FMath::SmoothStep(.46,1.68,FVector2D(X,Z-1.84).Size()));
        const FVector P(-16.+X,-53.69+Thickness*.42-Bite*(Defended ? .46 : .65),Z);
        const FQuat Tilt=FRotator(21.+K*7.,K*14.,38.+K*3.).Quaternion();
        Part(Vein ? Steel : K%2 ? Slate : Dark,P,{1.04,Thickness,1.2},Tilt);
        if (Vein)
        {
            const FQuat Ore=FRotator(25.+K%9,11.-K%17,17.).Quaternion();
            for (int32 I=0;I<3;++I)
                Part((K+I)%7 ? Alloy : Amber,P+FVector(.14*I,.51,.18*I-.21),
                    {.56-.05*I,.22,.085+.028*(K%3)},Ore);
        }
    }
    Part(Dark,{-16.,-53.37-Depth*(Defended ? .40 : .57),1.92},{1.72,1.18,1.7},FQuat::Identity);
    if (Lost) return;
    if (Tick>=585 && Tick<=686)
        for (int32 I=0;I<12;++I)
        {
            const double A=UE_DOUBLE_PI*I/6.;
            Part(I%3 ? Amber : Lamp,{-16.+.39*FMath::Cos(A),Contact-Cut*.22,1.93+.39*FMath::Sin(A)},
                {.14,.19,.094},FQuat(FVector::RightVector,-A));
        }
    if (Tick<585 || Tick>686 || Quiet) return;
    // Tangential chips fall under gravity. Stagger births over half a second.
    for (int32 I=0;I<32;++I)
    {
        const double Age=((Tick-585+I*5)%16)/30.;
        if (Age>(Tick-585)/30.) continue;
        const double A=I*5.21+(Tick-int32(Age*30.))*.35+(Defended ? Trip*.83 : 0.);
        const FVector V(4.37*FMath::Sin(A),2.2+I%4,4.22*FMath::Cos(A));
        const FVector P=FVector(-16.,Contact-.05-(Defended ? Cut*.22 : 0.),1.96)+V*Age-FVector(0.,0.,4.9*Age*Age);
        if (P.Z>.2) Part(I%3 ? Lamp : Steel,P,{.135,.046,.043},V.ToOrientationQuat());
    }
}

// The bogie docks under a transverse magnetic hoist. These are deck metres
// relative to its parked wheels. Both the transfer and the camera ride the ship.
static const FVector Dock(5.,-4.65,.155);
static constexpr double TrayX=-.84, BinY=2.94;

struct Hoist
{
    int32 Tick,Trip;
    double Slide,Height;
    Hoist(int32 K,int32 Index) : Tick(K),Trip(Index)
    {
        auto Lift=[K](double A,double B){ return FMath::SmoothStep(A,B,double(K)); };
        // Reach the tray after the rover stops. Lift clear of the side rails
        // before crossing and release over the bin while the head is still.
        Slide=BinY*(Lift(969.,989.)-Lift(992.,1010.));
        Height=3.74-1.24*Lift(951.,962.)+1.15*Lift(963.,972.)
            -.74*Lift(982.,989.)+.83*Lift(992.,1006.);
    }

    static FVector Seat(int32 Load,int32 I)
    {
        return {TrayX+.36*(I%4-1.5),BinY+.36*(I/4-1.5),.72+.38*Load+.027*((I+Load)%3)};
    }

    // Carry the same sixteen fragments from the belt through to their final
    // berths. Different release times and fall distances break up the pile.
    FVector Carry(FVector Ore,int32 I,double& Fall) const
    {
        if (Tick<960) return Ore;
        const double Release=989.+(5*I)%3;
        if (Tick<Release)
        {
            const FVector Held(Ore.X,Ore.Y+Slide,Height-.35);
            return FMath::Lerp(Ore,Held,FMath::SmoothStep(960.,963.,double(Tick)));
        }
        const FVector Start(Ore.X,Ore.Y+BinY,2.56),End=Seat(Trip,I);
        const double Time=(Tick-Release)/30.;
        Fall=FMath::Min(1.,4.9*Time*Time/(Start.Z-End.Z));
        return FMath::Lerp(Start,End,Fall);
    }
};

static void OrePiece(Draw Part,FVector P,int32 I,int32 Trip,double Roll)
{
    const FQuat Q=FRotator(18.*I,32.*I,Roll).Quaternion();
    Part(I%4 ? Alloy : Steel,P,{.328,.361,.336},Q);
    if ((I+Trip)%3==0)
        Part(Amber,P+Q.RotateVector({-.165,0.,0.}),{.022,.281,.043},Q);
}

static double Tumble(int32 Trip,int32 I) { return (I%2 ? -1. : 1.)*(43.+Trip*19.+I*3.); }

static void Hold(Draw Part,const Hoist& H,int32 Loaded)
{
    const FQuat Flat=FQuat::Identity;
    const FVector C(TrayX,BinY,0.);
    // Open inspection slots expose each layer of ore. The three lamps on
    // the aft frame change only when the corresponding load is committed.
    Part(Slate,C+FVector(0.,0.,.185),{2.16,2.13,.55},Flat);
    Part(Steel,C+FVector(0.,0.,.45),{2.02,2.02,.09},Flat);
    for (double S : {-1.,1.})
    {
        Part(Steel,C+FVector(0.,S*.968,.99),{2.07,.108,1.34},Flat);
        Part(Alloy,C+FVector(0.,S*.974,1.69),{2.19,.17,.13},Flat);
        Part(Lamp,C+FVector(0.,S*.907,1.57),{1.84,.034,.056},Flat);
        Part(Alloy,C+FVector(S*.985,0.,1.69),{.142,1.86,.13},Flat);
        Part(Amber,C+FVector(S*1.061,0.,1.69),{.018,1.68,.034},Flat);
        Part(Ice,C+FVector(S*1.091,0.,.281),{.023,1.5,.071},Flat);
        for (double Side : {-1.,1.})
        {
            Part(Slate,C+FVector(S*.98,Side*.94,.87),{.214,.223,1.77},Flat);
            Part(Steel,C+FVector(S*.985,Side*.31,1.015),{.068,.059,1.23},Flat);
        }
        for (int32 J=0;J<3;++J)
        {
            const int32 Light=J<Loaded ? Mint : J==H.Trip && H.Tick>=960 ? Amber : Steel;
            Part(Light,C+FVector(-1.093,S*.94,.674+J*.39),{.03,.133,.236},Flat);
        }
    }
    for (int32 J=0;J<Loaded;++J)
    for (int32 I=0;I<16;++I)
        OrePiece(Part,Hoist::Seat(J,I),I,J,91.+Tumble(J,I));

    // Twin bridge rails suspended from the lander's roof. The telescoping
    // posts stay directly over the two pickup shoes throughout the crossing.
    const int32 Signal=H.Tick>=960 && H.Tick<992 ? Amber : Ice;
    for (double S : {-1.,1.})
    {
        const double X=TrayX+.49*S;
        for (double Y : {-1.22,4.17})
            Part(Steel,{X,Y,6.59},{.19,.23,4.32},Flat);
        Part(Slate,{X,BinY*.5,4.57},{.25,5.69,.32},Flat);
        Part(Alloy,{X,BinY*.5,4.401},{.32,5.69,.058},Flat);
        Part(Steel,{X,H.Slide,4.28},{.39,.81,.23},Flat);
        Part(Alloy,{X,H.Slide,(4.18+H.Height)*.5},{.123,.2,4.18-H.Height},Flat);
        Part(Slate,{X,H.Slide,H.Height},{.29,1.37,.22},Flat);
        Part(Signal,{X+.156*S,H.Slide,H.Height},{.033,1.18,.086},Flat);
        Part(Steel,{TrayX,H.Slide+.41*S,H.Height},{1.22,.19,.132},Flat);
    }
    Part(Dark,{TrayX,H.Slide,H.Height-.084},{1.16,1.18,.097},Flat);
}

// All dimensions relative to the bogie, in metres. The bit, collar and
// telescoping ram share one axis with the hole in the rock.
static void Rover(Draw Part,const Miner& M,int32 Tick,const Hoist* H=nullptr)
{
    auto Box=[&](int32 Paint,FVector P,FVector Size,FQuat Q=FQuat::Identity)
    {
        Part(Paint,M.At+M.Face.RotateVector(P),Size,M.Face*Q);
    };
    Box(Slate,{0.,0.,.75},{3.12,1.48,.67});
    Box(Steel,{0.,0.,1.22},{3.37,1.89,.36});
    Box(Alloy,{.64,0.,1.63},{1.49,1.53,.61});
    Box(Dark,{.33,0.,2.07},{.85,1.23,.47});
    Box(Alloy,{.27,0.,2.38},{.92,1.36,.16});
    Box(Ice,{.758,0.,2.12},{.036,.98,.108});
    Box(Slate,{.57,0.,2.48},{.45,.68,.15});
    Box(Steel,{.63,0.,2.59},{.41,.47,.17});
    Box(Mint,{.849,0.,2.59},{.045,.34,.093});
    for (double S : {-1.,1.})
    {
        Box(Slate,{0.,.89*S,1.01},{3.21,.35,.36});
        Box(Alloy,{0.,1.04*S,1.18},{3.46,.54,.16});
        Box(Amber,{0.,1.322*S,1.17},{2.93,.048,.059});
        Box(Dark,{1.57,.96*S,1.37},{.31,.42,.39});
        Box(Pearl,{1.738,.96*S,1.4},{.037,.31,.18});
        Box(Scarlet,{-1.7,1.03*S,1.19},{.073,.39,.105});
        for (double X : {-1.14,0.,1.14})
        {
            const FVector Hub(X,1.02*S,.507);
            const FQuat Roll(FVector::RightVector,M.Travel/.507);
            for (int32 I=0;I<5;++I)
            {
                const FQuat Q=Roll*FQuat(FVector::RightVector,I*UE_DOUBLE_PI/5.);
                Box(Slate,Hub,{.95,.54,.32},Q);
                Box(Steel,Hub+FVector(0.,.29*S,0.),{.676,.14,.22},Q);
                for (double Side:{-1.,1.})
                    Box(Dark,Hub+Q.RotateVector({0.,0.,Side*.462}),{.179,.597,.086},Q);
            }
            Box(Alloy,Hub+FVector(0.,.376*S,0.),{.37,.075,.37},Roll);
            Box(Amber,Hub+FVector(0.,.427*S,0.),{.22,.048,.071},Roll);
        }
        Box(Steel,{-.88,.708*S,1.63},{1.58,.11,.55});
        Box(Alloy,{-.88,.745*S,1.935},{1.67,.17,.09});
        Box(Dark,{.88,.72*S,1.75},{1.21,.21,.26});
        Box(Amber,{.58,.83*S,1.76},{.71,.038,.074});
        for (int32 I=0;I<6;++I)
        {
            Box(Slate,{.23+I*.155,.653*S,2.18},{.077,.083,.225},FQuat(FVector::RightVector,.32));
            Box(Steel,{-1.35+.16*I,.787*S,1.63},{.094,.071,.45});
        }
        for (int32 I=0;I<4;++I)
            Box(Amber,{-1.47+.143*I,.842*S,1.62},{.065,.044,.28},FQuat(FVector::RightVector,.36));
        Box(Slate,{-.06,.901*S,1.85},{.18,.13,1.21});
        Box(Lamp,{-.06,.901*S,2.49},{.13,.13,.17});
        // Two rails either side of the nozzle.
        Box(Steel,{1.47+.37*M.Reach,.425*S,1.77},{.56+.74*M.Reach,.18,.18});
    }
    Box(Steel,{-1.64,0.,1.66},{.14,1.55,.62});
    Box(Dark,{-1.721,0.,1.68},{.039,1.24,.21});
    for (int32 I=0;I<8;++I)
        Box(Tick>596+I*10 && (!H || Tick<962+I) ? Mint : Ice,{-1.746,I*.145-.51,1.68},{.039,.106,.135});
    const double Stroke=.98*M.Reach;
    Box(Slate,{1.46+Stroke*.5,0.,1.81},{.68+Stroke,.57,.59});
    const FQuat Spin(FVector::ForwardVector,M.Spin);
    for (int32 I=0;I<8;++I)
    {
        const FQuat Q=Spin*FQuat(FVector::ForwardVector,I*UE_DOUBLE_PI*.25);
        Box(Steel,{1.93+Stroke,0.,1.81},{.58,.81,.335},Q);
        for (int32 J=0;J<3;++J)
        {
            const FQuat Twist=Q*FQuat(FVector::ForwardVector,J*.393);
            const FVector Tooth=Twist.RotateVector({2.19+.19*J+Stroke,.393-J*.105,0.});
            Box(J==1 ? Dark : Alloy,Tooth+FVector(0.,0.,1.81),{.25,.245,.189},Twist);
        }
    }

    // A covered belt feeds the open bin from the cutter housing.
    if (H && Tick>=FAquilaLanding::MineStow) return;
    for (int32 I=0;I<16;++I)
    {
        if (Tick<595+I*5) break;
        const double U=FMath::Clamp((Tick-595.-I*5)/19.,0.,1.);
        const double X=-.36-.321*(I%4),Y=-.448+.293*(I/4);
        const FVector P=FMath::Lerp(FVector(-.07,Y*.5,2.24),FVector(X,Y,1.92+.13*(I%3)),U)
            +FVector(0.,0.,.96*U*(1.-U));
        if (H)
        {
            double Fall=0.;
            const FVector Ore=H->Carry(P,I,Fall);
            OrePiece(Box,Ore,I,H->Trip,91.*U+Fall*Tumble(H->Trip,I));
        }
        else Box(I%4 ? Alloy : Steel,P,{.328,.361,.336},FRotator(18.*I,32.*I,91.*U).Quaternion());
    }
}
}

bool AAquilaAtlas::FollowMiner()
{
    auto& Battle=Yard.Battle;
    if (!bGround || bVisiting || !Yard.bActive || bPortFault || Battle.Landing.Tick>=Battle.Landing.FinishTick()) return false;
    if (!Battle.bDrilling)
    {
        if (!Battle.StartDefendedMine()) return false;
        SaveRun();
        if (bPortFault) return false;
    }
    SetLens(GroundLens==EGroundLens::Miner ? EGroundLens::Cutter : EGroundLens::Miner);
    return true;
}

bool AAquilaAtlas::SendMinerBack()
{
    if (!bGround || bVisiting || !Yard.bActive || bPortFault || !Yard.Battle.OrderSecondRun()) return false;
    SaveRun();
    return !bPortFault;
}

void AAquilaAtlas::DrawIronMine()
{
    using namespace AquilaIron;
    const auto& L=Yard.Battle.Landing;
    const auto Part=[this](int32 Paint,FVector P,FVector Size,FQuat Q){ Metal(Paint,P,Size,Q); };
    Lining(Part);
    const int32 K=L.MinerTick();
    const bool Defended=L.DefendedMine();
    const int32 Trip=Defended ? L.MineIndex() : int32(K!=L.Tick);
    IronFace(Part,K,AquilaInspection::ReducedMotion(),Trip,Defended,L.bTransportLost);
    if (L.bTransportLost) return;
    if (Defended)
    {
        if (L.Ramp()<=0. || L.Tick>=L.FinishTick()) return;
        const FVector Base=L.Ship()+AquilaIron::Dock;
        auto Bay=[&](int32 Paint,FVector P,FVector Size,FQuat Q){ Part(Paint,Base+P,Size,Q); };
        const Hoist H(K,Trip);
        AquilaIron::Hold(Bay,H,L.StowedLoads());
        Miner Machine(K,Trip,true);
        if (K<=310 || K>=960) Machine.At=Base;
        Rover(Part,Machine,K,&H);
        return;
    }
    if (K>=310 && K<1010) Rover(Part,Miner(K,Trip,false),K);

    // Keep the decision visible from any live guard or miner feed.
    if (L.Tick<L.SecondOpen || L.Tick>(L.bSecondRun ? 1030 : L.SecondClose) ||
        !L.FriendlyAlive() || Yard.Battle.EscapeLeft>0.f || Yard.Battle.bLost || Yard.Battle.bExtracted) return;
    const bool CanSend=Yard.Battle.CanOrderSecondRun();
    const int32 Seconds=(L.SecondClose-L.Tick+30)/30;
    const FString Header=L.bSecondRun ? TEXT("SECOND LOAD    /    DEFEND THE MINE") :
        CanSend ? FString::Printf(TEXT("[N]   DOUBLE IRON    /    %d s"),Seconds) : TEXT("NO CARGO SPACE");
    const FString Detail=L.bSecondRun ? TEXT("Four more attackers. Hold for 24 s longer.") :
        CanSend ? FString::Printf(TEXT("%d guards vs 4. Risk both loads for 24 s."),L.FriendlyAlive()) :
        TEXT("A full hold leaves both crates behind.");
    const FQuat Face=Look.Quaternion()*FRotator(0.,180.,0.).Quaternion();
    constexpr double Depth=.64;
    const double Pixel=Depth*FMath::Tan(FMath::DegreesToRadians(37.))/800.;
    Metal(Dark,Aim(800.,797.,Depth),FVector(5.,680.,104.)*Pixel,Face);
    // The cave has no sunlight. Ink on a backlit plate stays readable at the vein.
    Metal(Pearl,Aim(800.,794.,Depth-3.*Pixel),FVector(2.,662.,84.)*Pixel,Face);
    const double Width=L.bSecondRun ? 662. : 662.*(L.SecondClose-L.Tick+1)/(L.SecondClose-L.SecondOpen+1);
    Metal(L.bSecondRun ? Mint : Amber,Aim(469.+Width*.5,842.,Depth-4.*Pixel),FVector(2.,Width,5.)*Pixel,Face);
    WriteAt(Aim(800.,775.,Depth-6.*Pixel),Face,Header,Pixel*34.,FColor(4,12,26));
    WriteAt(Aim(800.,814.,Depth-6.*Pixel),Face,Detail,Pixel*28.,FColor(14,28,37));
}

void AAquilaAtlas::MinerCamera()
{
    const auto& L=Yard.Battle.Landing;
    const int32 K=L.MinerTick();
    const bool Defended=L.DefendedMine();
    const AquilaIron::Miner M(K,Defended ? L.MineIndex() : int32(K!=L.Tick),Defended);
    auto Point=[&](FVector From,FVector To)
    {
        Eye=From;
        Look=(To-From).Rotation();
    };
    if (Defended && K>=948)
    {
        // Look through the open side of the bin from inside the aft hold.
        const FVector Base=L.Ship()+AquilaIron::Dock;
        const double Track=AquilaInspection::ReducedMotion() ? .5 : FMath::SmoothStep(958.,1007.,double(K));
        if (GroundLens==EGroundLens::Cutter)
            Point(Base+FVector(-5.21,.17+1.61*Track,3.86),Base+FVector(-.84,.79+1.42*Track,2.03-.69*Track));
        else
            Point(Base+FVector(-6.49+.51*Track,1.72,4.34),Base+FVector(-.38,1.17+.51*Track,1.65-.21*Track));
    }
    else if (GroundLens==EGroundLens::Cutter)
    {
        if (K<716) Point(M.Local(.89,0.,2.59),M.Local(4.89,0.,1.55));
        else Point(M.Local(-1.83,0.,1.71),M.Local(-6.,0.,1.17));
    }
    else if (K<403)
    {
        Point(FVector(-21.,-12.2,3.36),M.Local(.4,0.,1.18));
    }
    else if (K<455)
    {
        Point(Yard.Battle.Landing.Forts[0].At+FVector(13.,1.,17.),FVector(-16.,-20.,9.3));
    }
    else if (K<749)
    {
        const double Side=FMath::SmoothStep(525.,603.,double(K));
        // Remain alongside the tray until the cutter has cleared the rock.
        const double Tray=FMath::SmoothStep(642.,693.,double(K));
        Point(M.Local(-6.52+7.24*Side-2.58*Tray,2.56+1.61*Side,3.42+1.25*Tray),
            M.Local(.72+.41*Side-1.26*Tray,0.,1.54+.19*Tray));
    }
    else if (K<869)
    {
        Point(M.Local(4.48,-3.78,4.05),M.Local(-1.,0.,1.44));
    }
    else
    {
        Point(FVector(-24.,-13.6,4.83),M.Local(-.54,0.,1.39));
    }
}
