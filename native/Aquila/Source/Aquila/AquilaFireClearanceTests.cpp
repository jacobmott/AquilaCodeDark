#if WITH_DEV_AUTOMATION_TESTS
#include "AquilaDuelContact.h"
#include "AquilaGunRig.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaFireClearanceTest,"Aquila.Combat.CarrierSightlines",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAquilaFireClearanceTest::RunTest(const FString&)
{
    for (bool Glacier : {false,true})
    {
        const TCHAR* Name=Glacier ? TEXT("Glacier") : TEXT("Delta");
        FAquilaDuelLoadout Fit;
        Fit.Resolute.Armor=Fit.Sentinel.Armor=EAquilaArmor::Light;
        Fit.ForShip(Glacier).Rack.Emplace().Stock.Add({6,EAquilaWeapon::TwinTurrets});
        Fit.ForShip(!Glacier).Rack.Emplace().Stock.Add({Glacier ? 9 : 14,EAquilaWeapon::KineticCannon,EAquilaAmmo::Phase});
        Fit.ForShip(!Glacier).bReserveCapacitor=true;
        FAquilaCampaign C;
        C.BeginDuel(Fit,true);
        C.Order=EAquilaOrder::Hold;
        C.Guns[0].Deployment=C.Guns[1].Deployment=1.;
        auto& Battery=C.Guns[int32(Glacier)];
        const auto& Gun=C.Loadout.ForShip(Glacier).Rack->Stock[0];
        const FVector Ship=Glacier ? C.EnemyPosition : C.ShipPosition;
        FVector& Target=Glacier ? C.ShipPosition : C.EnemyPosition;
        const FRotator Facing(0,Glacier ? 180. : FMath::RadiansToDegrees(C.Heading),0);
        const FVector InitialTarget=Target;
        auto Signs=[&](bool Side)
        {
            const auto& G=C.Loadout.ForShip(Side).Rack->Stock[0];
            const auto Pose=FAquilaRigPose::Tracking(C,G,Side);
            const FTransform Head=Pose.HeadToShip(G,Side,1.);
            const FRotator Rotation(0,Side ? 180. : FMath::RadiansToDegrees(C.Heading),0);
            FVector Offset=(Side ? C.ShipPosition-C.EnemyPosition : C.EnemyPosition-C.ShipPosition)*AquilaHulls::DuelScale;
            FVector Mark;
            if (G.Ammo==EAquilaAmmo::Phase && AquilaDuelContact::AimAtTwin(C,!Side,Mark))
                Offset+=FRotator(0,Side ? FMath::RadiansToDegrees(C.Heading) : 180.,0).RotateVector(Mark);
            const FVector Destination=Rotation.UnrotateVector(Offset);
            int32 Mask=0;
            for (int32 I=0;I<(G.Weapon==EAquilaWeapon::TwinTurrets ? 2 : 1);++I)
                if (AquilaDuelContact::ClearDeparture(C,Side,G,I,Head,Pose.Muzzle(G,Side,I),Destination)) Mask|=1<<I;
            return Mask;
        };
        Target=InitialTarget+FVector(0,0,14500);
        AddInfo(FString::Printf(TEXT("Earlier %s review | watched twin open mask %d | opposite cannon open mask %d"),Name,Signs(Glacier),Signs(!Glacier)));
        C.Guns[int32(!Glacier)].Clock[0]=0.;
        C.FireBattery(!Glacier,FVector::ZeroVector,40000.,1./120.);
        TestTrue(FString::Printf(TEXT("%s review's opposing cannon cannot fire through its own deck at the former angle"),Name),
            Signs(!Glacier)==0 && C.Rounds.IsEmpty() && C.Guns[int32(!Glacier)].LastMuzzleTime.IsEmpty());
        auto Bench=C;
        Bench.TrialSupply.Emplace(Gun.Mount);
        const FAquilaRigPose Fixed{0,0};
        const FTransform FixedHead=Fixed.HeadToShip(Gun,Glacier,1.);
        for (int32 I=0;I<2;++I)
        {
            const FVector Tip=Fixed.Muzzle(Gun,Glacier,I);
            TestTrue(FString::Printf(TEXT("%s cutaway barrel %d clears the closed neighboring hatches"),Name,I),
                AquilaDuelContact::ClearDeparture(Bench,Glacier,Gun,I,FixedHead,Tip,Tip+FixedHead.GetUnitAxis(EAxis::X)*3000.));
        }
        if (Glacier) C.EnemyPosition=Ship;
        else C.ShipPosition=Ship;
        Target=Ship+Facing.RotateVector(FVector(3200,1000,-18000));
        Battery.Clock[0]=0.;
        const int32 BlockedMask=Signs(Glacier);
        for (int32 I=0;I<120;++I) C.FireBattery(Glacier,FVector::ZeroVector,19000.,1./120.);
        TestTrue(FString::Printf(TEXT("%s holds both barrels behind its own plating"),Name),
            BlockedMask==0 && C.Rounds.IsEmpty() && !Battery.LastMuzzleTime.Contains(Gun.Mount) &&
            Battery.Burst[0]==0 && C.DuelStats->NextRoundId==0);
        Target=Ship+Facing.RotateVector(FVector(3200,1000,18000));
        const int32 ClearMask=Signs(Glacier);
        for (int32 I=0;I<15;++I) C.FireBattery(Glacier,FVector::ZeroVector,19000.,1./120.);
        TestTrue(FString::Printf(TEXT("%s resumes from the real muzzle when the same fitting clears"),Name),
            ClearMask!=0 && C.Rounds.Num()==1 && Battery.LastMuzzleTime.Contains(Gun.Mount) && Battery.Burst[0]==1);
        AddInfo(FString::Printf(TEXT("Hold and release %s | covered mask %d | clear mask %d | released shots %d"),
            Name,BlockedMask,ClearMask,C.Rounds.Num()));
        C.Rounds.Reset();
        Battery.Clock[0]=0.;
        C.Loadout.ForShip(Glacier).Rack->Stock[0].bIntercept=true;
        const FVector Seat=Ship+Facing.RotateVector(Gun.MountedPose(Glacier).GetLocation())/AquilaHulls::DuelScale;
        for (int32 I=0; I<2; ++I)
        {
            auto& Incoming=C.Rounds.AddDefaulted_GetRef();
            Incoming.Id=I+73; Incoming.bEnemy=!Glacier;
            Incoming.Position=Seat+FVector(0,0,I ? 6000. : -6000.);
        }
        C.FireBattery(Glacier,FVector::ZeroVector,100000.,1./120.);
        TestTrue(FString::Printf(TEXT("%s interceptor skips a covered projectile and claims the visible one"),Name),
            !C.Rounds[0].bClaimed && C.Rounds[1].bClaimed && C.DuelStats->ScreenShots.Num()==1 && C.DuelStats->ScreenShots[0].TargetId==74);
        C.Rounds.Reset();
        C.Loadout.ForShip(Glacier).Rack->Stock[0].bIntercept=false;
        const int32 OpenBarrel=Glacier ? 1 : 0;
        Target=Ship+Facing.RotateVector(FRotator(Glacier ? 7. : 24.,Glacier ? -177. : -180.,0).Vector()*27000.);
        const int32 SplitMask=Signs(Glacier);
        Battery.LastMuzzleTime.Reset();
        Battery.Clock[0]=0.;
        Battery.Burst[0]=1-OpenBarrel;
        C.FireBattery(Glacier,FVector::ZeroVector,27000.,1./120.);
        const FVector2D* Fired=Battery.LastMuzzleTime.Find(Gun.Mount);
        TestTrue(FString::Printf(TEXT("%s uses the other intact outlet when the preferred barrel is covered"),Name),
            SplitMask==(1<<OpenBarrel) && C.Rounds.Num()==1 && Fired && (*Fired)[OpenBarrel]>=0. && (*Fired)[1-OpenBarrel]<0.);
        AddInfo(FString::Printf(TEXT("Partial deck cover %s | open mask %d | used barrel %d"),Name,SplitMask,OpenBarrel));
    }
    return true;
}
#endif
