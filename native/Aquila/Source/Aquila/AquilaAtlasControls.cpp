#include "AquilaAtlas.h"
#include "AquilaGameMode.h"
#include "AquilaOrbitStage.h"
#include "Components/TextRenderComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

FString AAquilaAtlas::DescribeMark(int32 Key) const
{
    const int32 Index=Key-Point;
    if (!Marks.IsValidIndex(Index)) return {};
    if (Plane==Universe)
    {
        const auto D=AquilaAtlas::Describe(Index);
        return FString::Printf(TEXT("%s    /    %s class    /    %s    /    %s"),*AquilaAtlas::Region(Index),*D.Hull,*D.Weapon,*D.Resource);
    }
    if (Plane==Galaxy)
    {
        const int32 ID=Sector*AquilaAtlas::Stars+Index;
        const int32 D=AquilaAtlas::Risk(Region,ID);
        return FString::Printf(TEXT("%s     /     Danger %d"),*AquilaAtlas::StarName(Region,ID),D);
    }
    return AquilaAtlas::Describe(Region,Star,Index).Name+TEXT("    /    Select planet for orbital survey");
}

void AAquilaAtlas::Draw()
{
    if (bDirty) Rebuild();
    Nodes.Reset();
    PrepareTools();
    PlateCount=StaticPlates;
    BeadCount=StaticBeads;
    TextCount=0;
    if (Warp>0.f && Plane<=Galaxy) Dive();
    else if (Warp>0.f)
    {
        const float Burn=FMath::Square(1.f-Warp);
        Mask(Nova,Aim(800,450),540,540,{.62f,.88f,1.f,Burn},Time*12.,6);
        for (int32 J=0;J<38;++J)
        {
            const double A=2.399*J, R=200.+580.*FMath::Frac(Time*2.+J*.17);
            Mask(Fog,Aim(800.+R*FMath::Cos(A),450.+R*FMath::Sin(A)),13.+66.*Burn,1.3,
                {.33f,.75f,1.f,.74f},FMath::RadiansToDegrees(A),5);
        }
    }
    else if (Kestrel.Step!=FAquilaKestrelDeck::Closed) DrawKestrel();
    else if (Trial) DrawTrial();
    else if (bGround) DrawLanding();
    else if (Plane==Berth || Plane==Raid)
    {
        if (Plane==Berth) DrawPort(); else DrawRaid();
    }
    else if (Plane<=Galaxy)
    {
        Compass();
        FiltersAndSectors();
        DrawResults(Message);
    }
    else if (Plane==System) DrawSurvey();
    else if (Plane==Orbit) Commands();
    if (Plane<=System && !ChartReady())
        Mask(Ring,Aim(800,450,181.),10.,10.,{.12f,.94f,.91f,.95f},Time*129.,9);
    ShowReading();
    Tools->FinishFrame();
    for (int32 I=PlateCount;I<Plates.Num();++I) Plates[I]->SetVisibility(false);
    for (int32 I=TextCount;I<Words.Num();++I) Words[I]->SetVisibility(false);
    for (int32 I=BeadCount;I<Beads.Num();++I) Beads[I]->SetVisibility(false);
}
