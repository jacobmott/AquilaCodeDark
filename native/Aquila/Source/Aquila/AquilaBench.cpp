#include "AquilaFlightPawn.h"
#include "AquilaConsole.h"
#include "AquilaGameMode.h"
#include "AquilaOrbitStage.h"
#include "Components/SceneComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "SceneView.h"

namespace AquilaBench
{
    // Selection keys refer to a physical socket, never the stock index of its occupant.
    enum EChoice : int32
    {
        ChooseDelta=1000, ChooseGlacier, Turrets, Plating, Shields, Trials, Close, Start, Aboard, Strip,
        Selector=1010, Transfer, Intercept, Supply, Finish,
        Weapon=1020, Round=1030, Defense=1040, SampleShield=1050, SampleHull,
        Belt=1060, Charger=1064, Plates, Decoys, RemoveEscort, Embark, Berths,
        Cutaway=1070, Twin, Receiver, Earlier=1080, Later, Fold,
        Socket=1100, Mount=1200
    };
    constexpr int32 PageSize=10;
    enum ETray { Main, Mounts, Tests };

    FString PortName(const FAquilaTurretRack& Rack,int32 Port)
    {
        const int32 Index=Rack.At(Port);
        if (Index==INDEX_NONE)
            return FString::Printf(TEXT("Mount %02d\n%s"),Port+1,Rack.At(INDEX_NONE)==INDEX_NONE ?
                TEXT("Empty. No spare turrets.") : TEXT("Empty socket"));
        const auto& Gun=Rack.Stock[Index];
        return FString::Printf(TEXT("Mount %02d\n%s\n%s%s"),Port+1,AquilaWeapons::Models[int32(Gun.Weapon)].Name,
            Gun.RoundsName(),Gun.bIntercept ? TEXT("\nInterceptor fitted") : TEXT(""));
    }

    FString DefenseTip(const AquilaDefenses::FModel& Part,bool Installed,bool Powered)
    {
        if (Part.Type==EAquilaDefense::ReserveCapacitor)
        {
            if (!Powered) return TEXT("Reserve capacitor\nFit a shield first");
            return Installed ? TEXT("Remove capacitor\nOne full recharge") :
                TEXT("Fit capacitor\nRestores 100 shield once. Extra damage hits the new charge.");
        }
        if (Part.Type==EAquilaDefense::EmptySocket) return Installed ? TEXT("No shield") : TEXT("Remove shield");
        return FString::Printf(TEXT("%s\n%s"),Part.Name,Installed ? TEXT("Installed") : TEXT("Fit to this ship"));
    }
}

void AAquilaFlightPawn::FittingHover(int32 Key)
{
    const int32 Slot=Key-AquilaBench::Weapon;
    if (EditingShip() && SelectedPart>=0 && Slot>=0 && Slot<int32(UE_ARRAY_COUNT(AquilaWeapons::Models)))
        HoveredWeapon=AquilaWeapons::Models[Slot].Weapon;
    else HoveredWeapon.Reset();
}

