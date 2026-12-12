#pragma once
#include "AquilaPropulsion.h"

enum class EAquilaShipFeeling : uint8 { Steady, Hurt, Critical, Ahead, Safe, Silent, Dying };
enum class EAquilaShipQuestion : uint8 { Feeling, Maneuver, Reassure };

// Encounter-local memory. Views, the intercom and the hologram all consult the same ship.
struct FAquilaShipMind
{
    EAquilaShipFeeling Feeling=EAquilaShipFeeling::Steady;
    TOptional<FAquilaHelmDecision> LastManeuver;
    FString LastLine;
    uint32 LineNumber=0;
    bool bReassured=false;
    void Observe(const FAquilaCampaign& Campaign,bool bGlacier,double Seconds);
    void Answer(const FAquilaCampaign& Campaign,bool bGlacier,EAquilaShipQuestion Question);
    const TCHAR* MoodName(bool bGlacier) const;
private:
    uint32 Encounter=MAX_uint32;
    uint32 Announced=0;
    double QuietFor=0.;
    void Say(FString Line);
    const TCHAR* FeelingLine(bool bGlacier) const;
};
