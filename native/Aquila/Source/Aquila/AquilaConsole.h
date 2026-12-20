#pragma once
#include "AquilaOrbitStage.h"

class AAquilaAtlas;
class AAquilaFlightPawn;
namespace AquilaConsoleArt
{
    enum ETool { Play=100,Pause,Fast,Camera,Chip,Plates,Gun,Missile,Power,ReturnStock,Left,Right,Eye,Film,
        Repeat,Swap,Plus,Stop,Beam,Repair,Arrow,Anchor };
}

// One pass builds the physical controls. A separate pass evaluates only the
// selected command against live state, without storing callbacks across saves.
struct FAquilaConsole
{
    AAquilaFlightPawn& Pilot;
    AAquilaAtlas& Deck;
    int32 Press;
    bool Key(int32 Id,int X,int Y,int32 Kind,FString Hint,bool On=false,double Fill=-1.);
    bool Part(int32 Id,FVector2D UV,double Radius,int32 Kind,FString Hint,bool On=false);
    void Frame();
    FVector Point(FVector2D UV,double Depth) const;
    FVector2D Site(FVector World) const;
    double Aspect=16./9., Width=.64;
};
