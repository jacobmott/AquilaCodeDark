#pragma once

#include "AquilaOrbitStage.h"

namespace AquilaShoreArt
{
// The orbital projection and the permanent waterfront use the same pieces.
// Local X runs inland. Construction ends with the lights reaching the houses.
template<typename T>
void Waterfront(T&& Part,bool Relay,double Progress,double Time)
{
    using namespace AquilaOrbitArt;
    auto Box=[&](int32 Paint,FVector P,FVector Span)
    {
        Part(Paint,P,Span,FQuat::Identity);
    };
    auto Beam=[&](int32 Paint,FVector A,FVector B,double Gauge)
    {
        const FVector Span=B-A;
        Part(Paint,(A+B)*.5,{Span.Size(),Gauge,Gauge},Span.ToOrientationQuat());
    };
    Box(Slate,{4.,0.,.1},{23.,56.,2.});
    for (int32 I=0;I<9;++I)
    {
        const double Y=(I-4)*6.;
        const double H=6.+((I*7)%5)*1.5;
        const bool Lit=Progress>=.69+.035*I;
        const int32 Strip=Lit ? Lamp : Ice;
        Box(Dark,{10.,Y,H*.5+1.},{7.,5.5,H});
        Box(Steel,{10.,Y,H+1.},{7.6,5.9,1.});
        Box(Alloy,{11.,Y,H+2.},{3.8,4.1,1.4});
        for (int32 J=0;J<3;++J)
            Box(Lit ? Strip : Slate,{6.42,Y,2.6+H*(.19+.22*J)},{.22,3.9,.62});
        Box(Strip,{6.13,Y,H+.9},{.24,4.6,.32});
    }
    for (double S:{-1.,1.})
    {
        Box(Steel,{-2.,S*22.,3.5},{9.,10.,6.});
        Box(Alloy,{-2.,S*22.,6.8},{9.6,10.6,1.});
        Box(Progress>.72 ? Lamp : Slate,{-6.58,S*22.,4.8},{.27,8.,1.3});
        for (int32 I=0;I<3;++I)
            Box(Slate,{-6.72,S*(19.+3.*I),3.4},{1.1,.69,6.});
    }
    const double Lift=FMath::SmoothStep(.04,.66,Progress);
    if (Relay)
    {
        const double Top=8.+22.*Lift;
        Box(Steel,{-2.,0.,3.6},{11.,12.,6.});
        Box(Alloy,{-2.,0.,6.5},{12.,13.,1.});
        for (double S:{-1.,1.})
        {
            Beam(Alloy,{-2.,5.*S,7.},{-2.,1.5*S,Top},1.1);
            Beam(Slate,{-4.,4.8*S,7.},{-3.,-1.3*S,Top},.75);
            Beam(Progress>.63 ? Mint : Slate,{-4.1,4.8*S,7.},{-4.1,1.5*S,Top},.4);
            Beam(Steel,{-2.,S*20.,7.},{-2.,S*20.,14.},.9);
            Box(Progress>.8 ? Mint : Amber,{-2.,S*20.,14.2},FVector(1.2));
        }
        // A segmented dish slews onto the islands once its mast extends.
        const FVector Hub(-2.,0.,Top);
        const FQuat Aim=FRotator(24.,173.+Lift*12.*FMath::Sin(Time*.93),0.).Quaternion();
        auto Rim=[&](int32 I)
        {
            const double Phase=UE_TWO_PI*I/20.;
            return Hub+Aim.RotateVector({3.,7.8*FMath::Cos(Phase),7.8*FMath::Sin(Phase)});
        };
        for (int32 I=0;I<20;++I)
        {
            Beam(Steel,Hub,Rim(I),.84);
            Beam(Progress>.68 ? Mint : Ice,Rim(I),Rim(I+1),.72);
        }
        const FVector Receiver=Hub+Aim.GetForwardVector()*6.;
        Beam(Alloy,Hub,Receiver,1.);
        Box(Progress>.68 ? Pearl : Scarlet,Receiver,FVector(1.6));
    }
    else
    {
        // The paired gates slide out of their housings and meet on the centreline.
        for (double S:{-1.,1.})
        {
            const double Y=S*(16.-10.5*Lift);
            Box(Slate,{-7.,Y,5.1},{2.8,11.,9.});
            Box(Alloy,{-7.,Y,9.7},{3.3,11.,.8});
            for (int32 J=-2;J<=2;++J)
                Box(Steel,{-8.55,Y+2.*J,5.1},{.54,.97,8.7});
            for (double End:{-1.,1.})
                Beam(Alloy,{-9.,Y-5.,5.+End*3.7},{-9.,Y+5.,5.-End*3.7},.56);
            Box(Progress>.65 ? Mint : Amber,{-9.3,Y,9.3},{.5,10.,.48});
            Box(Steel,{-7.,S*12.7,7.6},{6.,4.,14.6});
            Box(Alloy,{-7.,S*12.7,15.},{6.7,4.8,1.});
            Box(Progress>.67 ? Mint : Scarlet,{-7.,S*12.7,16.2},{3.,2.6,1.45});
        }
        for (int32 I=0;I<10;++I)
        {
            const double Y=5.4*I-24.3;
            const double Wave=.55*FMath::Sin(Time*2.4+I*.81);
            Box(Ice,{-13.+Wave,Y,1.2},{4.,5.3,.34});
            Box(Pearl,{-11.+Wave,Y,1.45},{.37,4.2,.33});
        }
    }
}
}
