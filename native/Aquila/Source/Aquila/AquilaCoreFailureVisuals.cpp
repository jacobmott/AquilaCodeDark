#include "AquilaFlightPawn.h"
#include "AquilaSimulation.h"
#include "Components/InstancedStaticMeshComponent.h"

void AAquilaFlightPawn::RenderCoreFailure(const FAquilaCampaign& C,const FVector* Centers,const FQuat* Rotations)
{
    CoreVents->ClearInstances();
    for (int32 Side=0;Side<2;++Side)
    {
        if (!C.CoreFailing(Side!=0)) continue;
        const auto& Core=C.DuelStats->Flight->Stores[Side];
        const double Elapsed=FMath::Max(0.,C.BattleTime-(Core.BreakupAt-Core.CoreWarningSeconds));
        // The first wound stays lit. Secondary vents spread along the decks and both flanks.
        const FVector Sites[]={{},{100.,0.,0.},{-215.,0.,0.},{315.,0.,0.},{-390.,0.,0.},{-80.,0.,0.}};
        const FVector Rays[]={{},{0.,0.,-1.},{0.,1.,-.22},{0.,-1.,-.16},{0.,0.,-1.},{0.,0.,1.}};
        const double Onsets[]={0.,.18,1.35,2.55,3.85,4.75};
        for (int32 Site=0;Site<UE_ARRAY_COUNT(Sites);++Site)
        {
            const double Age=Elapsed-Onsets[Site];
            if (Age<0.) break;
            FVector Normal=Core.BreachNormal;
            const FVector Anchor=Site ? HullContact(Side,Sites[Site],Rays[Site].GetSafeNormal(),Normal,false,true) : Core.BreachPoint;
            Normal=Rotations[Side].RotateVector(Normal);
            const FVector P=Centers[Side]+Rotations[Side].RotateVector(Anchor);
            const FQuat Facing=FRotationMatrix::MakeFromZ(Normal).ToQuat();
            const double Swell=1.-FMath::Exp(-Age*2.3);
            const double Width=(96.+104.*Swell+Elapsed*8.)*(1.+.1*FMath::Sin(Age*7.+Site));
            const double Height=Width*(.9+.42*Swell);
            const int32 Vent=CoreVents->AddInstance(FTransform(Facing,P+Normal*Height*.26,FVector(Width,Width*.9,Height)/100.));
            const float Heat[]={float(.17+.12*(1.+FMath::Sin(4.5*Age+Site))),float(EAquilaBurst::Hull),float(Site*3+Side+1)};
            CoreVents->SetCustomData(Vent,MakeArrayView(Heat));
            FRandomStream Sparks(4321+Side*41+Site);
            for (int32 J=0;J<6;++J)
            {
                const double Start=J*.088;
                if (Age<Start) break;
                const double T=FMath::Fmod(Age-Start,1.13);
                const FVector Out=(Normal+Sparks.VRand()*.75).GetSafeNormal();
                const double Length=(9.+Sparks.FRandRange(0.,12.))*(1.-T/1.13);
                HotFragments->AddInstance(FTransform(Out.Rotation(),P+Out*T*(110.+12.*Site),FVector(Length,4.,3.)/100.));
            }
        }
    }
}
