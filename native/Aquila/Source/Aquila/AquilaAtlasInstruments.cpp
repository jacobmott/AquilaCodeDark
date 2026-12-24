#include "AquilaAtlas.h"
#include "AquilaTune.h"
#include "AquilaGameMode.h"
#include "AquilaOrbitStage.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

namespace AquilaNavigation
{
    // Survey equipment stays where it was rigged, even during a fly-through.
    const FVector Mooring(-2800.,0.,0.);
    const FVector Stations[]={
        {1320.,-779.,155.},{1900.,-885.,-172.},{1030.,-265.,-182.},
        {1520.,368.,-224.},{1070.,496.,-37.},{1840.,1057.,283.}};
    const FVector Patrols[]={
        {1330.,-693.,191.},{1840.,-1096.,40.},{1150.,-615.,-102.},
        {1670.,-686.,-282.},{1120.,-315.,-265.}};
    const FLinearColor Ivory(1.f,.52f,.16f), Green(.07f,1.f,.65f);
}

// The scope opens around the inspected star or planet. Its twin tracks tilt
// independently in world space. A tracer bead rides on each track.
void AAquilaAtlas::Armillary(FVector At,double Radius,FLinearColor Hue,double Seed,bool Active)
{
    const double T=Seed+Time*(Active ? 1.40 : .48);
    for (int32 I=0;I<2;++I)
    {
        const double Side=I==0 ? 1. : -1.;
        const FQuat Orbit=FRotator(19.*Side+11.*FMath::Cos(T*.51),Side*50.+17.*FMath::Sin(T*.74),T*33.*Side).Quaternion();
        const double R=Radius*(I ? 1.12 : .89);
        const float Alpha=I ? .68f : 1.14f;
        Mask(Ring,At,2.45*R,2.45*R,{Hue.R,Hue.G,Hue.B,Alpha},0.,2);
        Plates[PlateCount-1]->SetRelativeRotation(Orbit*FRotator(0.,180.,0.).Quaternion());
        const FVector P=Orbit.RotateVector(FVector(0.,FMath::Cos(T*Side),FMath::Sin(T*Side)));
        Gem(At+P*R,R*.075,Hue,Active ? 6.f : 3.f);
    }
}

void AAquilaAtlas::Beacon(int32 Key,FVector At,double Radius,const FString& Name,const FString& Hint,int32 Symbol,bool On)
{
    using namespace AquilaOrbitArt;
    const double Depth=(At-Eye).Dot(Look.Vector());
    if (Depth<Radius*1.7 || Depth>Radius*313.) return;
    // Face the instrument's home berth, never the moving spectator.
    const FQuat Front=(AquilaNavigation::Mooring-At).ToOrientationQuat();
    const FString Tip=Name.IsEmpty() ? Hint : Hint.IsEmpty() ? Name : Name+TEXT("\n")+Hint;
    if (Key==Reset && Flash>.16f)
    {
        Nodes.Add({Key,At,Radius,Radius,Tip});
        return;
    }
    Instrument(Key,At,Radius,Symbol,Tip,On,Front);
    const bool Lens=Key>=Trait && Key<Trait+6;
    if (!Lens && Key!=JumpBack && Key!=Jump) return;

    // Graduated metal cowl. One through three energized segments encode the
    // minimum. On a patrol lens the number of teeth is its danger class.
    const int32 Index=Key-Trait;
    const bool Minimum=Lens && Plane==Universe;
    const int32 Count=Minimum ? 3 : Lens ? Index+1 : 2;
    const int32 Lit=Minimum ? (Filters[Index] ? (Filters[Index]-30)/20 : 0) : Count;
    const int32 Ink=Minimum ? Mint : !Lens ? Pearl : Index<2 ? Blue : Index<3 ? Amber : Scarlet;
    for (int32 I=0;I<Count;++I)
    {
        const double Angle=(I-(Count-1)*.5)*.38;
        const FQuat Turn=Front*FQuat(FVector::ForwardVector,Angle);
        const FVector U=Turn.GetUpVector(), F=Turn.GetForwardVector();
        Metal(Steel,At+Radius*(U*.975-F*.06),FVector(.38,.32,.34)*Radius,Turn);
        Metal(I<Lit ? Ink : Slate,At+Radius*(U*1.046+F*.148),FVector(.054,.217,.115)*Radius,Turn);
    }
}

