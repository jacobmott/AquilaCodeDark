#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"

namespace AquilaForestry
{
using namespace AquilaOrbitArt;
using Draw=TFunctionRef<void(int32,FVector,FVector,FQuat)>;

// Metres, in the harvester's working frame. The tree is on the right of
// the track, so it falls parallel to the open bunk, away from the chassis.
constexpr double Stem=2.30, Lane=3., Radius=.34, Length=2.30;
constexpr double Butt=Stem-.44, BackCut=Butt-2.*Length, MidCut=Butt-Length;
const FVector Clearing(-16.,-39.,.12);
const FQuat Heading(FVector::UpVector,-UE_DOUBLE_HALF_PI);

static double Ease(double T,double A,double B) { return FMath::SmoothStep(A,B,T); }

struct Route
{
    FVector At;
    FQuat Turn;
    double Travel,Angle;
    explicit Route(double T)
    {
        auto Run=[](double U)
        {
            const double V=FMath::Clamp(U,0.,1.);
            return (V<.1 ? 5.*V*V : V>.9 ? .9-5.*(1.-V)*(1.-V) : V-.05)/.9;
        };
        constexpr double Bend=7., Arc=Bend*UE_DOUBLE_HALF_PI;
        Travel=(20.+Arc+27.35)*(Run((T-310.)/194.)-Run((T-790.)/177.));
        Angle=FMath::Clamp((Travel-20.)/Bend,0.,UE_DOUBLE_HALF_PI);
        Turn=FQuat(FVector::UpVector,-Angle);
        At={-43.+FMath::Min(20.,Travel)+Bend*FMath::Sin(Angle),
            -4.65-Bend*(1.-FMath::Cos(Angle))-FMath::Max(0.,Travel-20.-Arc),
            .12+.035*(1.-Ease(Travel,11.,19.))};
    }
    FVector Local(FVector P) const { return At+Turn.RotateVector(P); }
};

// The centre of each grapple follows the exact same path as its log.
// Keeping pickup, lift, traverse and set-down separate clears the bunk posts.
struct Lift
{
    double Start;
    FVector Source,Seat;
    FVector At(double T) const
    {
        const double U=T-Start;
        FVector P=FMath::Lerp(Source,Seat,Ease(U,12.,29.));
        P.Z=FMath::Lerp(Radius,2.55,Ease(U,0.,14.))-
            (2.55-Seat.Z)*Ease(U,29.,37.);
        return P;
    }
};
const Lift RearLog{683.,{BackCut+Length*.5,Lane,Radius},{-.68,-.42,1.67}};
const Lift FrontLog{744.,{MidCut+Length*.5,Lane,Radius},{-.68,.42,1.67}};

struct Rig
{
    FVector Tool;
    double Jaw,Blade,Rail;
    explicit Rig(double T)
    {
        const FVector Park(1.53,1.28,1.71);
        const double Push=Ease(T,521.,561.)-Ease(T,561.,574.)+
            Ease(T,618.,632.)-Ease(T,632.,638.)+Ease(T,646.,660.)-Ease(T,660.,666.);
        const double Ready=Ease(T,478.,508.);
        const double CutX=Stem+(MidCut-Stem)*Ease(T,578.,614.)-Length*Ease(T,636.,646.);
        Tool=FMath::Lerp(Park,FVector(CutX,1.63,Radius),Ready);
        Tool.Y+=.81*Push;
        Tool.Z+=.74*(Ease(T,563.,576.)-Ease(T,602.,617.));
        Blade=Ease(T,504.,521.)-Ease(T,666.,675.);
        Rail=3.03+1.15*(Ease(T,475.,510.)-Ease(T,796.,819.));
        Jaw=0.;
        if (T<666.) return;
        if (T<RearLog.Start)
        {
            Tool=FMath::Lerp(Tool,RearLog.Source,Ease(T,666.,678.));
            Tool.Z+=.89*(Ease(T,666.,671.)-Ease(T,673.,678.));
        }
        else if (T<724.) Tool=RearLog.At(T);
        else if (T<FrontLog.Start)
        {
            Tool=FMath::Lerp(RearLog.Seat,FrontLog.Source,Ease(T,727.,735.));
            Tool.Z=RearLog.Seat.Z+.91*Ease(T,724.,728.)-(2.58-Radius)*Ease(T,735.,739.);
        }
        else if (T<785.) Tool=FrontLog.At(T);
        else
        {
            Tool=FMath::Lerp(FrontLog.Seat,Park,Ease(T,789.,802.));
            Tool.Z+=.82*(Ease(T,785.,789.)-Ease(T,800.,809.));
        }
        for (const Lift* Step : {&RearLog,&FrontLog})
            Jaw+=Ease(T,Step->Start-5.,Step->Start)-Ease(T,Step->Start+37.,Step->Start+41.);
    }
};

static void Beam(Draw Part,int32 Paint,FVector A,FVector B,double Width)
{
    const FVector D=B-A;
    Part(Paint,(A+B)*.5,{D.Size(),Width,Width},D.ToOrientationQuat());
}

// Four intersecting flats form an octagon. Disks on the cut ends keep the
// pale heartwood inside a rim of bark, even during the grapple transfer.
static void Round(Draw Part,int32 Paint,FVector P,FQuat Q,double R,double Height)
{
    for (int32 I=0;I<4;++I)
        Part(Paint,P,{R*1.848,R*.7654,Height},Q*FQuat(FVector::UpVector,UE_DOUBLE_PI*.25*I));
}

static void Timber(Draw Part,FVector P,FQuat Q)
{
    Round(Part,Bark,P,Q,Radius,Length-.012);
    for (double S : {-1.,1.})
    {
        const FVector Axis=Q.RotateVector({0.,0.,S});
        Round(Part,Sapwood,P+Axis*(Length*.5-.006),Q,.294,.006);
        Round(Part,Bark,P+Axis*(Length*.5-.002),Q,.176,.003);
        Round(Part,Sapwood,P+Axis*(Length*.5+.0005),Q,.154,.003);
    }
    for (int32 I=0;I<8;++I)
    {
        const FQuat Ridge=Q*FQuat(FVector::UpVector,I*UE_DOUBLE_PI*.25);
        Part(Bark,P+Ridge.RotateVector({.318,.015,.127*(I%5-2)}),
            {.044,.079,1.17+.17*(I%4)},Ridge);
    }
}

static void Fir(Draw Part,double T,bool Still)
{
    const FVector Root(Stem,Lane,0.);
    Round(Part,Bark,Root+FVector(0.,0.,.15),FQuat::Identity,.389,.36);
    Round(Part,Sapwood,Root+FVector(0.,0.,.329),FQuat::Identity,.32,.008);
    for (int32 I=0;I<7;++I)
    {
        const FQuat Q(FVector::UpVector,I*UE_DOUBLE_TWO_PI/7.);
        Part(Bark,Root+Q.RotateVector({.44,0.,.067}),{.79,.17,.15},
            Q*FQuat(FVector::RightVector,.34));
    }

    // Rotate around the uncut edge, then let the butt slip off the stump.
    // The final rest pose is also the pickup position in the grapple path.
    const double U=FMath::Clamp((T-562.)/54.,0.,1.);
    const double Slip=Ease(T,608.,616.);
    const double Impact=Still ? 0. : FMath::Sin(UE_DOUBLE_PI*FMath::Clamp((T-616.)/8.,0.,1.));
    const FQuat Tilt(FVector::RightVector,-UE_DOUBLE_HALF_PI*(.15*U+.85*U*U)+.024*Impact);
    const FVector Base=Root+FVector(-Radius-.10*Slip,0.,Radius*(1.-Slip))+
        Tilt.RotateVector({Radius,0.,0.});
    if (T<RearLog.Start) Timber(Part,Base+Tilt.RotateVector({0.,0.,Length*1.5}),Tilt);
    if (T<FrontLog.Start) Timber(Part,Base+Tilt.RotateVector({0.,0.,Length*.5}),Tilt);

    const FVector Crown=Base+Tilt.RotateVector({0.,0.,2.*Length});
    Round(Part,Bark,Crown+Tilt.RotateVector({0.,0.,1.06}),Tilt,.27,2.10);
    Round(Part,Sapwood,Crown+Tilt.RotateVector({0.,0.,.009}),Tilt,.223,.006);
    Round(Part,Bark,Crown+Tilt.RotateVector({0.,0.,3.05}),Tilt,.165,2.01);
    // Swept boughs fan out from the same stem. Ground contact folds the
    // bottom fans rather than letting the canopy float above the stump.
    for (int32 J=0;J<5;++J)
    {
        for (int32 I=0;I<8;++I)
        {
            const FQuat Radial=Tilt*FQuat(FVector::UpVector,I*UE_DOUBLE_PI*.25+J*.46);
            const FVector Joint=Crown+Tilt.RotateVector({0.,0.,.97+.732*J+.05*(I%3)});
            const double Span=1.69-J*.278+.13*FMath::Sin(double(I*9+J*4));
            const FVector Outer=Joint+Radial.RotateVector({Span,0.,-.62});
            const double Height=FMath::Max(.21,Outer.Z);
            const FVector Tip(Outer.X,Outer.Y,Height);
            const FQuat Q=(Tip-Joint).ToOrientationQuat();
            const double Reach=(Tip-Joint).Size();
            Part(Pine,FMath::Lerp(Joint,Tip,.41),{Reach*.89,Span*.64,.482},Q);
            Part((I+J)%3 ? Leaf : Pine,FMath::Lerp(Joint,Tip,.82),
                {Reach*.55,Span*.36,.31},Q);
        }
    }
    for (int32 I=0;I<3;++I)
        Part(I ? Leaf : Pine,Crown+Tilt.RotateVector({0.,0.,3.84+I*.21}),
            {.64-I*.20,.64-I*.20,.71},Tilt*FQuat(FVector::UpVector,.61*I));
    if (Still || T<616. || T>638.) return;
    const double Seconds=(T-616.)/30.;
    for (int32 I=0;I<24;++I)
    {
        const FVector P=Crown+FVector(-.4-I*.14,1.3*FMath::Sin(I*1.69),.21)+
            FVector(-1.8,FMath::Cos(I*7.12)*4.,1.+(I%6)*.7)*Seconds-
            FVector(0.,0.,4.9*Seconds*Seconds);
        if (P.Z>.08)
            Part(I%2 ? Pine : Leaf,P,{.19,.08,.05},FRotator(I*19.,I*44.,I*13.+T*7.).Quaternion());
    }
}

static void Chassis(Draw Part,const Route& M,double T)
{
    const FQuat Flat=FQuat::Identity;
    Part(Slate,{0.,0.,.65},{4.13,1.77,.78},Flat);
    Part(Steel,{0.,0.,1.07},{4.45,2.52,.28},Flat);
    Part(Dark,{-.73,0.,1.195},{2.72,1.91,.14},Flat);
    // Optical head above a sloped nose, and a rear camera over the bunk.
    Part(Alloy,{1.338,0.,1.45},{1.31,1.59,.67},Flat);
    Part(Alloy,{1.99,0.,1.412},{.39,1.55,.62},FQuat(FVector::RightVector,.41));
    Part(Slate,{1.391,0.,1.98},{1.15,1.38,.49},Flat);
    Part(Alloy,{1.391,0.,2.245},{1.28,1.52,.136},Flat);
    Part(Ice,{1.969,0.,2.01},{.05,1.29,.095},Flat);
    Part(Dark,{2.039,0.,2.01},{.15,.46,.38},Flat);
    Part(Pearl,{2.12,0.,2.01},{.041,.24,.21},Flat);
    Part(Steel,{1.19,0.,2.458},{.68,.74,.308},Flat);
    Part(Dark,{.826,0.,2.48},{.089,.58,.237},Flat);
    Part(Mint,{.77,0.,2.48},{.05,.28,.096},Flat);
    for (int32 I=0;I<7;++I)
        Part(Dark,{2.18,-.51+I*.17,1.402},{.083,.071,.33},FQuat(FVector::RightVector,.41));
    for (double S : {-1.,1.})
    {
        const double Side=S*1.014;
        Part(Slate,{0.,Side,.524},{3.54,.566,.816},Flat);
        // Integrate the arc on each side of the turn independently. Shoes
        // in contact move backward by the distance their track travelled.
        constexpr double Half=1.63, R=.431, Arc=R*UE_DOUBLE_PI, Loop=4.*Half+2.*Arc;
        const double D=M.Travel+M.Angle*Side;
        for (int32 I=0;I<32;++I)
        {
            const double A=FMath::Fmod(D+Loop*I/32.,Loop);
            double X=0.,Z=0.,Tilt=0.;
            if (A<2.*Half) { X=A-Half; Z=R; }
            else if (A<2.*Half+Arc)
            {
                Tilt=(A-2.*Half)/R;
                X=Half+R*FMath::Sin(Tilt);
                Z=R*FMath::Cos(Tilt);
            }
            else if (A<4.*Half+Arc) { X=3.*Half+Arc-A; Z=-R; }
            else
            {
                Tilt=(A-4.*Half-Arc)/R;
                X=-Half-R*FMath::Sin(Tilt);
                Z=-R*FMath::Cos(Tilt);
            }
            Part(Dark,{X,Side,.506+Z},{.273,.782,.148},FQuat(FVector::RightVector,Tilt));
        }
        for (int32 I=0;I<5;++I)
        {
            const FQuat Q(FVector::RightVector,D/R);
            const FVector P((I-2)*Half*.5,S*1.308,.513);
            for (int32 K=0;K<3;++K)
                Part(Steel,P,{.656,.186,.37},Q*FQuat(FVector::RightVector,K*UE_DOUBLE_PI/3.));
            Part(Alloy,P+FVector(0.,S*.101,0.),{.283,.08,.283},Q);
            Part(Slate,P+FVector(0.,S*.166,0.),{.186,.063,.072},Q);
        }
        Part(Alloy,{0.,S*1.226,1.146},{4.45,.44,.15},Flat);
        Part(Amber,{.037,S*1.452,1.14},{3.67,.033,.052},Flat);
        Part(Dark,{2.187,Side,1.275},{.23,.35,.374},Flat);
        Part(Pearl,{2.316,Side,1.294},{.046,.256,.098},Flat);
        Part(Scarlet,{-2.228,Side,1.12},{.045,.328,.107},Flat);
        Part(T>(S<0. ? 719. : 780.) ? Mint : Ice,{-2.102,S*.42,1.215},{.067,.64,.095},Flat);
        for (int32 I=0;I<4;++I)
            Part(Slate,{1.068+.184*I,.814*S,1.52},{.079,.046,.341},FQuat(FVector::RightVector,.33));
        for (double X : {-1.52,.16})
        {
            Part(Steel,{X,S*.921,1.627},{.159,.143,.946},Flat);
            Part(Amber,{X,S*.921,2.09},{.165,.148,.067},Flat);
        }
    }
    for (double X : {-1.52,.16})
    {
        Part(Steel,{X,0.,1.289},{.24,1.893,.133},Flat);
        if (T>=789.)
        {
            const double A=Ease(T,789.,801.);
            for (double S : {-1.,1.})
            {
                const FVector Tip(X,S*.931*(1.-A),2.065+.36*FMath::Sin(UE_DOUBLE_PI*A));
                Beam(Part,Slate,{X,S*.917,2.077},Tip,.082);
            }
        }
    }
}

// A travelling rail drives the saw and grapple. Raising the saw retracts
// it towards the cab and leaves both jaws free to cradle a section.
static void Gantry(Draw Part,const Rig& G,double T)
{
    const FQuat Flat=FQuat::Identity;
    const double X=G.Tool.X, Y=G.Tool.Y, Top=G.Rail;
    for (double End : {-1.97,1.94})
    {
        Part(Slate,{End,-1.137,1.936},{.32,.33,1.559},Flat);
        Part(Alloy,{End,-1.137,2.34+(Top-2.34)*.5},{.21,.21,Top-2.34},Flat);
        Part(Amber,{End,-1.137,2.67},{.326,.34,.097},Flat);
    }
    Part(Steel,{-.245,-1.137,Top-.20},{5.39,.32,.365},Flat);
    Part(Dark,{-.245,-.963,Top-.19},{5.26,.063,.145},Flat);
    Part(Alloy,{X,-1.138,Top-.07},{.528,.518,.673},Flat);
    Part(Slate,{X,(Y-1.137)*.5,Top},{.34,Y+1.225,.281},Flat);
    Part(Amber,{X,(Y-1.137)*.5,Top+.126},{.174,Y+1.22,.065},Flat);
    Part(Alloy,{X,Y,Top},{.48,.51,.413},Flat);
    Part(Ice,{X,Y+.264,Top},{.28,.027,.107},Flat);
    const double H=G.Tool.Z+.755;
    Part(Steel,{X,Y,(Top+H)*.5},{.228,.234,Top-H},Flat);
    for (double S : {-1.,1.})
    {
        Part(Alloy,{X+.16*S,Y,(Top+H)*.5},{.061,.087,Top-H},Flat);
        Part(Dark,{X+.16*S,Y,Top-(Top-H)*.22},{.134,.172,(Top-H)*.44},Flat);
    }
    const FVector Joint(X,Y,H);
    Part(Slate,Joint,{.72,.517,.282},Flat);
    Part(Alloy,Joint+FVector(0.,0.,.113),{.74,.63,.081},Flat);
    Part(G.Jaw>.5 ? Mint : Amber,Joint+FVector(0.,.271,0.),{.63,.04,.085},Flat);
    const double Fold=1.-Ease(T,666.,676.)+Ease(T,787.,796.);
    for (double S : {-1.,1.})
    {
        const FVector Knuckle=G.Tool+FVector(0.,S*(.52-.117*G.Jaw),.09+.49*Fold);
        const FVector Pad=G.Tool+FVector(0.,S*(.461-.19*G.Jaw),-.226+.78*Fold);
        for (double W : {-.23,.23})
        {
            const FVector Shift(W,0.,0.);
            Beam(Part,Steel,Joint+Shift,Knuckle+Shift,.102);
            Beam(Part,Alloy,Knuckle+Shift,Pad+Shift,.084);
            Part(Dark,Knuckle+Shift,{.17,.152,.154},Flat);
        }
        Part(Slate,Pad,{.54,.087,.098},Flat);
    }
    const FQuat Flip(FVector::RightVector,-UE_DOUBLE_HALF_PI*Ease(T,573.,607.));
    const FVector Motor=G.Tool+FVector(0.,-.215-.82*(1.-G.Blade),.67*(1.-G.Blade));
    Beam(Part,Steel,Joint,Motor,.153);
    Part(Slate,Motor,{.289,.341,.291},Flip);
    Part(Amber,Motor+FVector(0.,-.172,0.),{.207,.058,.204},Flat);
    Part(Alloy,Motor+FVector(0.,.635,0.),{.181,1.224,.068},Flip);
    Part(Dark,Motor+FVector(0.,.638,0.),{.085,1.17,.076},Flip);
    for (int32 K=0;K<12;++K)
        for (double S : {-1.,1.})
        {
            const double Run=FMath::Fmod(K*.1+FMath::Clamp(T,509.,666.)*(.063*S+1.2),1.2);
            const FVector Tooth=Motor+Flip.RotateVector({S*.104,.051+Run,0.});
            Part(K%3 ? Steel : Amber,Tooth,{.062,.068,.082},Flip);
        }
}

static void Sawdust(Draw Part,double T)
{
    for (double Start : {521.,618.,646.})
    {
        const double Duration=Start<600. ? 40. : 14.;
        if (T<Start || T>Start+Duration+18.) continue;
        for (int32 I=0;I<42;++I)
        {
            const double Age=FMath::Fmod(T-Start+I*7.,18.);
            const double Born=T-Age;
            if (Born<Start || Born>Start+Duration) continue;
            const double X=Start<600. ? Stem : Start<630. ? MidCut : BackCut;
            const double Seconds=Age/30.;
            const double A=I*4.73+Born*1.74;
            const FVector V(FMath::Sin(A)*3.,-2.1+FMath::Cos(A),1.+I%7*.51);
            const FVector P=FVector(X,Lane-.299,Radius)+V*Seconds-FVector(0.,0.,4.9*Seconds*Seconds);
            if (P.Z>.03)
                Part(I%4 ? Sapwood : Bark,P,{.094,.044,.037},FRotator(A*67.,A*13.,Age*18.).Quaternion());
        }
    }
}
}

