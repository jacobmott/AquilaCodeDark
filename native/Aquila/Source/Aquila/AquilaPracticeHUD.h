#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AquilaPracticeHUD.generated.h"

// The dedicated practice process owns the entire encounter. No campaign actions.
UCLASS()
class AAquilaPracticeHUD : public AHUD
{
    GENERATED_BODY()
public:
#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
    void Advance(class AAquilaFlightPawn& Pilot,float Seconds);
    virtual void DrawHUD() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    friend class FAquilaPracticeWalk;
    TSharedPtr<struct FAquilaPracticeSession> Lab;
    bool Start(class AAquilaAtlas& Scene);
    void Step(class AAquilaAtlas& Scene);
    void Input(class AAquilaAtlas& Scene,float Seconds);
    void Watch(class AAquilaAtlas& Scene,int32 View);
    void DrawPanel(class AAquilaAtlas& Scene);
#endif
};