void AAquilaAtlas::Compass()
{
    using namespace AquilaNavigation;
    namespace D=AquilaDockArt;
    const bool Fault=Mode->bCargoFault || (bCampaign && bPortFault);
    Beacon(Menu,Mooring+FVector(1600,-928,480),56.,TEXT("Ship menu"),
        Fault ? TEXT("Save unavailable. Return to the menu and reopen.") : TEXT("Return to your ship"),D::Return,Fault);
    if (Plane==Galaxy)
        Beacon(Bread,Mooring+FVector(1200,-502,399),39.,TEXT("Universe"),TEXT("Return to galaxy search"),D::Spiral);
    Beacon(Home,Mooring+FVector(1780,1044,521),63.,TEXT("Recenter with Home or middle click"),
        TEXT("Fly with WASD. Right drag to look. Wheel to dive."),D::Orrery);
    const FVector Pier=Mooring+FVector(1190,474,382);
    if (bCampaign)
    {
        const int32 G=Plane==Universe ? FMath::Max(HomePort,0) : Region;
        const bool Known=Yard.Bases.Contains(G);
        Beacon(LocalBase,Pier,43.,Known ? AquilaAtlas::Region(G)+TEXT(" base") : TEXT("Starter route"),
               Known ? TEXT("Revisit your dock") : TEXT("Preview a low danger trip"),D::Tower,true);
        if (const auto* W=Yard.FirstWreck(Plane==Universe ? INDEX_NONE : Region))
        {
            const auto Site=AquilaAtlas::Describe(W->Galaxy,W->System,W->Planet);
            const FVector Signal=Mooring+FVector(1490,282,461);
            Beacon(WreckSignal,Signal,66.,W->Label(),
                FString::Printf(TEXT("%s  /  %s  /  Danger %d\nPlan recovery  [R]\nSend tug in orbit  [R]"),
                    *AquilaAtlas::Region(W->Galaxy),*Site.Name,Site.Danger),D::Tug,true);
            Armillary(Signal,92.,Ivory,.72,true);
        }
    }
    else if (Current!=INDEX_NONE)
        Beacon(Resume,Pier,43.,TEXT("Last orbit"),TEXT("Revisit salvage site"),D::Tug,true);
}

void AAquilaAtlas::FiltersAndSectors()
{
    using namespace AquilaNavigation;
    namespace D=AquilaDockArt;
    if (Plane==Universe)
    {
        static const int32 Models[]={D::Fighter,D::Beacon,D::Pod,D::Magazine,D::Hull0,D::Shield};
        static const TCHAR* Names[]={TEXT("Speed"),TEXT("Blast radius"),TEXT("Hit density"),TEXT("Kinetic"),TEXT("Explosive"),TEXT("Shields")};
        static const TCHAR* Tips[]={TEXT("Patrol speed"),TEXT("Blast spread"),TEXT("Damage at impact"),
            TEXT("Kinetic fire"),TEXT("Explosive damage"),TEXT("Shield resilience")};
        for (int32 I=0;I<6;++I)
        {
            const FString Minimum=Filters[I] ? FString::Printf(TEXT("%d+"),Filters[I]) : TEXT("off");
            const FString Description=FString::Printf(TEXT("%s. Cycle 50, 70, 90 or off."),Tips[I]);
            const FVector A=Mooring+Stations[I];
            const double R=Stations[I].X*.046;
            Beacon(Trait+I,A,R,FString(Names[I])+TEXT("  ")+Minimum,Description,Models[I],Filters[I]>0);
        }
    }
    else
    {
        static const TCHAR* Titles[]={TEXT("1  Low"),TEXT("2  Guarded"),TEXT("3  Hostile"),TEXT("4  Severe"),TEXT("5  Extreme")};
        static const int32 Classes[]={D::Fighter,D::Hull0,D::Hull0+1,D::Hull0+2,D::Hull0+3};
        for (int32 I=0;I<5;++I)
            Beacon(Trait+I,Mooring+Patrols[I],Patrols[I].X*.039,Titles[I],TrafficHint(I+1),Classes[I],Risk==I+1);
        const FVector Hub=Mooring+FVector(1800,868,12);
        const FString Page=FString::Printf(TEXT("%s   Sector %04d"),*AquilaAtlas::Region(Region),Sector+1);
        Beacon(Previous,Hub+FVector(-95,-139,63),57.,Page,TEXT("Previous sector"),D::Gate);
        Beacon(Next,Hub+FVector(75,135,30),63.,Page,TEXT("Next sector"),D::Gate);
        Beacon(JumpBack,Hub+FVector(-130,-140,-131),56.,Page,TEXT("Back 32 sectors"),D::Gate);
        Beacon(Jump,Hub+FVector(-45,99,-162),59.,Page,TEXT("Advance 32 sectors"),D::Gate);
    }
    Beacon(Reset,Mooring+FVector(945,-529,-272),35.,TEXT("Clear filters"),TEXT("Reset this search"),D::Beacon,Searching());
    auto* Sparks=Swarms[8].Get();
    if (Sparks->GetInstanceCount()) Sparks->ClearInstances();
    if (Flash>0.f)
    {
        if (Flash>.38f) Mask(Nova,BurstOrigin,760,760,{1.f,.42f,.08f,Flash},Time*50.,8);
        for (int32 J=0;J<65;++J)
        {
            const double A=J*2.399, R=(1.-Flash)*(57.+J*4.);
            Stamp(8,BurstOrigin+FVector((J-33)*R*.014,R*FMath::Cos(A),R*FMath::Sin(A)),Flash*(1.+.046*J));
        }
    }
}