void AAquilaFlightPawn::FittingBench(FAquilaConsole& C)
{
    namespace B=AquilaBench;
    namespace D=AquilaDockArt;
    namespace A=AquilaConsoleArt;
    const auto* Fit=EditingShip();
    if (!Fit || !Fit->Rack || Game()->InReplay()) return;
    const auto& Rack=Fit->Rack.GetValue();
    const auto& Layout=AquilaHulls::Layout(bFitEnemy);
    const auto& Duel=Game()->Campaign;
    const auto* Gun=FittedTurret();
    const bool Moving=Duel.DuelStats && Duel.DuelStats->Flight;
    const int32 Installed=Rack.Installed();
    const bool Guns=SelectedPart>=0;

    if (BenchPage==B::Mounts && Guns)
    {
        // The two wings of the dial cover ten sockets per detent. Keep a second
        // route to recessed and overlapping mounts on the underside of each hull.
        BenchFirst=FMath::Clamp(BenchFirst,0,((Layout.NumGuns-1)/B::PageSize)*B::PageSize);
        if (C.Key(B::Fold,-5,3,D::Return,TEXT("Close mount selector"))) { BenchPage=B::Main; return; }
        if (BenchFirst>0 && C.Key(B::Earlier,-5,-3,A::Left,TEXT("Previous ten mounts")))
        { BenchFirst-=B::PageSize; return; }
        if (BenchFirst+B::PageSize<Layout.NumGuns && C.Key(B::Later,5,-3,A::Right,TEXT("Next ten mounts")))
        { BenchFirst+=B::PageSize; return; }
        for (int32 I=0;I<B::PageSize && BenchFirst+I<Layout.NumGuns;++I)
        {
            const int32 Port=BenchFirst+I;
            const bool Used=Rack.At(Port)!=INDEX_NONE;
            if (C.Key(B::Mount+Port,I<5 ? -5 : 5,2-I%5,Used ? int32(A::Gun) : int32(D::Pod),
                    B::PortName(Rack,Port),Port==SelectedPart))
            {
                SelectPart(Port);
                if (!bMoveHere) BenchPage=B::Main;
                return;
            }
        }
    }
    else
    {
        for (int32 Side=0;Side<2;++Side)
            if (C.Key(B::ChooseDelta+Side,-5,3-Side,D::Hull0+Side+2,
                Side ? TEXT("Fit Glacier Tongue") : TEXT("Fit Delta Tree"),bFitEnemy==(Side!=0)))
            {
                bFitEnemy=Side!=0;
                SelectedPart=bFitEnemy ? 14 : 6;
                ClearFiringSelection();
                bMoveHere=false;
                BenchPage=B::Main;
                return;
            }
        if (C.Key(B::Turrets,-5,1,A::Gun,TEXT("Turrets\nChoose a gun, then a socket on the hull."),Guns))
        { BenchPage=B::Main; if (!Guns) SelectPart(bFitEnemy ? 14 : 6); return; }
        if (C.Key(B::Plating,-5,0,A::Plates,TEXT("Armor\nChoose plating and reinforce one side."),SelectedPart==ArmorPart))
        { BenchPage=B::Main; SelectPart(ArmorPart); return; }
        if (C.Key(B::Shields,-5,-1,D::Shield,TEXT("Shield\nChoose a field and reserve charge."),SelectedPart==ShieldPart))
        { BenchPage=B::Main; SelectPart(ShieldPart); return; }
        if (C.Key(B::Trials,-5,-2,D::Wrench,TEXT("Turret trials"),BenchPage==B::Tests))
        { BenchPage=BenchPage==B::Tests ? B::Main : B::Tests; return; }
        if (C.Key(B::Close,-5,-3,D::Return,ReturnToCoreSide ? TEXT("Return to AI core") : TEXT("Close fitting\nKeep changes in this duel")))
        { BenchPage=B::Main; CloseDuelFittings(); return; }
        if (C.Key(B::Strip,-4,-3,A::ReturnStock,TEXT("Strip this ship\nRemove all fittings and return turrets to stock.")))
        {
            EditFitting([](FAquilaShipLoadout& Ship){ Ship.ClearFitting(); });
            ClearFiringSelection();
            bMoveHere=false;
            return;
        }
        if (C.Key(B::Aboard,4,-3,D::Tower,TEXT("Start duel aboard\nN switches ships. Tab returns to space.")))
        { StartDuelAboard(); return; }
        if (C.Key(B::Start,5,-3,A::Play,TEXT("Start a fresh duel\nUse both fitted ships.")))
        { Game()->StartDuel(Duel.Loadout,true); ResetSessionView(); return; }

        if (BenchPage==B::Tests)
        {
            if (C.Key(B::Cutaway,5,2,D::Wrench,TEXT("Turret damage trial\nInspect a twin turret in cutaway.")))
            { OpenTurretTrial(); return; }
            if (C.Key(B::Twin,5,1,A::Gun,TEXT("Start turret duel\nWatch the selected ship trade fire.")))
            { WatchTwinDuel(bFitEnemy); return; }
            if (C.Key(B::Receiver,5,0,A::Power,TEXT("Start power test\nCompare power and casing damage.")))
            { WatchTwinDuel(bFitEnemy,false,EAquilaTwinAim::Power); return; }
        }
        else if (Guns)
        {
            const FString Selection=B::PortName(Rack,SelectedPart);
            if (C.Key(B::Selector,5,3,D::Orrery,Selection+TEXT("\nChoose a mount")))
            { BenchPage=B::Mounts; BenchFirst=(SelectedPart/B::PageSize)*B::PageSize; return; }
            if (Installed && C.Key(B::Transfer,5,2,Gun ? A::ReturnStock : A::Swap,
                Gun ? TEXT("Return turret to stock") : bMoveHere ? TEXT("Cancel turret move") :
                TEXT("Move a turret here\nChoose the occupied mount next."),bMoveHere))
            {
                ClearFiringSelection();
                if (Gun) EditFittedTurret([](FAquilaTurret& Item){ Item.Mount=INDEX_NONE; });
                else bMoveHere=!bMoveHere;
                return;
            }
            if (Gun && C.Key(B::Intercept,5,1,A::Chip,Gun->bIntercept ? TEXT("Remove interception chip") :
                TEXT("Fit interception chip\nPrioritize incoming fire."),Gun->bIntercept))
            {
                EditFittedTurret([](FAquilaTurret& Item){ Item.bIntercept=!Item.bIntercept; });
                bInspectPort=true;
                return;
            }
            const bool Stocked=Rack.Stock.Num()>=Layout.NumGuns;
            if (C.Key(B::Supply,5,0,D::Crate,FString::Printf(TEXT("%d mounted\n%d in stock\n%s"),Installed,
                Rack.Stock.Num()-Installed,Stocked ? TEXT("Full lab stock") : TEXT("Borrow full lab stock")),
                Stocked,double(Rack.Stock.Num())/Layout.NumGuns) && !Stocked)
            {
                EditFitting([Count=Layout.NumGuns](FAquilaShipLoadout& Ship){ Ship.Rack->Stock.SetNum(Count); });
                return;
            }
            if (PlacementWeapon && C.Key(B::Finish,5,-1,A::Stop,TEXT("Done placing turrets")))
            { ClearFiringSelection(); return; }
        }
        else if (Moving)
        {
            if (SelectedPart==ArmorPart)
            {
                if (Fit->Armor!=EAquilaArmor::BareHull)
                {
                    for (int32 I=0;I<4;++I)
                    {
                        const auto Side=AquilaArmorSections::Sides[I];
                        const bool Fitted=Fit->ReinforcedSide==Side;
                        if (C.Key(B::Belt+I,5,3-I,A::Plates,FString::Printf(TEXT("%s %s belt"),
                            Fitted ? TEXT("Remove") : TEXT("Fit"),AquilaArmorSections::Name(Side)),Fitted))
                        {
                            EditFitting([Side,Fitted](FAquilaShipLoadout& Ship){
                                Ship.ReinforcedSide=Fitted ? EAquilaHullSide::None : Side;
                            });
                            return;
                        }
                    }
                }
                if (C.Key(B::Plates,5,-1,A::Repair,Fit->bReservePlates ?
                    TEXT("Remove spare plates") : TEXT("Carry spare plates"),Fit->bReservePlates))
                {
                    EditFitting([](FAquilaShipLoadout& Ship){ Ship.bReservePlates=!Ship.bReservePlates; });
                    return;
                }
            }
            else
            {
                if (Fit->bShield && C.Key(B::Charger,5,2,A::Power,Fit->bShieldRecharger ?
                    TEXT("Remove recharger") : TEXT("Fit recharger\nFaster pulses between hits."),Fit->bShieldRecharger))
                {
                    EditFitting([](FAquilaShipLoadout& Ship){ Ship.bShieldRecharger=!Ship.bShieldRecharger; });
                    return;
                }
                if (C.Key(B::Decoys,5,1,D::Beacon,Fit->bEchoDecoys ?
                    TEXT("Remove echo decoys") : TEXT("Fit echo decoys\nDivert seekers."),Fit->bEchoDecoys))
                {
                    EditFitting([](FAquilaShipLoadout& Ship){ Ship.bEchoDecoys=!Ship.bEchoDecoys; });
                    return;
                }
            }
            const int32 Count=Fit->EmbarkedFighters();
            constexpr int32 Max=FAquilaCarrierStores::MaxFighters;
            const bool Locked=FAquilaDuelWing::HasWinner(Duel);
            C.Key(B::Berths,5,-2,D::Fighter,FString::Printf(TEXT("Fighters\n%d of %d berths%s"),Count,Max,
                Locked ? TEXT("\nWing locked after battle") : TEXT("")),Count>0,double(Count)/Max);
            if (!Locked)
            {
                for (int32 Change : {-1,1})
                {
                    if (Count+Change<0 || Count+Change>Max) continue;
                    if (C.Key(Change>0 ? B::Embark : B::RemoveEscort,Change>0 ? 3 : 2,-3,
                        Change>0 ? D::Add : D::Minus,Change>0 ? TEXT("Embark fighter") : TEXT("Remove fighter")))
                    {
                        EditFitting([Total=Count+Change](FAquilaShipLoadout& Ship){
                            Ship.bEscort=Total>0;
                            Ship.FighterBerths=FMath::Max(1,Total);
                        });
                        return;
                    }
                }
            }
        }
    }

    // Match the displayed gallery's own pivots. Firing comes from a separate
    // sample duel. An inspection never changes the fitted gun or its ammunition.
    if (Guns)
    {
        if (FiringPreview)
        {
            const auto& Trial=*FiringPreview;
            C.Key(B::SampleShield,-2,3,D::Shield,FString::Printf(TEXT("Target shield\n%.0f / %.0f\n%s"),
                Trial.Range.EnemyShield,Trial.ShieldCapacity,*Trial.Outcome()),false,Trial.Range.EnemyShield/Trial.ShieldCapacity);
            C.Key(B::SampleHull,2,3,A::Plates,FString::Printf(TEXT("Target hull\n%.0f / %.0f\n%s"),
                Trial.Range.EnemyHull,Trial.HullCapacity,*Trial.Outcome()),false,Trial.Range.EnemyHull/Trial.HullCapacity);
        }
        for (const auto& Model : AquilaWeapons::Models)
        {
            const auto Type=Model.Weapon;
            const bool Chosen=PlacementWeapon==Type;
            FString Hint=FString(Model.Name)+(Chosen ? TEXT("\nPick a mount") : TEXT("\nSelect to place"));
            if (FiringPreview && FiringPreview->Gun.Weapon==Type)
                Hint+=TEXT("\n")+FiringPreview->Description;
            if (C.Part(B::Weapon+int32(Type),TurretPreviewUV(Type),.091,
                FAquilaTurret::IsPlasma(Type) ? A::Beam : A::Gun,Hint,Chosen))
            {
                PlacementAmmo.Reset();
                bInspectPort=false;
                if (Chosen) PlacementWeapon.Reset();
                else PlacementWeapon=Type;
                bMoveHere=false;
                return;
            }
        }
        if (const auto Current=AmmoFittingWeapon())
        {
            const auto SelectedAmmo=SampleGun(Current.GetValue()).Ammo;
            for (const auto& Style : AquilaAmmunition::Models)
            {
                const auto Kind=Style.Type;
                if (C.Part(B::Round+int32(Kind),AmmoPreviewUV(Kind),.068,D::Magazine,
                    FString::Printf(TEXT("%s\n%s"),Style.Name,Style.Description),SelectedAmmo==Kind))
                {
                    if (PlacementWeapon && (!Gun || Gun->Weapon!=PlacementWeapon.GetValue())) PlacementAmmo=Kind;
                    else if (Gun)
                    {
                        EditFittedTurret([Kind](FAquilaTurret& Item){ Item.Ammo=Kind; });
                        PlacementAmmo.Reset();
                        bInspectPort=true;
                    }
                    return;
                }
            }
        }
    }
    else for (const auto& Model : AquilaDefenses::Models)
    {
        const auto Type=Model.Type;
        if (!DefenseGalleryVisible(Type)) continue;
        const bool Armor=AquilaDefenses::IsPlating(Type);
        const bool Reserve=Type==EAquilaDefense::ReserveCapacitor;
        const bool Fitted=Armor ? AquilaDefenses::Plate(Fit->Armor)==Type :
            Reserve ? Fit->bReserveCapacitor : Type==EAquilaDefense::ShieldEmitter ? Fit->bShield : !Fit->bShield;
        if (C.Part(B::Defense+int32(Type),DefensePreviewUV(Type),.091,Armor ? int32(A::Plates) : Reserve ? int32(A::Power) : int32(D::Shield),
            B::DefenseTip(Model,Fitted,Fit->bShield),Fitted))
        {
            if (Reserve ? !Fit->bShield : Fitted) return;
            EditFitting([Type,Armor,Reserve](FAquilaShipLoadout& Ship){
                if (Armor) Ship.Armor=static_cast<EAquilaArmor>(Type);
                else if (Reserve) Ship.bReserveCapacitor=!Ship.bReserveCapacitor;
                else
                {
                    Ship.bShield=Type==EAquilaDefense::ShieldEmitter;
                    if (!Ship.bShield) Ship.bReserveCapacitor=false;
                }
            });
            return;
        }
    }

    // Project the real hull sockets once per camera view, including letterbox
    // offsets. Only the gallery carries a reader, leaving the guns unobstructed.
    auto* PC=Cast<APlayerController>(GetController());
    const auto* Player=PC ? PC->GetLocalPlayer() : nullptr;
    FSceneViewProjectionData View;
    if (!Player || !Player->ViewportClient || !Player->GetProjectionData(Player->ViewportClient->Viewport,View)) return;
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    if (W<=0 || H<=0) return;
    const auto Matrix=View.ComputeViewProjectionMatrix();
    const auto& FromHull=(bFitEnemy ? EnemyRoot : ShipRoot)->GetComponentTransform();
    for (int32 Port=ShieldPart;Port<Layout.NumGuns;++Port)
    {
        if (Port==INDEX_NONE) continue;
        const auto& Local=Port>=0 ? Layout.Guns[Port] : Port==ArmorPart ? Layout.Armor : Layout.Shield;
        FVector2D Pixel;
        if (!FSceneView::ProjectWorldToScreen(FromHull.TransformPosition(Local.GetLocation()),
            View.GetConstrainedViewRect(),Matrix,Pixel)) continue;
        if (C.Part(B::Socket+Port,Pixel/FVector2D(W,H),Port<0 ? .024 : .017,INDEX_NONE,
            Port<0 ? FString(Port==ArmorPart ? TEXT("Armor") : TEXT("Shield")) : B::PortName(Rack,Port),SelectedPart==Port))
        {
            SelectPart(Port);
            if (!bMoveHere) BenchPage=B::Main;
            return;
        }
    }
}
