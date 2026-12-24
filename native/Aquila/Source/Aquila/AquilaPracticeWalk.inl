// Capture from the real practice scene. No key events and no personal settings.
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

class FAquilaPracticeWalk : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    AAquilaPracticeHUD& Hud;
    FString Folder,Pending;
    int32 Cue=0,N=0,Frame=0;
    const double Started=FPlatformTime::Seconds();
    bool Fail(const TCHAR* Why) { Test.AddError(Why); return true; }

    bool Compare(AAquilaAtlas& A)
    {
        auto& P=*Hud.Lab;
        auto& D=P.Dials;
        auto& L=A.Yard.Battle.Landing;
        auto AdvanceTo=[&](int32 Target)
        {
            while (!P.bFinished && L.Tick<Target) Hud.Step(A);
            return L.Tick==Target;
        };
        D.Use(1);
        if (!Hud.Start(A) || !AdvanceTo(2215) || !P.bFinished || L.ReturnedTimber()!=12 ||
            L.RecallTick!=1170 || L.Wing.RecallTick!=2025 || L.LiftEnd(0)!=1360 || L.Wave!=4) return false;
        D.Use(2);
        if (!Hud.Start(A) || !AdvanceTo(2185) || !P.bFinished || L.Wave!=3 || L.ReturnedTimber()!=12) return false;
        D.Use(7);
        if (!Hud.Start(A) || !AdvanceTo(1049) || L.PracticeRecall(1) || !AdvanceTo(1050) || !L.PracticeRecall(1) ||
            !L.RecallQueued(1) || !AdvanceTo(1080) || !L.Wing.bRecalled || L.bRecalled || L.RecallQueued(1)) return false;
        if (!AdvanceTo(1270) || L.ReturnedTimber()!=4) return false;
        D.Selected=1;
        D.Turn(4);
        D.Apply(L.Practice);
        if (L.Practice.Fire!=120) return false;
        D.Toggle();
        D.Apply(L.Practice);
        if (L.Practice.Fire!=100 || !D.SaveSlot(8)) return false;
        FAquilaPracticeDials Reopened;
        Reopened.Load(FPaths::GetPath(Folder)/TEXT("ForestDials"));
        if (!Reopened.Use(8) || !Reopened.Bypassed(1) || Reopened.bAuto) return false;
        Reopened.Selected=1;
        Reopened.Toggle();
        Reopened.Apply(L.Practice);
        if (L.Practice.Fire!=120 || L.ReturnedTimber()!=4 || L.Wing.RecallTick!=1080) return false;
        D.Reset();
        P.Previous.Reset();
        P.Attempts=0;
        UE_LOG(LogTemp,Display,TEXT("Forest dials verified | 2215 vs 2185 | 12 logs | early Gold held | bypass and personal slot restored"));
        return true;
    }
public:
    FAquilaPracticeWalk(FAutomationTestBase& InTest,AAquilaPracticeHUD& InHud,FString Dir)
        : Test(InTest),Hud(InHud),Folder(MoveTemp(Dir)) {}
    virtual bool Update() override
    {
        if (FPlatformTime::Seconds()-Started>850.) return Fail(TEXT("Practice review timeout"));
        if (!Hud.Lab || !Hud.Lab->bReady || !Hud.Lab->Scene.IsValid()) return false;
        auto& P=*Hud.Lab;
        auto& D=P.Dials;
        auto& A=*P.Scene.Get();
        auto& L=A.Yard.Battle.Landing;
        if (!P.bReview || A.bCampaign) return Fail(TEXT("Expected an isolated practice window"));
        if (!Pending.IsEmpty() && (FScreenshotRequest::IsScreenshotRequested() ||
            IFileManager::Get().FileSize(*Pending)<=0)) return false;
        struct FShot { int32 Setup,Focus,Lens,First,Frames; const TCHAR* Label; };
        static const FShot Shots[]={
            {1,4,0,93,91,TEXT("Forest practice   /   Two ships and six guards")},
            {3,2,1,937,153,TEXT("Advance warning   /   Watch the gate")},
            {7,7,0,1025,116,TEXT("Kestrel   /   Call before the rack fills")},
            {4,0,6,1280,133,TEXT("Guard priority   /   Watch the flanking drones")},
            {1,9,3,2110,138,TEXT("Original   /   Kestrel clears on wave four")},
            {2,9,3,2080,138,TEXT("Early call   /   Kestrel clears on wave three")}
        };
        if (Cue>=UE_ARRAY_COUNT(Shots))
        {
            UE_LOG(LogTemp,Display,TEXT("Forest practice filmed | %d frames | %d setups"),Frame,Cue);
            return true;
        }
        const auto& Shot=Shots[Cue];
        if (!N)
        {
            if (!Cue && !Compare(A)) return Fail(TEXT("Forest timing, early recall or personal settings mismatch"));
            D.Use(Shot.Setup);
            D.Selected=Shot.Focus;
            if (Shot.Setup==4)
            {
                D.Turn(20);
                D.Selected=1;D.Turn(9);
                D.Selected=8;D.Turn(10);
                D.Selected=0;
            }
            P.View=Shot.Lens;
            if (!Hud.Start(A)) return Fail(TEXT("Could not restart the practice scene"));
            while (L.Tick<Shot.First && !P.bFinished) Hud.Step(A);
            if (L.Tick!=Shot.First) return Fail(TEXT("Practice scene ended too soon"));
            P.Note(Shot.Label);
            P.bRunning=true;
            UE_LOG(LogTemp,Display,TEXT("Practice shot | %d | %d | %s"),Frame,L.Tick,Shot.Label);
        }
        else if (!P.bFinished) Hud.Step(A);
        if (Shot.Setup==7 && L.Tick==1058 && !L.PracticeRecall(1)) return Fail(TEXT("Early Gold command rejected"));
        if (P.bFinished) P.NoteTime=0.f;
        A.UpdateLens();
        A.Draw();
        Pending=Folder/FString::Printf(TEXT("Dials%04d.png"),Frame++);
        FScreenshotRequest::RequestScreenshot(Pending,false,false);
        if (++N==Shot.Frames)
        {
            UE_LOG(LogTemp,Display,TEXT("Practice cut | %d | wave %d | redirects %d | logs %d"),L.Tick,L.Wave,L.Practice.Retargets,L.ReturnedTimber());
            ++Cue;N=0;
        }
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaPracticeReview,"Aquila.Windows.ForestPractice",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaPracticeReview::RunTest(const FString&)
{
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Hud=PC ? Cast<AAquilaPracticeHUD>(PC->GetHUD()) : nullptr;
    FString Folder,Settings,Save;
    const TCHAR* Args=FCommandLine::Get();
    if (!TestTrue(TEXT("Isolated forest practice"),Hud && FParse::Param(Args,TEXT("AgentMode")) &&
        FParse::Param(Args,TEXT("RenderOffscreen")) && FParse::Value(Args,TEXT("AquilaArenaFrames="),Folder) &&
        FParse::Value(Args,TEXT("AquilaPracticeDir="),Settings) && FParse::Value(Args,TEXT("AquilaSaveDir="),Save) &&
        !FPaths::IsRelative(Folder) && FPaths::GetCleanFilename(Folder)==TEXT("frames") &&
        FPaths::GetPath(Folder)==FPaths::GetPath(Save) && FPaths::GetPath(Settings)==FPaths::GetPath(Folder) &&
        FPaths::GetCleanFilename(Settings)==TEXT("ForestDials") &&
        !IFileManager::Get().FileExists(*(Settings/TEXT("forest-dials.json"))))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaPracticeWalk(*this,*Hud,Folder));
    return true;
}
