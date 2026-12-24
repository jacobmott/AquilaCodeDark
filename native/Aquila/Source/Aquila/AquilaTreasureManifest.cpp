#include "AquilaTreasureRoom.h"
#include "AquilaTune.h"
#include "AquilaWood.h"
#include "AquilaGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void AAquilaTreasureRoom::ShowRoute()
{
    const auto& C=Mode->Cargo;
    Status->SetWorldSize(12.7f);
    if (C.Job==INDEX_NONE || Mode->bCargoFault)
    {
        Shuttle->SetVisibility(false);
        if (!Mode->bCargoFault && C.Timber && bStock)
        {
            // Keep each species and quantity together on the dock's engraved strip.
            TArray<FString,TInlineAllocator<AquilaWood::Count>> Bins;
            for (int32 Kind=AquilaWood::Count-1;Kind>=0;--Kind)
                if (const int32 Logs=C.WoodUnits(Kind))
                    Bins.Add(FString::Printf(TEXT("%s %d"),AquilaWood::Name(Kind),Logs));
            FString Readout;
            int32 Longest=0,Columns=0;
            for (int32 I=0;I<Bins.Num();++I)
            {
                if (I%2==0 && I) { Readout+=TEXT("\n"); Columns=0; }
                if (I%2) { Readout+=TEXT("   "); Columns+=3; }
                Readout+=Bins[I];
                Columns+=Bins[I].Len();
                Longest=FMath::Max(Longest,Columns);
            }
            Status->SetWorldSize(FMath::Min(Bins.Num()>4 ? 8.6f : 12.7f,282.f/FMath::Max(1,Longest)));
            Status->SetText(FText::FromString(Readout.ToUpper()));
            return;
        }
        Status->SetText(Mode->bCargoFault ? INVTEXT("CARGO LOCKED / EXIT TO RELOAD") : INVTEXT("DOCKED / PICK A ROUTE"));
        return;
    }
    const double Progress=1.-C.Remaining/C.Duration;
    const int32 Phase=Progress<.4 ? 0 : Progress<.6 ? 1 : 2;
    const double Range=FMath::Clamp(FMath::Min(Progress,1.-Progress)*2.5,0.,1.);
    Shuttle->SetVisibility(true);
    // Ease into the loading stop and back into port. The manifest clock
    // stays authoritative even after loading a job partway through.
    const double Run=FMath::Lerp(Range,FMath::SmoothStep(0.,1.,Range),AquilaTune::Scale(AquilaTune::PortEase));
    Shuttle->SetRelativeLocation(FVector(1.346,-4.38+2.42*Run,1.238)*100.);
    const TCHAR* States[]={TEXT("OUTBOUND"),TEXT("LOADING"),TEXT("RETURNING")};
    const TCHAR* Calls[]={TEXT("VALE"),TEXT("RIME"),TEXT("WRECK")};
    const double Stop=Phase==0 ? .4 : Phase==1 ? .6 : 1.;
    const int32 StageLeft=FMath::CeilToInt32((Stop-Progress)*C.Duration);
    Status->SetText(FText::FromString(FString::Printf(TEXT("%s / %s %ds"),Calls[C.Job],States[Phase],StageLeft)));
}

void AAquilaTreasureRoom::Refresh()
{
    const auto& C=Mode->Cargo;
    const bool Ready=!Mode->bCargoFault && !bOpening;
    const bool Free=Ready && C.Job==INDEX_NONE;
    Label(Garden,FString::Printf(TEXT("SEND TO VALE / %.0f s\nHABITABLE / GRAY OR GREEN"),C.TripSeconds(0)),Free);
    Label(Barren,C.bSuit ? FString::Printf(TEXT("SEND TO RIME / %.0f s\nAIRLESS / BLUE TO ORANGE"),C.TripSeconds(1)) :
        FString(TEXT("RIME / AIRLESS\nVACUUM KIT REQUIRED")),Free && C.bSuit);
    Label(Wreck,WreckId.IsValid() ? FString::Printf(TEXT("SALVAGE %s\nALL SIX CRATES"),*Target) :
        C.Job==Wreck ? FString(TEXT("RECOVERING SIX CRATES")) : FString(TEXT("SALVAGE A WRECK\nFINISH A CARRIER DUEL")),Free && WreckId.IsValid());
    ShowRoute();
    int32 Best=INDEX_NONE;
    for (int32 I=0;I<6;++I)
    {
        if (C.Boxes[I]>0) Best=I;
        Label(Bin0+I,FString::Printf(TEXT("%s\n%d"),C.Grade(I),C.Boxes[I]),Ready && C.Boxes[I]>0);
    }
    const int32 Balance=C.Total()-C.SuitCost;
    Label(Suit,C.bSuit ? FString(TEXT("ROBOT KIT FITTED")) :
        Balance<0 ? FString::Printf(TEXT("VACUUM KIT / %d SHORT\nTIMBER EXCLUDED"),-Balance) :
        FString::Printf(TEXT("KIT / %d UNITS / %d LEFT\nLOWEST GRADE FIRST"),C.SuitCost,Balance),Ready && !C.bSuit && Balance>=0);
    Label(Exit,TEXT("EXIT"));
    // Show all stored material here. Only the graded stock can pay for a suit.
    Label(Stock,FString::Printf(TEXT("%s\n%lld UNITS"),bStock ? TEXT("CRATES") : TEXT("STOCK"),
        int64(C.Total())+C.Timber),Ready);
    const bool Sealed=Tier>=0 && Reveal==0.f && !bOpening;
    const bool HasTimber=Sealed && C.SealedTimber(Tier)>0;
    Label(OpenCrate,bOpening ? TEXT("UNSEALING") : HasTimber ? TEXT("OPEN TIMBER CRATE") : Sealed ? TEXT("OPEN CRATE") : Best!=INDEX_NONE ?
        TEXT("NEXT CRATE") : C.Job==INDEX_NONE ? TEXT("NO CRATES\nSTART WITH VALE") : TEXT("SHUTTLE IN FLIGHT"),Ready && Best!=INDEX_NONE);
    if (Mode->bCargoFault)
    {
        Label(OpenCrate,TEXT("CARGO LOCKED\nEXIT TO RELOAD"),false);
        Label(Stock,TEXT("CARGO\nLOCKED"),false);
    }
    PoseCrate(Tier,Reveal);
    TimberSeal->SetVisibility(HasTimber,true);
    if (Reveal==0.f && TimberRack->IsVisible())
    {
        TimberRack->SetVisibility(false,true);
        TimberLabel->SetText(FText::GetEmpty());
    }
    Stamps[SealInfo].Letter->SetVisibility(Sealed);
    if (!Sealed && Reading==SealInfo) Dismiss();
    Stamps[SealInfo].Reader->SetVisibility(Sealed && Reading==SealInfo,true);
    if (Sealed)
        SealLabel->SetText(FText::FromString(FString::Printf(TEXT("%s / SEALED\n%d %s%s"),C.Grade(Tier),Tier+1,
            Tier ? TEXT("STACKS") : TEXT("STACK"),HasTimber ? TEXT(" + TIMBER") : TEXT(""))));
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
        if (!bStock) Counts=FString::Printf(TEXT("%d SEALED%s"),C.Boxes[Grade],
            C.SealedTimber(Grade) ? TEXT(" / TIMBER NEXT") : TEXT(""));
        Amount[I]->SetWorldSize(FMath::Min(13.1f,325.f/Counts.Len()));
        Amount[I]->SetText(FText::FromString(Counts));
    }
}
