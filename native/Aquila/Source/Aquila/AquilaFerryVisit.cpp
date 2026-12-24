#include "AquilaAtlas.h"
#include "AquilaFerry.h"
#include "AquilaInspection.h"

bool AAquilaAtlas::SignalFerry()
{
    if (!bVisiting || ShoreTime<8. || LiftTime>=0. || bPortFault || !Yard.CanVisitShore()) return false;
    if (Passage==EPassage::Exploring) { VisitLookout(1); return true; }
    if (Passage==EPassage::Outbound || Passage==EPassage::Returning) return false;
    if (FerryTime<0.)
    {
        // The captain can finish the crossing even if Aquila leaves. Save before lighting the beacon.
        if (!Yard.ReopenFerry())
        {
            if (Yard.bFault) { bPortFault=true; EndVisit(); }
            return false;
        }
        bFirstCrossing=true;
        FerryTime=0.;
        ShoreSound(false);
    }
    ShoreView=EShoreView::Ferry;
    bTurning=false;
    ShoreCamera();
    return true;
}

void AAquilaAtlas::FerryCamera()
{
    const double T=FerryTime;
    const bool Still=AquilaInspection::ReducedMotion();
    auto FrameBoat=[this](FVector From,FVector At)
    {
        Eye=From;
        Look=(At-From).Rotation();
    };
    const FVector Boat=AquilaFerry::Hull(T,Still);
    if (T<2.3)
    {
        FrameBoat({62.,-59.5,3.75},{64.1,-64.8,3.94});
    }
    else if (T<7.6)
    {
        if (Still) FrameBoat({13.,-84.,15.},{69.,-109.,3.});
        else FrameBoat(Boat+FVector(-17.,17.,5.5),Boat+AquilaFerry::CameraLead(T)+FVector(0.,1.,2.8));
    }
    else if (T<11.5)
    {
        FrameBoat({47.,-90.,11.},{68.,-72.,2.6});
    }
    else if (T<16.8)
    {
        const double U=Still ? .5 : FMath::SmoothStep(11.5,16.8,T);
        FrameBoat({83.-1.5*U,-59.,7.45},{69.,-70.3+2.4*U,2.94});
    }
    else if (T<20.6 && bFirstCrossing)
    {
        // Stay between the two waiting relatives and look back at the open bow.
        const double U=Still ? .5 : FMath::SmoothStep(16.8,20.6,T);
        FrameBoat({69.,-56.24,4.98},{69.,-64.65+4.45*U,2.54});
    }
    else if (T<26.5)
    {
        const double U=Still ? .5 : FMath::SmoothStep(20.6,26.5,T);
        FrameBoat({70.48-.22*U,-59.85+.35*U,3.3-.34*U},{67.21,-57.36,2.71});
    }
    else
    {
        FrameBoat({38.,-95.,14.},{67.,-66.,4.8});
    }
}
