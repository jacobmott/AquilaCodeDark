#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaDuelContact.h"
#include "AquilaSave.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaCarrierSurfaceStops,"Aquila.Combat.CarrierSurfaceStops",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaCarrierSurfaceStops::RunTest(const FString&)
{
    constexpr double Dt=1./120.;
    for (int32 Side=0;Side<2;++Side)
    {
        const bool Glacier=Side!=0;
        FAquilaCampaign Base;
        Base.BeginDuel(FAquilaDuelLoadout::Carriers(),true);
        auto& Flight=Base.DuelStats->Flight.Emplace(Base.ShipPosition,Base.EnemyPosition);
        for (auto& Drive : Flight.Drives) {Drive.bPowered=false; Drive.Velocity=FVector::ZeroVector; Drive.YawRate=0.;}
        for (auto& Cycle : Base.Guns) for (double& Clock : Cycle.Clock) Clock=500.;
        (Glacier ? Flight.GlacierYaw : Base.Heading)=.73;
        // Find real outboard surfaces beyond either old sphere and away from the selected twin.
        // Run each path through gameplay at a speed that can cross both faces within one tick.
        for (double End : {-1.,1.})
        {
            FVector A=FVector::ZeroVector,B=FVector::ZeroVector;
            AquilaDuelContact::FSurface Metal,Field;
            bool Found=false;
            for (int32 X=530;X>=320 && !Found;X-=14)
            {
                A={End*X,0.,800.}; B={End*X,0.,-800.};
                Metal={}; Field={};
                Found=!AquilaDuelContact::NearTwin(Base,Glacier,A,(B-A).GetSafeNormal()) &&
                    AquilaDuelContact::Sweep(Base,Glacier,A,B,Metal) && AquilaDuelContact::ShieldEntry(Glacier,A,B,Field) &&
                    Field.Fraction<Metal.Fraction;
            }
            if (!TestTrue(TEXT("A real shield and hull both cross this line beyond the old contact sphere"),Found)) return false;
            auto Fire=[&](FAquilaCampaign& C,FVector From,FVector To,EAquilaAmmo Ammo) {
                auto& R=C.Rounds.AddDefaulted_GetRef();
                R.Id=++C.DuelStats->NextRoundId; R.bEnemy=!Glacier; R.Ammo=Ammo;
                const auto Facing=C.HullFacing(Glacier);
                R.Position=(Glacier ? C.EnemyPosition : C.ShipPosition)+Facing.RotateVector(From)/AquilaHulls::DuelScale;
                R.Velocity=Facing.RotateVector(To-From)/(Dt*AquilaHulls::DuelScale);
                C.Step(Dt);
            };
            for (int32 Case=0;Case<3;++Case)
            {
                auto C=Base;
                if (Case==2) (Glacier ? C.EnemyShield : C.Shield)=0.;
                const bool StopsOnField=Case==0;
                Fire(C,A,B,Case==1 ? EAquilaAmmo::Phase : EAquilaAmmo::Standard);
                const bool Stopped=C.Rounds.IsEmpty() && C.Impacts.Num()==1;
                TestTrue(TEXT("A standard or phase round stops on the first solid surface within the tick"),Stopped);
                if (!Stopped) continue;
                const auto& Hit=C.Impacts[0];
                const auto& Expected=StopsOnField ? Field : Metal;
                TestTrue(TEXT("The flash sits on the near face of the shield or metal the shot encountered"),
                    Hit.LocalContact.Equals(Expected.Point/AquilaHulls::DuelScale,.1) && Hit.SurfaceNormal.IsUnit() &&
                    Hit.bShield==StopsOnField && (StopsOnField || Hit.bHull || Hit.bBlocked));
                if (Case==1) TestEqual(TEXT("Phase passage preserves the live field"),Glacier ? C.EnemyShield : C.Shield,100.);
            }
            auto Dying=Base;
            (Glacier ? Dying.EnemyHull : Dying.Hull)=0.;
            (Glacier ? Dying.EnemyShield : Dying.Shield)=0.;
            Dying.DuelStats->Flight->Stores[Side].BreakupAt=4.;
            Fire(Dying,A,B,EAquilaAmmo::Phase);
            TestTrue(TEXT("A visible dying hull stops the last volley without resetting its destruction time"),
                Dying.Rounds.IsEmpty() && Dying.Impacts.Num()==1 && Dying.Impacts[0].bHull && !Dying.Impacts[0].bDestroyed &&
                Dying.DuelStats->Flight->Stores[Side].BreakupAt==4.);
            auto Miss=Base;
            Fire(Miss,A+FVector(0.,1800.,0.),B+FVector(0.,1800.,0.),EAquilaAmmo::Standard);
            TestTrue(TEXT("An unobstructed parallel shot creates no explosion and spends no shield charge"),
                Miss.Impacts.IsEmpty() && (Glacier ? Miss.EnemyShield : Miss.Shield)==100.);
            AddInfo(FString::Printf(TEXT("Carrier surface | %s %s | x %.1f | shield z %.2f | metal z %.2f"),
                Glacier?TEXT("Glacier"):TEXT("Delta"),End<0.?TEXT("stern"):TEXT("bow"),A.X,Field.Point.Z,Metal.Point.Z));
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaWreckContinuity,"Aquila.Combat.CarrierWreckContinuity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaWreckContinuity::RunTest(const FString&)
{
    constexpr double Dt=1./120.;
    FAquilaCampaign C;
    C.BeginDuel(FAquilaDuelLoadout::Carriers(),true);
    auto& Flight=C.DuelStats->Flight.Emplace(C.ShipPosition,C.EnemyPosition);
    const FVector Velocities[]={{135.,-77.,12.},{-150.,45.,-8.}};
    const double Spins[]={.14,-.09};
    C.Hull=C.EnemyHull=C.Shield=C.EnemyShield=0.;
    for (int32 Side=0;Side<2;++Side)
    {
        auto& Drive=Flight.Drives[Side];
        Drive.bPowered=false; Drive.Velocity=Velocities[Side]; Drive.YawRate=Spins[Side];
        Flight.Stores[Side].BreakupAt=(Side+1)*.1;
    }
    for (int32 Frame=0;Frame<360;++Frame) C.Step(Dt);
    for (int32 Side=0;Side<2;++Side)
    {
        if (!TestTrue(TEXT("Each carrier left a distinct wreck"),C.Wrecks[Side].IsSet())) return false;
        const auto& W=C.Wrecks[Side].GetValue();
        TestTrue(TEXT("Sections inherit the blast's actual velocity and turn rate"),
            W.Velocity.Equals(Velocities[Side],.01) && FMath::IsNearlyEqual(W.YawRate,Spins[Side],.0001));
        const FVector HullCenter=Side ? C.EnemyPosition : C.ShipPosition;
        TestTrue(TEXT("The drifting center conserves momentum after transient impacts expire"),
            (W.Origin+W.Velocity*W.Age).Equals(HullCenter,.01) && W.Age>2.7 && C.Impacts.IsEmpty());
    }
    FAquilaCampaign Save;
    Save.RevisionId=FGuid::NewGuid().ToString(); Save.Sequence=1;
    Save.EnemyHull=0.; Save.Wrecks[1]=C.Wrecks[1];
    FAquilaCampaign Loaded;
    FString Error;
    if (!TestTrue(TEXT("Ordinary save restores the wreck in memory"),FAquilaSave::Decode(FAquilaSave::Encode(Save),Loaded,Error) &&
        Loaded.Wrecks[1].IsSet() && !Loaded.Wrecks[0])) return false;
    TestTrue(TEXT("Restored debris resumes at the same age, origin, velocity and spin"),
        FAquilaSave::Encode(Save)==FAquilaSave::Encode(Loaded));
    Save.Wrecks[1].Reset();
    TestTrue(TEXT("Older saves without debris metadata remain readable"),
        FAquilaSave::Decode(FAquilaSave::Encode(Save),Loaded,Error) && !Loaded.Wrecks[1]);
    C.BeginDuel(FAquilaDuelLoadout::Carriers(),true);
    TestTrue(TEXT("A fresh duel clears both debris fields"),!C.Wrecks[0] && !C.Wrecks[1]);
    return true;
}
#endif
