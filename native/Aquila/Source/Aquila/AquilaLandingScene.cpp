#include "AquilaAtlas.h"
#include "AquilaShoreColony.h"
#include "AquilaShoreRepairs.h"
#include "AquilaInspection.h"
#include "AquilaLandingCraft.h"
#include "AquilaLandingInfantry.h"
#include "AquilaLandingDrone.h"
#include "AquilaWalkerWeapons.h"
#include "AquilaWalkerFlight.h"
#include "AquilaShoreBattery.h"
#include "ProceduralMeshComponent.h"

void AAquilaAtlas::DrawLanding()
{
    using namespace AquilaOrbitArt;
    if (!Sky || bInlet!=bVisiting || bDepthScene!=BelowWater()) BuildCoast();
    Sky->SetRelativeLocation(Eye);
    if (bDepthScene) { DrawObservatory(); return; }
    const auto& L=Yard.Battle.Landing;
    const double T=bVisiting ? (AquilaInspection::ReducedMotion() ? 0. : ShoreTime) : L.Tick/30.;
    const auto Box=[this](int32 Paint,FVector P,FVector Size,FQuat Q){ Metal(Paint,P,Size,Q); };
    AquilaShoreArt::Colony(Box,T);
    if (Yard.Restored(Yard.Battle.World))
    {
        auto Waterfront=[&](int32 Paint,FVector P,FVector Size,FQuat Q)
        {
            Metal(Paint,FVector(82.,-29.,0.)+P*.78,Size*.78,Q);
        };
        AquilaShoreArt::Waterfront(Waterfront,Yard.Battle.World.LinkedEnvoy(),1.,
            AquilaInspection::ReducedMotion() ? 0. : T);
    }
    if (bVisiting) { DrawPier(); return; }
    if (Yard.Battle.bLogging)
    {
        if (!ForestTerrain) BuildForest();
        DrawForester();
    }
    if (Yard.Battle.bDrilling)
    {
        if (!MineTerrain) BuildMineTerrain();
        DrawIronMine();
    }
    if (L.bWalkers)
    {
        for (int32 I=0;I<2;++I)
        {
            const auto& B=L.Forts[I];
            const FQuat Angle=FRotator(0.,B.Yaw,0.).Quaternion();
            auto Mount=[&](int32 Paint,FVector P,FVector Size,FQuat Q)
            {
                Metal(Paint,B.At+Angle.RotateVector(P),Size,Angle*Q);
            };
            AquilaLandingArt::Battery(Mount,I!=0,T,B.HP,B.Hit,B.Flash);
            if (B.Flash>0 && B.HP)
                Tools->Segment(I ? Scarlet : Ice,B.At+Angle.RotateVector({3.5,0.,5.3}),B.Impact,.11);
        }
        for (const auto& Round : L.Shells)
        {
            const FVector Tip=Round.Position(Round.Age);
            AquilaLandingArt::ShellTrail(Box,Tip,(Tip-Round.Position(Round.Age-1))*30.,Round.bEnemy);
        }
    }
    FRandomStream Rocks(6609);
    for (int32 I=0;I<100;++I)
    {
        const double X=Rocks.FRandRange(-68.f,75.f);
        const double Y=(I%2 ? -1. : 1.)*Rocks.FRandRange(28.f,40.f);
        if ((X>45. && Y>0.) || (Y<0. && X<3. && X>-44. && Yard.Battle.bDrilling) ||
            (Y<0. && X<30. && X>-67. && Yard.Battle.bLogging)) continue;
        const double H=Rocks.FRandRange(.24f,4.5f);
        const FQuat Q=FRotator(0.,X,Y).Quaternion();
        Metal(I%3 ? Steel : Slate,{X,Y,.2*H},{1.2*H,H,H},Q);
        if (!(I%5)) Metal(Mint,{X,Y,.72*H},{.16*H,.16*H,1.24*H},Q);
    }
    if (L.Tick<L.FinishTick())
    {
        const int32 Pickup=L.PickupTick();
        const FVector C=L.Ship();
        const double Thrust=1.-FMath::SmoothStep(142.,193.,double(Pickup))+FMath::SmoothStep(1040.,1090.,double(Pickup));
        const double Scale=L.bWalkers ? 1.88 : 1.;
        auto Body=[&](int32 Paint,FVector P,FVector Size,FQuat Q){ Metal(Paint,C+P*Scale,Size*Scale,Q); };
        AquilaLandingArt::Lander(Body,T,L.Ramp(),Thrust);
        // The mine sends two skimmers when the road clears. The raid
        // checks free storage only when this shipment reaches orbit.
        if (Pickup>=892 && L.FriendlyAlive() && !L.EnemyAlive())
        {
            for (int32 I=0;I<2;++I)
            {
                const FVector P=L.Shipment(I);
                Metal(Steel,P,{2.87,2.28,1.92});
                for (double S : {-1.,1.})
                {
                    Metal(Dark,P+FVector(S,0.,0.),{.24,2.47,2.14});
                    Metal(Amber,P+FVector(S,0.,0.),{.096,2.51,2.18});
                    Metal(Slate,P+FVector(0.,1.32*S,-.64),{3.61,.36,.57});
                    Metal(Mint,P+FVector(0.,1.52*S,-.64),{2.56,.04,.14});
                    Metal(Alloy,P+FVector(0.,.86*S,1.03),{2.9,.22,.14});
                    Metal(Lamp,P+FVector(-1.82,1.31*S,-.5),{.08,.23,.21});
                    if (Pickup<993+I*11) Metal(Blue,P+FVector(1.82,1.31*S,-.63),{.21,.29,.36});
                }
            }
        }
        if (C.Z<7. && Thrust>0.)
        {
            for (int32 I=0;I<60;++I)
            {
                const double A=I*2.4,S=FMath::Frac(T*1.12+I*.563);
                const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                const FVector P=FVector(C.X,C.Y,.18+S*S*1.2)+Out*(7.+S*11.);
                Metal(I%6 ? Steel : Lamp,P,FVector(1.4,.1,.08)*(1.-S)*Thrust,Out.ToOrientationQuat());
            }
        }
    }
    int32 Slot=0;
    for (const auto& U : L.Units)
    {
        ++Slot;
        if (!U.bVisible) continue;
        const bool Dead=U.HP<=0;
        const bool Air=U.Role==EAquilaGroundRole::Drone;
        const bool Foot=U.Role==EAquilaGroundRole::Infantry;
        const FQuat Basis=FRotator(0.,U.Yaw,Air && Dead && U.At.Z>0. ? U.Bank : 0.).Quaternion();
        const FVector Hub(0.,0.,.475);
        const FVector Origin=Air && Dead && U.At.Z>0. ? U.At+Hub-Basis.RotateVector(Hub) : U.At;
        auto Unit=[&](int32 Paint,FVector P,FVector Size,FQuat Q)
        {
            Metal(Paint,Origin+Basis.RotateVector(P*U.Size),Size*U.Size,Basis*Q);
        };
        if (U.Heavy())
        {
            const double Flight=U.Flight;
            Metal(Slate,{U.At.X,U.At.Y,.068},{3.35,3.9,.053},Basis);
            AquilaLandingArt::Walker(Unit,U.bSiege,U.bEnemy,T,U.Pace,U.Run,U.Flash,U.Hit,U.FallenTicks,U.Swing,Flight);
            AquilaLandingArt::WalkerWeapons(Unit,U.bSiege,U.bEnemy,T,U.Pitch,U.Flash,U.FallenTicks,U.Swing,Flight);
            AquilaLandingArt::WingPack(Unit,U,T);
        }
        if (U.Heavy() || (Foot && L.bWalkers))
        {
            AquilaLandingArt::Scout(Box,U,T);
            const auto& P=U.Scout;
            if (P.Mode==EAquilaScoutMode::Survey)
            {
                if (P.Flash>0) Tools->Segment(U.bEnemy ? Scarlet : Mint,P.At,P.Impact,.095);
                else
                {
                    const FVector Sweep(2.7*FMath::Cos(5.*T),2.7*FMath::Sin(5.*T),-P.At.Z+.16);
                    Tools->Segment(U.bEnemy ? Scarlet : Mint,P.At,P.At+Sweep,.028);
                }
            }
        }
        if (Foot)
        {
            Unit(Slate,{0.,0.,.068},{.87,.68,.027},FQuat::Identity);
            AquilaLandingArt::Infantry(Unit,U.bEnemy,T,U.Pace,U.Run,U.Pitch,U.Flash,U.Hit,Dead);
        }
        else if (Air)
        {
            Metal(Slate,{U.At.X,U.At.Y,.081},{1.76,2.9,.023},FRotator(0.,U.Yaw,0.).Quaternion());
            AquilaLandingArt::Drone(Unit,U.bEnemy,T,U.Bank,U.Pitch,U.Flash,U.Hit,Dead);
        }
        else if (!U.Heavy())
        {
            Unit(Slate,{-.12,0.,.081},{3.8,2.36,.03},FQuat::Identity);
            AquilaLandingArt::Soldier(Unit,U.bEnemy,T,U.Pace,U.Pitch,U.Flash>0,Dead);
        }
        if (U.Flash>0 && !Dead && !(U.bSiege && !U.Flight))
        {
            const FVector Muzzle=U.Muzzle();
            const FVector StartRay=FMath::Lerp(Muzzle,U.Impact,1.-U.Flash/6.);
            Tools->Segment(U.bEnemy ? Scarlet : Blue,StartRay,U.Impact,(Foot ? .018 : Air ? .023 : .031)*(1.+.57*U.Flash));
        }
        if (U.Hit>0)
        {
            const double Age=(10.-U.Hit)/10.;
            const FVector Center=U.At+FVector(0.,0.,Dead ? .85 : U.CenterHeight());
            for (int32 I=0;I<(Dead ? 26 : 11);++I)
            {
                const FVector Out=FRotator(I*41.-68.,I*137.+Slot,0.).Vector();
                const FVector P=Center+Out*(Age*(Dead ? 5. : 2.7));
                Metal(I%3 ? Amber : White,P,FVector(.83,.085,.085)*(1.-Age),Out.ToOrientationQuat());
            }
            if (Dead) Metal(Lamp,Center,FVector(2.6*(1.-Age)),FRotator(32.,T*200.,15.).Quaternion());
        }
        if (Dead)
        {
            for (int32 I=0;I<6;++I)
            {
                const double A=FMath::Frac(T*.5+I/6.+Slot*.33);
                Metal(A<.22 ? Amber : Dark,U.At+FVector(-2.6*A*A,.21*FMath::Sin(T+I),.96+4.8*A),
                    FVector(.23+.52*FMath::Sin(UE_DOUBLE_PI*A)),FRotator(A*174.,I*51.,42.).Quaternion());
            }
        }
    }
}
