#include "AquilaAtlas.h"
#include "AquilaInspection.h"

bool AAquilaAtlas::ToggleObservatory()
{
    if (!bVisiting || LiftTime>=0. || Passage!=EPassage::Exploring || HatchAt<0. ||
        Chimes!=3 || bPortFault || !Yard.CanVisitShore()) return false;
    if (DiveAt>=0.)
    {
        DiveAt=-1.;
        VisitLookout(6);
        ShoreSound(false);
        return true;
    }
    // A request during the answer waits for the last petal to clear the shaft.
    DiveAt=FMath::Max(HatchAt+6.,ShoreTime+2.6);
    IslandView=0;
    ShoreView=EShoreView::Ferry;
    bTurning=false;
    DeepCamera();
    return true;
}

void AAquilaAtlas::DeepCamera()
{
    const bool Still=AquilaInspection::ReducedMotion();
    const double T=ShoreTime-DiveAt;
    const FVector Origin(69.,-195.,0.);
    auto Set=[this,&Origin](FVector From,FVector At)
    {
        Eye=Origin+From;
        Look=(At-From).Rotation();
    };
    if (T<0.)
    {
        const double U=Still ? 0. : FMath::SmoothStep(-2.6,0.,T);
        Set({-10.+10.*U,-11.+11.*U,11.-7.*U},{.5,0.,-.8});
    }
    else if (IslandView==0)
    {
        const double U=Still ? .77 : FMath::SmoothStep(0.,6.2,T);
        Set({-1.,0.,-1.2-17.*U},{2.+4.*U,0.,-24.+3.*U});
    }
    else if (IslandView==1) Set({-15.,-9.,-17.},{5.,1.,-21.});
    else if (IslandView==2) Set({.5,-10.4,-19.3},{6.,0.,-21.});
    else if (IslandView==3)
    {
        const double U=Still ? .5 : FMath::SmoothStep(0.,7.,ShoreTime-ChartAt);
        Set({-6.+3.*U,-12.-2.*U,-15.4-3.*U},{6.,0.,-20.});
    }
    // Stay beyond the outer orbit at every phase of the turning lens.
    else if (IslandView==4) Set({8.4,6.5,-17.4},{21.,14.,-17.});
    else Set({5.,-8.,-6.},{5.,0.,-24.});
}

// The mix is tied to the submerged clock. Renewing it never repeats the entry or lens notes.
void AAquilaAtlas::OceanSound()
{
    constexpr int32 Rate=22050;
    NextSurf=ShoreTime+12.;
    FRandomStream Noise(114+int32(ShoreTime));
    TArray<int16> Stereo;
    Stereo.Reserve(24*Rate);
    double Wash[2]={};
    for (int32 I=0;I<12*Rate;++I)
    {
        const double T=double(I)/Rate;
        const double S=ShoreTime+T-DiveAt;
        const double Envelope=FMath::Min(1.,FMath::Min(T,12.-T)*16.);
        const double Breathing=.072+.028*FMath::Sin(S*1.03);
        const double Hum=Breathing*(FMath::Sin(UE_DOUBLE_TWO_PI*55.*S)+.35*FMath::Sin(UE_DOUBLE_TWO_PI*82.41*S));
        auto Ping=[](double U,double Hz)
        {
            if (U<0. || U>=5.) return 0.;
            const double A=UE_DOUBLE_TWO_PI*Hz*U;
            return .22*FMath::Min(1.,U*23.)*FMath::Exp(-1.21*U)*(FMath::Sin(A)+.25*FMath::Sin(2.004*A));
        };
        const double Entry=Ping(S,220.)+Ping(S-.8,164.81)+Ping(S-1.6,110.);
        const double Chord[]={261.63,329.63,392.,523.25,659.26,784.};
        const double Since=ShoreTime+T-ChartAt;
        double Stars=0.;
        if (ChartAt>=DiveAt && Since<9.)
            for (int32 J=0;J<UE_ARRAY_COUNT(Chord);++J) Stars+=Ping(Since-.6*J,Chord[J]);
        for (int32 Ear=0;Ear<2;++Ear)
        {
            Wash[Ear]=.972*Wash[Ear]+.028*Noise.FRandRange(-1.f,1.f);
            const double Water=(.61+.14*FMath::Sin(S*2.+Ear)) * Wash[Ear];
            const double Echo=Ping(FMath::Fmod(S+Ear*.11,9.)-5.,440.);
            const double Sample=Water+Hum+Entry*(Ear ? .68 : 1.)+Stars*(Ear ? 1. : .78)+.38*Echo;
            Stereo.Add(int16(24000.*Envelope*FMath::Clamp(Sample,-1.,1.)));
        }
    }
    PlayRadio(Stereo,Rate);
}
