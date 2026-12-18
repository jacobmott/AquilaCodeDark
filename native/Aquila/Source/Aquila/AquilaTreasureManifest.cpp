#include "AquilaTreasureRoom.h"
#include "AquilaGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "ProceduralMeshComponent.h"

void AAquilaTreasureRoom::ShowRoute()
{
    const auto& C=Mode->Cargo;
    if (C.Job==INDEX_NONE || Mode->bCargoFault)
    {
        Shuttle->SetVisibility(false);
        Status->SetText(Mode->bCargoFault ? INVTEXT("CARGO FILE UNAVAILABLE") : INVTEXT("DOCKED   /   PICK A ROUTE"));
        return;
    }
    const double Progress=1.-C.Remaining/C.Duration;
    const int32 Phase=Progress<.4 ? 0 : Progress<.6 ? 1 : 2;
    const double Range=FMath::Clamp(FMath::Min(Progress,1.-Progress)*2.5,0.,1.);
    Shuttle->SetVisibility(true);
    Shuttle->SetRelativeLocation(FVector(1.407,-4.38+2.42*Range,1.261)*100.);
    const TCHAR* States[]={TEXT("OUTBOUND"),TEXT("LOADING"),TEXT("RETURNING")};
    const TCHAR* Calls[]={TEXT("VALE"),TEXT("RIME"),TEXT("WRECK")};
    Status->SetText(FText::FromString(FString::Printf(TEXT("%s   /   %s   %ds"),Calls[C.Job],States[Phase],FMath::CeilToInt32(C.Remaining))));
}

void AAquilaTreasureRoom::Refresh()
{
    const FColor Warm(255,198,107), Cool(164,221,255), White(240,247,255);
    const auto& C=Mode->Cargo;
    const bool Ready=!Mode->bCargoFault && !bOpening;
    const bool Free=Ready && C.Job==INDEX_NONE;
    Label(Garden,TEXT("SEND   /   VALE"),Free);
    Label(Barren,TEXT("SEND   /   RIME"),Free && C.bSuit);
    Label(Wreck,TEXT("SALVAGE   /   WRECK"),Free && WreckId.IsValid());
    Outpost[0]->SetText(INVTEXT("HABITABLE   /   GRAY OR GREEN"));
    Outpost[1]->SetText(C.bSuit ? INVTEXT("AIRLESS   /   BLUE TO ORANGE") : INVTEXT("AIRLESS   /   SUIT REQUIRED"));
    Outpost[2]->SetText(WreckId.IsValid() ? FText::FromString(Target+TEXT("   /   ALL SIX")) :
        C.Job==Wreck ? INVTEXT("RECOVERING ALL SIX CRATES") : INVTEXT("FINISH A NEW CARRIER DUEL"));
    ShowRoute();
    int32 Best=INDEX_NONE;
    for (int32 I=0;I<6;++I)
    {
        if (C.Boxes[I]>0) Best=I;
        Label(Bin0+I,FString::Printf(TEXT("%s   %d"),C.Grade(I),C.Boxes[I]),Ready && C.Boxes[I]>0);
    }
    Label(Suit,C.bSuit ? TEXT("SUIT EQUIPPED") : TEXT("TRADE 5   /   GET SUIT"),Ready && !C.bSuit && C.Total()>=5);
    Label(Exit,TEXT("EXIT"));
    Label(Stock,bStock ? TEXT("CRATES") : TEXT("STOCK"),Ready);
    const bool Sealed=Tier>=0 && Reveal==0.f && !bOpening;
    Label(OpenCrate,bOpening ? TEXT("UNSEALING") : Sealed ? TEXT("OPEN CRATE") :
        Best!=INDEX_NONE ? TEXT("NEXT CRATE") : TEXT("NO CRATES"),Ready && Best!=INDEX_NONE);
    PoseCrate(Tier,Reveal);
    Centre->SetVisibility(!bOpening && Reveal==0.f);
    Heading->SetVisibility(Centre->IsVisible());
    if (Mode->bCargoFault) Prompt->SetText(INVTEXT("CARGO LOCKED    /    EXIT AND RELOAD"));
    Manifest->SetText(bStock ? INVTEXT("RESOURCE STOCK") : INVTEXT("SEALED CARGO"));
    Footer->SetText(FText::FromString(FString::Printf(TEXT("%d UNITS   /   %s"),C.Total(),C.bSuit ? TEXT("SUITED") : TEXT("NO SUIT"))));
    for (int32 I=0;I<6;++I)
    {
        const int32 Grade=5-I;
        Column[I]->SetVisibility(bStock);
        auto* Row=Detail[I];
        Row->SetRelativeLocation(FVector(1.43,bStock ? 2.217 : 3.17,3.513-I*.387)*100.);
        Row->SetWorldSize(bStock ? 13.8f : 16.f);
        Row->SetTextRenderColor(bStock ? White : Tint(Grade));
        Row->SetText(FText::FromString(bStock ? FString(C.Resource(I)) : FString::Printf(TEXT("%s%s   /   %d"),
            Sealed && Grade==Tier ? TEXT(">   ") : TEXT(""),Grade==5 ? TEXT("YELLOW   LEGENDARY") : C.Grade(Grade),C.Boxes[Grade])));
        for (int32 K=0;K<6;++K)
        {
            auto* Number=Amount[I][K];
            Number->SetVisibility(bStock);
            if (bStock)
            {
                const FString Value=FString::FromInt(C.Stock[K][I]);
                Number->SetWorldSize(FMath::Min(14.5f,45.f/Value.Len()));
                Number->SetText(FText::FromString(Value));
            }
        }
        auto* Line=Receipt[I];
        Line->SetTextRenderColor(Cool);
        Line->SetText(FText::GetEmpty());
    }
    if (bOpening || Reveal>0.f) return;
    if (Mode->bCargoFault) { Receipt[2]->SetText(INVTEXT("RELOAD CARGO")); return; }
    Receipt[0]->SetTextRenderColor(Sealed ? Tint(Tier) : Warm);
    if (Sealed)
    {
        Receipt[0]->SetText(FText::FromString(FString(C.Grade(Tier))+TEXT("   /   SEALED")));
        Receipt[2]->SetText(FText::FromString(FString::Printf(TEXT("%d RESOURCE %s"),Tier+1,Tier ? TEXT("STACKS") : TEXT("STACK"))));
        Receipt[4]->SetText(INVTEXT("CLICK THE CRATE"));
    }
    else
    {
        Receipt[0]->SetText(C.Job!=INDEX_NONE ? INVTEXT("SHUTTLE IN FLIGHT") : INVTEXT("CARGO BAY READY"));
        Receipt[2]->SetText(C.Job!=INDEX_NONE ? INVTEXT("AWAITING CARGO") : INVTEXT("CHOOSE A ROUTE"));
        Receipt[4]->SetText(C.Job!=INDEX_NONE ? INVTEXT("TRACK ON THE LEFT") : INVTEXT("START WITH VALE"));
    }
}
