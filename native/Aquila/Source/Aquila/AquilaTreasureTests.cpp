#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "AquilaTreasureRoom.h"
#include "AquilaInspection.h"
#include "AquilaBoarding.h"
#include "AquilaFlightPawn.h"
#include "AquilaGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MaterialShared.h"
#include "ProceduralMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Use the deck's own hit test and actions. Never generate keyboard or pointer events.
class FAquilaTreasureWalk : public IAutomationLatentCommand
{
    using Room=AAquilaTreasureRoom;
    FAutomationTestBase& Test;
    AAquilaGameMode& G;
    AAquilaFlightPawn& P;
    FString Path;
    int32 Stage=0, Frames=0, Wait=0, Opened=INDEX_NONE;
    FAquilaCargo Before;
    FGuid Wreck;
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("AquilaTreasureFilm"));
    int32 Clock=0, Take=0;
    TWeakObjectPtr<ACameraActor> Lens;
    bool Shoot();

    bool Fail(const TCHAR* Why)
    {
        Test.AddError(FString::Printf(TEXT("Treasure Room step %d: %s"),Stage,Why));
        return true;
    }

    void Snap(const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(Path/(FString(Name)+TEXT(".png")),true,false);
        Wait=6;
    }

    bool Press(int32 Key)
    {
        auto* R=P.TreasureRoom.Get();
        const FVector Eye(-5.4,0.,1.64);
        const FVector At=R->KeyPose(Key).GetLocation();
        const int32 Hit=R->PointedAt(Eye,(At-Eye).GetSafeNormal());
        if (Hit!=Key)
        {
            Test.AddError(FString::Printf(TEXT("Treasure key %d hit %d from entry"),Key,Hit));
            return false;
        }
        R->Activate(Hit);
        return true;
    }

    bool SameStock() const
    {
        for (int32 Tier=0;Tier<FAquilaCargo::Tiers;++Tier)
        {
            if (G.Cargo.Boxes[Tier]!=Before.Boxes[Tier]) return false;
            for (int32 Type=0;Type<FAquilaCargo::Types;++Type)
                if (G.Cargo.Stock[Tier][Type]!=Before.Stock[Tier][Type]) return false;
        }
        return true;
    }

    bool Send(int32 Key,int32 Job)
    {
        auto& C=G.Cargo;
        Before=C;
        if (!Press(Key) || C.Job!=Job || C.Remaining<=0.) return false;
        // Skip part of the trip. The normal game clock must deliver the cargo.
        return C.Advance(C.Remaining*.65) && C.Job==Job && C.Remaining>0. && SameStock();
    }

    bool FinishTrip()
    {
        auto& C=G.Cargo;
        Wait=12; // Let the last 0.2 s play and the deck update before interacting again.
        return SameStock() && C.Remaining>.2 && C.Advance(C.Remaining-.2) &&
            C.Job!=INDEX_NONE && SameStock();
    }

    bool Open(int32 Low,int32 High)
    {
        auto* R=P.TreasureRoom.Get();
        const auto& C=G.Cargo;
        const int32 Grade=R->Tier;
        if (C.Job!=INDEX_NONE || Grade<Low || Grade>High || C.Boxes[Grade]!=1) return false;
        for (int32 I=0;I<FAquilaCargo::Tiers;++I)
            if (C.Boxes[I]!=int32(Grade==5 || I==Grade)) return false;
        Before=C;
        Opened=Grade;
        const FVector From(-5.4,0.,1.64);
        if (R->PointedAt(From,(FVector(-.62,0.,1.12)-From).GetSafeNormal())!=Room::OpenCrate) return false;
        if (R->SealLabel->IsVisible() || !R->InspectSeal() || !R->SealLabel->IsVisible() ||
            !R->SealLabel->Text.ToString().Contains(C.Grade(Grade))) return false;
        R->Inspect(INDEX_NONE);
        if (R->SealLabel->IsVisible() || !SameStock()) return false;
        return Press(Room::OpenCrate);
    }

    bool CheckEngravings(Room& R) const
    {
        const FVector Eye(-5.4,0.,1.64);
        for (const auto& Mark : R.Stamps)
            if (!Mark.Letter || !Mark.Reader || Mark.Reader->IsVisible() ||
                Mark.Letter->GetCollisionEnabled()!=ECollisionEnabled::NoCollision) return false;
        // The same switch is usable beyond the small engraved pocket, without exposing any text.
        const auto& Vale=R.Keys[Room::Garden];
        int32 Found=INDEX_NONE;
        const FVector Ray=(Vale.Face.GetLocation()-Eye).GetSafeNormal();
        if (R.PointedAt(Eye,Ray,&Found)!=Room::Garden || Found!=INDEX_NONE || Vale.Ink->IsVisible()) return false;
        const auto* Stamp=R.Stamps[Room::Garden].Letter;
        const auto Frame=Stamp->GetComponentTransform().GetRelativeTransform(R.GetActorTransform());
        const FVector Center=Frame.GetLocation()*.01;
        const FVector On=(Center-Eye).GetSafeNormal();
        const FVector Side=Frame.GetRotation().GetRightVector()*R.Stamps[Room::Garden].Width;
        const FVector ApproachRay=(Center+Side-Eye).GetSafeNormal();
        int32 Nearby=INDEX_NONE;
        R.PointedAt(Eye,ApproachRay,&Found,&Nearby);
        if (Nearby!=Room::Garden || Found!=INDEX_NONE) return false;
        R.Approach(Nearby,.25f);
        if (R.Rim->IsVisible()==AquilaInspection::ReducedMotion() || Vale.Ink->IsVisible()) return false;
        R.Approach(Nearby,.78f);
        R.Approach(Nearby,.1f);
        if (R.Rim->IsVisible() || R.PointedAt(Eye,On)!=INDEX_NONE ||
            R.PointedAt(Eye,On,&Found)!=INDEX_NONE || Found!=Room::Garden) return false;
        if (!R.Review(Found,false) || !Vale.Ink->IsVisible() || Stamp->GetMaterial(0)!=R.LitInlay.Get()) return false;
        if (!R.Review(Found,true) || !R.Review(INDEX_NONE,false) || !Vale.Ink->IsVisible() ||
            Stamp->GetMaterial(0)!=R.HeldInlay.Get()) return false;
        if (!R.Review(Found,true) || !R.Review(Found,false) || Vale.Ink->IsVisible() ||
            Stamp->GetMaterial(0)!=R.Inlay.Get()) return false;
        if (R.Review(INDEX_NONE,false) || !R.Review(Found,true) || !R.Review(INDEX_NONE,true) ||
            R.Pinned!=INDEX_NONE || Vale.Ink->IsVisible()) return false;
        if (!R.Review(Found,true) || !R.Review(Room::Barren,true) || Vale.Ink->IsVisible() ||
            R.Pinned!=Room::Barren || !R.Dismiss() || R.Dismiss()) return false;
        UE_LOG(LogTemp,Display,TEXT("Treasure Room | information rim, safe center ray, pin, transfer, dismissal and rearm verified"));
        if (!R.InspectFromEntry(Room::Garden) || !Vale.Ink->IsVisible()) return false;
        // Equipment requirements must remain discoverable on a disabled route.
        const auto& Rime=R.Keys[Room::Barren];
        if (!R.InspectFromEntry(Room::Barren) || Vale.Ink->IsVisible() || Rime.Enabled ||
            !Rime.Ink->IsVisible() || !Rime.Ink->Text.ToString().Contains(TEXT("VACUUM KIT"))) return false;
        R.Inspect(INDEX_NONE);
        return !Rime.Ink->IsVisible() && G.Cargo.Job==INDEX_NONE;
    }

    bool WalkThrough(const Room& R) const
    {
        const auto* Body=R.Visitor->GetCapsuleComponent();
        const auto Deck=R.GetActorTransform();
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(R.Visitor);
        for (const auto& Key : R.Keys)
        {
            if (Key.Plate->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
                !IsTranslucentBlendMode(*Key.Plate->GetMaterial(0)))
            {
                Test.AddError(FString::Printf(TEXT("Control %s needs a translucent nonblocking plate"),*Key.Ink->Text.ToString()));
                return false;
            }
            const auto Point=Key.Face.GetLocation();
            const FVector Mid(Point.X*100.,Point.Y*100.,Body->GetScaledCapsuleHalfHeight()+9.);
            // Cross the full plane plus a capsule radius. Stop before the solid pallet behind the middle controls.
            const FVector Span(55.,0.,0.);
            FHitResult Hit;
            if (R.GetWorld()->SweepSingleByChannel(Hit,Deck.TransformPosition(Mid-Span),Deck.TransformPosition(Mid+Span),
                FQuat::Identity,ECC_Pawn,Body->GetCollisionShape(),Params))
            {
                Test.AddError(FString::Printf(TEXT("Control %s blocked by %s"),*Key.Ink->Text.ToString(),*GetNameSafe(Hit.GetComponent())));
                return false;
            }
        }
        return true;
    }

    bool Received() const
    {
        const int32 Grade=Opened;
        const auto& C=G.Cargo;
        if (auto* R=P.TreasureRoom.Get())
        {
            if (R->bOpening || R->Shown!=Grade+1) return false;
            for (int32 I=0; I<FAquilaCargo::Tiers; ++I)
            {
                const auto& Prize=R->Prizes[I];
                if (Prize.Mount->IsVisible()!=(I<=Grade)) return false;
                if (I>Grade) continue;
                if (Prize.Type!=C.LastType[I] || Prize.Gem->GetNumChildrenComponents()!=1 ||
                    Prize.Count->IsVisible() || Prize.Name->IsVisible() || !R->InspectReward(I) ||
                    !Prize.Count->IsVisible() || !Prize.Name->IsVisible() ||
                    Prize.Count->Text.ToString()!=FString::Printf(TEXT("+%d  %s"),C.LastAmount[I],C.Resource(C.LastType[I])))
                    return false;
                R->Inspect(INDEX_NONE);
                if (Prize.Name->IsVisible() || Prize.Count->IsVisible()) return false;
            }
        }
        if (C.LastTier!=Grade || Grade<0 || Grade>=FAquilaCargo::Tiers) return false;
        for (int32 I=0;I<FAquilaCargo::Tiers;++I)
        {
            if (C.Boxes[I]!=Before.Boxes[I]-int32(I==Grade)) return false;
            if (I<=Grade && (C.LastType[I]<0 || C.LastType[I]>=FAquilaCargo::Types ||
                C.LastAmount[I]<=0 || (I>0 && C.LastAmount[I]<=C.LastAmount[I-1]))) return false;
            for (int32 T=0;T<FAquilaCargo::Types;++T)
            {
                const int32 Gain=I<=Grade && C.LastType[I]==T ? C.LastAmount[I] : 0;
                if (C.Stock[I][T]!=Before.Stock[I][T]+Gain) return false;
            }
        }
        return true;
    }

