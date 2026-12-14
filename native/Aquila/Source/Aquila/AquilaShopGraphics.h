#pragma once
#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaMachineShop.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

// Accelerated Windows checks can run an entire order before the renderer
// finishes the shop. Poll from the latent test, never from gameplay.
class FAquilaShopGraphics
{
    double Started=-1.;
    int32 Polls=0;
    bool Complete=false;

    static bool Drawn(const UStaticMeshComponent* Mesh)
    {
        if (!IsValid(Mesh) || !Mesh->GetStaticMesh() || !Mesh->IsRegistered() || !Mesh->IsVisible() ||
            Mesh->IsPSOPrecaching() || !Mesh->GetSceneProxy() || !Mesh->GetWorld()) return false;
        const float Last=Mesh->GetLastRenderTimeOnScreen();
        return Last>0.f && Mesh->GetWorld()->GetTimeSeconds()-Last<=.25;
    }

public:
    enum EStatus { Waiting, Ready, Failed };
    EStatus Prepare(FAutomationTestBase& Test,const AAquilaMachineShop* Shop)
    {
        if (Complete) return Ready;
        if (!IsValid(Shop) || !Shop->HasCrewArt() || !Shop->Fits() || !Shop->Pilot)
        {
            Test.AddError(TEXT("Missing shop or fighter kit before delivery"));
            return Failed;
        }
        const double Now=FPlatformTime::Seconds();
        if (Started<0.) Started=Now;
        // Assembly sections, hull and pilot start hidden. They need their graphics
        // prepared now, but do not receive a scene proxy until they become visible.
        TInlineComponentArray<UStaticMeshComponent*> Meshes(Shop);
        for (const auto* Mesh : Meshes)
        {
            if (!Mesh->GetStaticMesh() || !Mesh->IsRegistered() || Mesh->IsPSOPrecaching() ||
                (Mesh->IsVisible() && Mesh->ShouldRender() && !Mesh->GetSceneProxy()))
            {
                if (Now-Started<60.) { ++Polls; return Waiting; }
                Test.AddError(FString::Printf(TEXT("Shop graphics timeout after 60s | %s | %s | registered=%d pending=%d proxy=%d"),
                    *Mesh->GetName(),*GetNameSafe(Mesh->GetStaticMesh()),Mesh->IsRegistered(),
                    Mesh->IsPSOPrecaching(),Mesh->GetSceneProxy()!=nullptr));
                return Failed;
            }
        }
        Complete=true;
        Test.AddInfo(FString::Printf(TEXT("Shop graphics ready | meshes %d polls %d seconds %.3f"),Meshes.Num(),Polls,Now-Started));
        return Ready;
    }

    enum EPhase { Assembly, Hull, Occupied };
    static bool AssemblyDrawn(const AAquilaMachineShop& Shop)
    {
        for (const auto& Section : Shop.Section) if (!Drawn(Section)) return false;
        return true;
    }
    static bool Check(FAutomationTestBase& Test,const AAquilaMachineShop& Shop,EPhase Phase,const TCHAR* Label)
    {
        if (Phase!=Occupied && Shop.Pilot && Shop.Pilot->IsVisible())
        {
            Test.AddError(FString::Printf(TEXT("Pilot visible before delivery | %s"),Label));
            return false;
        }
        auto Require=[&](const UStaticMeshComponent* Part)
        {
            if (Drawn(Part)) return true;
            Test.AddError(FString::Printf(TEXT("Missing delivery graphics | %s | %s | visible=%d pending=%d proxy=%d"),
                Label,Part ? *GetNameSafe(Part->GetStaticMesh()) : TEXT("Missing component"),
                Part && Part->IsVisible(),Part && Part->IsPSOPrecaching(),Part && Part->GetSceneProxy()!=nullptr));
            return false;
        };
        if (Phase==Assembly)
        {
            for (const auto& Section : Shop.Section) if (!Require(Section)) return false;
        }
        else if (!Require(Shop.Body) || (Phase==Occupied && !Require(Shop.Pilot))) return false;
        Test.AddInfo(FString::Printf(TEXT("Shop graphics visible | %s"),Label));
        return true;
    }
};
#endif
