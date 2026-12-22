#include "AquilaAtlas.h"
#include "AquilaFlightPawn.h"
#include "AquilaFerry.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"

void AAquilaAtlas::BeginVisit()
{
    // Close the holograms first. BridgeEye and BridgeLook belong to the orbit camera.
    CloseChannel();
    SaveRun();
    if (bPortFault) return;
    OrbitEye=Eye;
    OrbitLook=Look;
    bVisiting=bGround=true;
    if (Stage) Stage->SetActorHiddenInGame(true);
    if (auto* PC=Cast<APlayerController>(Host->GetController())) PC->bShowMouseCursor=false;
    GroundLens=EGroundLens::Free;
    ShoreView=EShoreView::Tour;
    ShoreTime=0.;
    LiftTime=-1.;
    FerryTime=Yard.FerryOpen(Yard.Battle.World) ? 0. : -1.;
    bFirstCrossing=false;
    Passage=EPassage::None;
    IslandView=Chimes=LastChime=0;
    DockTime=0.;
    BellTime=-100.;
    HatchAt=DiveAt=ChartAt=-1.;
    ShoreCamera();
    // Build the ground before starting the engine mix on a first visit.
    if (!Sky || !bInlet || bDepthScene) BuildCoast();
    ShoreSound(true);
}

void AAquilaAtlas::EndVisit()
{
    if (!bVisiting) return;
    bVisiting=bGround=bTurning=false;
    HatchAt=DiveAt=ChartAt=-1.;
    Passage=EPassage::None;
    if (IsValid(ChannelAudio)) ChannelAudio->Stop();
    if (IsValid(Stage)) Stage->SetActorHiddenInGame(false);
    if (IsValid(Host))
        if (auto* PC=Cast<APlayerController>(Host->GetController())) PC->bShowMouseCursor=bBridgeCursor;
    Eye=OrbitEye;
    Look=OrbitLook;
}

void AAquilaAtlas::LiftOff()
{
    if (!bVisiting) return;
    // Leave at once during approach or skip the outward flight with a second press.
    if (ShoreTime<8. || LiftTime>=0.) { EndVisit(); return; }
    LiftTime=0.;
    HatchAt=DiveAt=ChartAt=-1.;
    Passage=EPassage::None;
    ShoreView=EShoreView::Tour;
    ShoreSound(true);
    ShoreCamera();
}

void AAquilaAtlas::AdvanceVisit(float Seconds)
{
    const bool WasBelow=BelowWater();
    ShoreTime+=Seconds;
    if (FerryTime>=0.) AdvanceFerry(Seconds);
    if (!WasBelow && BelowWater()) ShoreSound(false);
    if (LiftTime>=0.)
    {
        LiftTime+=Seconds;
        if (LiftTime>=5.)
        {
            EndVisit();
            const auto& B=Yard.Battle;
            const auto* W=Yard.WreckAt(B.World);
            if (Stage) Stage->Render(B,B.World,Time,W ? W->Tier : INDEX_NONE);
            return;
        }
    }
    else if (ShoreTime>=NextSurf) ShoreSound(false);
    ShoreCamera();
}

FVector AAquilaAtlas::Shuttle() const
{
    const FVector Pad(47.,-58.,1.52);
    if (LiftTime>=0.)
    {
        const double Burn=FMath::Max(0.,(LiftTime-.9)/4.1);
        return Pad+FVector(-39.*Burn*Burn*Burn,-25.*Burn*Burn,47.*Burn*Burn);
    }
    const double Left=FMath::Max(0.,1.-ShoreTime/7.5);
    return Pad+FVector(-61.*Left*Left*Left,-38.*Left*Left,43.*Left*Left);
}

void AAquilaAtlas::ShoreCamera()
{
    if (ShoreView==EShoreView::Free) return;
    if (LiftTime<0. && Passage!=EPassage::None && Passage!=EPassage::Waiting) { IslandCamera(); return; }
    if (ShoreView==EShoreView::Ferry) { FerryCamera(); return; }
    const bool Still=AquilaInspection::ReducedMotion();
    const bool Relay=Yard.Battle.World.LinkedEnvoy();
    const FVector Craft=Shuttle();
    auto AimAt=[this](FVector From,FVector Target)
    {
        Eye=From;
        Look=(Target-From).Rotation();
    };
    auto Dolly=[&](double StartAt,double EndAt)
    {
        return Still || ShoreView!=EShoreView::Tour ? .5 : FMath::SmoothStep(StartAt,EndAt,ShoreTime);
    };
    if (LiftTime>=0.)
    {
        if (Still) AimAt({21.,-96.,13.},{45.,-54.,14.});
        else
        {
            const double Up=FMath::SmoothStep(.4,5.,LiftTime);
            AimAt(Craft+FVector(15.+7.*Up,-17.-6.*Up,5.+11.*Up),Craft+FVector(0.,0.,2.));
        }
        return;
    }
    if (ShoreView==EShoreView::Tour && ShoreTime<4.5)
    {
        if (Still) AimAt({-65.,-142.,60.},{24.,-63.,24.});
        else AimAt(Craft+FVector(-16.,-16.,10.),Craft+FVector(7.,5.,-.5));
        return;
    }
    auto Shot=ShoreView;
    if (Shot==EShoreView::Tour)
        Shot=ShoreTime<10.8 ? EShoreView::Pier : ShoreTime<17. ? EShoreView::Repair :
            ShoreTime<23. ? EShoreView::Steps : EShoreView::Harbour;
    if (Shot==EShoreView::Pier)
    {
        const double U=Dolly(4.5,10.8);
        if (Still) AimAt({62.,-79.,6.5},{46.,-58.,7.8});
        else AimAt({55.+6.*U,-76.+5.*U,5.8-2.4*U},Craft+FVector(1.,0.,2.4));
    }
    else if (Shot==EShoreView::Repair)
    {
        const double U=Dolly(10.8,17.);
        if (Relay) AimAt({36.+6.*U,-45.+8.*U,7.+2.*U},{79.,-29.,15.});
        else AimAt({48.+4.*U,-43.+14.*U,3.4+2.6*U},{75.,-29.,6.6});
    }
    else if (Shot==EShoreView::Steps)
    {
        const double U=Dolly(17.,23.);
        AimAt({56.+3.*U,-57.+5.*U,3.7-.9*U},{66.,-51.,3.2});
    }
    else
    {
        const double U=Dolly(23.,30.);
        AimAt({9.+8.*U,-91.+2.*U,20.+9.*U},{66.,-41.,8.});
    }
}

