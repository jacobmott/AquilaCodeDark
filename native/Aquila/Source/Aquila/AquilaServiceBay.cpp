#include "AquilaFlightPawn.h"
#include "AquilaAtlas.h"
#include "AquilaConsole.h"
#include "AquilaGameMode.h"
#include "AquilaInspection.h"
#include "Components/SceneComponent.h"

void AAquilaFlightPawn::ServiceInstruments(FAquilaConsole& C)
{
    using namespace AquilaOrbitArt;
    using Phase=FAquilaDuelWing::EPhase;
    namespace K=AquilaConsoleArt;
    auto* G=Game();
    if (!G || !G->Servicing || G->InShop() || !ServiceDeck) return;
    if (C.Key(6090,0,-3,G->bPaused ? K::Play : K::Pause,
        G->bPaused ? TEXT("Resume service\nEscape") : TEXT("Pause service\nEscape"),G->bPaused))
    {
        G->Command(8);
        return;
    }
    if (C.Press!=INDEX_NONE) return;

    const auto& Wing=*G->Servicing;
    const auto& Store=G->Campaign.DuelStats->Flight->Stores[int32(Wing.bGlacier)];
    const auto Step=Wing.Phase();
    const bool Ready=Step==Phase::Ready || Step==Phase::Depart;
    const bool Loading=Step==Phase::Rearm;
    const bool Moving=!AquilaInspection::ReducedMotion();
    const int32 Accent=Wing.bGlacier ? Lamp : AquilaOrbitArt::Ice;
    const int32 Signal=Ready ? Mint : Loading ? AquilaOrbitArt::Amber : Step==Phase::Repair ? Blue : Pearl;

    // The tools pool lives on the camera. Convert the deck's metre coordinates
    // back into that pool so the lamps, pointer tests and steel share one pose.
    auto& D=C.Deck;
    const FTransform Basis=ServiceDeck->GetComponentTransform().GetRelativeTransform(D.GetActorTransform());
    const double Unit=Basis.GetScale3D().X;
    auto Block=[&](int32 Paint,FVector P,FVector Size,FQuat Rot=FQuat::Identity)
    {
        D.Metal(Paint,Basis.TransformPosition(P),Size*Unit,Basis.GetRotation()*Rot);
    };
    auto Mark=[&](int32 Key,FVector P,FQuat Rot,double Width,const FString& Hint)
    {
        D.Etch(Key,Basis.TransformPosition(P),Basis.GetRotation()*Rot,Width*Unit,Hint);
    };

    // A raised bridge spans the two work tracks. Its four diagonal vanes
    // light in process order. The second pair is bypassed on turnarounds
    // which need neither repair nor ammunition.
    Block(Slate,{34.,0.,7.},{5.,146.,21.});
    for (int32 I=-7; I<=7; ++I)
    {
        Block(Dark,{31.,I*10.,8.},{2.,9.75,17.});
        Block(Steel,{30.,I*10.+4.8,8.},{1.4,.56,18.});
        Block(Accent,{29.,I*10.+4.8,7.},{.62,.22,9.});
        Block(Alloy,{29.,I*10.,13.},{3.,9.4,1.});
        Block(Pearl,{27.41,I*10.,12.6},{.24,6.,.32});
    }
    for (double Side : {-1.,1.})
    {
        Block(Steel,{24.,Side*9.,4.8},{4.,1.84,9.6});
        Block(Dark,{21.8,Side*9.,4.8},{.6,1.4,9.6});
        Block(Signal,{21.4,Side*9.,5.},{.3,.42,6.3});
    }
    const FQuat Bridge=FRotator(31.,180.,0.).Quaternion();
    const FVector BridgeAt(23.,0.,10.2);
    auto Top=[&](int32 Paint,FVector Offset,FVector Size,double Bank=0.)
    {
        Block(Paint,BridgeAt+Bridge.RotateVector(Offset),Size,Bridge*FRotator(0.,0.,Bank).Quaternion());
    };
    Top(Steel,{0.,0.,0.},{3.2,23.,7.6});
    Top(Slate,{1.7,0.,0.},{.48,21.9,6.8});
    for (int32 I=0; I<4; ++I)
    {
        const double Y=3.8-I*2.55;
        const bool Current=int32(Step)==I;
        const bool Skipped=(I==1 && Wing.RepairTime()==0.) || (I==2 && Wing.RearmTime()==0.);
        const int32 Paint=Current ? Signal : Skipped ? Steel : int32(Step)>I ? Mint : Dark;
        for (double S : {-1.,1.})
            Top(Paint,{Current ? 2.6 : 2.1,Y,S*1.04},{.7,.88,2.77},S*32.);
    }
    const TCHAR* Label=Wing.Count()==0 ? TEXT("My hangar is empty") : Ready ? TEXT("I cleared the flight deck") :
        Loading ? TEXT("I am loading magazines") : Step==Phase::Repair ? TEXT("I am repairing fighters") : TEXT("I am checking fighters");
    const auto Summary=FString::Printf(TEXT("%s AI core\n%s\nFighters %d/%d\nTurrets %d/%d\nParts sets %d"),Wing.Carrier(),Label,
        Wing.Count(),Wing.Slots.Num(),FAquilaTurret::MountCount-Wing.EmptyMounts.Num(),FAquilaTurret::MountCount,int32(Wing.HasParts()));
    Mark(6110,BridgeAt+Bridge.RotateVector({2.,-8.,0.}),Bridge,4.35,Summary);
    Top(Signal,{2.3,8.,0.},{.65,4.,1.15});
    Top(Signal,{2.3,8.,0.},{.65,1.15,4.});

    // The carriage follows the fighter receiving parts, even when its neighbour is full.
    if (ServiceArm && ServiceArm->IsVisible())
    {
        const FVector Head=ServiceArm->GetRelativeLocation();
        const double T=Moving ? Wing.Age : 0.;
        const int32 Coat=Loading ? AquilaOrbitArt::Amber : Ice;
        Block(Dark,Head+FVector(0,6.,11.2),{3.7,4.6,1.7});
        for (double E : {-1.,1.})
        {
            Block(Steel,Head+FVector(E*1.8,6.,10.),{.64,3.8,2.9});
            Block(Coat,Head+FVector(E*1.8,6.,11.55),{.72,3.56,.21});
        }
        for (int32 I=0;I<6;++I)
        {
            const double U=FMath::Frac(I/6.+T*.78);
            Block(I==0 ? Pearl : Coat,Head+FVector(0,20.-11.7*U,11.2),{.88,1.03,.45});
        }
        if (Loading)
        {
            Block(Alloy,Head+FVector(0.,6.,8.),{1.7,2.,4.});
            for (int32 I=0;I<3;++I)
                Block(Coat,Head+FVector(0.,6.,8.5-2.2*FMath::Frac(I/3.+T)),{1.87,2.16,.33});
        }
        else
        {
            // Short-lived welding sparks peel away from the torch tip.
            for (int32 I=0;I<20;++I)
            {
                const double A=I*2.4, U=FMath::Frac(I*.723+T*(1.65+I*.037));
                const FVector P=Head+FVector(4.*U*FMath::Cos(A),6.+4.*U*FMath::Sin(A),7.4+5.*U-4.*U*U);
                Block(I%3 ? Ice : Pearl,P,FVector(.74,.17,.17)*(1.12-.77*U),FRotator(31.-69.*U,57.29578*A,0.).Quaternion());
            }
        }
    }
    const int32 Start=FirstServiceBerth();
    for (int32 Lane=0; Lane<2; ++Lane)
    {
        const int32 Index=Start+Lane;
        const bool Fitted=Wing.Slots.IsValidIndex(Index);
        const FAquilaFighter* Fighter=Fitted && Store.Fighters[Index].Leg==EAquilaEscortLeg::Berthed ?
            &Store.Fighters[Index] : nullptr;
        const int32 Glow=Fighter ? Signal : Fitted ? AquilaOrbitArt::Amber : Steel;
        const double Side=Lane ? 1. : -1., Center=Side*26.;
        // A break in the approach lights and a crossed deck identify an empty
        // cradle from the far end. Unfitted bays stay dark.
        for (double Edge : {-1.,1.})
        {
            for (int32 I=0; I<12; ++I)
            {
                const bool Running=Fighter && !Ready && Moving && (I+int32(Wing.Age*6.))%12==0;
                Block(Running ? White : Glow,{I*3.5-19.25,Center+Edge*18.8,.47},{2.92,.34,.14});
            }
            if (!Fighter)
                Block(Glow,{0.,Center,.46},{26.,1.2,.23},FRotator(0.,Edge*45.,0.).Quaternion());
        }

        // A raked cast-metal rack at the foot of the berth. Hull and shield
        // arcs sit beside a belt of ten-round groups and four missile sockets.
        const FVector Base(-26.,Side*23.,3.8);
        const FQuat Face=FRotator(52.,180.+Side*12.,0.).Quaternion();
        auto Tool=[&](int32 Paint,double Out,double H,double V,FVector Size,double Bank=0.)
        {
            Block(Paint,Base+Face.RotateVector({Out,-H,V}),Size,Face*FRotator(0.,0.,Bank).Quaternion());
        };
        for (double S : {-1.,1.})
        {
            Block(Dark,{Base.X,Base.Y+S*9.,1.8},{5.,2.8,4.6});
            Tool(Steel,-.16,S*11.9,0.,{2.8,1.85,7.5});
            Tool(Glow,1.39,S*11.9,0.,{.23,.48,4.54});
        }
        Tool(Dark,0.,0.,0.,{2.7,23.,6.9});
        Tool(Slate,1.4,0.,0.,{.28,22.,6.23});
        Tool(Alloy,1.38,0.,3.25,{.48,22.9,.38});
        Tool(Accent,1.4,0.,-3.19,{.35,21.7,.21});

        FString Hint=FString::Printf(TEXT("Berth %02d%s\n"),Index+1,Fighter ? TEXT(" / Robot pilot") : TEXT(""));
        if (Fighter)
        {
            const auto& F=*Fighter;
            const double Hull=F.Hull/F.FullHull,Field=F.Shield/F.FullShield;
            Hint+=FString::Printf(TEXT("Hull %.0f%%   Shield %.0f%%\nRounds %d/%d\nMissiles %d/%d"),
                Hull*100.,Field*100.,F.ShotsLeft,F.Magazine,F.SeekersLeft,F.SeekerCapacity);
            for (int32 I=0; I<16; ++I)
            {
                const double Angle=(I-7.5)*16.;
                const auto Rad=FMath::DegreesToRadians(Angle);
                for (int32 J=0; J<2; ++J)
                {
                    const double Radius=J ? 2.47 : 1.70;
                    const int32 Paint=J ? Blue : Hull<.4 ? Scarlet : Mint;
                    Tool((I+.5)/16.<=(J ? Field : Hull) ? Paint : Steel,1.91,-6.97+FMath::Sin(Rad)*Radius,
                        FMath::Cos(Rad)*Radius-.2,{.53,J ? .59 : .36,.46},-Angle);
                }
            }
            Tool(Pearl,2.,-6.97,-.2,{.56,1.97,.53});
            Tool(Pearl,2.,-6.97,-.2,{.56,.53,1.97});
            for (int32 I=0; I<12; ++I)
            {
                const double H=-3.6+I*.53;
                const double Fill=FMath::Clamp((F.ShotsLeft-I*10)/10.,0.,1.);
                Tool(Steel,1.8,H,0.,{.46,.43,3.58});
                Tool(Alloy,1.82,H,-2.13,{.64,.44,.33});
                if (Fill>0.) Tool(Lamp,2.13,H,-1.79+1.79*Fill,{.23,.32,3.58*Fill});
            }
            for (int32 I=0; I<F.SeekerCapacity; ++I)
            {
                const double H=3.1+I*1.12;
                Tool(Steel,1.85,H,0.,{.48,.98,4.76});
                if (I>=F.SeekersLeft) continue;
                Tool(Alloy,2.25,H,0.,{.6,.56,2.92});
                Tool(Pearl,2.5,H,1.59,{.45,.54,.57},45.);
                Tool(AquilaOrbitArt::Amber,2.36,H,-1.36,{.47,.91,.51});
            }
        }
        else
        {
            Hint+=Fitted ? TEXT("Fighter lost\nNo replacement") : TEXT("No berth fitted");
            for (int32 I=-4; I<=4; ++I)
                Tool(Glow,1.83,I*1.84-1.,0.,{.47,.77,4.8},-26.);
        }
        Mark(6100+Lane,Base+Face.RotateVector({1.77,-8.8,0.}),Face,3.55,Hint);
    }
}
