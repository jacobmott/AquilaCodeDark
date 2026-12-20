#include "AquilaConsole.h"
#include "AquilaAtlas.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "AquilaInspection.h"
#include "Camera/CameraComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"

// A hinged binocular stand sits between the spectator and the action. Local
// dimensions are scaled together for a human observer and a miniature gun cam.
FVector FAquilaConsole::Point(FVector2D UV,double Depth) const
{
    return FVector(1.,(UV.X-.5)*Width*2.,(.5-UV.Y)*Width*2./Aspect)*Depth;
}

FVector2D FAquilaConsole::Site(FVector World) const
{
    const FVector Local=Pilot.Camera->GetComponentTransform().InverseTransformPositionNoScale(World);
    if (Local.X<=0.) return FVector2D(-1.,-1.);
    const double K=2.*Local.X*Width;
    return {.5+Local.Y/K,.5-Local.Z*Aspect/K};
}

void FAquilaConsole::Frame()
{
    using namespace AquilaOrbitArt;
    const double Unit=Width*2./Aspect;
    for (double Sign : {-1.,1.})
    {
        // Raked canopy posts. The tips of the inner rails taper away at the brow.
        auto P=[&](double U,double V,double Depth){return Point({.5+Sign*U,V},Depth);};
        for (int32 I=0;I<7;++I)
        {
            const double A=.035+I*.14, B=A+.14;
            const FVector From=P(.482,A,928.-250.*A),To=P(.482,B,928.-250.*B);
            Deck.Tools->Segment(Dark,From,To,35.*Unit);
            Deck.Tools->Segment(Steel,From-FVector(22,0,0),To-FVector(22,0,0),13.*Unit);
            Deck.Tools->Segment(Sign<0 ? Ice : Lamp,From-FVector(30,0,0),To-FVector(30,0,0),3.*Unit);
            Deck.Tools->Segment(Alloy,From,P(.494,A+.031,874.-250.*A),12.*Unit);
        }
        FVector End=P(0.,.984,684.);
        for (int32 I=1;I<=6;++I)
        {
            const double T=I/6.;
            const FVector Next=P(.492*T,.984,684.+143.*T*T);
            Deck.Tools->Segment(Dark,End,Next,49.*Unit);
            Deck.Tools->Segment(Steel,End+FVector(0,0,24)*Unit,Next+FVector(0,0,24)*Unit,12.*Unit);
            Deck.Tools->Segment(Ice,End+FVector(0,0,31)*Unit,Next+FVector(0,0,31)*Unit,2.1*Unit);
            End=Next;
        }
    }
    if (Pilot.Game()->ArenaDraft)
    {
        // Two crewed scale models on independent turntables. Fit changes
        // update the corresponding mount here before a new duel starts.
        for (int32 Side=0;Side<2;++Side)
        {
            const auto* Mesh=Deck.Tools->Craft[DeltaFighter+Side].Get();
            if (!Mesh) continue;
            const double Sign=Side ? 1. : -1.;
            const int32 Paint=Side ? Lamp : Ice;
            const double Clock=AquilaInspection::ReducedMotion() ? 0. : Deck.Time;
            const FVector Center=Point({.5+Sign*.185,.42},1080.);
            const double U=FMath::Min(Width*1.125,Unit)*1080.;
            const double Size=.52*U/FMath::Max(1.,Mesh->GetBoundingBox().GetSize().X);
            const FQuat Tilt=FRotator(6.,-Sign*(72.+24.*FMath::Sin(Clock*.75)),Sign*(32.+14.*FMath::Sin(Clock))).Quaternion();
            const FTransform Pose(Tilt,Center-Tilt.RotateVector(Mesh->GetBoundingBox().GetCenter()*Size),FVector(Size));
            Deck.Tools->Place(DeltaFighter+Side,Pose);
            Deck.Tools->Place(DeltaPilot+Side,Pose);
            const auto& Draft=Pilot.Game()->ArenaDraft->Side[Side];
            for (int32 Slot=0; Slot<FAquilaArenaFit::Slots; ++Slot)
            {
                const auto Type=Draft.Mount[Slot];
                if (Type==EAquilaArenaTurret::Empty) continue;
                const FVector Seat=Slot==2 ? FVector(.23,0.,Side ? -4.93 : -6.13) :
                    Side ? (Slot ? FVector(-10.8,0.,3.88) : FVector(10.5,0.,1.42)) : FVector(-5.,Slot ? 10. : -10.,-.55);
                const FVector At=Pose.TransformPosition(Seat*100.);
                const FQuat Aim=Tilt*FRotator(0.,Side && Slot==1 ? 180. : 0.,Slot==2 ? 180. : 0.).Quaternion();
                Deck.Metal(Steel,At,FVector(.063,.052,.046)*U,Aim);
                for (double Offset : {-1.,1.})
                {
                    Deck.Metal(Alloy,At+Aim.RotateVector(FVector(.038,.014*Offset,.02)*U),FVector(.082,.014,.015)*U,Aim);
                    Deck.Metal(Type==EAquilaArenaTurret::Pulse ? Mint : Lamp,At+Aim.RotateVector(FVector(.08,.014*Offset,.02)*U),FVector(.013)*U,Aim);
                }
            }
            const FVector Base=Center-FVector(0,0,.302*U);
            for (int32 I=0; I<48; ++I)
            {
                const FQuat Q=FRotator(0.,I*7.5,0.).Quaternion();
                const FVector P=Base+Q.GetForwardVector()*(.206*U);
                Deck.Metal(I%4 ? Dark : Steel,P,U*FVector(.078,.032,.056),Q);
                Deck.Metal((I+int32(Clock*6.))%8==0 ? Pearl : Paint,P+FVector(0,0,.031*U),
                    U*FVector(.016,.029,.007),Q);
            }
            Deck.Tools->Segment(Slate,Base,Base-FVector(0,0,.43*U),.14*U);
            Deck.Tools->Segment(Steel,Base,Base+FVector(.12,Sign*.37,-.25)*U,.054*U);
        }
    }
    // The tracking sight is made of lenses, with target details on the lock.
    const bool Arena=Pilot.Game()->Arena.IsSet();
    const FVector M=Arena ? Pilot.ArenaMarker : Pilot.CarrierMarker;
    if ((Arena ? Pilot.bArenaTracking && Pilot.ArenaTarget!=INDEX_NONE && !Pilot.Game()->ArenaDraft :
        Pilot.CarrierContact!=INDEX_NONE && Pilot.CarrierCamerasAvailable()) && M.Z>0. && M.X>0. && M.X<1. && M.Y>0. && M.Y<1.)
    {
        const double R=FMath::Clamp(M.Z*Aspect+.0055,.023,.26);
        for (double X : {-1.,1.})
            for (double Y : {-1.,1.})
            {
                const FVector Corner=Point({M.X+R*X/Aspect,M.Y+R*Y},860.);
                for (FVector Dir : {FVector(0,-X,0),FVector(0,0,Y)})
                    Deck.Tools->Segment(Mint,Corner,Corner+Dir*(Unit*860.*FMath::Min(.022,R*.42)),1.7*Unit);
            }
    }
}

