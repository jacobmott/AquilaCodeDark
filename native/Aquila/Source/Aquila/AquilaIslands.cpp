#include "AquilaAtlas.h"
#include "AquilaFerry.h"
#include "AquilaInspection.h"

bool AAquilaAtlas::RideFerry()
{
    if (!bVisiting || ShoreTime<8. || LiftTime>=0. || bPortFault || FerryTime<0. ||
        !Yard.CanVisitShore() || !Yard.FerryOpen(Yard.Battle.World)) return false;
    if (Passage==EPassage::Waiting)
    {
        Passage=EPassage::None;
        ShoreView=EShoreView::Pier;
    }
    else if (Passage==EPassage::Exploring)
    {
        if (DockTime<1.) return false;
        DiveAt=-1.;
        Passage=EPassage::Returning;
        FerryTime=0.;
        ShoreSound(false);
    }
    else if (Passage==EPassage::None)
    {
        Passage=EPassage::Waiting;
        AdvanceFerry(0.);
    }
    else return false;
    bTurning=false;
    ShoreView=EShoreView::Ferry;
    ShoreCamera();
    return true;
}

void AAquilaAtlas::AdvanceFerry(double Seconds)
{
    if (Passage==EPassage::Exploring)
    {
        DockTime+=Seconds;
        return;
    }
    // Intersect the boarding window even if a slow frame spans the entire stop.
    if (Passage==EPassage::Waiting)
    {
        const double Ready=FerryTime>=AquilaFerry::Close ? AquilaFerry::Period+AquilaFerry::Open :
            bFirstCrossing ? 23.6 : AquilaFerry::Open;
        if (FerryTime+Seconds>=Ready)
        {
            bFirstCrossing=false;
            Passage=EPassage::Outbound;
            ShoreView=EShoreView::Ferry;
            bTurning=false;
            FerryTime=AquilaFerry::Close;
            ShoreSound(false);
            return;
        }
    }
    FerryTime+=Seconds;
    if (Passage==EPassage::Returning && FerryTime>=AquilaFerry::Open)
    {
        Passage=EPassage::None;
        FerryTime=AquilaFerry::Open;
        ShoreView=EShoreView::Ferry;
    }
    if (FerryTime<AquilaFerry::Period) return;
    bFirstCrossing=false;
    if (Passage==EPassage::Outbound)
    {
        Passage=EPassage::Exploring;
        FerryTime=AquilaFerry::Period;
        DockTime=0.;
        VisitLookout(1);
        ShoreSound(false);
        return;
    }
    FerryTime=FMath::Fmod(FerryTime,AquilaFerry::Period);
    if (ShoreView==EShoreView::Ferry && Passage==EPassage::None) ShoreView=EShoreView::Harbour;
}

void AAquilaAtlas::VisitLookout(int32 View)
{
    if (Passage!=EPassage::Exploring || (DiveAt>=0. && !BelowWater())) return;
    ShoreView=EShoreView::Ferry;
    bTurning=false;
    IslandView=View;
    if (BelowWater())
    {
        if (View==3 && ChartAt<0.)
        {
            ChartAt=ShoreTime;
            OceanSound();
        }
    }
    else if (View==2 || View==4)
    {
        LastChime=View/2;
        Chimes|=LastChime;
        if (Chimes==3 && HatchAt<0.) HatchAt=ShoreTime;
        BellTime=ShoreTime;
        ShoreSound(false);
    }
    IslandCamera();
}

void AAquilaAtlas::IslandCamera()
{
    if (DiveAt>=0.) { DeepCamera(); return; }
    const bool Still=AquilaInspection::ReducedMotion();
    const FVector Boat=AquilaFerry::Hull(FerryTime,Still);
    auto Frame=[this](FVector From,FVector At)
    {
        Eye=From;
        Look=(At-From).Rotation();
    };
    if (Passage==EPassage::Outbound)
    {
        if (Still) Frame({-8.,-119.,24.},{69.,-119.,4.});
        else if (FerryTime<29.6) Frame(Boat+FVector(.4,.3,3.24),{69.,-59.,2.4});
        else if (FerryTime<35.4) Frame(Boat+FVector(-17.,22.,10.),Boat+AquilaFerry::CameraLead(FerryTime)+FVector(3.,-5.,3.));
        else Frame(Boat+FVector(2.,-3.8,7.2),{89.,-181.,11.});
    }
    else if (Passage==EPassage::Returning)
    {
        if (Still) Frame({-8.,-119.,24.},{69.,-119.,4.});
        else if (FerryTime<6.5) Frame(Boat+FVector(-1.4,1.,3.22),{66.,-59.,4.});
        else Frame(Boat+FVector(18.,-19.,9.),Boat+AquilaFerry::CameraLead(FerryTime)+FVector(-2.,7.,3.5));
    }
    else if (IslandView==6) Frame({57.,-208.,10.},{69.,-194.,1.4});
    else if (IslandView==1) Frame({67.,-160.46,3.1},{91.,-161.,5.2});
    else if (IslandView==2) Frame({77.,-154.,7.},{106.,-179.,16.});
    else if (IslandView==3 && Chimes==3) Frame({90.,-210.,20.},{60.,-181.,4.});
    else if (IslandView==3) Frame({96.,-183.,6.3},{38.,-183.,7.2});
    else if (IslandView==4) Frame({14.,-190.,5.2},{32.,-178.,9.2});
    else Frame({62.,-228.,65.},{69.,-176.,8.});
}
