#pragma once

#include "AquilaFerry.h"
#include "AquilaOrbitStage.h"

namespace AquilaFerry
{
template<typename TBox>
void Families(TBox&& Box,bool Relay,double T,bool First,bool Still)
{
    using namespace AquilaOrbitArt;
    // One adult and child on each side. Their relatives wait inland of the opening.
    for (int32 I=0;I<6;++I)
    {
        const bool Waiting=I>=4;
        if (!Waiting && T<0.) continue;
        const bool Child=!Waiting && I%2!=0;
        const double Side=(Waiting ? I==4 : I<2) ? -1. : 1.;
        const int32 Son=Side<0. ? 1 : 3;
        const double Done=T<0. ? 0. : First ? Passage(T,Son) : 1.;
        const double Hug=FMath::SmoothStep(.898,1.,Done);
        const double Step=Waiting || !First ? 0. : Passage(T,I);
        const double Scale=Child ? .69 : Waiting ? .98 : 1.05;
        const double Distance=Step*(Child ? 12.99 : 13.88);
        const double Cycle=Distance/(1.32*Scale);
        const double Walk=Still ? 0. : FMath::SmoothStep(.0,.05,Step)*(1.-FMath::SmoothStep(.95,1.,Step));
        const double Sway=Still ? 0. : FMath::Sin(3.7*T+I);
        const int32 Trim=Side<0. ? Lamp : Mint;
        const int32 Coat=Child ? (Relay ? Dark : Steel) : Waiting ? Steel : Slate;
        const FVector Feet=Waiting ? FVector(BeamX+1.55*Side,-56.66,FloorZ) : Passenger(T,I,First,Still);
        const FQuat Face=FRotator(0.,Waiting ? -90. : 90.+(Child ? -8. : 48.)*Side*Hug,0.).Quaternion();
        auto Part=[&](int32 Paint,FVector P,FVector Span,FRotator Q=FRotator::ZeroRotator)
        {
            Box(Paint,Feet+Face.RotateVector(P*Scale),Span*Scale,Face*Q.Quaternion());
        };
        auto Link=[&](int32 Paint,FVector A,FVector B,double Size)
        {
            const FVector D=B-A;
            Part(Paint,(A+B)*.5,{D.Size()+.035,Size,Size},D.Rotation());
        };
        const double Bend=Waiting ? Hug : 0.;
        const double Hip=.79-.2*Bend+.026*Walk*FMath::Cos(Cycle*2.*UE_DOUBLE_TWO_PI);
        const double Chest=Hip+.351+.014*Sway;
        const double Z=Chest+.49;
        for (double S:{-1.,1.})
        {
            // Plant each foot for half a stride. Swing it clear on the return half.
            const double Phase=FMath::Frac(Cycle+(S<0. ? .5 : 0.));
            const double TravelX=Phase<.5 ? .33-1.32*Phase : -.33+.66*FMath::SmoothStep(.5,1.,Phase);
            const double Lift=Phase<.5 ? 0. : .16*FMath::Square(FMath::Sin(Phase*UE_DOUBLE_TWO_PI));
            const FVector Top(0.,.14*S,Hip);
            const FVector Ankle(Walk*TravelX,.145*S,.12+Walk*Lift);
            const FVector Shin=Top-Ankle;
            const double KneeX=FMath::Sqrt(FMath::Max(0.,.382*.382-Shin.SizeSquared()*.25));
            const FVector Knee=(Top+Ankle)*.5+FVector(Shin.Z,0.,-Shin.X).GetSafeNormal()*KneeX;
            Link(Coat,Top,Knee,.206);
            Link(Steel,Knee,Ankle,.178);
            Part(Dark,Ankle+FVector(.06,0.,-.036),{.376,.209,.165});
            Part(Trim,Ankle+FVector(.236,0.,-.019),{.042,.19,.053});
        }
        Part(Coat,{.032*Bend,0.,Chest},{.439,.55,.722});
        Part(Waiting ? Slate : Alloy,{.21,0.,Chest+.06},{.087,.51,.426});
        Part(Trim,{.256,0.,Chest+.16},{.024,.448,.093});
        Part(Trim,{0.,0.,Chest+.314},{.477,.623,.083});
        if (!Waiting && !Child)
        {
            Part(Dark,{-.322,0.,Chest-.04},{.262,.482,.646});
            Part(Trim,{-.46,0.,Chest+.038},{.043,.439,.081});
        }
        const double Lean=.14*Bend;
        Part(Relay ? Dark : Alloy,{Lean,0.,Z},{.5,.52,.478});
        Part(Canopy,{.216+Lean,0.,Z},{.314,.56,.404});
        for (double S:{-1.,1.})
        {
            Part(Child ? Pearl : Ice,{.365+Lean,.092*S,Z+.01},{.061,.071,.106});
            if (Relay)
            {
                Part(Steel,{Lean,.292*S,Z+.12},{.216,.103,.591});
                Part(Trim,{Lean,.292*S,Z+.48},{.117,.14,.13});
            }
            else for (int32 J=0;J<4;++J)
            {
                const double A=.228+.307*J+.054*Sway;
                Part(J%2 ? Trim : Alloy,{Lean-.138,.419*S*FMath::Sin(A),Z+.419*FMath::Cos(A)},
                    {.094,.093,.462},FRotator(0.,0.,S*FMath::RadiansToDegrees(A)));
            }
            const double Swing=.232*Walk*S*FMath::Sin(Cycle*UE_DOUBLE_TWO_PI);
            const FVector Shoulder(.01,.351*S,Chest+.191);
            const FVector Elbow(.055+Swing,.438*S,Chest-.093);
            FVector Hand(.166+Swing,.467*S,Chest-.424);
            if (Waiting && T<0.) Hand.X=.02;
            else if (Waiting || Child)
            {
                if (S>0.) Hand=FMath::Lerp(Hand,FVector(.27,.64+.12*Sway,Chest+.25),
                    Waiting ? 1. : 1.-Walk);
                Hand=FMath::Lerp(Hand,FVector(Waiting ? .56 : .68,.25*S,Chest+(Child ? .24 : -.16)),Hug);
            }
            else if (S==Side) Hand=FMath::Lerp(Hand,FVector(.68,.33*S,Chest-.174),Hug);
            Link(Coat,Shoulder,Elbow,.184);
            Link(Alloy,Elbow,Hand,.135);
            Part(Trim,Hand,FVector(.153));
        }
    }
}
}