bool FAquilaConsole::Part(int32 Id,FVector2D UV,double Radius,int32 Kind,FString Hint,bool On)
{
    if (Press!=INDEX_NONE) return Press==Id;
    using namespace AquilaOrbitArt;
    if (UV.X<=0. || UV.X>=1. || UV.Y<=0. || UV.Y>=1.) return false;
    Pilot.ConsoleHits.Add({Id,UV,Radius,Kind==INDEX_NONE ? 0 : 1});
    const FVector At=Point(UV,850.);
    const double Unit=850.*Width*2./Aspect;
    const bool Focus=Deck.Focus==Id;
    if (Kind==INDEX_NONE)
    {
        const double R=Radius*Unit*.73;
        for (double S : {-1.,1.})
        {
            const FVector Q=At+FVector(0,S*R,0);
            Deck.Metal(Focus ? Pearl : On ? Lamp : Steel,Q,FVector(.18,.25,.85)*R);
        }
        return false;
    }
    // The original gallery models rotate inside their cradles. Leave their
    // centres unobstructed and put the reader on the toe of each cradle.
    const FQuat Face=(-At).ToOrientationQuat();
    const FVector Foot=Point(UV+FVector2D(0.,Radius*.96),850.);
    const double R=Unit*Radius;
    Deck.Metal(Slate,Foot,FVector(.29,1.46,.20)*R,Face);
    Deck.Metal(On ? Mint : Focus ? Pearl : Steel,Foot+Face.GetForwardVector()*(.16*R),FVector(.06,1.34,.058)*R,Face);
    Deck.Etch(Id,Foot+Face.GetForwardVector()*(.21*R),Face,Unit*.038,Hint);
    return false;
}