void AAquilaAtlas::DrawForester()
{
    using namespace AquilaForestry;
    const double T=Yard.Battle.Landing.Tick;
    const auto Site=[this](int32 Paint,FVector P,FVector Size,FQuat Q)
    {
        Metal(Paint,Clearing+Heading.RotateVector(P),Size,Heading*Q);
    };
    const bool Still=AquilaInspection::ReducedMotion();
    Fir(Site,T,Still);
    if (T<310. || T>=1010.) return;
    if (!Still) Sawdust(Site,T);
    const Route M(T);
    const auto Machine=[this,&M](int32 Paint,FVector P,FVector Size,FQuat Q)
    {
        Metal(Paint,M.Local(P),Size,M.Turn*Q);
    };
    Chassis(Machine,M,T);
    AquilaForestry::Gantry(Machine,Rig(T),T);
    for (const Lift* Step : {&RearLog,&FrontLog})
        if (T>=Step->Start) Timber(Machine,Step->At(T),FQuat(FVector::RightVector,-UE_DOUBLE_HALF_PI));
}

void AAquilaAtlas::ForesterCamera()
{
    using namespace AquilaForestry;
    const double T=Yard.Battle.Landing.Tick;
    const Route M(T);
    auto Point=[this](FVector From,FVector To)
    {
        Eye=From;
        Look=(To-From).Rotation();
    };
    auto Follow=[&](FVector From,FVector To){ Point(M.Local(From),M.Local(To)); };
    if (GroundLens==EGroundLens::Cutter)
    {
        if (T<499.) Follow({2.21,0.,2.03},{6.89,0.,1.18});
        else if (T<615.) Follow({.51,1.36,1.49},{Stem,2.82,.61});
        else if (T<670.) Follow({.41,1.39,1.78},{Rig(T).Tool.X,Lane,Radius});
        else if (T<789.) Follow({1.62,1.62,3.08},{-.77,1.64,1.38});
        else Follow({.69,0.,2.49},{-1.79,0.,1.47});
    }
    else if (T<376.) Point({-21.,-12.2,3.65},M.Local({.22,0.,1.49}));
    else if (T<470.) Follow({-5.91,2.54,3.27},{.6,0.,1.58});
    else if (T<618.)
    {
        // A high view clears both the tool and the arc of the falling crown.
        const double Arrive=Ease(T,470.,512.);
        const double Down=Ease(T,583.,618.);
        // View across the cut. Looking down the trunk hides the crane.
        const FVector From=FMath::Lerp(FVector(1.36,8.62,4.24),FVector(.25,14.45,9.01),Arrive);
        const FVector To=FMath::Lerp(FVector(.44,1.15,1.78),FVector(.12,2.44,4.86),Arrive);
        Follow(FMath::Lerp(From,FVector(-.81,6.15,2.52),Down),
            FMath::Lerp(To,FVector(-1.49,2.68,.68),Down));
    }
    else if (T<668.) Follow({-.81,6.15,2.52},{-1.49,2.68,.68});
    else if (T<809.)
    {
        const double Slide=Ease(T,669.,787.);
        Follow({-3.95-1.35*Slide,6.41-.87*Slide,4.93},{-.47,1.22,1.64});
    }
    else if (T<859.) Follow({-5.21,2.32,2.94},{-.14,0.,1.48});
    else if (T<898.) Follow({5.63,1.93,3.59},{-.42,0.,1.41});
    else Point({-23.86,-13.62,4.93},M.Local({-.44,0.,1.31}));
}
