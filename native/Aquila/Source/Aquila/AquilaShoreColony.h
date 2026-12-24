#pragma once

#include "AquilaOrbitStage.h"

// Salt Reach. Local metres, +X down the haul road. All pieces use the stage's
// existing cube batches. Time is in seconds. A frozen clock parks the machinery.
namespace AquilaShoreArt
{
template<typename T>
void Colony(T&& Part,double Time,bool bForest=false,bool bMineGate=false)
{
    using namespace AquilaOrbitArt;
    auto Box=[&](int32 Paint,FVector P,FVector Size)
    {
        Part(Paint,P,Size,FQuat::Identity);
    };
    auto Rod=[&](int32 Paint,FVector A,FVector B,double Gauge)
    {
        const FVector Span=B-A;
        Part(Paint,(A+B)*.5,FVector(Span.Size(),Gauge,Gauge),Span.ToOrientationQuat());
    };
    auto Radial=[](double Step,double Count)
    {
        return FQuat(FVector::UpVector,UE_DOUBLE_TWO_PI*Step/Count);
    };
    // Interleaved bars give a solid octagonal cross section without end caps.
    auto Drum=[&](int32 Paint,FVector P,double Diameter,double H)
    {
        for (int32 I=0;I<4;++I)
            Part(Paint,P,FVector(Diameter,.4142*Diameter,H),Radial(I,8.));
    };

    // Flush steel pad. Inlaid direction chevrons point down the haul road.
    const FVector Pad(-48.,0.,0.);
    for (int32 I=-15;I<=15;++I)
    {
        const double Half=FMath::Sqrt(16.*16.-FMath::Square(FMath::Abs(I)+.5));
        Box(I%5==0 ? Slate : Dark,Pad+FVector(0.,I,-.088),{Half*2.,.992,.2});
    }
    for (int32 I=0;I<32;++I)
    {
        const FQuat Turn=Radial(I,32.);
        auto Plate=[&](int32 Paint,double R,double Width,double Length,double Top)
        {
            Part(Paint,Pad+Turn.RotateVector({R,0.,Top-.06}),{Width,Length,.12},Turn);
        };
        Plate(Steel,15.43,.964,2.98,.024);
        Plate(I%4 ? Alloy : Lamp,14.74,.17,2.76,.021);
        Plate(Steel,9.6,.46,1.79,.025);
        Plate(I%8 ? Alloy : Ice,9.56,.112,1.61,.036);
        if (I%2) continue;
        Plate(Slate,15.5,.59,1.66,.032);
        Plate(I%8 ? Lamp : Pearl,15.5,.26,1.17,.04);
        Plate(Steel,12.14,3.84,.21,.034);
        Plate(Steel,6.74,3.33,.084,.028);
    }
    for (double S : {-1.,1.})
    {
        for (int32 I=0;I<3;++I)
        {
            const double X=10.66+I*1.48;
            for (double End : {-1.,1.})
                Part(I==1 ? Lamp : Alloy,Pad+FVector(End*X,S*1.23,-.016),
                     {.42,2.83,.112},FRotator(0.,S*29.,0.).Quaternion());
        }
        for (double X : {-5.,5.})
            Box(Alloy,Pad+FVector(X,S*5.5,-.013),{3.1,.24,.098});
    }
    // Offset wheel tracks, patched transverse plates, eroded shoulders and inset cat's eyes.
    Box(Slate,{16.5,0.,-.096},{97.,22.,.216});
    constexpr double Pitch=97./18.;
    for (int32 I=0;I<18;++I)
    {
        const double X=-32.+(I+.5)*Pitch;
        const double Wear=((I*17+11)%31)/31.;
        Box(I%7 ? Dark : Slate,{X,0.,-.064},{Pitch-.09,19.77,.172});
        if (I%5) Box(Alloy,{X+.3*Wear,0.,.032},{2.63-.87*Wear,.18,.018});
        for (double S : {-1.,1.})
        {
            Box(Slate,{X,S*(5.3+.094*Wear),.031},{Pitch-.12,2.25+.2*Wear,.017});
            Box(Dark,{X+.37*S,S*(5.6-.123*Wear),.045},{3.19+Wear,.12,.015});
            Box(Steel,{X,S*10.41,.003},{Pitch-.1,1.,.061});
            Box(Alloy,{X-.5,S*9.39,.032},{3.8-.67*Wear,.154,.018});
            Box(Slate,{X,S*10.44,.051},{1.83,.72,.061});
            Box(Amber,{X,S*10.44,.091},{1.21,.234,.044});
            for (int32 J=0;J<2;++J)
            {
                const double Chip=FMath::Abs(FMath::Sin(7.*I+S+J*2.7));
                Part(J ? Slate : Steel,{X+J*2.-.87,S*(10.81+.14*Chip),.044},
                     {.23+Chip*1.23,.12+.52*Wear,.066},FRotator(0.,32.*Chip*S,0.).Quaternion());
            }
        }
    }

    // A brine pump on a tapered trestle. The walking beam, counterweights and
    // polished rod share one crank angle. Each pushrod follows both pivots.
    // On logging trips the salt works sit on the inland end of the road.
    // Keep the pad, both batteries and the fighting lanes in place.
    const FVector Rig=bForest ? FVector(87.,-1.,0.) : FVector(7.,-21.,0.);
    const FQuat Mount=FRotator(0.,-21.,0.).Quaternion();
    auto Point=[&](FVector P){ return Rig+Mount.RotateVector(P); };
    auto Plate=[&](int32 Paint,FVector P,FVector Size)
    {
        Part(Paint,Point(P),Size,Mount);
    };
    auto Tube=[&](int32 Paint,FVector A,FVector B,double D)
    {
        Rod(Paint,Point(A),Point(B),D);
    };
    Drum(Slate,Rig+FVector(0.,0.,.21),5.6,.42);
    for (double S : {-1.,1.})
    {
        Plate(Steel,{S*1.7,0.,.47},{.79,9.96,.88});
        for (double D : {-1.,1.})
        {
            Plate(Alloy,{S*1.7,D*3.52,.95},{1.08,1.4,.39});
            Tube(Steel,{S*1.75,D*3.5,.79},{S*.78,D*.28,14.33},.54);
            Tube(Alloy,{S*1.92,D*3.69,.9},{S*.98,D*.45,14.17},.15);
            Tube(Dark,{S*1.61,D*2.73,3.74},{S*1.16,-D*1.61,8.97},.22);
            Tube(Steel,{S*1.16,-D*1.61,8.97},{S*.89,D*.69,12.63},.25);
        }
        Plate(Dark,{S*1.5,0.,3.81},{.77,6.,.49});
        Plate(Ice,{S*1.91,0.,3.81},{.08,4.24,.133});
        Plate(Alloy,{S*1.21,0.,8.97},{.83,3.72,.36});
    }
    Plate(Slate,{0.,0.,13.85},{3.36,2.74,1.12});
    Plate(Alloy,{0.,0.,14.37},{3.86,2.,.42});
    const FVector Pivot(0.,0.,14.84);
    const double Angle=Time*1.63;
    const FQuat Beam(FVector::ForwardVector,.258*FMath::Sin(Angle));
    auto Lever=[&](int32 Paint,FVector P,FVector Size)
    {
        Part(Paint,Point(Pivot+Beam.RotateVector(P)),Size,Mount*Beam);
    };
    Lever(Steel,{0.,-.19,0.},{1.52,9.09,1.21});
    for (double S : {-1.,1.})
    {
        Lever(Alloy,{0.,-.19,S*.62},{1.86,9.12,.19});
        Lever(Ice,{S*.78,-.19,.098},{.07,7.96,.14});
        for (int32 I=0;I<4;++I)
            Part(Slate,Point(Pivot+FVector(S*1.59,0.,0.)),{.66,1.45,.6},
                 Mount*FQuat(FVector::ForwardVector,I*UE_DOUBLE_PI*.25));
        Plate(Lamp,{S*1.93,0.,14.84},{.086,.46,.46});
        const FVector Shaft(S*1.86,2.84,5.47);
        const FQuat Drive(FVector::ForwardVector,Angle);
        for (int32 I=0;I<4;++I)
            Part(Dark,Point(Shaft),{.53,2.84,1.18},Mount*FQuat(FVector::ForwardVector,I*UE_DOUBLE_PI*.25));
        Part(Alloy,Point(Shaft),{.62,2.47,.41},Mount*Drive);
        const FVector Pin=Shaft+Drive.RotateVector({0.,1.02,0.});
        const FVector Bearing=Pivot+Beam.RotateVector({S*1.86,3.96,0.});
        Plate(Amber,Pin,{.69,.47,.47});
        Plate(Steel,Bearing,{2.29,.84,.9});
        Tube(Alloy,Pin,Bearing,.33);
        Tube(Steel,{S*1.7,2.84,.65},Shaft,.75);
        Lever(Slate,{S*.92,-4.51,.13},{.5,1.18,3.96});
        Lever(Blue,{S*1.19,-4.48,.11},{.054,.53,2.96});
    }
    Lever(Alloy,{0.,-4.49,1.81},{2.59,1.46,.41});
    Lever(Pearl,{0.,-4.57,1.91},{1.34,1.51,.157});
    Lever(Steel,{0.,-4.52,-1.63},{2.41,1.42,.81});
    const double Stroke=Beam.RotateVector({0.,-4.52,-1.63}).Z+Pivot.Z;
    const FVector Intake(0.,-4.52,0.);
    Tube(Alloy,Intake+FVector(0.,0.,3.3),Intake+FVector(0.,0.,Stroke),.36);
    Tube(Ice,Intake+FVector(0.,0.,Stroke-1.07),Intake+FVector(0.,0.,Stroke-.43),.56);
    Drum(Steel,Point(Intake+FVector(0.,0.,2.2)),1.76,4.4);
    for (double Z : {1.84,3.38,4.39}) Drum(Blue,Point(Intake+FVector(0.,0.,Z)),1.96,.2);
    Plate(Slate,{0.,3.86,1.13},{3.7,2.44,2.26});
    for (double S : {-1.,1.})
    {
        Tube(Steel,{0.,-4.52,1.23},{2.58*S,-4.52,1.23},.5);
        Tube(Steel,{2.58*S,-4.52,1.23},{2.58*S,3.85,1.23},.5);
        Tube(Steel,{2.58*S,3.85,1.23},{S*1.7,3.85,1.23},.5);
        for (int32 I=0;I<6;++I)
            Plate(Ice,{2.58*S,-4.+I*1.39,1.23},{.59,.18,.59});
    }

    // The seam breaks through a dark rind on the exposed edge of the well.
    for (int32 I=0;I<16;++I)
    {
        const double J=FMath::Sin(4.87*I);
        const double H=.7+J*J*1.87;
        const FQuat Turn=Radial(2.+I*.64,24.);
        const FVector Foot=Rig+Turn.RotateVector({4.69+J*.39,0.,0.});
        Part(Slate,Foot,{1.13,1.06,.77},Turn);
        const FQuat Tilt=Turn*FRotator(11.-J*17.,0.,9.*J).Quaternion();
        Part(Blue,Foot+FVector(0.,0.,H*.32),{.52,.54,H},Tilt);
        Part(Ice,Foot+FVector(0.,0.,H*.37),{.34,.39,H*1.09},Tilt);
        Part(Steel,Foot+FVector(0.,0.,H*.24),{.63,.41,H*.62},Tilt);
    }

    // Ceramic smelter. An open cage surrounds a glowing crucible. The three
    // exhaust stacks sit behind it so that the radial louvers read from the road.
    // Leave room for the north gate tower without moving the mine rig.
    const FVector Site=bForest ? FVector(97.,45.,0.) : bMineGate ? FVector(66.,41.,0.) : FVector(62.,28.,0.);
    const FVector Pot=Site+FVector(-2.21,-1.48,0.);
    Drum(Slate,Site+FVector(0.,0.,.52),17.3,1.04);
    Drum(Dark,Pot+FVector(0.,0.,4.12),9.4,7.78);
    Drum(Scarlet,Pot+FVector(0.,0.,9.32),7.34,6.12);
    Drum(Steel,Pot+FVector(0.,0.,13.02),8.14,2.2);
    Drum(Slate,Pot+FVector(0.,0.,14.71),6.56,1.5);
    Drum(Amber,Pot+FVector(0.,0.,15.41),5.8,.42);
    Drum(Steel,Pot+FVector(0.,0.,16.27),4.17,1.39);
    for (int32 I=0;I<16;++I)
    {
        const FQuat Turn=Radial(I,16.);
        auto Furnace=[&](int32 Paint,double R,double Z,FVector Size)
        {
            Part(Paint,Pot+Turn.RotateVector({R,0.,Z}),Size,Turn);
        };
        Furnace(I%2 ? Steel : Slate,4.93,4.14,{.88,1.76,5.61});
        Furnace(Dark,5.36,3.44,{.17,1.07,2.37});
        Furnace(I%3 ? Scarlet : Amber,5.46,3.07,{.14,.43,1.36});
        Furnace(Amber,3.91,9.65,{.26,.71,2.9+.64*FMath::Sin(3.*Time+I*1.34)});
        Furnace(Slate,4.63,9.43,{.66,.68,5.36});
        Furnace(Alloy,4.99,10.26,{.18,.34,2.47});
        Furnace(Steel,5.24,7.25,{.85,2.01,.84});
        Furnace(Lamp,5.67,7.29,{.11,1.49,.12});
        Furnace(Slate,4.48,12.41,{1.16,1.81,.82});
        if (I%2==0)
        {
            Rod(Steel,Pot+Turn.RotateVector({4.6,0.,12.7}),Pot+Turn.RotateVector({2.,0.,17.43}),.51);
            Furnace(Scarlet,2.14,17.09,{.56,.56,.35});
        }
    }
    for (int32 I=0;I<3;++I)
    {
        const double H=I==1 ? 24. : 18.67+I*.91;
        const FVector Stack=Site+FVector(I==1 ? 5.62 : 4.48,(I-1)*4.11,0.);
        Drum(Steel,Stack+FVector(0.,0.,H*.48),3.24,H*.96);
        Drum(Slate,Stack+FVector(0.,0.,6.),4.,10.);
        Drum(Dark,Stack+FVector(0.,0.,H-1.),3.91,1.76);
        Drum(Scarlet,Stack+FVector(0.,0.,H-.13),3.68,.26);
        for (int32 J=0;J<3;++J)
        {
            Drum(J ? Alloy : Dark,Stack+FVector(0.,0.,H-2.61-J*1.02),3.4,.44);
            Box(Amber,Stack+FVector(-1.64,0.,13.+J*.56),{.16,.96,.26});
        }
        const FVector Root=Stack+FVector(0.,0.,H*.57);
        Rod(Steel,Root,Pot+FVector(0.,0.,9.),1.51);
        Rod(Slate,Stack+FVector(0.,0.,.5),Pot+FVector(0.,0.,12.12),.86);
    }

    // Three tiers of windbreaks along the saltern. The tallest are split by
    // a through-slot. Smaller leached-white terraces step toward the coast.
    // Compress the inland district to fit the existing shelf of dry land.
    const double Scale=bForest ? .62 : 1.;
    const FVector Offset=bForest ? FVector(61.,24.,0.) : FVector::ZeroVector;
    const auto District=[&](FVector P){ return Offset+P*Scale; };
    for (int32 Row=0;Row<3;++Row)
    {
        for (int32 I=0;I<10;++I)
        {
            const int32 Seed=(I*19+Row*31+I*Row*4)%47;
            const double H=Row==0 ? 7.+Seed%8 : Row==1 ? 13.+Seed%15 :
                (I==3 || I==6 ? 42. : 20.+Seed%19);
            const double W=7.8+Seed%5;
            const FVector Lot(99.+14.7*Row+(Seed%3-1)*.92,(I-4.5)*16.4+(Row-1)*3.38,0.);
            auto Tier=[&](int32 Paint,double X,double Y,double Z,FVector Size)
            {
                Box(Paint,District(Lot+FVector(X,Y,Z)),Size*Scale);
            };
            const int32 Panels=Seed%3 ? Steel : Alloy;
            const int32 Strip=Seed%5 ? Ice : Lamp;
            Tier(Slate,0.,0.,H*.12,{10.5,W+1.26,H*.24});
            Tier(Dark,0.,0.,H*.36,{8.72,W*.94,H*.49});
            Tier(Panels,-.32,0.,H*.261,{10.17,W+1.48,H*.074});
            Tier(Strip,-5.44,0.,H*.248,{.18,W*.74,.16});
            if (Row==2 || (Row==1 && Seed%2))
            {
                // Forked profile. The two uprights have different cap heights.
                for (double S : {-1.,1.})
                {
                    const double Height=S>0. ? H : H*.85;
                    const double Wing=W*.29*S;
                    Tier(Slate,0.,Wing,Height*.58,{7.12,W*.35,Height*.8});
                    Tier(Panels,-3.52,Wing+W*S*.13,Height*.59,{.99,W*.124,Height*.75});
                    Tier(Panels,0.,Wing,Height*.974,{7.63,W*.39,Height*.052});
                    Tier(Strip,-3.71,Wing,Height*.91,{.38,W*.165,.28});
                    Tier(Strip,-.17,Wing+W*S*.18,Height*.7,{4.13,.16,.24});
                    Rod(Alloy,District(Lot+FVector(-4.,Wing,Height*.72)),District(Lot+FVector(-4.,-Wing,H*.49)),.49*Scale);
                }
                Tier(Steel,.13,0.,H*.741,{4.33,W*.77,.94});
                Tier(Pearl,-2.13,0.,H*.742,{.26,W*.27,.24});
                if (H>34.) Tier(Scarlet,-2.81,W*.29,H-.26,{.3,.68,.31});
            }
            else
            {
                Tier(Steel,.43,0.,H*.67,{7.81,W*.85,H*.36});
                Tier(Alloy,.58,0.,H*.84,{8.72,W*.97,.57});
                Tier(Slate,1.27,.74,H*.914,{4.91,W*.54,H*.172});
                Tier(Panels,-3.75,0.,H*.586,{1.54,W+.27,.51});
                Tier(Dark,-3.53,0.,H*.759,{.31,W*.71,H*.083});
                Tier(Strip,-3.73,0.,H*.76,{.13,W*.61,.165});
                for (double S : {-1.,1.})
                {
                    Tier(Panels,-4.38,W*.41*S,H*.431,{1.09,.72,H*.345});
                    Tier(Strip,-1.,W*.435*S,H*.711,{3.43,.25,.23});
                }
            }
            for (int32 Floor=0;Floor<4+Row;++Floor)
            {
                const double Z=H*(.324+Floor*(.215/(3+Row)));
                Tier(Slate,-4.43,0.,Z,{.26,W*.72,H*.034});
                for (double S : {-1.,1.})
                {
                    if ((Seed+Floor+int32(S))%5==0) continue;
                    Tier((Floor+Seed)%4 ? Strip : Lamp,-4.59,S*W*.166,Z,{.09,W*.241,.11+.038*Row});
                }
            }
        }
    }
    // Elevated transfer galleries span the gaps between the middle terraces.
    for (int32 I=0;I<9;++I)
    {
        if (I==2 || I==6) continue;
        const FVector Bridge=District({113.7,16.4*(I-4.),5.62});
        Box(Dark,Bridge,FVector(3.75,14.,2.51)*Scale);
        Box(Alloy,Bridge+FVector(0.,0.,1.26)*Scale,FVector(4.21,14.,.57)*Scale);
        Box(Lamp,Bridge+FVector(-1.9,0.,.41)*Scale,FVector(.27,13.,.23)*Scale);
    }
}
}
