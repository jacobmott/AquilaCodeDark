#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
#include "AquilaTuneBank.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaTuneTest,"Aquila.Combat.GameDials",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FAquilaTuneTest::RunTest(const FString&)
{
    using namespace AquilaTune;
    FBank Local;
    TSet<FString> Names,Groups;
    for (int32 I=0;I<AquilaTune::Count;++I)
    {
        const auto& R=Rows[I];
        Names.Add(R.Key);
        Groups.Add(R.Group);
        if (!TestTrue(R.Key,R.Step>0.f && R.Min<R.Max && R.Home()>=0 && R.Home()<=R.Steps() &&
            R.Home()*R.Step+R.Min==R.Stock && R.Steps()*R.Step+R.Min==R.Max &&
            Local.End(I)-Local.First(I)<=6 && Local.Read(I)==R.Stock)) return false;
        Local.Select(I);
        Local.Adjust(-10000);
        TestTrue(TEXT("Lower limit"),Local.Read(I)==R.Min);
        Local.Adjust(10000);
        TestTrue(TEXT("Upper limit"),Local.Read(I)==R.Max);
        Local.Toggle();
        TestTrue(TEXT("Bypass preserves the trial"),Local.Read(I)==R.Stock && Local.Current.Stop[I]==R.Steps());
        Local.Toggle();
        Local.bStock=true;
        TestTrue(TEXT("Full comparison"),Local.Read(I)==R.Stock);
        Local.bStock=false;
        TestTrue(TEXT("Full comparison restores"),Local.Read(I)==R.Max);
    }
    TestTrue(TEXT("Unique dial keys and tab count"),Names.Num()==AquilaTune::Count && Groups.Num()==9);
    Local.Select(0);
    Local.Page(-1);
    TestTrue(TEXT("Wrap back one group"),Local.Selected==Local.First(AquilaTune::Count-1));
    Local.Page(1);
    TestTrue(TEXT("Wrap forward"),!Local.Selected);
    Local.Reset(true);
    TestTrue(TEXT("Only this group returns to default"),Local.Read(GroundAlarm)==3.f &&
        Local.Read(OrbitAlarm)==Rows[OrbitAlarm].Max);
    auto Doc=Local.Current.Write();
    FSetup Copy;
    TestTrue(TEXT("All values round-trip"),Copy.Read(*Doc) && Copy.Same(Local.Current));
    auto Legacy=Local.Current.Write();
    Legacy->RemoveField(Rows[PortFlyby].Key);
    TestFalse(TEXT("Reject a partial flyby setting"),Copy.Read(*Legacy));
    Legacy->GetObjectField(TEXT("bypass"))->RemoveField(Rows[PortFlyby].Key);
    TestTrue(TEXT("Previous setup keeps its weld setting and receives the default flight"),
        Copy.Read(*Legacy) && Copy.Stop[PortWeld]==Local.Current.Stop[PortWeld] && Copy.Stop[PortFlyby]==Rows[PortFlyby].Home());
    Legacy->RemoveField(Rows[PortWeld].Key);
    Legacy->GetObjectField(TEXT("bypass"))->RemoveField(Rows[PortWeld].Key);
    TestTrue(TEXT("Older setups receive the default welding effect"),Copy.Read(*Legacy) && Copy.Stop[PortWeld]==Rows[PortWeld].Home());
    Doc->SetNumberField(Rows[GroundAlarm].Key,2.25);
    TestFalse(TEXT("Reject off-grid values"),Copy.Read(*Doc));
    Doc->SetNumberField(Rows[GroundAlarm].Key,500.);
    TestFalse(TEXT("Reject unsafe values"),Copy.Read(*Doc));
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation")/FGuid::NewGuid().ToString();
    const FString File=Folder/TEXT("game-dials.json");
    if (IFileManager::Get().DirectoryExists(*Folder)) return false;
    Local.Open(Folder);
    for (int32 I=0;I<3;++I)
    {
        Local.Adjust(2+I);
        Local.Slot(I,true);
    }
    FBank Again;
    Again.Open(Folder);
    TestTrue(TEXT("Current saved"),Again.Current.Same(Local.Current));
    for (int32 I=0;I<3;++I)
    {
        Again.Slot(I,false);
        TestTrue(TEXT("Personal setup reloads"),Again.Read(GroundAlarm)==1.f+I*.5f);
    }
    Local.Adjust(8);
    TestTrue(TEXT("Another writer committed"),Local.Flush());
    TestFalse(TEXT("A stale instance preserves the other write"),Again.Flush());
    Again.Open(Folder);
    TestTrue(TEXT("Newer value still on disk"),Again.Read(GroundAlarm)==4.f);
    TestTrue(TEXT("Damaged fixture"),FFileHelper::SaveStringToFile(TEXT("{}"),*File));
    Again.Open(Folder);
    Again.Adjust(7);
    TestTrue(TEXT("Unreadable settings are protected"),Again.Locked() && !Again.Flush());
    FString Remains;
    TestTrue(TEXT("Original bytes still readable"),FFileHelper::LoadFileToString(Remains,*File) && Remains==TEXT("{}"));
    IFileManager::Get().Delete(*File);
    IFileManager::Get().DeleteDirectory(*Folder,false,false);
    return true;
}
#endif
