#include "AquilaAtlas.h"
#include "AquilaWood.h"
#include "AquilaGameMode.h"
#include "AquilaOrbitStage.h"

// Results hold mark keys, never pointers into the rebuilt chart.
bool AAquilaAtlas::Searching() const
{
    if (Plane==Galaxy) return Risk>0;
    if (Plane==Universe) for (int32 Limit : Filters) if (Limit) return true;
    return false;
}

void AAquilaAtlas::Rank()
{
    const bool Filtered=Searching();
    for (const auto& M : Marks)
        if (!Filtered || M.Strength>=75) Results.Add(M.Key);
    if (Results.IsEmpty()) return;

    // The strongest match comes first. Prefer the home sightline on equal scores.
    Results.Sort([this](int32 A,int32 B)
    {
        const auto& L=Marks[A-Point];
        const auto& R=Marks[B-Point];
        if (L.Strength!=R.Strength) return L.Strength>R.Strength;
        const auto Offset=[](FVector P)
        {
            return (P.Y*P.Y+P.Z*P.Z)/FMath::Square(P.X+2800.);
        };
        const double X=Offset(L.Center), Y=Offset(R.Center);
        return X!=Y ? X<Y : A<B;
    });
    ResultIndex=Results.IndexOfByKey(Selection[Plane]);
    if (ResultIndex==INDEX_NONE && Filtered) ResultIndex=0;
    if (Results.IsValidIndex(ResultIndex)) Selection[Plane]=Results[ResultIndex];
}

void AAquilaAtlas::StepResult(int32 Direction)
{
    if (Plane==System)
    {
        const int32 N=AquilaAtlas::Planets;
        Planet=((Planet<0 && Direction<0 ? 0 : Planet)+Direction+N)%N;
        return;
    }
    if (Plane>Galaxy || Results.IsEmpty()) return;
    const int32 Count=Results.Num();
    if (ResultIndex<0) ResultIndex=Direction<0 ? Count-1 : 0;
    else ResultIndex=(ResultIndex+Count+Direction)%Count;
    const int32 Key=Selection[Plane]=Results[ResultIndex];
    FVector Delta=Marks[Key-Point].Center-Eye;
    if (Delta.SizeSquared()<FMath::Square(240.))
    {
        Frame();
        Delta=Marks[Key-Point].Center-Eye;
    }
    Approach=0.f;
    ScanFrom=Look;
    ScanTo=Delta.Rotation();
    TurningTime=1.f;
}

// Selection rings orbit the globe itself. A new camera shows a new side.
void AAquilaAtlas::GuideMark(int32 Key,bool Hover)
{
    if (!Marks.IsValidIndex(Key-Point)) return;
    const auto& M=Marks[Key-Point];
    Armillary(M.Center,M.Radius*1.42,Hover ? FLinearColor(.12f,1.f,.78f) : FLinearColor(1.f,.58f,.09f),.31*Key,Hover);
}

FString AAquilaAtlas::TrafficHint(int32 Danger) const
{
    static const TCHAR* Patrols[]={TEXT("Scout fighter"),TEXT("Lone carrier"),TEXT("Carrier and escort"),
        TEXT("Carrier pair and escort"),TEXT("Three carriers and escort")};
    if (!bCampaign) return Patrols[Danger-1];
    auto Ships=[Danger](int32 Wave)
    {
        int32 Counts[4];
        FAquilaOrbitBattle::WaveCounts(Danger,Wave,Counts);
        return Counts[0]+Counts[1]+Counts[2]+Counts[3];
    };
    return FString::Printf(TEXT("Wave 1    /    %d ships         Wave 2    /    %d ships"),Ships(1),Ships(2));
}