public:
    FAquilaTreasureWalk(FAutomationTestBase& T,AAquilaGameMode& Game,AAquilaFlightPawn& Pawn,FString Dir)
        : Test(T),G(Game),P(Pawn),Path(MoveTemp(Dir)) {}

    virtual bool Update() override
    {
        // Shader preparation uses wall time. The guarded launcher bounds the process even on a cold cache.
        if (P.TreasureRoom && P.TreasureRoom->Loading)
        {
            FPlatformProcess::Sleep(.008f);
            return false;
        }
        if (++Frames>9000) return Fail(TEXT("Timed out"));
        if (Wait>0) { --Wait; return false; }
        auto* R=P.TreasureRoom.Get();
        auto& C=G.Cargo;
        if (G.bCargoFault) return Fail(TEXT("Cargo store unavailable"));
        if (Film && Stage!=0) return Shoot();
        if (!R && Stage!=0 && Stage!=9 && Stage!=10 && Stage!=20)
            return Fail(TEXT("Missing deck"));
        switch (Stage)
        {
        case 0:
            G.ListHistory();
            if (!G.LoadCargo() || !G.History.IsEmpty() || G.UnreadableBattles || C.Total()!=0 ||
                C.bSuit || !C.Recovered.IsEmpty() || C.Job!=INDEX_NONE || !SameStock())
                return Fail(TEXT("Expected fresh profile"));
            P.EnterTreasureRoom();
            Wait=25;
            break;
        case 1:
            if (R->Loading) return false;
            if (!R->Visitor || !R->Visitor->GetController() || R->WreckId.IsValid() ||
                !R->CrateRoot || !R->CrateLid || R->CrateRoot->IsVisible())
                return Fail(TEXT("Fresh room unavailable"));
            if (!WalkThrough(*R)) return Fail(TEXT("Hologram collision or opacity"));
            if (!CheckEngravings(*R)) return Fail(TEXT("Treasure engravings"));
            Snap(TEXT("arrival"));
            break;
        case 2:
            R->Activate(Room::Barren);
            R->Activate(Room::Wreck);
            if (C.Job!=INDEX_NONE || !Send(Room::Garden,0)) return Fail(TEXT("Planet selection or equipment gate"));
            Wait=6;
            break;
        case 3:
            Snap(TEXT("inbound"));
            break;
        case 4:
            if (!FinishTrip()) return Fail(TEXT("Premature delivery"));
            break;
        case 5:
            if (C.Job!=INDEX_NONE) return false;
            if (!Open(0,1)) return Fail(TEXT("First crate unavailable"));
            Wait=95;
            break;
        case 6:
            if (!Received()) return Fail(TEXT("Incorrect first award"));
            Before=C;
            if (!Press(Room::Suit) || !C.bSuit || C.Total()!=Before.Total()-5)
                return Fail(TEXT("Vacuum kit purchase"));
            if (!Send(Room::Barren,1) || !FinishTrip()) return Fail(TEXT("Vacuum-rated robot flight"));
            break;
        case 7:
            if (C.Job!=INDEX_NONE) return false;
            if (!Open(2,4)) return Fail(TEXT("Airless world delivery"));
            Wait=95;
            break;
        case 8:
            if (!Received()) return Fail(TEXT("Incorrect airless world award"));
            Before=C;
            if (!Press(Room::Exit)) return true;
            Wait=5;
            break;
        case 9:
            if (R || !P.GetController() || G.Session()!=EAquilaSession::Menu) return Fail(TEXT("Menu return"));
            G.StartDuel(FAquilaDuelLoadout::Carriers(),true);
            P.ResetSessionView();
            break;
        case 10:
            if (G.HistoryStatus.IsEmpty())
            {
                if (G.Campaign.BattleTime>900.) return Fail(TEXT("Carrier duel stalled"));
                for (int32 I=0;I<6 && G.HistoryStatus.IsEmpty();++I) G.Tick(.25f);
                return false;
            }
            if (!G.ReturnToMenu()) return Fail(TEXT("Carrier duel exit"));
            P.ResetSessionView();
            G.ListHistory();
            if (G.History.Num()!=1 || G.History[0].bArena ||
                (G.History[0].Lost!=1 && G.History[0].Lost!=2)) return Fail(TEXT("Missing carrier loss"));
            Wreck=G.History[0].Id;
            P.EnterTreasureRoom();
            Wait=20;
            break;
        case 11:
            if (R->Loading) return false;
            if (!Wreck.IsValid() || R->WreckId!=Wreck || !SameStock() || !C.bSuit ||
                !Send(Room::Wreck,2) || !FinishTrip()) return Fail(TEXT("Wreck pickup"));
            break;
        case 12:
            if (C.Job!=INDEX_NONE) return false;
            if (!C.Recovered.Contains(Wreck) || R->Tier!=5 || R->Reveal!=0.f)
                return Fail(TEXT("Missing sealed legendary crate"));
            Wait=8;
            break;
        case 13:
            if (!R->CrateRoot->IsVisible() || !R->CrateLid->GetRelativeRotation().IsNearlyZero())
                return Fail(TEXT("Missing crate or unsealed lid"));
            Snap(TEXT("sealed"));
            break;
        case 14:
            if (!Open(5,5)) return Fail(TEXT("Incomplete battleship recovery"));
            break;
        case 15:
            if (R->Reveal<.285f) return false;
            if (!R->Wave->IsVisible() || !R->BeamFan->IsVisible()) return Fail(TEXT("Missing light pulse"));
            if (R->Reveal>=1.f || R->CrateLid->GetRelativeRotation().IsNearlyZero())
                return Fail(TEXT("No intermediate opening pose"));
            Snap(TEXT("opening"));
            Wait=85;
            break;
        case 16:
            if (!Received() || R->Reveal<.99f || R->CrateLid->GetRelativeRotation().Quaternion().GetAngle()<UE_DOUBLE_HALF_PI)
                return Fail(TEXT("Incorrect six-grade reveal"));
            Snap(TEXT("jackpot"));
            break;
        case 17:
            Before=C;
            if (!Press(Room::Stock) || !R->bStock) return Fail(TEXT("Stock panel did not open"));
            // Walker's view from the clear aisle beside the right bank.
            R->Visitor->SetActorLocation(R->GetActorTransform().TransformPosition(FVector(-140,355,94)),
                false,nullptr,ETeleportType::TeleportPhysics);
            R->Visitor->GetController()->SetControlRotation(FRotator(15.,-7.,0.));
            Wait=14;
            break;
        case 18:
            if (!R->InspectFromEntry(Room::Row0) || !R->Detail[0]->IsVisible() ||
                R->Detail[0]->Text.ToString()!=C.Resource(0)) return Fail(TEXT("Stock engraving"));
            Snap(TEXT("stock"));
            break;
        case 19:
            if (!Press(Room::Exit)) return true;
            Wait=5;
            break;
        case 20:
            if (R || !P.GetController()) return Fail(TEXT("Still on deck"));
            P.EnterTreasureRoom();
            Wait=16;
            break;
        case 21:
            if (R->Loading) return false;
            R->Activate(Room::Wreck);
            if (!SameStock() || !C.bSuit || !C.Recovered.Contains(Wreck) ||
                R->WreckId.IsValid() || C.Job!=INDEX_NONE) return Fail(TEXT("Reopened cargo or duplicate pickup"));
            if (!Press(Room::Exit)) return true;
            if (P.TreasureRoom || !P.GetController() || G.Session()!=EAquilaSession::Menu)
                return Fail(TEXT("Final menu return"));
            if (!CastChecked<APlayerController>(P.GetController())->bShowMouseCursor ||
                G.GetWorld()->GetGameViewport()->GetMouseCaptureMode()!=P.ExteriorCapture)
                return Fail(TEXT("Menu cursor restoration"));
            UE_LOG(LogTemp,Display,TEXT("Treasure Room | inspection ray, locked route, seal, six prizes, inventory and menu cursor verified"));
            UE_LOG(LogTemp,Display,TEXT("Treasure Room | verified both planets, gear, delayed pickup, six grades, unique wreck and return | %d units"),C.Total());
            return true;
        }
        ++Stage;
        return false;
    }
};

