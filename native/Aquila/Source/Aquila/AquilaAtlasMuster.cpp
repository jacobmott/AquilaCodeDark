#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "AquilaWalkerFlight.h"
#include "AquilaWalkerWeapons.h"

// The staging deck uses the same chassis, weapon sockets and wing transforms
// as the landing. Only the two selected roles pass into the expedition.
void AAquilaAtlas::DrawMuster()
{
    using namespace AquilaOrbitArt;
    using Job=EAquilaWalkerOrder;
    // Keep the 24,000-unit horizon inside the 25,000-unit sky walls.
    const FVector Floor(776.,0.,530.);
    const bool Steady=AquilaInspection::ReducedMotion();
    const double T=Steady ? 0. : Time;
    const FQuat Face=FRotator(24.,180.,0.).Quaternion();
    auto Box=[&](int32 Paint,FVector P,FVector Size){ Metal(Paint,Floor+P,Size); };
    auto Bar=[&](int32 Paint,FVector A,FVector B,double Width){ Tools->Segment(Paint,Floor+A,Floor+B,Width); };
    Box(Dark,{0.,0.,-1.2},{19.,31.,1.4});
    for (int32 I=-10;I<=10;++I)
    {
        const double Y=I*1.46;
        Box(I%2 ? Slate : Steel,{0.,Y,-.36},{18.6,1.42,.42});
        Box(Steel,{-7.7,Y,-.08},{.72,1.3,.16});
        Box(I%3 ? Ice : White,{8.6,Y,-.13},{.14,.78,.07});
    }
    // A paired cradle on the outer ring. Two fixed guide posts show the
    // original height even when both walkers carry the same weapon.
    for (int32 I=0;I<2;++I)
    {
        const double Side=I ? 1. : -1.;
        const double Y=Side*6.42;
        const double Height=I ? 6.2 : 8.;
        const int32 Stripe=I ? Amber : Ice;
        const FVector Pad(.45,Y,0.);
        for (int32 K=0;K<8;++K)
        {
            const FQuat A=FRotator(0.,K*22.5,0.).Quaternion();
            Metal(Dark,Floor+Pad-FVector(0.,0.,.12),{9.,1.81,.32},A);
            Metal(Slate,Floor+Pad,{8.41,1.74,.17},A);
        }
        for (int32 K=0;K<48;++K)
        {
            const double A=K*UE_DOUBLE_PI/48.;
            const FVector V(FMath::Cos(A),FMath::Sin(A),0.);
            const FQuat Q=V.ToOrientationQuat();
            Metal(K%6 ? Steel : Stripe,Floor+Pad+V*4.31+FVector(0.,0.,.1),{.28,.43,.065},Q);
            if (K%6!=5) Metal(Stripe,Floor+Pad+V*3.98+FVector(0.,0.,.1),{.063,.53,.046},Q);
        }
        const FVector Post(2.8,Side*12.97,0.);
        Box(Slate,Post+FVector(0.,0.,4.55),{1.08,1.13,9.4});
        Box(Steel,Post+FVector(-.55,0.,4.67),{.26,.84,9.02});
        Box(Stripe,Post+FVector(-.698,.27*Side,Height*.5),{.08,.094,Height});
        for (int32 K=1;K<=9;++K)
            Box(Alloy,Post+FVector(-.695,0.,K),{.09,K%2 ? .27 : .54,.064});
        Box(Stripe,Post+FVector(-.8,0.,Height),{.19,.95,.15});
        Bar(Steel,Post+FVector(0.,0.,6.7),{7.8,Post.Y,0.},.46);
        for (int32 K=0;K<4;++K)
            Box(K%2 ? Dark : Stripe,{7.8,Side*(11.-.82*K),.19},{.57,.63,.68});

        FAquilaGroundUnit U;
        U.Role=EAquilaGroundRole::Walker;
        U.bHeavyFrame=!I;
        U.MountRole(Draft.Roles[I]);
        U.Flight=Steady ? (U.bRampLaunch ? 1. : 0.) : WingPreview[I];
        const double Lift=FMath::SmoothStep(.14,1.,U.Flight);
        U.At=Floor+Pad+FVector(0.,0.,.115+Lift*(1.5+.11*FMath::Sin(T*2.8+I)));
        // Both barrels clear the visor from the fixed approach camera.
        U.Yaw=(I ? 216. : 191.)+5.*FMath::Sin(.74*T+I);
        const FQuat Basis=FRotator(0.,U.Yaw,0.).Quaternion();
        auto Part=[&](int32 Paint,FVector P,FVector Size,FQuat Q)
        {
            Metal(Paint,U.At+Basis.RotateVector(P*U.Size),Size*U.Size,Basis*Q);
        };
        AquilaLandingArt::Walker(Part,U.bSiege,false,T,0.,0.,0,0,0,0,U.Flight);
        AquilaLandingArt::WalkerWeapons(Part,U.bSiege,false,T,U.bSiege ? 9. : -4.,0,0,0,U.Flight);
        AquilaLandingArt::WingPack(Part,U,T);
        AquilaLandingArt::Scout([&](int32 Paint,FVector P,FVector Size,FQuat Q){Metal(Paint,P,Size,Q);},U,T);

        Box(Dark,{-5.77,Y,.53},{1.42,10.94,1.48});
        Box(Stripe,{-6.5,Y,.64},{.08,10.72,.064});
        for (int32 J=0;J<4;++J)
        {
            const Job Choice=Job(J);
            const int32 Key=RoleSwitch+I*4+J;
            const bool On=Draft.Roles[I]==Choice;
            const int32 Light=On ? Mint : Focus==Key ? Amber : Steel;
            const FVector At=Floor+FVector(-6.,Y+(J-1.5)*2.65,1.67);
            const FString Info=FString(I ? TEXT("6.2 m  /  ") : TEXT("8 m  /  "))+FAquilaLandingPlan::Name(Choice)+
                (On ? TEXT("  /  Set") : TEXT(""))+TEXT("\n")+
                (Choice==Job::Auto ? (I ? TEXT("Close assault.") : TEXT("Siege, then air cover.")) :
                 Choice==Job::Siege ? TEXT("Shell the battery.") :
                 Choice==Job::Assault ? TEXT("Rotary gun and melee.") : TEXT("Take off past the ramp."))+
                (I ? TEXT("\nRight arrow cycles.") : TEXT("\nLeft arrow cycles."));
            Nodes.Add({Key,At,1.16,1.16,Info});
            auto P=[&](double Across,double Up,double Out=.4){ return At+Face.RotateVector({Out,-Across,Up}); };
            Metal(Slate,P(0.,0.,-.14),{.71,2.45,2.31},Face);
            Metal(Dark,P(0.,.31,.24),{.16,2.18,1.35},Face);
            Metal(Light,P(0.,1.02,.3),{.22,2.13,.124},Face);
            Metal(Light,P(0.,-.78,.33),{.14,1.04,.83},Face);
            Etch(Key,P(0.,-.78,.42),Face,.77,Info);
            auto Stroke=[&](double A,double B,double C,double D)
            {
                Tools->Segment(On ? Mint : Alloy,P(A,B),P(C,D),.135);
            };
            if (Choice==Job::Auto)
            {
                for (int32 K=0;K<10;++K)
                {
                    const double A=K*.52;
                    Stroke(.5*FMath::Cos(A),.28+.5*FMath::Sin(A),.5*FMath::Cos(A+.53),.28+.5*FMath::Sin(A+.53));
                }
                Stroke(.49,.28,.17,.56);
                Stroke(.49,.28,.77,.61);
            }
            else if (Choice==Job::Siege)
            {
                Metal(Alloy,P(-.25,.11),{.25,.79,.52},Face);
                Stroke(-.13,.22,.81,.76);
                Stroke(-.79,-.18,.35,-.18);
            }
            else if (Choice==Job::Assault)
            {
                for (double X:{-.38,.23})
                {
                    Stroke(X-.23,-.23,X+.31,.3);
                    Stroke(X+.31,.3,X-.23,.81);
                }
            }
            else
            {
                Stroke(-.86,-.13,0.,.83);
                Stroke(0.,.83,.86,-.13);
                Stroke(-.86,-.13,0.,.15);
                Stroke(0.,.15,.86,-.13);
            }
        }
    }
    Box(Slate,{-5.81,0.,.42},{1.37,2.,1.1});
    Instrument(Visit+Outfitting,Floor+FVector(-6.,0.,1.68),1.08,AquilaDockArt::Return,
        TEXT("Return to fitting  [G]\n")+Draft.Summary()+TEXT("\nThis visit only. Launch saves the plan."),false,Face);
}