// A sample rack curves along the near edge of the orrery. One luminous
// crystal in a tube represents one ore unit on each mining trip.
void AAquilaAtlas::DrawSurvey()
{
    namespace D=AquilaDockArt;
    namespace M=AquilaOrbitArt;
    const FVector Origin(-2800.,0.,0.);
    const bool Fault=Mode->bCargoFault || (bCampaign && bPortFault);
    Beacon(Menu,Origin+FVector(1600,-928,480),56.,TEXT("Ship menu"),
        Fault ? TEXT("Save unavailable. Return and reopen.") : TEXT("Visit the Treasure Room to open cargo"),D::Return,Fault);
    Beacon(Bread,Origin+FVector(1200,-502,399),39.,TEXT("Universe"),TEXT("Return to galaxy search"),D::Spiral);
    Beacon(Bread+Galaxy,Origin+FVector(1470,-361,465),52.,AquilaAtlas::Region(Region),TEXT("Return to this sector"),D::Orrery);
    Beacon(Home,Origin+FVector(1780,1044,521),63.,TEXT("Recenter / Home"),TEXT("Right drag to look. Wheel to zoom."),D::Dish);
    if (!bCampaign && Current!=INDEX_NONE)
        Beacon(Resume,Origin+FVector(1190,474,382),43.,TEXT("Last orbit"),TEXT("Revisit salvage site"),D::Tug,true);

    for (int32 I=0;I<AquilaAtlas::Planets;++I)
    {
        const auto Body=AquilaAtlas::Describe(Region,Star,I);
        const bool Chosen=Planet==I;
        const bool Hover=Focus==Survey+I || Focus==Point+I;
        const FString Title=Body.Name+TEXT(" / ")+Body.Terrain+
            (bCampaign && Body.HasColony() ? TEXT("\n")+Yard.MineBrief(Body) : FString());
        const FString Yield=FString::Printf(TEXT("%d ore per trip / %s"),Body.OrePerTrip,*Body.Resource);
        const auto* W=bCampaign ? Yard.WreckAt(Body) : nullptr;
        const FString Tip=Title+TEXT("\n")+Yield+
            (bCampaign && Body.HasColony() ? TEXT("\n")+AquilaWood::Survey(Body) : FString())+TEXT("\nSelect to inspect")+
            (W ? TEXT("\n")+W->Label() : FString());
        const auto& Globe=Marks[I];
        // Each sphere has a survey fitting embedded at a fixed latitude.
        const FQuat Plate=(Origin-Globe.Center).ToOrientationQuat()*FRotator(-30.,0.,0.).Quaternion();
        const FVector Normal=Plate.GetForwardVector();
        Metal(M::Dark,Globe.Center+Normal*(Globe.Radius*.943),Globe.Radius*FVector(.13,.57,.57),Plate);
        Etch(Point+I,Globe.Center+Normal*(Globe.Radius*1.008),Plate,Globe.Radius*.53,Tip);
        const double Angle=(I-2.5)*.144-.09;
        const FVector A=Origin+FVector(1400.*FMath::Cos(Angle),1400.*FMath::Sin(Angle),-390.);
        const FQuat Front=(Origin-A).ToOrientationQuat();
        const FVector Up=Front.GetUpVector(),Side=Front.GetRightVector();
        Instrument(Survey+I,A,56.,D::Planetary,Tip,Chosen || Hover,Front);
        if (W) Armillary(A,67.,FLinearColor(1.f,.52f,.16f),.72,true);
        // Samples share the planet's mineral colour. Clamp both ends into the socket.
        Metal(M::Steel,A+Side*58.,{14.,31.,19.},Front);
        Metal(M::Dark,A+Side*72.,{26.,29.,107.},Front);
        for (int32 Q=0;Q<5;++Q)
        {
            const FVector P=A+Side*72.+Up*((Q-2)*19.)+Front.GetForwardVector()*13.;
            if (Q<Body.OrePerTrip) Gem(P,8.,Body.Surface,Chosen ? 3.8f : 2.f);
            Metal(M::Alloy,P-Up*9.,{12.,30.,3.},Front);
        }
        if (Chosen || Hover) GuideMark(Point+I,Hover);
    }
    Beacon(Earlier,Origin+FVector(1240,-765,-343),42.,TEXT("Previous planet"),TEXT("Left arrow"),D::Gate);
    Beacon(Later,Origin+FVector(1280,575,-365),44.,TEXT("Next planet"),TEXT("Right arrow"),D::Gate);
    Details();
}