#include "AquilaTreasureFilm.inl"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquilaTreasureTest,"Aquila.Windows.TreasureRoom",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)
bool FAquilaTreasureTest::RunTest(const FString&)
{
    auto* World=GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Pawn=PC ? Cast<AAquilaFlightPawn>(PC->GetPawn()) : nullptr;
    auto* Game=World ? World->GetAuthGameMode<AAquilaGameMode>() : nullptr;
    const TCHAR* Args=FCommandLine::Get();
    FString Dir,Saves,Wing;
    if (!TestTrue(TEXT("Isolated cargo test"),Game && Pawn && Game->Session()==EAquilaSession::Menu &&
        FParse::Param(Args,TEXT("AgentMode")) && FParse::Param(Args,TEXT("RenderOffscreen")) &&
        FParse::Param(Args,TEXT("AquilaHistoryTest")) &&
        FParse::Value(Args,TEXT("AquilaSaveDir="),Saves) && !FPaths::IsRelative(Saves) &&
        FParse::Value(Args,TEXT("AquilaDuelDir="),Wing) && !FPaths::IsRelative(Wing) &&
        FParse::Value(Args,TEXT("AquilaArenaFrames="),Dir) && !FPaths::IsRelative(Dir) &&
        FPaths::GetCleanFilename(Wing)==TEXT("NextDuel") && FPaths::GetCleanFilename(Saves)==TEXT("Campaign") &&
        FPaths::GetCleanFilename(Dir)==TEXT("frames") && FPaths::GetPath(Wing)==FPaths::GetPath(Saves) &&
        FPaths::GetPath(Dir)==FPaths::GetPath(Wing))) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAquilaTreasureWalk(*this,*Game,*Pawn,Dir));
    return true;
}
#endif
