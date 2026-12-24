#pragma once
#include "CoreMinimal.h"

// These are presentation and input preferences. No simulation or save uses them.
namespace AquilaTune
{
    enum EDial : uint8
    {
#define AQ_DIAL(Id, ...) Id,
#include "AquilaTuneRows.inl"
#undef AQ_DIAL
        Count
    };
    float Get(EDial Id);
    inline double Scale(EDial Id) {return Get(Id)/100.;}
    inline int32 AlarmTicks() {return FMath::RoundToInt(Get(GroundAlarm)*30.f);}
}