void AAquilaAtlas::Details()
{
    namespace D=AquilaDockArt;
    namespace M=AquilaOrbitArt;
    const FVector Origin(-2800.,0.,0.);
    const bool Chosen=Planet>=0;
    const auto Body=AquilaAtlas::Describe(Region,Star,Chosen ? Planet : 0);
    const FString SystemSummary=FString::Printf(TEXT("%s / Danger %d"),*AquilaAtlas::StarName(Region,Star),Body.Danger);
    const auto& Hull=Body.Hull;
    static const TCHAR* Effects[]={TEXT("Closes faster. Rapid fire."),TEXT("Damages nearby targets."),TEXT("Concentrates damage."),
        TEXT("Pierces shields."),TEXT("Breaks heavy hulls. Splash damage."),TEXT("Recharges shields in combat.")};
    const FString Design=Hull+TEXT(" / ")+Body.Weapon+TEXT("\n")+Effects[Body.Tech];
    Beacon(INDEX_NONE,Origin+FVector(1660,786,280),80.,SystemSummary,Design,D::Hull0+2);
    if (bCampaign)
    {
        for (int32 Wave=1;Wave<=2;++Wave)
        {
            int32 Counts[4];
            FAquilaOrbitBattle::WaveCounts(Body.Danger,Wave,Counts);
            const FString Intel=FString::Printf(TEXT("%d scouts / %d gunships\n%d corvettes / %d frigates"),Counts[0],Counts[1],Counts[2],Counts[3]);
            const FVector A=Origin+(Wave==1 ? FVector(1240,538,19) : FVector(1490,860,-34));
            const FQuat Front=(Origin-A).ToOrientationQuat();
            const double R=Wave==1 ? 53. : 64.;
            Instrument(INDEX_NONE,A,R,D::Fighter,FString::Printf(TEXT("Wave %d\n%s"),Wave,*Intel),false,Front);
            for (int32 I=0;I<Wave;++I)
                Metal(M::Amber,A+Front.GetUpVector()*(R*.92)+Front.GetRightVector()*(R*(I-.5*(Wave-1))*.41),
                      R*FVector(.29,.24,.24),Front);
        }
    }
    else Beacon(INDEX_NONE,Origin+FVector(1220,609,21),60.,TEXT("Local patrol"),TrafficHint(Body.Danger),D::Fighter);
    const int32 Crates=bCampaign ? FAquilaOrbitBattle::MiningCrates(Body.Danger) : 1;
    const FString Yield=Chosen ? FString::Printf(TEXT("%s / %d ore\n%s"),*Body.Resource,Body.OrePerTrip,
        Crates==1 ? TEXT("1 crate") : Crates==2 ? TEXT("Up to 2 crates") : TEXT("Up to 3 crates")) : TEXT("Select a planet to check yields");
    Beacon(INDEX_NONE,Origin+FVector(1160,584,-153),53.,Yield,bCampaign ? TEXT("First delivery after 30 seconds") :
        TEXT("Return shuttle exposed to fire"),D::Crate,Chosen);
    if (Chosen)
    {
        FString Route=bCampaign ? TEXT("Plan expedition at the local base") : TEXT("Explore orbit with carrier, escort and shuttle");
        if (bCampaign)
        {
            if (const auto* Base=Yard.Bases.Find(Region)) Route=Base->FleetBrief();
            else Route=TEXT("Found a base / Start with a cutter");
            if (Body.HasColony()) Route+=TEXT("\n")+AquilaWood::Survey(Body);
        }
        Beacon(Explore,Origin+FVector(1300,705,-339),84.,Body.Name,Route,D::Gate,true);
    }
}
