#include "AquilaInspection.h"
#include "CoreMinimal.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

bool AquilaInspection::ReducedMotion()
{
    static const bool Reduce=[]()
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("AquilaReducedMotion"))) return true;
#if PLATFORM_WINDOWS
        BOOL Enabled=1;
        if (::SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&Enabled,0)) return Enabled==0;
#endif
        return false;
    }();
    return Reduce;
}
