#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaFlightPawn.h"
#include "AquilaBoarding.h"
#include "AquilaGameMode.h"
#include "AquilaShopGraphics.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Exercise the real shortcut from a private win. The real-time control starts
// immediately so a readiness wait cannot conceal slow assembly during play.
class FAquilaGalleryPlaytest : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaGameMode& G;
    AAquilaFlightPawn& P;
    FString Dir,Mode;
    bool Glacier,Joined=false;
    FAquilaShopGraphics Graphics;
    int32 Shot=0;
    double Started=FPlatformTime::Seconds(),Ordered=-1.,Delivered=-1.,FirstAssembly=-1.,Arrived=-1.;
    FMinimalViewInfo Wide;

    bool Photo(const TCHAR* Name,FAquilaShopGraphics::EPhase Phase)
    {
        if (!Graphics.Check(Test,*P.Workshop,Phase,Name)) return true;
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),true,false);
        ++Shot;
        return false;
    }
public:
    FAquilaGalleryPlaytest(FAutomationTestBase& Owner,AAquilaGameMode& Game,AAquilaFlightPawn& Player,
        FString Folder,FString Timing,bool Side)
        :Test(Owner),G(Game),P(Player),Dir(MoveTemp(Folder)),Mode(MoveTemp(Timing)),Glacier(Side){}
    bool Update() override
    {
        const double Now=FPlatformTime::Seconds();
        if (Now-Started>130.) { Test.AddError(TEXT("Gallery test timed out")); return true; }
        if (!Test.TestTrue(TEXT("Same simulator shop"),G.InShop() && P.Workshop &&
            G.Servicing->bGlacier==Glacier && G.Campaign.BattleTime==0.)) return true;
        const auto& W=*G.Servicing;
        if (Ordered<0.)
        {
            if (Mode!=TEXT("Immediate"))
            {
                const auto State=Graphics.Prepare(Test,P.Workshop);
                if (State!=Graphics.Ready) return State==Graphics.Failed;
            }
            if (!Test.TestTrue(TEXT("Order one fighter on a private win"),W.HasParts() && W.Count()==1 &&
                W.Work==0. && P.OrderShop() && !P.OrderShop())) return true;
            Ordered=Now;
            return false;
        }
        if (FirstAssembly<0. && W.Work<9. && Graphics.AssemblyDrawn(*P.Workshop)) FirstAssembly=W.Work;
        if (!Joined && W.Work>=(Mode==TEXT("Early") ? 4. : 19.))
        {
            P.WalkShop();
            if (!Test.TestTrue(TEXT("Following gallery cart"),P.ShopVisitor && P.bFollowCart)) return true;
            Test.AddInfo(FString::Printf(TEXT("Gallery entry | %s %.3f"),*Mode,W.Work));
            Joined=true;
        }
        if (Delivered<0. && !W.InProgress())
        {
            Delivered=Now;
            if (!Test.TestTrue(TEXT("Delivery complete"),W.Count()==2 && !W.HasParts() && W.Work==26.)) return true;
        }
        if (FScreenshotRequest::IsScreenshotRequested()) return false;
        // Check the three separate pieces from the wide shop view. After the
        // early turn into the gallery the far wing can be out of view. The
        // immediate run stays at the counter and measures late assembly too.
        const double AssemblyAt=Mode==TEXT("Immediate") ? 7. : 2.;
        if (Shot==0 && W.Work>=AssemblyAt) return Photo(TEXT("assembly"),Graphics.Assembly);
        if (Shot==1 && W.Work>=16.) return Photo(TEXT("cart"),Graphics.Hull);
        if (Shot==2 && W.Work>=19.6) return Photo(TEXT("crossing"),Graphics.Hull);
        if (Shot==3 && W.Work>=22.9) return Photo(TEXT("turn"),Graphics.Hull);
        if (Shot<4 || Delivered<0.) return false;
        if (!Test.TestNotNull(TEXT("Gallery visitor"),P.ShopVisitor.Get())) return true;
        const auto Feet=P.ShopVisitor->GetActorLocation();
        if (Arrived<0.)
        {
            if (P.Workshop->Local(Feet).X<63.4 || P.ShopVisitor->GetVelocity().Size2D()>=1.) return false;
            if (!Test.TestTrue(TEXT("Pilot in reach"),P.Workshop->PilotInReach(Feet))) return true;
            Arrived=G.GetWorld()->GetTimeSeconds();
            return Photo(TEXT("berth"),Graphics.Occupied);
        }
        const double Elapsed=G.GetWorld()->GetTimeSeconds()-Arrived;
        if (Shot==5)
        {
            // The capsule stops before the gallery finishes turning. Sample the
            // heading immediately before inspection, after the view settles.
            if (Elapsed<1.) return false;
            if (!P.bInspectPreview)
            {
                P.ShopVisitor->CalcCamera(0.f,Wide);
                P.bInspectPreview=true;
                return false;
            }
            if (Elapsed<2.) return false;
            FMinimalViewInfo Lens;
            P.ShopVisitor->CalcCamera(0.f,Lens);
            if (!Test.TestTrue(TEXT("Looking at seated pilot"),P.ShopVisitor->LookingAtPilot() &&
                Lens.Rotation.Vector().Equals((P.Workshop->PilotPosition()-Lens.Location).GetSafeNormal(),.001))) return true;
            return Photo(TEXT("pilot"),Graphics.Occupied);
        }
        P.bInspectPreview=false;
        if (Elapsed<3.) return false;
        if (Shot==6)
        {
            FMinimalViewInfo Back;
            P.ShopVisitor->CalcCamera(0.f,Back);
            if (!Test.TestTrue(FString::Printf(TEXT("Return to gallery | %s %.2f to %s %.2f"),
                *Wide.Rotation.ToString(),Wide.FOV,*Back.Rotation.ToString(),Back.FOV),!P.ShopVisitor->LookingAtPilot() &&
                Back.FOV==Wide.FOV && Back.Rotation.Equals(Wide.Rotation,.05))) return true;
            return Photo(TEXT("restored"),Graphics.Occupied);
        }
        Test.AddInfo(FString::Printf(TEXT("Gallery complete | %s | first assembly %.3f | delivery wall %.3f"),
            *Mode,FirstAssembly,Delivered-Ordered));
        return true;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaGalleryWindowsTest,"Aquila.Windows.Gallery",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaGalleryWindowsTest::RunTest(const FString&)
{
    UGameViewportClient* V=GEngine->GameViewport;
    auto* World=V ? V->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    const TCHAR* Args=FCommandLine::Get();
    FString Dir,Side,Saves,Mode;
    if (!TestTrue(TEXT("Isolated gallery review"),
        Pawn && Game && Game->Session()==EAquilaSession::Simulator &&
        FParse::Param(Args,TEXT("AgentMode")) && FParse::Param(Args,TEXT("RenderOffscreen")) &&
        FParse::Value(Args,TEXT("AquilaDuelDir="),Saves) && !FPaths::IsRelative(Saves) &&
        FPaths::GetCleanFilename(Saves)==TEXT("NextDuel") &&
        FParse::Value(Args,TEXT("AquilaDuelFrames="),Dir) && !FPaths::IsRelative(Dir) &&
        FParse::Value(Args,TEXT("AquilaResumeWing="),Side) && (Side==TEXT("Delta") || Side==TEXT("Glacier")) &&
        FParse::Value(Args,TEXT("AquilaGalleryTiming="),Mode) &&
        (Mode==TEXT("Early") || Mode==TEXT("Late") || Mode==TEXT("Immediate")) &&
        (Mode==TEXT("Immediate"))!=FApp::UseFixedTimeStep())) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaGalleryPlaytest(*this,*Game,*Pawn,Dir,Mode,Side==TEXT("Glacier")));
    return true;
}
#endif