void AAquilaAtlas::DrawResults(FString Hint)
{
    using namespace AquilaNavigation;
    namespace D=AquilaDockArt;
    namespace M=AquilaOrbitArt;
    const bool Wide=Plane==Universe;
    const bool bLocated=Results.IsValidIndex(ResultIndex);
    const int32 Key=bLocated ? Results[ResultIndex] : INDEX_NONE;
    const int32 Inspect=PinIndex!=INDEX_NONE && Marks.IsValidIndex(PinKey-Point) ? PinKey :
        Marks.IsValidIndex(Focus-Point) ? Focus : Key;
    const bool Fault=Mode->bCargoFault || (bCampaign && bPortFault);
    if (Fault) Hint=TEXT("Save unavailable. Return to menu.");
    const FString Count=FString::Printf(TEXT("%d %s"),Results.Num(),Searching() ? TEXT("matches") :
        Wide ? TEXT("galaxies") : TEXT("stars"));
    auto Readout=[&](int32 ID)
    {
        const auto Dossier=AquilaAtlas::Describe(Wide ? ID : Region);
        const FString Class=Dossier.Hull+TEXT(" / ")+Dossier.Weapon+TEXT(" / ")+Dossier.Resource;
        if (Wide)
        {
            const auto& V=Dossier.Traits;
            FString Summary=FString::Printf(TEXT("%s / %s\nSpeed %d  Radius %d  Density %d\nKinetic %d  Blast %d  Shield %d"),
                *AquilaAtlas::Region(ID),*Class,V[0],V[1],V[2],V[3],V[4],V[5]);
            if (bCampaign)
                if (const auto* Base=Yard.Bases.Find(ID)) Summary+=TEXT("\n")+Base->FleetBrief();
            return Summary;
        }
        const int32 SystemId=Sector*AquilaAtlas::Stars+ID;
        const int32 Danger=AquilaAtlas::Risk(Region,SystemId);
        return FString::Printf(TEXT("%s / Danger %d\n%s\n%s"),*AquilaAtlas::StarName(Region,SystemId),Danger,*TrafficHint(Danger),*Class);
    };
    if (Marks.IsValidIndex(Inspect-Point))
    {
        const auto& Mark=Marks[Inspect-Point];
        const FVector Ray=Mark.Center-Eye;
        const double Range=Ray.Size();
        if (Ray.Dot(Look.Vector())>Range*.55 && Range>200.)
        {
            const bool Hover=Inspect==Focus;
            const double Span=FVector::Distance(Mooring,Mark.Center);
            const double Radius=FMath::Clamp(Mark.Radius*.74,Span*.019,Span*.076);
            Armillary(Mark.Center,Radius,Hover ? Green : Ivory,2.,Hover);
            // A small optical pickup spans the lower part of the scanner.
            // Keep the socket inside the existing star pick so the cursor
            // can travel to it without dropping the inspected destination.
            const FQuat Front=(Mooring-Mark.Center).ToOrientationQuat();
            const FVector Up=Front.GetUpVector(), Fwd=Front.GetForwardVector();
            const double Width=Span*.019;
            const double Drop=FMath::Min(Radius*.77,FMath::Max(Mark.Radius*.55,Span*.006));
            const FVector Pin=Mark.Center+Fwd*Radius*.79-Up*Drop;
            Metal(M::Steel,Pin-Up*((Radius-Drop)*.5),{Width*.29,Width*.33,Radius-Drop},Front);
            Metal(M::Slate,Pin,{Width*.32,Width*1.11,Width*1.09},Front);
            Etch(Inspect,Pin+Fwd*Width*.16,Front,Width,Readout(Inspect-Point));
        }
    }
    const FVector Station=Mooring+FVector(1320,0,-366);
    if (Fault || Results.IsEmpty())
    {
        if (!Fault) Hint=TEXT("No matches. Lower a minimum or clear filters.");
        Beacon(INDEX_NONE,Station,58.,Count,Hint,D::Dish,true);
        return;
    }
    Beacon(Earlier,Station+FVector(-64,-154,20),43.,Count,TEXT("Previous match / Left arrow"),D::Gate);
    Beacon(Later,Station+FVector(60,171,-12),47.,Count,TEXT("Next match / Right arrow"),D::Gate);
    if (bLocated)
    {
        const FString Name=Wide ? AquilaAtlas::Region(Key-Point) : AquilaAtlas::StarName(Region,Sector*AquilaAtlas::Stars+Key-Point);
        const FString Index=FString::Printf(TEXT("%d of %d / %s"),ResultIndex+1,Results.Num(),*Name);
        Beacon(WarpTo,Station,54.,Index,TEXT("Warp to destination / Enter"),D::Gate,true);
        Beacon(Locate,Station+FVector(110,0,121),45.,TEXT("Aim"),Readout(Key-Point),D::Dish,Focus==Locate);
    }
    else Beacon(INDEX_NONE,Station,45.,Count,TEXT("Browse destinations with left and right arrows"),D::Dish);
}