// Short stereo sections keep memory bounded even if the player stays at the pier.
void AAquilaAtlas::ShoreSound(bool Engines)
{
    if (BelowWater()) { OceanSound(); return; }
    const bool Out=LiftTime>=0.,Relay=Yard.Battle.World.LinkedEnvoy();
    constexpr int32 Rate=22050;
    const int32 Duration=Out ? 5 : Engines ? 8 : 12;
    NextSurf=ShoreTime+Duration;
    FRandomStream Noise(111+int32(ShoreTime));
    TArray<int16> Stereo;
    Stereo.Reserve(Duration*Rate*2);
    double Swell[2]={},Foam[2]={},Motor=0.;
    for (int32 I=0;I<Duration*Rate;++I)
    {
        const double T=double(I)/Rate;
        const double Envelope=FMath::Min(1.,FMath::Min(T,Duration-T)*15.);
        const double Power=!Engines ? 0. : Out ? FMath::SmoothStep(.3,2.,T) : 1.-FMath::SmoothStep(5.8,7.6,T);
        Motor+=UE_DOUBLE_TWO_PI*(53.+Power*37.)/Rate;
        const double Engine=Power*(.13*FMath::Sin(Motor)+.055*FMath::Sin(Motor*2.012)+.025*FMath::Sin(Motor*5.));
        const double Bell=FMath::Fmod(T,4.);
        const double Notes[]={392.,493.88,587.33};
        const double Phase=UE_DOUBLE_TWO_PI*Notes[int32(T/4.)%3]*Bell;
        const double Chime=Engines ? 0. : FMath::Min(Bell*22.,1.)*FMath::Exp(-(Relay ? 3.6 : 1.6)*Bell)*
            (.1*FMath::Sin(Phase)+.036*FMath::Sin(Phase*(Relay ? 2. : 1.5)));
        const bool AtIslands=Passage==EPassage::Exploring;
        const double Boat=FerryTime>=0. && !AtIslands ? AquilaFerry::Sound(FMath::Fmod(FerryTime+T,AquilaFerry::Period)) : 0.;
        const double Speed=Passage==EPassage::Outbound || Passage==EPassage::Returning ?
            FMath::Abs(AquilaFerry::Travel(FerryTime+T+.5)-AquilaFerry::Travel(FerryTime+T-.5))*6. : 0.;
        const double Diesel=Speed*(.12*FMath::Sin(UE_DOUBLE_TWO_PI*64.*T)+.05*FMath::Sin(UE_DOUBLE_TWO_PI*96.6*T));
        const double Ring=AtIslands ? ShoreTime-BellTime+T : 100.;
        auto Toll=[Ring](double Note,double Delay)
        {
            const double U=Ring-Delay;
            if (U<0. || U>6.) return 0.;
            const double A=UE_DOUBLE_TWO_PI*Note*U;
            return FMath::Min(1.,U*60.)*FMath::Exp(-.86*U)*(.26*FMath::Sin(A)+.105*FMath::Sin(2.018*A)+.057*FMath::Sin(3.54*A));
        };
        const double Song=Toll(LastChime==1 ? 329.63 : 493.88,0.)+
            (Chimes==3 ? Toll(LastChime==1 ? 493.88 : 329.63,.78)+Toll(659.26,1.56)+Toll(987.77,2.34) : 0.);
        for (int32 Ear=0;Ear<2;++Ear)
        {
            Foam[Ear]=.78*Foam[Ear]+.22*Noise.FRandRange(-1.f,1.f);
            Swell[Ear]=.957*Swell[Ear]+.043*Foam[Ear];
            const double Surf=(.68+.32*FMath::Sin(T*1.57+Ear*.72))*(Swell[Ear]*.78+Foam[Ear]*.18);
            const double Sample=Engine+Surf+Diesel+(AtIslands ? Song : Chime)*(Ear ? .67 : 1.)+Boat*(Ear ? 1. : .78);
            Stereo.Add(int16(24000.*Envelope*FMath::Clamp(Sample,-1.,1.)));
        }
    }
    PlayRadio(Stereo,Rate);
}
