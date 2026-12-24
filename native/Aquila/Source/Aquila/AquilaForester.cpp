#include "AquilaAtlas.h"
#include "AquilaTune.h"
#include "AquilaGameMode.h"
#include "AquilaInspection.h"
#include "AquilaLandingCraft.h"
#include "AquilaOrbitStage.h"
#include "AquilaWood.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace AquilaForestry
{
using namespace AquilaOrbitArt;
using Draw=TFunctionRef<void(int32,FVector,FVector,FQuat)>;

// Stable AquilaWood indices. The four wood-only batches on the landing
// stage tint the standing grove, chips, travelling logs and hold together.
enum : int32 { Cedar=1, Redwood, Silverwood, Starwood };
struct TimberStyle
{
    FLinearColor Trunk,Cut,Shade,Tip;
    double Ring,Heart;
};
static const TimberStyle Woods[]={
    {{.23f,.075f,.031f},{.91f,.49f,.18f},{.023f,.17f,.095f},{.17f,.43f,.12f},.176,.154},
    {{.44f,.134f,.032f},{1.f,.635f,.24f},{.018f,.25f,.165f},{.13f,.57f,.29f},.236,.188},
    {{.416f,.042f,.025f},{.99f,.345f,.136f},{.03f,.16f,.057f},{.295f,.45f,.072f},.248,.08},
    {{.60f,.70f,.75f},{.26f,.423f,.54f},{.10f,.34f,.42f},{.50f,.89f,.90f},.252,.113},
    {{.10f,.03f,.19f},{1.f,.568f,.137f},{.16f,.044f,.35f},{.66f,.36f,.93f},.26,.055}
};
static_assert(UE_ARRAY_COUNT(Woods)==AquilaWood::Count);

// Metres, in the harvester's working frame. The tree is on the right of
// the track, so it falls parallel to the open bunk, away from the chassis.
constexpr double Stem=2.30, Lane=3., Radius=.34, Length=2.30;
constexpr double Butt=Stem-.44, BackCut=Butt-2.*Length, MidCut=Butt-Length;
const FVector Clearing(-16.,-39.,.12);
const FQuat Heading(FVector::UpVector,-UE_DOUBLE_HALF_PI);
const FVector Dock(5.,-4.65,.155); // Relative to the ship, inside the left ramp lane.
constexpr double Spacing=21.;

static double Ease(double T,double A,double B) { return FMath::SmoothStep(A,B,T); }

// The landing clock is authoritative, including after reload or while a
// different camera is active. Change trips only while parked in the hold.
struct Trip
{
    int32 Index,Side,Frame;
    double Time;
    explicit Trip(const FAquilaLanding& L,int32 ShipSide=0) : Side(ShipSide),Frame(L.CrewTick(ShipSide))
    {
        const auto& Craft=L.Lift(Side);
        Index=FMath::Clamp((Frame-220)/FAquilaLanding::LoggingCycle,0,FMath::Max(0,Craft.TimberLoads-1));
        Time=Frame-Index*FAquilaLanding::LoggingCycle;
    }
    FVector ClearingAt(int32 Harvesters,int32 Bay,int32 Row) const
    {
        return Clearing+FVector((Harvesters-1-Bay)*AquilaLandingArt::BayPitch-16.*Side,
            -Row*Spacing-32.*Side,0.);
    }
};

struct Route
{
    FVector At;
    FQuat Turn;
    double Travel,Angle;
    explicit Route(const Trip& Job,int32 Harvesters=1,int32 Bay=0)
    {
        auto Run=[](double U)
        {
            const double V=FMath::Clamp(U,0.,1.);
            return (V<.1 ? 5.*V*V : V>.9 ? .9-5.*(1.-V)*(1.-V) : V-.05)/.9;
        };
        const double Bend=Job.Side ? 4. : 7., Arc=Bend*UE_DOUBLE_HALF_PI;
        const double T=Job.Time;
        // Keep every convoy member parked through the full recall window.
        const double Start=Job.Index && Harvesters==1 ? 230. : 310.;
        const double U=Run((T-Start)/(504.-Start))-Run((T-790.)/177.);
        // The outermost gate turns first. Nested bends keep the paths
        // disjoint both on departure and when reversing with a full bunk.
        const double Shift=Bay*AquilaLandingArt::BayPitch;
        const double Road=Job.Side ? 16.-Bay*4. : 20.+(Harvesters-Bay-1)*AquilaLandingArt::BayPitch;
        const FVector Pad=FAquilaLanding::PadOffset(Job.Side);
        const double Runout=-4.65+Pad.Y-Shift-Bend-Job.ClearingAt(Harvesters,Bay,0).Y;
        // Use more time for the longer runs and pick up speed on the straight.
        Travel=(Road+Arc+Runout)*U+Job.Index*Spacing*U*U;
        const double Curve=FMath::Clamp((Travel-Road)/Bend,0.,UE_DOUBLE_HALF_PI);
        const double South=FMath::Max(0.,Travel-Road-Arc);
        // Clear the second ramp's outboard hinge first, then fan west into
        // the parallel lanes. Follow the tangent on both legs of the drive.
        const double West=Job.Side ? 1.+Bay*4. : 0.;
        const double V=FMath::Clamp((South-2.)/11.,0.,1.);
        Angle=Curve+FMath::Atan(West*6.*V*(1.-V)/11.);
        Turn=FQuat(FVector::UpVector,-Angle);
        At={-43.+FMath::Min(Road,Travel)+Bend*FMath::Sin(Curve)-West*Ease(V,0.,1.),
            -4.65+Pad.Y-Shift-Bend*(1.-FMath::Cos(Curve))-South,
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

// Stow each pair on one shelf. Load the far side first so the returning
// grapple has room to open. Both the jaws and the timber use this path.
struct Transfer
{
    const Lift& Log;
    double Start,Side;
    static constexpr double Duration=33.;
    FVector Shelf(int32 Row) const { return {-.68,Side,.598+Row*.675}; }
    static FVector Over(FVector A,FVector B,double U)
    {
        FVector P=FMath::Lerp(A,B,Ease(U,.25,.72));
        P.Z=A.Z+(3.06-A.Z)*Ease(U,0.,.26)-(3.06-B.Z)*Ease(U,.71,1.);
        return P;
    }
    FVector At(double T,int32 Row) const
    {
        return T<Start ? Log.At(T) : Over(Log.Seat,Shelf(Row),(T-Start)/Duration);
    }
};
const Transfer FarSlot{FrontLog,980.,3.43};
const Transfer NearSlot{RearLog,1040.,2.43};

struct Rig
{
    FVector Tool;
    double Jaw,Blade,Rail,Fold;
    explicit Rig(double T,int32 Row=INDEX_NONE)
    {
        const FVector Park(1.53,1.28,1.71);
        Fold=1.-Ease(T,666.,676.)+Ease(T,787.,796.);
        if (Row!=INDEX_NONE && T>=937.)
        {
            Rail=3.03+1.44*(Ease(T,937.,958.)-Ease(T,1103.,1118.));
            Blade=0.;
            Fold=1.-Ease(T,962.,974.)+Ease(T,1083.,1095.);
            Jaw=0.;
            for (const Transfer* Move : {&FarSlot,&NearSlot})
            {
                const double U=T-Move->Start;
                Jaw+=Ease(U,-4.,0.)-Ease(U,Transfer::Duration,Transfer::Duration+4.);
            }
            if (T<FarSlot.Start) Tool=Transfer::Over(Park,FarSlot.Log.Seat,(T-948.)/28.);
            else if (T<1017.) Tool=FarSlot.At(T,Row);
            else if (T<NearSlot.Start) Tool=Transfer::Over(FarSlot.Shelf(Row),NearSlot.Log.Seat,(T-1017.)/19.);
            else if (T<1077.) Tool=NearSlot.At(T,Row);
            else Tool=Transfer::Over(NearSlot.Shelf(Row),Park,(T-1077.)/26.);
            return;
        }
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

static void Timber(Draw Part,FVector P,FQuat Q,int32 Species)
{
    const auto& Style=Woods[Species];
    Round(Part,Bark,P,Q,Radius,Length-.012);
    for (double S : {-1.,1.})
    {
        const FVector Axis=Q.RotateVector({0.,0.,S});
        Round(Part,Sapwood,P+Axis*(Length*.5-.006),Q,.294,.006);
        Round(Part,Bark,P+Axis*(Length*.5-.002),Q,Style.Ring,.003);
        Round(Part,Sapwood,P+Axis*(Length*.5+.0005),Q,Style.Heart,.003);
        if (Species==Cedar)
            Round(Part,Bark,P+Axis*(Length*.5+.003),Q,.083,.003);
        if (Species==Starwood)
            for (int32 J=0;J<5;++J)
            {
                const FQuat Ray=Q*FQuat(FVector::UpVector,J*UE_DOUBLE_TWO_PI/5.);
                Part(Sapwood,P+Axis*(Length*.5+.003)+Ray.RotateVector({.116,0.,0.}),{.2,.039,.003},Ray);
            }
    }
    for (int32 I=0;I<8;++I)
    {
        const FQuat Ridge=Q*FQuat(FVector::UpVector,I*UE_DOUBLE_PI*.25);
        const double Z=.127*(I%5-2);
        if (Species==Silverwood)
        {
            // Short transverse scars in pale, smooth bark.
            for (int32 J=-1;J<=1;++J)
                Part(J ? Steel : Dark,P+Ridge.RotateVector({.315,.013*(I%3-1),Z+.61*J}),
                    {.014,.096+.036*((I+J+3)%3),.038+.016*(I%3)},Ridge);
        }
        else if (Species==Starwood)
        {
            // Split veins meet at the same angle as the rays in the heartwood.
            for (double S : {-1.,1.})
                Part(Leaf,P+Ridge.RotateVector({.315,.01,Z+.35*S}),{.018,.042,.736},
                    Ridge*FQuat(FVector::ForwardVector,.194*S));
        }
        else
        {
            const int32 Grain=Species==Redwood ? Slate : Species==Cedar && I%2 ? Sapwood : Bark;
            Part(Grain,P+Ridge.RotateVector({.318,.015,Z}),
                {.044,Species==Redwood ? .042 : .079,1.17+.17*(I%4)},Ridge);
        }
    }
}

// Bolted to the deck beside the robot. Cross straps close above a pair
// only after the second log settles and the grapple has withdrawn.
static void Rack(Draw Part,const FAquilaLanding& L,int32 Species,int32 Side)
{
    const FQuat Flat=FQuat::Identity;
    const FQuat Axial(FVector::RightVector,-UE_DOUBLE_HALF_PI);
    Part(Slate,{-.68,2.93,.037},{2.87,2.26,.256},Flat);
    for (double X : {-1.52,.16})
    {
        Part(Steel,{X,2.93,.222},{.22,2.21,.123},Flat);
        for (double Y : {1.94,3.92})
        {
            Part(Alloy,{X,Y,1.26},{.153,.149,2.32},Flat);
            Part(Slate,{X,Y,.356},{.29,.237,.429},Flat);
            Part(Amber,{X,Y,2.361},{.167,.165,.148},Flat);
        }
        Part(Steel,{X,2.93,1.27},{.091,.087,2.18},Flat);
    }
    for (int32 Row=0;Row<L.Lift(Side).TimberLoads;++Row)
    {
        const double T=L.CrewTick(Side)-Row*FAquilaLanding::LoggingCycle;
        for (const Transfer* Move : {&FarSlot,&NearSlot})
        {
            const FVector Seat=Move->Shelf(Row);
            const bool Seated=T>=Move->Start+Transfer::Duration;
            if (Seated) Timber(Part,Seat,Axial,Species);
            Part(Seated ? Mint : Steel,{.772,Seat.Y+.252*(Row-1),.043},{.062,.205,.092},Flat);
        }
        const double Lock=Ease(T,1082.,1093.);
        if (Lock<=0.) continue;
        for (double X : {-1.52,.16})
        {
            const double Z=NearSlot.Shelf(Row).Z+.338;
            Part(Dark,{X,1.94+.99*Lock,Z},{.18,1.98*Lock,.042},Flat);
            for (double Y : {1.94,3.92})
            {
                Part(Steel,{X,Y,Z},{.25,.204,.175},Flat);
                Part(Mint,{X+.129,Y,Z},{.026,.164,.063},Flat);
            }
        }
    }
}

static void PineCrown(Draw Part,FVector Crown,FQuat Tilt,double Slip,int32 Tree)
{
    // Swept boughs fan out from the same stem. Ground contact folds the
    // bottom fans rather than letting the canopy float above the stump.
    for (int32 J=0;J<5;++J)
    {
        for (int32 I=0;I<8;++I)
        {
            const FQuat Radial=Tilt*FQuat(FVector::UpVector,I*UE_DOUBLE_PI*.25+J*.46+Tree*.31);
            const FVector Joint=Crown+Tilt.RotateVector({0.,0.,.97+.732*J+.05*((I+Tree)%3)});
            const double Span=1.69-J*.278+.13*FMath::Sin(double(I*9+J*4+Tree*5));
            const FVector Outer=Joint+Radial.RotateVector({Span,0.,-.62});
            const double Height=FMath::Max(.21,Outer.Z);
            // A fallen branch bends clear of the track on the next trip.
            const FVector Tip(Outer.X,FMath::Max(Outer.Y,1.76*Slip),Height);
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
}

// Build from the felling hinge, so the same branches land with the tree.
// Keep the new crowns within the pine camera's height and cut clearance.
static void Branches(Draw Part,FVector StemTop,FQuat Tilt,double Slip,int32 Tree,int32 Species)
{
    const int32 Layers=Species==Cedar ? 4 : Species==Redwood ? 6 : 3;
    const int32 Arms=Species==Starwood ? 5 : Species==Silverwood ? 6 : 8;
    auto Frond=[&](FVector A,FVector B,int32 Paint,double Width,double Thick)
    {
        const FVector D=B-A;
        if (D.SizeSquared()>.0001)
            Part(Paint,(A+B)*.5,{D.Size(),Width,Thick},D.ToOrientationQuat());
    };
    for (int32 J=0;J<Layers;++J)
    {
        const double U=double(J)/(Layers-1);
        const double H=Species==Silverwood ? 1.43+2.24*U : .92+2.82*U;
        const FVector Joint=StemTop+Tilt.RotateVector({0.,0.,H});
        for (int32 I=0;I<Arms;++I)
        {
            const FQuat Radial=Tilt*FQuat(FVector::UpVector,I*UE_DOUBLE_TWO_PI/Arms+J*.57+Tree*.31);
            const double Wobble=.09*FMath::Sin(double(5*I+J*3+Tree));
            auto Branch=[&](double Span,double Rise)
            {
                const FVector P=Joint+Radial.RotateVector({Span,0.,Rise});
                return FVector(P.X,FMath::Max(P.Y,1.96*Slip),FMath::Max(.18,P.Z));
            };
            if (Species==Cedar)
            {
                // Broad shelves of overlapping, flattened sprays.
                const double R=2.14-1.24*U+Wobble;
                Frond(Joint,Branch(.81*R,-.18),Pine,.72*R,.285);
                Frond(Branch(.62*R,-.18),Branch(R,.016),Leaf,.51*R,.175);
            }
            else if (Species==Redwood)
            {
                const double R=1.08-.65*U+Wobble;
                Frond(Joint,Branch(.87*R,.29),Pine,.8*R,.56);
                Frond(Branch(.64*R,.19),Branch(R,.71),I%3 ? Pine : Leaf,.45*R,.26);
            }
            else if (Species==Silverwood)
            {
                // Arching silver limbs carry hanging plumes at their tips.
                const double R=1.75-.58*U+Wobble;
                const FVector Elbow=Branch(.74*R,.61);
                Frond(Joint,Elbow,Bark,.142,.151);
                Frond(Elbow,Branch(R,.22),Pine,.72,.435);
                Frond(Branch(R,.31),Branch(R+.15,-.85+Wobble),Leaf,.46,.237);
            }
            else
            {
                const double R=2.04-.94*U;
                Frond(Joint,Branch(.68*R,.21),Pine,.56*R,.39);
                Frond(Branch(.52*R,.17),Branch(R,.64),Leaf,.26*R,.238);
                Frond(Branch(.9*R,.54),Branch(R+.17,.78),Sapwood,.127,.125);
            }
        }
    }
    Part(Leaf,StemTop+Tilt.RotateVector({0.,0.,4.07}),{.46,.46,.66},Tilt);
}

static void HarvestTree(Draw Part,double T,bool Still,int32 Tree,int32 Species)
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
    if (T<RearLog.Start) Timber(Part,Base+Tilt.RotateVector({0.,0.,Length*1.5}),Tilt,Species);
    if (T<FrontLog.Start) Timber(Part,Base+Tilt.RotateVector({0.,0.,Length*.5}),Tilt,Species);

    const FVector Crown=Base+Tilt.RotateVector({0.,0.,2.*Length});
    Round(Part,Bark,Crown+Tilt.RotateVector({0.,0.,1.06}),Tilt,.27,2.10);
    Round(Part,Sapwood,Crown+Tilt.RotateVector({0.,0.,.009}),Tilt,.223,.006);
    Round(Part,Bark,Crown+Tilt.RotateVector({0.,0.,3.05}),Tilt,.165,2.01);
    if (Species) Branches(Part,Crown,Tilt,Slip,Tree,Species);
    else PineCrown(Part,Crown,Tilt,Slip,Tree);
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

static void Chassis(Draw Part,const Route& M,double T,bool Unload)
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
        const Transfer& Move=S<0. ? NearSlot : FarSlot;
        const bool Loaded=T>=Move.Log.Start+37. && (!Unload || T<Move.Start);
        Part(Loaded ? Mint : Ice,{-2.102,S*.42,1.215},{.067,.64,.095},Flat);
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
        if (T>=789. && (!Unload || T<965.))
        {
            const double A=Ease(T,789.,801.)-(Unload ? Ease(T,950.,965.) : 0.);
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
    const double Fold=G.Fold;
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
    const auto& L=Yard.Battle.Landing;
    const int32 Species=Yard.Battle.ForestKind();
    const auto& Style=Woods[Species];
    // The bark color uniquely identifies the palette on this particular
    // stage. Reapply only when the landing changes, including back to pine.
    auto Finish=[this](int32 Paint)
    {
        return CastChecked<UMaterialInstanceDynamic>(Tools->Effects[Paint]->GetMaterial(0));
    };
    auto* Trunk=Finish(Bark);
    if (!Trunk->K2_GetVectorParameterValue(TEXT("Color")).Equals(Style.Trunk))
    {
        Trunk->SetVectorParameterValue(TEXT("Color"),Style.Trunk);
        Finish(Sapwood)->SetVectorParameterValue(TEXT("Color"),Style.Cut);
        Finish(Pine)->SetVectorParameterValue(TEXT("Color"),Style.Shade);
        Finish(Leaf)->SetVectorParameterValue(TEXT("Color"),Style.Tip);
    }
    const bool Still=AquilaInspection::ReducedMotion();
    auto DrawBay=[&](const Trip& Job,int32 Bay)
    {
        const auto& Craft=L.Lift(Job.Side);
        const double T=Job.Time;
        const bool Unload=Craft.TimberLoads>0;
        const int32 Trees=Unload ? FAquilaLanding::MaxTimberLoads : 1;
        const double LaneY=-Bay*AquilaLandingArt::BayPitch;
        const int32 Signal=AquilaLandingArt::GateLight(L.Fleet() ? Job.Side : Bay);
        for (int32 Tree=0;Tree<Trees;++Tree)
        {
            const FVector Stop=Job.ClearingAt(Craft.Harvesters,Bay,Tree);
            const auto Site=[this,Stop](int32 Paint,FVector P,FVector Size,FQuat Q)
            {
                Metal(Paint,Stop+Heading.RotateVector(P),Size,Heading*Q);
            };
            double Age=Tree>Job.Index ? 0. : Job.Frame-Tree*FAquilaLanding::LoggingCycle;
            if (Craft.bTransportLost)
            {
                // An already severed tree finishes falling. Stop the cut
                // and leave any timber still on the ground where it fell.
                const double Lost=L.Practice.bActive ? Age : Craft.TransportLostTick-Tree*FAquilaLanding::LoggingCycle;
                if (L.Practice.bActive) Age+=L.Tick-Craft.TransportLostTick;
                Age=FMath::Min(Age,Lost>=562. ? FMath::Max(616.,Lost) : Lost);
            }
            HarvestTree(Site,Age,Still || Craft.bTransportLost,Tree+(Bay+2*Job.Side)*Trees,Species);
            if (!Still && !Craft.bTransportLost && Tree==Job.Index) Sawdust(Site,T);
        }
        if (Craft.bTransportLost) return;
        if (Unload)
        {
            if (L.Ramp(Job.Side)<=0.) return;
            const FVector RackBase=L.Ship(Job.Side)+AquilaForestry::Dock+FVector(0.,LaneY,0.);
            const auto BayPart=[this,RackBase](int32 Paint,FVector P,FVector Size,FQuat Q)
            {
                Metal(Paint,RackBase+P,Size,Q);
            };
            AquilaForestry::Rack(BayPart,L,Species,Job.Side);
            if (Craft.Harvesters>1)
                for (double X : {-2.128,.768})
                    BayPart(Signal,{X,2.93,.126},{.042,1.61,.056},FQuat::Identity);
        }
        else if (T<310. || T>=1010.) return;
        const Route M(Job,Craft.Harvesters,Bay);
        const auto Machine=[this,&M](int32 Paint,FVector P,FVector Size,FQuat Q)
        {
            Metal(Paint,M.Local(P),Size,M.Turn*Q);
        };
        Chassis(Machine,M,T,Unload);
        if (Craft.Harvesters>1)
        {
            for (int32 Mark=0;Mark<=Bay;++Mark)
                Machine(Signal,{1.19,.2*(Mark-Bay*.5),2.625},{.562,.122,.034},FQuat::Identity);
            for (double Side : {-1.,1.})
                Machine(Signal,{.037,Side*1.452,1.14},{3.69,.048,.102},FQuat::Identity);
            if (L.Fleet()) Machine(Signal,{1.19,0.,2.645},{.14,1.07,.038},FQuat::Identity);
        }
        AquilaForestry::Gantry(Machine,Rig(T,Unload ? Job.Index : INDEX_NONE),T);
        const FQuat Axial(FVector::RightVector,-UE_DOUBLE_HALF_PI);
        for (const Transfer* Move : {&FarSlot,&NearSlot})
        {
            if (T<Move->Log.Start || (Unload && T>=Move->Start+Transfer::Duration)) continue;
            Timber(Machine,Unload ? Move->At(T,Job.Index) : Move->Log.At(T),Axial,Species);
        }
    };
    for (int32 Side=0;Side<(L.Fleet() ? 2 : 1);++Side)
    {
        const Trip Job(L,Side);
        for (int32 Bay=0;Bay<L.Lift(Side).Harvesters;++Bay) DrawBay(Job,Bay);
    }
}

void AAquilaAtlas::DrawGuardCoverOrder()
{
    using namespace AquilaOrbitArt;
    const auto& B=Yard.Battle;
    const auto& L=B.Landing;
    if ((L.bTransportLost && !L.Fleet()) || L.Tick>=L.FinishTick() || Mode->bCargoFault) return;
    const auto& Hold=Mode->Cargo;
    FString Label;
    int32 Accent=Mint;
    if (L.CoverTick)
    {
        const bool Hit=L.CoverHit[0] || L.CoverHit[1];
        // Hold the readout through the opening volleys. Individual hit
        // flashes last fewer frames than the gap between infantry shots.
        if (L.Tick>650 && !Hit && GroundLens!=EGroundLens::Cover && !L.CanRecall()) return;
        const int32 Left=L.CoverHP[0], Right=L.CoverHP[1];
        Label=FString::Printf(TEXT("[Y]  GUARD VIEW     /     WALLS   %d%%    %d%%"),
            (100*Left+L.CoverMaxHP-1)/L.CoverMaxHP,(100*Right+L.CoverMaxHP-1)/L.CoverMaxHP);
        if (!Left || !Right || Left+Right<L.CoverMaxHP) Accent=Amber;
    }
    else if (B.CanDeployCover())
    {
        const int32 Seconds=(B.DrillDeadline-L.Tick+30)/30;
        if (Hold.HasCover()) Label=FString::Printf(TEXT("[Y]   RAISE TIMBER COVER    /    %d s"),Seconds);
        else if (Hold.Timber>=Hold.CoverCost)
            Label=FString::Printf(TEXT("[Y]   BUILD COVER    /    %d LOGS ONCE    /    %d s"),Hold.CoverCost,Seconds);
        else return;
    }
    else return;
    const FQuat Face=Look.Quaternion()*FRotator(0.,180.,0.).Quaternion();
    constexpr double Depth=.64;
    const double Pixel=Depth*FMath::Tan(FMath::DegreesToRadians(37.))/800.;
    Metal(Dark,Aim(800.,85.,Depth),FVector(5.,672.,64.)*Pixel,Face);
    Metal(Pearl,Aim(800.,82.,Depth-3.*Pixel),FVector(2.,660.,46.)*Pixel,Face);
    Metal(Accent,Aim(800.,109.,Depth-4.*Pixel),FVector(2.,660.,5.)*Pixel,Face);
    WriteAt(Aim(800.,82.,Depth-6.*Pixel),Face,Label,Pixel*27.,FColor(4,12,26));
}

void AAquilaAtlas::DrawFleetOrders()
{
    using namespace AquilaOrbitArt;
    using Phase=FAquilaLanding::EPickup;
    const auto& B=Yard.Battle;
    const auto& L=B.Landing;
    const FQuat Face=Look.Quaternion()*FRotator(0.,180.,0.).Quaternion();
    constexpr double Depth=.64;
    const double Px=Depth*FMath::Tan(FMath::DegreesToRadians(37.))/800.;
    // The pilot can be three cameras away. Keep names, exact keys,
    // remaining time and cargo readable against trees, water or exhaust.
    auto Caption=[&](double X,double Y,const FString& Line,double Size,FColor Ink)
    {
        for (double S : {-1.,1.})
            WriteAt(Aim(X+S*1.6,Y+1.7,Depth),Face,Line,Px*Size,FColor(3,8,18),true);
        WriteAt(Aim(X,Y,Depth-.8*Px),Face,Line,Px*Size,Ink,true);
    };
    for (int32 Side=0;Side<2;++Side)
    {
        const auto& Ship=L.Lift(Side);
        const int32 Logs=L.StowedLoads(Side)*2*Ship.Harvesters;
        const int32 Health=(100*Ship.TransportHP+L.TransportMaxHP-1)/L.TransportMaxHP;
        const TCHAR* Name=Side ? TEXT("KESTREL") : TEXT("BLUE");
        const auto Step=L.PickupState(Side,HeldRecall[Side]!=0);
        const bool Ready=Step==Phase::Ready;
        const int32 Tint=Step==Phase::Lost ? Scarlet : Side ? Amber : Ice;
        const double X=Side ? 1280. : 320.;
        const FString Head=Step==Phase::Lost ? FString::Printf(TEXT("%s   /   SHIP LOST"),Name) :
            FString::Printf(TEXT("%s   /   %d LOGS"),Name,Logs);
        FString Detail=L.PickupMessage(Side,HeldRecall[Side]!=0);
        if (Step==Phase::Lost) Detail=TEXT("No logs recovered");
        else if (Step==Phase::Working) Detail=FString::Printf(TEXT("Trip %d of %d"),1+L.StowedLoads(Side),Ship.TimberLoads);
        if (Step!=Phase::Lost && Step!=Phase::Recovered)
            Detail+=FString::Printf(TEXT("    Hull %d%%"),Health);
        Caption(X,768.,Head,29.,FColor::White);
        Caption(X,812.,Detail,26.,FColor::White);
        // One or two stripes identify the crew without colour. The long
        // stroke only counts down while a pickup can still be accepted.
        for (int32 I=0;I<=Side;++I)
            Metal(Tint,Aim(X-147.-10.*I,767.,Depth),FVector(2.,5.,23.)*Px,Face);
        if (Ready)
        {
            const double Width=366.*L.WindowLeft(Side)/L.RecallWindow;
            Metal(Dark,Aim(X,844.,Depth),FVector(2.,370.,9.)*Px,Face);
            Metal(Tint,Aim(X-183.+Width*.5,844.,Depth-2.*Px),FVector(2.,Width,5.)*Px,Face);
        }
    }
    const bool Done=L.Tick>=L.FinishTick();
    const bool Tracking=GroundLens==EGroundLens::Miner || GroundLens==EGroundLens::Cutter;
    const FString Heading=Done ? FString::Printf(TEXT("%d LOGS IN ORBIT"),B.HarvestedTimber()) :
        FString::Printf(TEXT("WAVE %d   /   %d %s"),L.Wave,L.FriendlyAlive(),L.FriendlyAlive()==1 ? TEXT("GUARD") : TEXT("GUARDS"));
    const FString Detail=Done ? TEXT("[G]   Return to orbit") : Tracking ?
        (ForestSide ? TEXT("[U]   Blue    [1]   Both") : TEXT("[U]   Kestrel    [1]   Both")) :
        TEXT("[U]   Follow crews");
    const auto Lead=L.RecallLead();
    Caption(800.,768.,Heading,27.,FColor::White);
    Caption(800.,812.,Lead.IsSet() ? L.RecallForecast() : Detail,25.,
        Lead.IsSet() && Lead.GetValue()<=0 ? FColor(255,207,102) : FColor::White);
}

void AAquilaAtlas::DrawHarvestOrders()
{
    using namespace AquilaOrbitArt;
    const auto& B=Yard.Battle;
    const auto& L=B.Landing;
    if (L.Practice.bActive || B.bLost || B.bExtracted || B.EscapeLeft>0.f) return;
    DrawGuardCoverOrder();
    // Keep the watched tool in view. Only the most exposed off-camera
    // transport gets a bearing. Prioritize current fire, then hull and load.
    if (L.Defended() && L.Tick<L.FinishTick())
    {
        const int32 Gate=L.NextWaveTick()-L.Tick;
        const FQuat View=Look.Quaternion();
        const FQuat Facing=View*FRotator(0.,180.,0.).Quaternion();
        constexpr double Z=.68;
        const double Unit=Z*FMath::Tan(FMath::DegreesToRadians(37.))/800.;
        auto Signal=[&](double X,double Y,double Span,const FString& Text,int32 Paint)
        {
            Metal(Dark,Aim(X,Y,Z),FVector(4.,Span,39.)*Unit,Facing);
            Metal(Paint,Aim(X,Y+18.,Z-3.*Unit),FVector(2.,Span,3.)*Unit,Facing);
            WriteAt(Aim(X,Y-1.,Z-5.*Unit),Facing,Text,Unit*23.,FColor(255,232,176));
        };
        if (Gate>0 && Gate<=AquilaTune::AlarmTicks())
            Signal(800.,142.,298.,FString::Printf(TEXT("WAVE %d    /    %.1f s"),L.Wave+1,FMath::CeilToInt(Gate/3.)*.1),Amber);
        double Best=-1.;
        int32 DangerSide=INDEX_NONE;
        FVector2D Bearing=FVector2D::ZeroVector;
        for (int32 Side=0;Side<(L.Fleet() ? 2 : 1);++Side)
        {
            if (!L.LiftExposed(Side)) continue;
            const auto& Craft=L.Lift(Side);
            const FVector P=L.Ship(Side)+FVector(5.,-4.*(Craft.Harvesters-1),6.);
            const FVector V=View.UnrotateVector(P-Eye);
            const double Screen=V.X*Unit/Z;
            if (V.X>0. && FMath::Abs(V.Y)<740.*Screen && FMath::Abs(V.Z)<382.*Screen) continue;
            double Near=0.;
            for (const auto& U : L.Units)
                if (U.bBreach && U.bVisible && U.HP>0)
                    Near=FMath::Max(Near,1.-FVector::Dist(U.At,P)/AquilaTune::Get(AquilaTune::GroundRadius));
            if (Near<=0. && !Craft.TransportHit) continue;
            const double Priority=(Craft.TransportHit ? 4. : 0.)+Near+
                (1.-double(Craft.TransportHP)/L.TransportMaxHP)+.15*L.StowedLoads(Side);
            if (Priority<=Best) continue;
            Best=Priority;
            DangerSide=Side;
            Bearing=FVector2D(V.Y,-V.Z);
        }
        if (DangerSide!=INDEX_NONE)
        {
            if (Bearing.IsNearlyZero()) Bearing=FVector2D(0.,1.);
            const double Edge=FMath::Max(FMath::Abs(Bearing.X)/610.,FMath::Abs(Bearing.Y)/247.);
            const FVector2D Point=FVector2D(800.,450.)+Bearing/Edge;
            const bool Hit=L.Lift(DangerSide).TransportHit>0;
            const TCHAR* Pad=L.Fleet() ? (DangerSide ? TEXT("KESTREL") : TEXT("BLUE")) : TEXT("SHIP");
            Signal(Point.X,Point.Y,254.,FString::Printf(TEXT("%s   /   %s"),Pad,Hit ? TEXT("HIT") : TEXT("AT RISK")),Hit ? Scarlet : Amber);
            const FVector2D Ray=Bearing.GetSafeNormal();
            const double Rim=FMath::Min(132./FMath::Max(.01,FMath::Abs(Ray.X)),25./FMath::Max(.01,FMath::Abs(Ray.Y)));
            const FVector2D Tip=Point+Ray*(Rim+16.);
            for (double Sign : {-1.,1.})
            {
                const FVector2D Base=Point+Ray*Rim+FVector2D(-Ray.Y,Ray.X)*(Sign*10.);
                const FVector A=Aim(Base.X,Base.Y,Z),C=Aim(Tip.X,Tip.Y,Z);
                Metal(Amber,(A+C)*.5,{(C-A).Size(),5.*Unit,5.*Unit},(C-A).ToOrientationQuat());
            }
        }
    }
    if (L.Fleet()) { DrawFleetOrders(); return; }
    FString Header,Detail;
    double Fraction=1.;
    int32 Light=Mint;
    if (B.ToolBerthOpen() && B.ConvoySize()>1 && B.FreeSlots()>0)
    {
        Header=FString::Printf(TEXT("[J]   %d HARVESTERS    /    DEFEND AGAINST WAVES"),B.ConvoySize());
        Detail=TEXT("[L]   One harvester       [M]   Iron mine");
        if (B.Fit.Tier==3 && B.FreeSlots()>=4)
        {
            Header=TEXT("[U]   TWO DROPSHIPS   /   FOUR HARVESTERS");
            Detail=TEXT("[J]   Three harvesters    [L]   One    [M]   Mine");
        }
        Fraction=FMath::Clamp(1.-double(L.Tick-1)/B.DrillDeadline,0.,1.);
    }
    else if (L.Defended() && L.Tick<L.FinishTick())
    {
        const bool Mine=L.DefendedMine();
        const int32 Logs=L.StowedLoads()*L.Harvesters*2;
        const int32 HullLeft=(100*L.TransportHP+L.TransportMaxHP-1)/L.TransportMaxHP;
        if (L.bTransportLost)
        {
            Header=TEXT("DROPSHIP DESTROYED");
            Detail=Mine ? TEXT("Iron lost.  [G]   Return to orbit") : TEXT("Timber lost.  [G]   Return to orbit");
            Light=Amber;
        }
        else
        {
            const bool Queued=Mine && L.MineTrips()>L.MineIndex()+1;
            const int32 Iron=L.MineSlots*L.StowedLoads();
            if (HeldRecall[0]) Header=TEXT("RECALL QUEUED");
            else if (Mine && L.CanRecall())
            {
                const int32 Left=L.WindowLeft();
                if (B.CanOrderSecondRun())
                    Header=FString::Printf(TEXT("[J]   TAKE %d IRON    /    [N]   GO FOR %d    /    %d s"),Iron,Iron+L.MineSlots,(Left+29)/30);
                else if (Queued)
                    Header=FString::Printf(TEXT("[J]   TAKE %d IRON    /    NEXT TRIP IN %d s"),Iron,(Left+29)/30);
                else Header=FString::Printf(TEXT("[J]   LIFT WITH %d IRON    /    %d s"),Iron,(Left+29)/30);
                Fraction=double(Left)/L.RecallWindow;
                Light=Amber;
            }
            else if (Mine && (L.bRecalled || L.StowedLoads()==L.MineTrips()))
                Header=FString::Printf(TEXT("%s    /    %d IRON"),*L.PickupMessage().ToUpper(),Iron);
            else if (Mine && B.CanOrderSecondRun())
            {
                const int32 Left=L.MineStow+L.RecallWindow-(L.Tick-L.MineIndex()*L.MineCycle);
                Header=FString::Printf(TEXT("[N]   RISK ANOTHER TRIP FOR %d IRON"),L.MineSlots*(L.MineTrips()+1));
                Fraction=double(Left)/(L.MineStow+L.RecallWindow-L.SecondOpen);
                Light=Amber;
            }
            else if (Queued && L.MinerTick()>=L.SecondOpen)
                Header=L.MineTrips()==2 ? TEXT("SECOND LOAD ORDERED") : TEXT("THIRD LOAD ORDERED");
            else if (L.CanRecall())
            {
                const int32 Left=L.WindowLeft();
                Header=FString::Printf(TEXT("[J]   RECALL WITH %d LOGS    /    %d s"),Logs,(Left+29)/30);
                Fraction=double(Left)/L.RecallWindow;
                Light=Amber;
            }
            else if (L.bRecalled || (!Mine && L.StowedLoads()==L.TimberLoads))
                Header=FString::Printf(TEXT("%s    /    %d LOGS"),*L.PickupMessage().ToUpper(),Logs);
            else if (L.TransportHit || L.TransportHP<L.TransportMaxHP || L.Tick-L.LastWaveTick<75)
            {
                Header=L.TransportHP<L.TransportMaxHP ? TEXT("DROPSHIP UNDER FIRE") :
                    Mine ? TEXT("HOLD THE MINE") : TEXT("HOLD THE ROAD");
                Fraction=double(L.TransportHP)/L.TransportMaxHP;
                Light=L.TransportHP<L.TransportMaxHP ? Amber : Mint;
            }
            else return;
            Detail=FString::Printf(TEXT("Wave %d    /    %d guards    /    Hull %d%%"),L.Wave,L.FriendlyAlive(),HullLeft);
            if (L.CanRecall() && L.RecallLead().IsSet())
                Detail=FString::Printf(TEXT("%d guards   /   Hull %d%%   /   %s"),L.FriendlyAlive(),HullLeft,*L.RecallForecast());
        }
    }
    else return;
    // Match the mine's short decision prompt on every surface camera.
    const FQuat Face=Look.Quaternion()*FRotator(0.,180.,0.).Quaternion();
    constexpr double Depth=.64;
    const double Pixel=Depth*FMath::Tan(FMath::DegreesToRadians(37.))/800.;
    Metal(Dark,Aim(800.,797.,Depth),FVector(5.,724.,104.)*Pixel,Face);
    Metal(Pearl,Aim(800.,794.,Depth-3.*Pixel),FVector(2.,708.,84.)*Pixel,Face);
    const double Width=FMath::Max(1.,708.*Fraction);
    Metal(Light,Aim(446.+Width*.5,842.,Depth-4.*Pixel),FVector(2.,Width,5.)*Pixel,Face);
    WriteAt(Aim(800.,775.,Depth-6.*Pixel),Face,Header,Pixel*30.,FColor(4,12,26));
    WriteAt(Aim(800.,814.,Depth-6.*Pixel),Face,Detail,Pixel*26.,FColor(14,28,37));
}

void AAquilaAtlas::ForesterCamera()
{
    using namespace AquilaForestry;
    const auto& L=Yard.Battle.Landing;
    const int32 Side=L.Fleet() ? ForestSide : 0;
    const Trip Job(L,Side);
    const double T=Job.Time;
    const Route M(Job,L.Harvesters);
    auto Point=[this](FVector From,FVector To)
    {
        Eye=From;
        Look=(To-From).Rotation();
    };
    auto Follow=[&](FVector From,FVector To){ Point(M.Local(From),M.Local(To)); };
    if (L.Convoy() && GroundLens==EGroundLens::Miner)
    {
        if (L.Fleet())
        {
            const Route Partner(Job,2,1);
            const FVector Mid=(M.At+Partner.At)*.5;
            const FVector Pad=L.Ship(Side)+FVector(0.,-4.,0.);
            const auto Phase=L.PickupState(Side);
            if (Phase==FAquilaLanding::EPickup::Ready || Phase==FAquilaLanding::EPickup::Accepted ||
                Phase==FAquilaLanding::EPickup::Closing)
            {
                // Frame the guard lane and both harvesters at the hinge.
                // The camera stays with this crew when the other one leaves.
                Point(Pad+FVector(31.,12.,7.3),Pad+FVector(13.,3.2,2.8));
            }
            else if (T>=944. || (Job.Index && T<288.))
                Point(Pad+FVector(-10.75,-2.,6.),Pad+FVector(5.,-2.,2.));
            else if (T<382. || T>=901.)
                Point(Pad+FVector(39.,9.,15.),Pad+FVector(9.,-4.,2.));
            else if (T>=495. && T<790.)
                Point(Mid+FVector(-11.,16.,15.),Mid+FVector(2.,-1.,3.));
            else Point(Mid+FVector(4.,13.,25.),Mid+FVector(0.,0.,1.));
            return;
        }
        // Keep all ramps, saws and racks in frame. The cutter feed still
        // rides with the first machine.
        const double Half=.5*AquilaLandingArt::BayPitch*(L.Harvesters-1);
        const FVector Ship=L.Ship()-FVector(0.,Half,0.);
        const double Mid=-16.+Half;
        if (T>=944. || (Job.Index && T<288.))
            Point(Ship+FVector(-10.75,-2.,6.),Ship+FVector(5.,-2.,2.));
        else if (T<401. || T>=882.) Point({-6.,25.,23.},{-29.,-Half-4.,2.});
        else if (T>=468. && T<790.)
        {
            const double South=Clearing.Y-Spacing*Job.Index;
            Point({Mid-16.,South-18.,14.},{Mid+2.,South+1.,4.});
        }
        else
        {
            // The outside machine travels farther around the bend. Keep the
            // camera between the two moving ends of the group on both legs.
            const Route Inner(Job,L.Harvesters,L.Harvesters-1);
            const auto Center=(M.At+Inner.At)*.5+FVector(0.,0.,1.);
            Point(Center+FVector(1.,15.,30.),Center);
        }
        return;
    }
    if (L.TimberLoads && (T>=960. || (Job.Index && T<288.)))
    {
        const FVector RackBase=L.Ship(Side)+AquilaForestry::Dock;
        if (T<288. || T>=1082.)
        {
            // From the back of the hold, keep the ends of the stacked logs
            // in view while the empty robot drives away through the hatch.
            Point(RackBase+FVector(-5.47,1.78,2.38),RackBase+FVector(.4,1.4,1.44));
        }
        else if (GroundLens==EGroundLens::Cutter)
            Follow({.69,0.,2.49},Rig(T,Job.Index).Tool);
        else
        {
            const double Track=Ease(T,960.,1081.);
            Point(RackBase+FVector(5.28,4.47-1.41*Track,4.26),RackBase+FVector(-.4,1.51,1.93));
        }
    }
    else if (GroundLens==EGroundLens::Cutter)
    {
        if (T<499.) Follow({2.21,0.,2.03},{6.89,0.,1.18});
        else if (T<615.) Follow({.51,1.36,1.49},{Stem,2.82,.61});
        else if (T<670.) Follow({.41,1.39,1.78},{Rig(T).Tool.X,Lane,Radius});
        else if (T<789.) Follow({1.62,1.62,3.08},{-.77,1.64,1.38});
        else Follow({.69,0.,2.49},{-1.79,0.,1.47});
    }
    else if (Job.Index ? T<470. && M.Travel<20. : T<376.) Point({-21.,-12.2,3.65},M.Local({.22,0.,1.49}));
    else if (T<(Job.Index ? 478. : 470.)) Follow({-5.91,2.54,3.27},{.6,0.,1.58});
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
    else if (T<898. || M.Travel>28.) Follow({5.63,1.93,3.59},{-.42,0.,1.41});
    else Point({-23.86,-13.62,4.93},M.Local({-.44,0.,1.31}));
}
