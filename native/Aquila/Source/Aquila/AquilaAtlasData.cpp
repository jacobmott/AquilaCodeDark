#include "AquilaAtlasData.h"
#include "AquilaWood.h"

namespace AquilaAtlas
{
static uint32 Mix(uint32 V)
{
    V ^= V>>16;
    V *= 0x7feb352du;
    V ^= V>>15;
    V *= 0x846ca68bu;
    return V ^ (V>>16);
}

static FString Name(uint32 Seed)
{
    static const TCHAR* Starts[]={TEXT("Ma"),TEXT("Ve"),TEXT("Xa"),TEXT("Cal"),TEXT("Ori"),TEXT("Ke"),TEXT("Sae"),TEXT("Lu"),
        TEXT("Al"),TEXT("Thal"),TEXT("Na"),TEXT("Ae"),TEXT("Ly"),TEXT("Te"),TEXT("Io"),TEXT("Sir")};
    static const TCHAR* Centers[]={TEXT("ni"),TEXT("ru"),TEXT("si"),TEXT("do"),TEXT("va"),TEXT("tha"),TEXT("le"),TEXT("ka"),
        TEXT("ne"),TEXT("to"),TEXT("ma"),TEXT("lo"),TEXT("di"),TEXT("ri"),TEXT("na"),TEXT("vo")};
    static const TCHAR* Ends[]={TEXT("s"),TEXT("n"),TEXT("x"),TEXT("r"),TEXT("a"),TEXT("th"),TEXT("m"),TEXT("is")};
    return FString(Starts[Seed%16])+Centers[(Seed>>4)%16]+Ends[(Seed>>8)%8];
}

FString Region(int32 Galaxy)
{
    // Odd multiplier permutes all 2048 names without collisions.
    return Name(uint32(Galaxy)*873+705);
}

FString StarName(int32 Galaxy,int32 System)
{
    return FString::Printf(TEXT("%s %06X"),*Name(Mix(uint32(Galaxy)*Stars*Sectors+System)),uint32(System));
}

int32 Risk(int32 Galaxy,int32 System)
{
    return 1+int32(Mix((uint32(Galaxy)*Stars*Sectors+System)^0x216C6A42u)%5);
}
}

int32 AquilaWood::Kind(const FAquilaAtlasWorld& World)
{
    if (World.Danger<=1) return 0;
    // Give each site a permanent stand. Scouting cannot consume combat or crate rolls.
    const uint32 Star=uint32(World.Galaxy)*AquilaAtlas::Stars*AquilaAtlas::Sectors+uint32(World.System);
    const uint32 Seed=AquilaAtlas::Mix(Star^0x964592d7u);
    const int32 Roll=int32(AquilaAtlas::Mix(Seed+uint32(World.Planet))%100u);
    return FMath::Min(World.Danger,5)-2+int32(Roll<PrimeChance(World.Danger));
}

namespace AquilaAtlas
{
FAquilaAtlasWorld Describe(int32 Galaxy,int32 System,int32 Planet)
{
    static const TCHAR* Resources[]={TEXT("silk"),TEXT("glass"),TEXT("cores"),TEXT("steel"),TEXT("salt"),TEXT("ice")};
    static const TCHAR* Weapons[]={TEXT("Slip lance"),TEXT("Nova mortar"),TEXT("Pulse drill"),TEXT("Rail cannon"),TEXT("Burst missile"),TEXT("Arc beam")};
    static const TCHAR* Hulls[]={TEXT("Swift"),TEXT("Sunburst"),TEXT("Needle"),TEXT("Hammer"),TEXT("Corsair"),TEXT("Citadel")};
    static const FLinearColor Colors[]={{.09f,.8f,1.f},{1.f,.35f,.08f},{.82f,.22f,1.f},{.25f,.44f,1.f},{1.f,.12f,.21f},{.15f,1.f,.61f}};
    FAquilaAtlasWorld D;
    D.Galaxy=Galaxy;
    D.System=System;
    D.Planet=Planet;
    D.Danger=Risk(Galaxy,System);
    const uint32 Seed=Mix(199u+Galaxy);
    D.Tech=int32(Seed%6);
    for (int32 I=0;I<6;++I) D.Traits[I]=15+int32(Mix(Seed+I+1)%78);
    D.Traits[D.Tech]=93+int32((Seed>>8)%8);
    D.Name=Name(Mix((uint32(Galaxy)*Stars*Sectors+System)*7u+Planet))+FString::Printf(TEXT(" %d"),Planet+1);
    D.Resource=Region(Galaxy)+TEXT(" ")+Resources[D.Tech];
    D.Weapon=Weapons[D.Tech];
    D.Hull=Hulls[D.Tech];
    D.Hue=Colors[D.Tech];
    static const TCHAR* Zones[]={TEXT("Volcanic"),TEXT("Ocean"),TEXT("Temperate"),TEXT("Gas giant"),TEXT("Crystalline"),TEXT("Frozen")};
    static const FLinearColor Surfaces[]={{.92f,.37f,.16f},{.13f,.48f,.86f},{.13f,.75f,.49f},{.87f,.53f,.25f},{.56f,.28f,.88f},{.33f,.72f,.86f}};
    const int32 Zone=(System+Planet)%6;
    D.Terrain=Zones[Zone];
    D.Surface=Surfaces[Zone];
    // Rich crusts cost longer exposure on the return flight.
    D.OrePerTrip=Zone==0 || Zone==4 ? 5 : Zone==3 || Zone==5 ? 4 : 3;
    D.MiningSpeed=380.f-42.f*(D.OrePerTrip-3);
    return D;
}

int32 Match(const FAquilaAtlasWorld& Site,const int32 (&Filters)[6])
{
    int32 Total=0,Count=0,Worst=100;
    for (int32 I=0;I<6;++I)
    {
        if (!Filters[I]) continue;
        const int32 V=Site.Traits[I];
        const int32 Score=V>=Filters[I] ? 75+(V-Filters[I])*25/FMath::Max(1,100-Filters[I]) : V*56/Filters[I];
        Worst=FMath::Min(Worst,Score);
        Total+=Score;
        ++Count;
    }
    if (!Count) return 70;
    // A high mean cannot turn a failed minimum into a gold match.
    const int32 Score=(Worst+Total/Count)/2;
    return Worst<75 ? FMath::Min(Score,64) : Score;
}
}