void AAquilaAtlas::ChartFlight(float Seconds)
{
    if (!ChartReady() || Approach<=0.f || Warp>0.f) return;
    Approach=FMath::Max(0.f,Approach-Seconds/((Plane==Universe ? 2.95f : 1.8f)*float(AquilaTune::Scale(AquilaTune::PortApproach))));
    const double Ease=FMath::SmoothStep(0.,1.,double(Approach));
    const double Sign=Plane==Universe ? 1. : -1.;
    Eye=AquilaNavigation::Mooring+FVector(-980.*Ease,-730.*Ease*Sign,268.*Ease);
    Look=(AquilaNavigation::Mooring+FVector(9940.,0,0)-Eye).Rotation();
}

// Travel along the actual line to the star, through a moving cone of bright dust.
void AAquilaAtlas::Dive()
{
    const double Phase=1.-Warp;
    const double Fade=FMath::Sin(Phase*UE_DOUBLE_PI);
    const FQuat Heading=(Destination-Start).Rotation().Quaternion();
    for (int32 I=0;I<53;++I)
    {
        const double A=I*2.399963;
        const double D=1.-FMath::Frac(I*.734+Phase*1.44);
        const double R=215.+(I%5)*44.;
        const FVector At=Eye+Heading.RotateVector(FVector(180.+D*2700.,R*FMath::Cos(A),R*FMath::Sin(A)));
        const FQuat Q=Heading*FRotator(0.,0.,FMath::RadiansToDegrees(A)).Quaternion()*FRotator(0.,90.,0.).Quaternion();
        Mask(Fog,At,340.*Fade+50.,5.5,{.41f,.76f,1.f,float(.85*Fade)},0.,2);
        Plates[PlateCount-1]->SetRelativeRotation(Q);
    }
    if (Warp<.21f) Mask(Nova,Destination,3200.,3200.,{.66f,.85f,1.f,1.f-Warp*4.7f},Time*12.,6);
}
