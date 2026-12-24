#include "AquilaAtlas.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"
#include "AquilaTune.h"
#include "AquilaShipwright.h"
#include "GameFramework/PlayerController.h"

namespace AquilaDockFlight
{
    // The yard is drawn in metres at Atlas scale. These points never move with the spectator.
    struct Camera { FVector Position,Subject; };
    const Camera Spots[]={
        {{-1820.,-424.,654.},{-82.,0.,51.}},       // Arrival
        {{-1970.,46.,767.},{-288.,0.,102.}},       // Central launch ring
        {{-1230.,-97.,728.},{-96.,0.,290.}},       // Cutter and its stores
        {{-1200.,-563.,283.},{-694.,-407.,64.}},  // Port mill
        {{-1325.,608.,334.},{-722.,412.,74.}},    // Starboard dispatch
        {{0.,0.,0.},{1.,0.,0.}},                 // Builder uses the fixed observation deck below
        {{-924.,1234.,649.},{-33.,654.,190.}},    // Starboard observatory
        {{-877.,-109.,14.15},{-777.,-103.76,22.91}}, // Service balcony
        {{-360.,-225.,329.},{0.,0.,215.}},       // Inspection gantry
        {{752.,0.,539.7},{776.,0.,533.4}}       // Walker staging deck
    };
}

void AAquilaAtlas::VisitDeck(int32 ViewIndex,bool Cut)
{
    static_assert(UE_ARRAY_COUNT(AquilaDockFlight::Spots)==ViewCount);
    if (ViewIndex<0 || ViewIndex>=ViewCount) return;
    if (ViewIndex==Muster && !AquilaAtlas::Describe(Region,Star,Planet).HasColony()) return;
    ResetInspection();
    HullPass=-1.;
    if (!Yard.Bases.Contains(Region) && ViewIndex!=Navigation) ViewIndex=ApproachView;
    // The pedestrian camera is inside the truss. Cut through the airlock
    // instead of interpolating through equipment and crew.
    Cut=Cut || AquilaInspection::ReducedMotion() || ViewIndex==Pier || Deck==Pier || ViewIndex==Muster || Deck==Muster;
    if (ViewIndex==Muster)
        for (int32 I=0;I<2;++I) WingPreview[I]=Draft.Roles[I]==EAquilaWalkerOrder::Flight ? 1. : 0.;
    Deck=ViewIndex;
    DeskLean=0.;
    QuotedTier=INDEX_NONE;
    if (Deck==Construction)
    {
        const auto& Base=Yard.Bases.FindChecked(Region);
        DisplayTier=Base.OrderTier!=INDEX_NONE ? Base.OrderTier : Base.Fit.Tier;
        QuotedTier=Base.OrderTier;
        SpeakingUntil=Time+2.6;
    }
    ApproachEye=Eye;
    ApproachAim=Look.Quaternion();
    Focus=INDEX_NONE;
    SurveyRay=FVector::ZeroVector;
    OpenTime=Notice=0.f;
    Course=1.f;
    bAutoFrame=true;
    if (Cut) { FlyDock(3.f); OpenTime=1.f; }
}

