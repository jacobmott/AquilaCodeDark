#include "AquilaTreasureRoom.h"
#include "AquilaGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void AAquilaTreasureRoom::ShowRoute()
{
    const auto& C=Mode->Cargo;
    if (C.Job==INDEX_NONE || Mode->bCargoFault)
    {
        Shuttle->SetVisibility(false);
        if (!Mode->bCargoFault && C.Timber && bStock)
        {
            Status->SetText(FText::FromString(FString::Printf(TEXT("FOREST  /  %d TIMBER"),C.Timber)));
            return;
        }
        Status->SetText(Mode->bCargoFault ? INVTEXT("CARGO LOCKED / EXIT TO RELOAD") : INVTEXT("DOCKED / PICK A ROUTE"));
        return;
    }
    const double Progress=1.-C.Remaining/C.Duration;
    const int32 Phase=Progress<.4 ? 0 : Progress<.6 ? 1 : 2;
    const double Range=FMath::Clamp(FMath::Min(Progress,1.-Progress)*2.5,0.,1.);
    Shuttle->SetVisibility(true);
    Shuttle->SetRelativeLocation(FVector(1.346,-4.38+2.42*Range,1.238)*100.);
    const TCHAR* States[]={TEXT("OUTBOUND"),TEXT("LOADING"),TEXT("RETURNING")};
    const TCHAR* Calls[]={TEXT("VALE"),TEXT("RIME"),TEXT("WRECK")};
    Status->SetText(FText::FromString(FString::Printf(TEXT("%s / %s %ds"),Calls[C.Job],States[Phase],FMath::CeilToInt32(C.Remaining))));
}

void AAquilaTreasureRoom::Refresh()
{
    const auto& C=Mode->Cargo;
    const bool Ready=!Mode->bCargoFault && !bOpening;
    const bool Free=Ready && C.Job==INDEX_NONE;
    Label(Garden,TEXT("SEND ROBOTS TO VALE\nHABITABLE / GRAY OR GREEN"),Free);
    Label(Barren,C.bSuit ? TEXT("SEND ROBOTS TO RIME\nAIRLESS / BLUE TO ORANGE") :
        TEXT("RIME / AIRLESS\nVACUUM KIT REQUIRED"),Free && C.bSuit);
    Label(Wreck,WreckId.IsValid() ? FString::Printf(TEXT("SALVAGE %s\nALL SIX CRATES"),*Target) :
        C.Job==Wreck ? FString(TEXT("RECOVERING SIX CRATES")) : FString(TEXT("SALVAGE A WRECK\nFINISH A CARRIER DUEL")),Free && WreckId.IsValid());
    ShowRoute();
    int32 Best=INDEX_NONE;
    for (int32 I=0;I<6;++I)
    {
        if (C.Boxes[I]>0) Best=I;
        Label(Bin0+I,FString::Printf(TEXT("%s\n%d"),C.Grade(I),C.Boxes[I]),Ready && C.Boxes[I]>0);
    }
    Label(Suit,C.bSuit ? TEXT("ROBOT KIT FITTED") : TEXT("VACUUM KIT / 5 UNITS\nLOWEST GRADE FIRST"),Ready && !C.bSuit && C.Total()>=5);
    Label(Exit,TEXT("EXIT"));
    // Show all stored material here. Only the graded stock can pay for a suit.
    Label(Stock,FString::Printf(TEXT("%s\n%lld UNITS"),bStock ? TEXT("CRATES") : TEXT("STOCK"),
        int64(C.Total())+C.Timber),Ready);
    const bool Sealed=Tier>=0 && Reveal==0.f && !bOpening;
    Label(OpenCrate,bOpening ? TEXT("UNSEALING") : Sealed ? TEXT("OPEN CRATE") : Best!=INDEX_NONE ?
        TEXT("NEXT CRATE") : C.Job==INDEX_NONE ? TEXT("NO CRATES\nSTART WITH VALE") : TEXT("SHUTTLE IN FLIGHT"),Ready && Best!=INDEX_NONE);
    if (Mode->bCargoFault)
    {
        Label(OpenCrate,TEXT("CARGO LOCKED\nEXIT TO RELOAD"),false);
        Label(Stock,TEXT("CARGO\nLOCKED"),false);
    }
    PoseCrate(Tier,Reveal);
    Stamps[SealInfo].Letter->SetVisibility(Sealed);
    if (!Sealed && Reading==SealInfo) Dismiss();
    Stamps[SealInfo].Reader->SetVisibility(Sealed && Reading==SealInfo,true);
    if (Sealed)
        SealLabel->SetText(FText::FromString(FString::Printf(TEXT("%s / SEALED\n%d %s"),C.Grade(Tier),Tier+1,
            Tier ? TEXT("STACKS") : TEXT("STACK"))));
    // Crate wells show six individual units. In stock mode each column represents one grade,
    // with the exact six totals available on the row's engraved readout.
    for (int32 I=0;I<6;++I)
    {
        const int32 Grade=5-I;
        Detail[I]->SetTextRenderColor(bStock ? FColor::White : Tint(Grade));
        Detail[I]->SetText(FText::FromString(bStock ? FString(C.Resource(I)) :
            FString::Printf(TEXT("%s%s"),Grade==5 ? TEXT("YELLOW LEGENDARY") : C.Grade(Grade),
                Sealed && Grade==Tier ? TEXT(" / SELECTED") : TEXT(""))));
        FString Counts;
        for (int32 K=0;K<6;++K)
        {
            const int32 Quantity=C.Stock[K][I];
            if (bStock) Counts+=FString::Printf(TEXT("%s%d"),K ? TEXT("   ") : TEXT(""),Quantity);
            const double Fill=bStock ? FMath::Min(1.,Quantity/40.) : C.Boxes[Grade]>K ? 1. : 0.;
            auto* Cell=Cells[I][K];
            Cell->SetVisibility(Fill>0.);
            Cell->SetMaterial(0,Paint[5+(bStock ? K : Grade)]);
            Cell->SetRelativeScale3D({1.,1.,FMath::Max(.05,Fill)});
            Cell->SetRelativeLocation({130.1,201.5+36.6*K,363.3-I*49.-16.5*(1.-FMath::Max(.05,Fill))});
        }
        if (!bStock) Counts=FString::Printf(TEXT("%d SEALED"),C.Boxes[Grade]);
        Amount[I]->SetWorldSize(FMath::Min(13.1f,325.f/Counts.Len()));
        Amount[I]->SetText(FText::FromString(Counts));
    }
}
