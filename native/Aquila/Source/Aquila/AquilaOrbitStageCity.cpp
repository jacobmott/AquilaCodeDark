#include "AquilaOrbitStage.h"

void AAquilaOrbitStage::DrawCity(int32 City,float Seconds)
{
    using namespace AquilaOrbitArt;
    if (City<=0) return;

    // Twelve glazed sections between the structural nodes. Narrow rows share
    // the same deck pitch everywhere so that the eye can follow the curve.
    constexpr double Step=UE_TWO_PI/12.;
    constexpr double Deck=4.2;
    for (int32 I=0; I<12; ++I)
    {
        const FQuat Arc(FVector::UpVector,Step*(I+.5));
        const auto At=[&](double R,double Y,double Z){return Arc.RotateVector({R,Y,Z});};
        const auto Panel=[&](int32 Finish,double R,double Y,double Z,FVector Size)
        {
            Shape(Finish,At(R,Y,Z),Size,Arc);
        };
        Panel(Slate,582.,0.,-102.,{68.,174.,130.});
        Panel(Steel,588.,0.,-150.,{67.,181.,11.});
        Panel(Dark,571.,0.,-173.,{59.,149.,13.});
        Panel(Alloy,583.,0.,-40.,{76.,177.,7.});
        Panel(Dark,584.,0.,-34.,{48.,157.,6.});
        for (double Side : {-1.,1.})
        {
            Panel(Steel,615.,Side*84.,-96.,{20.,9.,98.});
            Panel(Alloy,625.,Side*84.,-110.,{4.,5.,57.});
            Panel(Steel,573.,Side*41.,-30.,{21.,73.,6.});
            Panel(Alloy,580.,Side*43.,-26.,{8.,65.,3.});
            // Pairs of service lines on each roof pass through raised clamps.
            for (double X : {594.,600.})
                Panel(Steel,X,Side*39.,-29.,{3.,75.,3.});
            for (double Y : {12.,63.})
                Panel(Alloy,597.,Side*Y,-29.,{13.,3.,6.});
        }
        for (int32 Band=0; Band<2; ++Band)
        {
            const double Floor=Band ? -129. : -77.;
            Panel(Steel,617.,0.,Floor-4.,{7.,158.,3.});
            Panel(Steel,619.,0.,Floor+13.,{11.,161.,4.});
            for (int32 J=0; J<9; ++J)
            {
                const double Lane=(J-4)*16.;
                Panel(Dark,616.,Lane,Floor+4.,{3.,14.,13.});
                for (int32 K=0; K<3; ++K)
                {
                    const int32 Circuit=(J*7+K*9+I*13+Band*11)%17;
                    if (Circuit<5) continue;
                    Panel(Circuit>10 ? Lamp : Pearl,618.,Lane+(K-1),Floor+Deck*K,
                          {1.6,Circuit%3 ? 9. : 4.,1.65});
                }
            }
        }
        // The inner belt faces passing tugs. Struts recede toward the keel.
        Panel(Slate,538.,0.,-112.,{26.,168.,97.});
        for (int32 J=0; J<7; ++J)
            Panel((J+I)%3 ? Pearl : Lamp,524.,(J-3)*22.,-83.,{3.,16.,2.});
        for (double Side : {-1.,1.})
        {
            Segment(Steel,At(572.,Side*61.,-148.),At(419.,0.,-247.),9.);
            Segment(Dark,At(419.,0.,-247.),At(128.,Side*42.,-226.),13.);
        }
        Segment(Slate,At(419.,0.,-247.),FQuat(FVector::UpVector,Step).RotateVector(At(419.,0.,-247.)),17.);

        // Recessed aprons below the rim have their own guide lamps.
        const FQuat Axis(FVector::UpVector,Step*I);
        const auto Bay=[&](int32 Finish,double R,double Y,double Z,FVector Size)
        {
            Shape(Finish,Axis.RotateVector({R,Y,Z}),Size,Axis);
        };
        Bay(Slate,638.,0.,-127.,{8.,118.,70.});
        Bay(Steel,657.,0.,-91.,{52.,121.,11.});
        Bay(Alloy,676.,0.,-89.,{12.,124.,4.});
        Bay(Steel,679.,0.,-161.,{103.,115.,11.});
        Bay(Dark,681.,0.,-155.,{91.,86.,3.});
        Bay(Pearl,645.,0.,-110.,{6.,63.,3.});
        Bay(Slate,591.,0.,-214.,{21.,109.,15.});
        for (double Side : {-1.,1.})
        {
            Bay(Dark,661.,Side*52.,-126.,{52.,19.,61.});
            Bay(Alloy,687.,Side*52.,-120.,{6.,13.,48.});
            Bay(Amber,690.,Side*52.,-105.,{3.,6.,4.});
            Bay(Slate,687.,Side*53.,-151.,{93.,10.,12.});
            for (int32 L=0; L<4; ++L)
                Bay(L ? Pearl : Amber,722.-L*19.,Side*39.,-153.,{6.,2.,2.});
            Segment(Steel,Axis.RotateVector({721.,Side*46.,-166.}),
                    Axis.RotateVector({591.,Side*43.,-213.}),9.);
            Segment(Steel,Axis.RotateVector({564.,Side*47.,-152.}),
                    Axis.RotateVector({591.,Side*43.,-213.}),11.);
        }

        // A shuttle train between hub and rim gives a moving yardstick. Cars
        // reach station platforms at either end of a pair of running rails.
        if (I%2==0)
        {
            Bay(Slate,381.,0.,-42.,{269.,17.,11.});
            for (double Side : {-1.,1.})
                Bay(Steel,381.,Side*4.,-36.,{270.,1.5,2.});
            for (double Stop : {266.,496.})
            {
                Bay(Steel,Stop,0.,-41.,{48.,34.,13.});
                Bay(Dark,Stop,14.,-28.,{48.,5.,14.});
                Bay(Alloy,Stop,5.,-21.,{49.,25.,2.});
                Bay(Lamp,Stop,-7.,-22.,{42.,1.,1.});
            }
            const double Phase=Seconds*.092+I*2.1;
            const double Travel=FMath::Sin(Phase);
            const double Car=381.+115.*Travel*(1.5-.5*Travel*Travel);
            Bay(Dark,Car,0.,-32.,{4.,5.,4.});
            for (double S : {-1.,1.})
            {
                Bay(Steel,Car+S*9.,0.,-31.,{17.,7.,7.});
                Bay(Dark,Car+S*9.,0.,-30.,{15.,7.5,3.});
                Bay(Alloy,Car+S*9.,0.,-27.,{16.,7.,1.});
                for (double X : {4.,9.,14.})
                    Bay(Pearl,Car+S*X,0.,-30.,{3.,7.8,1.4});
                Bay(S*FMath::Cos(Phase)>0. ? Pearl : Scarlet,
                    Car+S*17.5,0.,-32.,{1.,5.,1.});
            }
        }
    }

    // A pair of unequal observation stacks behind the launch well. Vertical
    // shafts connect staggered inhabited terraces to the wheel below.
    for (double S : {-1.,1.})
    {
        const FVector Seat(481.,S*341.,-52.);
        const double Tall=S<0. ? 288.+City*37. : 197.+City*31.;
        Shape(Slate,Seat,{263.,147.,51.});
        Shape(Steel,Seat+FVector(0.,0.,22.),{270.,152.,11.});
        for (int32 K=0; K<3; ++K)
        {
            const double Height=Tall*(K==1 ? 1. : K==0 ? .39 : .64);
            const FVector Base=Seat+FVector((K-1)*87.,K==1 ? 21.*S : -27.*S,25.);
            const FVector Top=Base+FVector(0.,0.,Height);
            Shape(Slate,Base+FVector(0.,0.,Height*.5),{62.,58.,Height});
            Shape(Steel,Base+FVector(24.,0.,Height*.46),{33.,76.,Height*.93});
            for (double Side : {-1.,1.})
            {
                Shape(Steel,Base+FVector(-29.,Side*27.,Height*.5),{13.,9.,Height});
                Segment(Alloy,Base+FVector(-36.,Side*28.,0.),Top+FVector(-36.,Side*28.,-13.),3.);
                Segment(Dark,Base+FVector(0.,Side*56.,0.),Base+FVector(0.,Side*29.,Height*.49),10.);
            }
            for (int32 Floor=1; Floor*Deck<Height-30.; ++Floor)
            {
                const double Z=Floor*Deck;
                const int32 Line=(Floor+K*5+(S<0. ? 2 : 5))%9;
                if (Line==0)
                    Shape(Steel,Base+FVector(0.,0.,Z),{77.,78.,3.});
                else if (Line!=6)
                {
                    Shape(Line==4 || Line==2 ? Lamp : Pearl,
                          Base+FVector(-31.,Line%2 ? -8. : 7.,Z),{2.,Line==7 ? 9. : 16.,1.65});
                    if (Line%2)
                        Shape(Line==5 ? Lamp : Pearl,Base+FVector(-12.,-29.*S,Z),{18.,2.,1.65});
                }
            }
            Shape(Steel,Top-FVector(0.,0.,26.),{88.,77.,12.});
            Shape(Alloy,Top-FVector(0.,0.,18.),{91.,80.,5.});
            Shape(Dark,Top-FVector(0.,0.,9.),{78.,67.,13.});
            Shape(Pearl,Top-FVector(39.,0.,10.),{3.,63.,3.});
            Shape(Pearl,Top+FVector(0.,-S*33.,-10.),{74.,3.,3.});
            Shape(Steel,Top,{89.,74.,6.});
            Shape(Alloy,Top+FVector(0.,0.,4.),{72.,58.,3.});
            Shape(Dark,Top+FVector(7.,0.,10.),{46.,23.,11.});
            const double HeightAbove=K==1 ? 101. : 39.;
            const FVector Light=Top+FVector(7.,0.,HeightAbove);
            Segment(Steel,Top+FVector(7.,0.,10.),Light,3.);
            Segment(Alloy,Top+FVector(-19.,0.,4.),Top+FVector(7.,0.,HeightAbove*.56),2.);
            Shape(Steel,Top+FVector(7.,0.,HeightAbove*.57),{8.,33.,3.});
            const double Blink=FMath::Pow(FMath::Max(0.,FMath::Cos(Seconds*2.6+K+S)),12.);
            Shape(Scarlet,Light,FVector(3.5+4.*Blink));
        }
    }
}