void AAquilaAtlas::FlyDock(float Seconds)
{
    if (Deck==Muster)
        for (int32 I=0;I<2;++I)
            WingPreview[I]=FMath::Clamp(WingPreview[I]+Seconds*(Draft.Roles[I]==EAquilaWalkerOrder::Flight ? 1.2 : -1.2),0.,1.);
    Discharge=FMath::Max(0.f,Discharge-Seconds*.71f);
    Notice=FMath::Max(0.f,Notice-Seconds);
    if (Course>0.f)
    {
        // Keep the current progress when changing speed in flight.
        const float Duration=AquilaTune::Get(AquilaTune::MoveDockFlight)/1000.f;
        Course=FMath::Max(0.f,Course-Seconds/Duration);
        auto Spot=AquilaDockFlight::Spots[Deck];
        if (Deck==Construction) Spot={FoundryEye(),FoundryAim()};
        if (Deck==Gantry)
        {
            // Keep the complete hull in view, including the 1,280 m carrier.
            const int32 Tier=Yard.Bases.FindChecked(Region).Fit.Tier;
            const double Range=FMath::Max(1.,AquilaDockArt::HullLength(Tier)/319.);
            const auto Side=Tier==3 ? FVector(-276.,321.,98.) : FVector(-360.,-225.,49.);
            Spot.Position=AquilaDockArt::Anchor(Tier)+Side*Range;
            Spot.Subject=AquilaDockArt::Anchor(Tier)-FVector(0.,0.,65.*Range);
        }
        const double U=FMath::SmoothStep(0.,1.,1.-Course);
        // Lift clear of the cranes on long crossings. Right-drag or fly to take over.
        Eye=FMath::Lerp(ApproachEye,Spot.Position,U);
        const double Rise=FMath::Clamp((ApproachEye-Spot.Position).Size()*.17,0.,680.);
        Eye.Z+=Rise*4.*U*(1.-U);
        const FQuat End=(Spot.Subject-Eye).ToOrientationQuat();
        Look=FQuat::Slerp(ApproachAim,End,FMath::SmoothStep(0.,.82,U)).Rotator();
    }
    InspectHull(Seconds);
    if (Deck==Construction && HullPass<0. && bAutoFrame && Course<=0.f)
    {
        // Move closer to read the slip as Pax sends it across the deck.
        const double Target=QuotedTier==INDEX_NONE ? 0. : 1.;
        DeskLean=AquilaInspection::ReducedMotion() ? Target :
            FMath::FInterpConstantTo(DeskLean,Target,double(Seconds),2.4);
        const double ApproachDesk=FMath::SmoothStep(0.,1.,DeskLean);
        Eye=FoundryEye()+YardHeading().RotateVector(FVector(GalleryStep+1.06,-.36,-.61)*ApproachDesk);
        Look=FoundryView().Rotator();
        Look.Yaw-=3.*ApproachDesk;
    }
    if (Course<.29f) OpenTime=FMath::Min(1.f,OpenTime+Seconds*1.85f);
}

bool AAquilaAtlas::DockInput(APlayerController& PC)
{
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    static_assert(UE_ARRAY_COUNT(Keys)==Muster);
    for (int32 I=0; I<Muster; ++I)
        if (PC.WasInputKeyJustPressed(Keys[I])) { VisitDeck(I,HullPass>=0.); return true; }
    if (Deck==Construction && Course<=0.f && !bPortFault)
    {
        if (PC.WasInputKeyJustPressed(EKeys::F))
        {
            if (HullPass>=0.)
            {
                HullPass=1.;
                InspectHull(0.f);
            }
            else Choose(Catalog+DisplayTier);
            return true;
        }
        const int32 Step=int32(PC.WasInputKeyJustPressed(EKeys::Right))-int32(PC.WasInputKeyJustPressed(EKeys::Left));
        if (Step) { Choose(Catalog+(DisplayTier+Step+5)%5); return true; }
        if (PC.WasInputKeyJustPressed(EKeys::H)) { Choose(Consult); return true; }
        if (PC.WasInputKeyJustPressed(EKeys::Enter))
        {
            if (HullPass>=0.) { Choose(Consult); return true; }
            const auto* Base=Yard.Bases.Find(Region);
            if (Base && Base->OrderTier!=INDEX_NONE) Choose(QuotedTier==Base->OrderTier ? Handover : Consult);
            else Choose(QuotedTier==DisplayTier ? PlaceOrder : Consult);
            return true;
        }
    }
    if (PC.WasInputKeyJustPressed(EKeys::G) && Yard.Bases.Contains(Region))
    {
        if (!DismissInspection()) VisitDeck(Deck==Muster ? Outfitting : Muster);
        return true;
    }
    if (Deck==Muster)
    {
        for (int32 I=0;I<2;++I)
            if (PC.WasInputKeyJustPressed(I ? EKeys::Right : EKeys::Left))
            {
                if (!DismissInspection()) Choose(RoleSwitch+I*4+(int32(Draft.Roles[I])+1)%4);
                return true;
            }
    }
    if (PC.WasInputKeyJustPressed(EKeys::Tab))
    {
        const bool PreviousCamera=PC.IsInputKeyDown(EKeys::LeftShift) || PC.IsInputKeyDown(EKeys::RightShift);
        const int32 Count=AquilaAtlas::Describe(Region,Star,Planet).HasColony() ? ViewCount : Muster;
        VisitDeck(Yard.Bases.Contains(Region) ? (Deck+(PreviousCamera ? Count-1 : 1))%Count :
            Deck==ApproachView ? Navigation : ApproachView);
        return true;
    }
    if (PC.WasInputKeyJustPressed(EKeys::MiddleMouseButton)) { VisitDeck(ApproachView); return true; }
    return false;
}
