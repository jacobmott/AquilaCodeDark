#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AquilaTuneController.generated.h"

UCLASS()
class AAquilaTuneController : public APlayerController
{
    GENERATED_BODY()
public:
#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float DeltaTime) override;
    virtual bool InputKey(const FInputKeyEventArgs& Event) override;
#if WITH_DEV_AUTOMATION_TESTS
    void ReviewDials(int32 Frame);
#endif
private:
    TSharedPtr<SWidget> Panel;
    bool bEnabled=false;
    bool Blocked() const;
    void ShowPanel(bool Visible);
#endif
};