bool FAquilaConsole::Key(int32 Id,int X,int Y,int32 Kind,FString Hint,bool On,double Fill)
{
    if (Press!=INDEX_NONE) return Press==Id;
    using namespace AquilaOrbitArt;
    namespace K=AquilaConsoleArt;
    namespace D=AquilaDockArt;
    const bool Side=FMath::Abs(X)==5;
    const bool Focus=Deck.Focus==Id;
    const double Sign=X<0 ? -1. : 1.;
    const double Depth=Side ? 700.+Y*41. : 616.+X*X*7.8+Y*14.;
    const double Rake=Side ? (.0024*Y*Y) : .0;
    const double Rise=FMath::Abs(Y)==3 && !Side ? .00124*X*X*FMath::Sign(double(Y)) : 0.;
    const FVector2D UV(.5+.088*X-Sign*Rake,.5-.138*Y+Rise);
    const FVector At=Point(UV,Depth);
    const double R=Depth*Width*2.*FMath::Min(.055/Aspect,.033);
    const FQuat Face=FRotator((-At).Rotation().Pitch*(Side ? .9 : 1.72),
        180.+At.Rotation().Yaw*(Side ? 1.63 : .61),0.).Quaternion();
    const FVector Out=Face.GetForwardVector(), Up=Face.GetUpVector(), Axis=Face.GetRightVector();
    Pilot.ConsoleHits.Add({Id,UV,.063,2});
    Deck.Nodes.Add({Id,At,.79*R,.79*R,Hint});
    // Each dial has a bolted cuff, recessed enamel and a separate moving part.
    const FVector Rail=Side ? Point({.5+Sign*.482,UV.Y},928.-250.*UV.Y) :
        FMath::Abs(Y)==3 ? Point({UV.X,Y==3 ? -.04 : .984},687.+5.*X*X) :
        Point({.5+Sign*.482,UV.Y},886.);
    Deck.Tools->Segment(Steel,At-Out*(.42*R),Rail,.43*R);
    Deck.Tools->Segment(Dark,At-Out*(.22*R),Rail,.24*R);
    const int32 Rim=Focus ? Pearl : On ? Mint : Steel;
    const int32 Light=Focus ? White : On ? Mint : Ice;
    auto Bar=[&](int32 Mat,double Dp,double H,double V,double W,double L,double Thick,double Bank=0.)
    {
        Deck.Metal(Mat,At+(Out*Dp-Axis*H+Up*V)*R,FVector(Thick,W,L)*R,Face*FRotator(0.,0.,Bank).Quaternion());
    };
    Bar(Steel,-.65,0,0,1.72,1.47,.46);
    Bar(Dark,-.41,0,0,1.66,1.34,.61);
    for (double Corner : {-1.,1.})
    {
        Bar(Alloy,-.25,Corner*.81,.51,.11,.17,.38);
        Bar(Steel,-.22,Corner*.81,-.51,.11,.17,.38);
    }
    Bar(Slate,-.13,0,0,1.32,1.65,.4);
    for (int32 I=0; I<8; ++I)
    {
        const FQuat Turn=Face*FRotator(0.,0.,45.*I).Quaternion();
        Deck.Metal((I%2 && !Focus) ? Steel : Rim,At+Turn.GetUpVector()*(.808*R)-Out*(.11*R),
            FVector(.49,.68,.126)*R,Turn);
    }
    const double Lift=Focus ? .36 : .23;
    if (Kind<K::Play && (Kind<D::Hull0 || Kind>D::Hull0+3) && Kind!=D::Fighter)
        Deck.Tools->Prop(Kind,At+Out*(Lift*R),.62*R,180.,On,Face);
    else if (Kind==D::Fighter || (Kind>=D::Hull0 && Kind<=D::Hull0+3))
    {
        const bool Wing=Kind==D::Fighter;
        Bar(Kind==D::Hull0+3 ? Lamp : Pearl,Lift,0,0,Kind==D::Hull0+3 ? .28 : .20,1.23,.26);
        for (double S : {-1.,1.})
        {
            Bar(Alloy,Lift,.29*S,-.1,.26,Wing ? .85 : .99,.19,Wing ? -S*46. : Kind==D::Hull0+2 ? -S*18. : 0.);
            Bar(X>0 ? Lamp : Ice,Lift+.04,.38*S,-.54,.21,.14,.21);
            if (!Wing) Bar(Steel,Lift,.47*S,.04,.16,.58,.14);
        }
    }
    else if (Kind==K::Play || Kind==K::Fast || Kind==K::Right || Kind==K::Left || Kind==K::Arrow)
    {
        const double Dir=Kind==K::Left ? -1. : 1.;
        const int32 Count=Kind==K::Fast ? 2 : 1;
        for (int32 I=0; I<Count; ++I)
            for (double S : {-1.,1.})
                Bar(Kind==K::Play ? Mint : Pearl,Lift,(I-.5*(Count-1))*.51,.234*S,.66,.18,.27,-S*Dir*42.);
        if (Kind==K::Play) Bar(Mint,Lift,-.227,0,.17,1.05,.27);
        if (Kind==K::Arrow) Bar(Light,Lift,-.21,0,.78,.13,.18);
    }
    else if (Kind==K::Pause || Kind==K::Stop)
    {
        if (Kind==K::Pause) for (double S : {-1.,1.}) Bar(Lamp,Lift,S*.24,0,.27,.97,.31);
        else Bar(Scarlet,Lift,0,0,.82,.82,.33);
    }
    else if (Kind==K::Gun || Kind==K::Missile || Kind==K::Beam)
    {
        Bar(Steel,Lift,0,-.28,1.,.4,.33);
        for (double S : {-1.,1.})
        {
            Bar(Kind==K::Missile ? Lamp : Alloy,Lift,.216*S,.1,.236,.93,.26);
            Bar(Kind==K::Beam ? Mint : Pearl,Lift,.216*S,.52,.155,.19,.18);
            if (Kind==K::Missile) Bar(Scarlet,Lift,.365*S,-.27,.12,.33,.22);
        }
    }
    else if (Kind==K::Camera || Kind==K::Film || Kind==K::Eye || Kind==K::Anchor || Kind==K::Repeat || Kind==K::Power)
    {
        if (Kind==K::Film || Kind==K::Camera)
        {
            Bar(Alloy,Lift,0,-.1,1.,.69,.32);
            if (Kind==K::Film)
                for (double S : {-1.,1.}) Bar(Lamp,Lift,S*.31,.37,.37,.37,.30,45.);
        }
        const double Size=Kind==K::Film || Kind==K::Camera ? .31 : .48;
        for (int32 I=0; I<12; ++I)
        {
            if (Kind==K::Power && (I==0 || I==11 || I==1)) continue;
            const FQuat Turn=Face*FRotator(0.,0.,30.*I).Quaternion();
            Deck.Metal(Kind==K::Repeat && I<3 ? Lamp : Light,
                At+Turn.GetUpVector()*(R*Size)+Out*(R*(Lift+.24)),R*FVector(.18,.58*Size,.126),Turn);
            if (Kind==K::Anchor && I%3==0)
                Deck.Metal(Pearl,At+Turn.GetUpVector()*(.45*R)+Out*(R*(Lift+.38)),R*FVector(.13,.10,.40),Turn);
        }
        if (Kind==K::Power) Bar(Lamp,Lift+.2,0,.38,.19,.59,.2);
        else if (Kind==K::Repeat) Bar(Pearl,Lift+.31,-.32,.43,.33,.33,.23,45.);
        else Bar(Kind==K::Eye ? Mint : Dark,Lift+.28,0,0,Size,Size,.15,45.);
    }
    else if (Kind==K::Swap || Kind==K::ReturnStock)
    {
        for (double S : {-1.,1.})
        {
            Bar(Pearl,Lift,0,.22*S,.95,.14,.26);
            Bar(Light,Lift,.4*S,.32*S,.34,.17,.25,-45.);
        }
    }
    else if (Kind==K::Plates || Kind==K::Chip)
    {
        for (int32 I=-1;I<=1;++I)
            Bar(I==0 ? Light : Alloy,Lift+.1*I,0,.31*I,.94,.16,.24,Kind==K::Chip ? 0. : 14.);
        if (Kind==K::Chip) for (double S : {-1.,1.}) Bar(Lamp,Lift+.15,S*.52,0,.109,.95,.18);
    }
    else
    {
        Bar(Mint,Lift,0,0,.96,.24,.25);
        Bar(Mint,Lift,0,0,.24,.96,.25);
    }
    if (Fill>=0.)
    {
        const double Value=FMath::Clamp(Fill,0.,1.);
        for (int32 I=0;I<8;++I)
            Bar((I+.5)/8.<=Value ? (Value<.28 ? Scarlet : Light) : Slate,.07,Sign*.973,(I-3.5)*.199,.193,.152,.23);
    }
    const FVector Socket=At+Out*(.37*R)+(Side ? Axis*(Sign*.77*R) : -Up*(.70*R));
    Deck.Etch(Id,Socket,Face,.57*R,Hint);
    return false;
}
