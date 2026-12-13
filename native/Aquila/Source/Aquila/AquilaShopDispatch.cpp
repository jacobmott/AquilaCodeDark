#include "AquilaMachineShop.h"
#include "Components/SceneComponent.h"

// Cargo handoff stays in the shop. The freight lift is a separate design decision.
void AAquilaMachineShop::MakeDispatch(int32 Slot)
{
    const auto Accent=Glacier ? Ice : Gold;
    const FColor Ink(230,246,255);
    Block({11.,24.,1.8},{23.,18.,3.55},Shadow);
    Block({11.,24.,3.9},{23.,18.,.65},Steel);
    for (int32 I=-5;I<=5;++I)
        Block({11.+I*1.95,24.,4.2},{1.,1.,16.},Panel,nullptr,FRotator(0,0,90),false,true);
    for (double S : {-1.,1.})
    {
        Block({11.+S*11.7,24.,7.7},{1.2,17.,15.4},Iron);
        Block({11.+S*11.7,15.3,7.9},{.84,.5,13.6},Paint);
        Block({11.+S*11.7,14.98,8.8},{.24,.16,8.4},Accent);
        Block({11.+S*11.7,15.,14.2},{1.15,.24,.34},Lamp);
    }
    Block({11.,25.,15.95},{25.,19.,1.25},Iron);
    Block({11.,15.4,15.68},{24.,.55,2.65},Shadow);
    Block({11.,15.02,14.51},{24.1,.35,.16},Accent);
    Sign(TEXT("D E C K    /    D I S P A T C H"),{11.,15.,15.8},1.4,-90.,Ink);
    Accepted=Node();
    Block({11.,14.9,14.5},{21.,.21,.35},Ice,Accepted);
    // Colour-coded sealed consignment. Its slot number travels with it across the rollers.
    Cargo=Node();
    Cover=Node(Cargo);
    Block({0,0,4.},{18.5,11.8,7.85},Iron,Cargo);
    Block({0,0,.22},{20.,12.8,.44},Shadow,Cargo);
    Block({0,0,8.28},{19.7,12.75,1.02},Paint,Cover);
    Block({0,0,8.87},{17.,10.5,.21},Steel,Cover);
    for (int32 I=-3;I<=3;++I)
        Block({I*2.4,0,9.03},{1.9,9.9,.16},Iron,Cover);
    for (double S : {-1.,1.})
    {
        Block({0,S*5.98,4.},{17.,.18,6.8},Steel,Cargo);
        Block({0,S*6.12,4.25},{12.7,.19,4.95},Shadow,Cargo);
        Block({0,S*6.14,1.13},{18.3,.21,.6},Paint,Cargo);
        Block({0,S*6.3,7.25},{17.8,.17,.14},Accent,Cargo);
        for (double X : {-9.,-6.8,6.8,9.})
        {
            Block({X,S*5.98,4.},{.72,1.03,7.55},Panel,Cargo);
            Block({X,S*6.52,4.},{.34,.18,5.9},Iron,Cargo);
            Block({X,S*6.52,6.7},{.41,.23,.35},Lamp,Cargo);
        }
        for (int32 I=-2;I<=2;++I)
            Block({S*9.38,I*2.07,4.},{.33,1.97,6.35},Steel,Cargo);
        Block({S*9.63,0,4.},{.19,8.95,4.1},Paint,Cargo);
        for (double Y : {-5.45,5.45})
            Block({S*9.48,Y,4.},{.89,.85,7.48},Paint,Cargo);
        Sign(FString::Printf(TEXT("TURRET   /   %02d"),Slot+1),{0,S*6.25,4.82},1.43,S*90.,Ink,Cargo);
        Sign(TEXT("UPPER DECK"),{0,S*6.25,3.04},.86,S*90.,FColor(126,225,250),Cargo);
        Sign(FString::Printf(TEXT("%02d"),Slot+1),{S*9.79,0,4.},3.35,S>0 ? 0 : 180,Ink,Cargo);
    }
    Cargo->SetVisibility(false,true);
    Accepted->SetVisibility(false,true);
}

FVector AAquilaMachineShop::FollowPoint() const
{
    if (Cargo && Cargo->IsVisible()) return Cargo->GetComponentLocation()+FVector(0.,0.,425.);
    return Point(Travel,0.,Lift);
}

bool AAquilaMachineShop::DispatchReady() const
{
    return Accepted && Accepted->IsVisible();
}
