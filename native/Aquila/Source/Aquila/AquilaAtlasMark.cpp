#include "AquilaAtlas.h"
#include "AquilaOrbitStage.h"

void AAquilaAtlas::DrawMark(int32 Index,bool Active,double Pulse)
{
    using namespace AquilaOrbitArt;
    const auto& Seal=Inlays[Index];
    const double W=Seal.Width;
    const FQuat& Face=Seal.Face;
    // Keep every stroke flush with the same machined plane used for picking.
    const FVector Origin=Seal.Center-Face.GetForwardVector()*(.013*W);
    const int32 Ink=Active ? Pearl : Inset;
    auto Stroke=[&](double Y,double Z,double Span,double Height)
    {
        Metal(Ink,Origin+Face.RotateVector(FVector(0.,Y,Z)*W),FVector(.026,Span,Height)*W,Face);
    };
    // A separate dot with clipped corners and a short serif. Viewed from
    // outside the socket, positive local Y is the reader's left.
    Stroke(0.,.176,.138,.09);
    Stroke(0.,.176,.09,.138);
    Stroke(.026,.016,.166,.059);
    Stroke(0.,-.077,.114,.183);
    Stroke(0.,-.178,.213,.061);

    // Only the light travels. The ring stays fixed to the rotating part.
    // The tangent bars meet at their outer corners even at the sweep's peak.
    const bool Sweeping=!Active && Pulse>=0. && Pulse<1.;
    const double Envelope=Sweeping ? FMath::Sin(UE_DOUBLE_PI*Pulse) : 0.;
    const auto Rim=Active ? (PinIndex!=INDEX_NONE ? Lamp : Pearl) : Inset;
    constexpr double Radius=.36;
    const int32 Count=W>.05*(Seal.Center-Eye).Size() ? 24 : 16;
    const double Step=2.*UE_DOUBLE_PI/Count;
    const double Span=2.*(Radius+.049)*FMath::Tan(Step*.5);
    for (int32 I=0; I<Count; ++I)
    {
        double Crest=0.;
        if (Sweeping)
        {
            const double Delta=FMath::Abs(double(I)/Count-Pulse);
            Crest=Envelope*FMath::SmoothStep(0.,.155,.155-FMath::Min(Delta,1.-Delta));
        }
        const FQuat Turn=Face*FQuat(FVector::ForwardVector,I*Step);
        const double Thickness=Active ? .087 : .065+.032*Crest;
        // Step overlapping facets by tint so the brightest wins the depth test.
        const auto Tint=Crest>.54 ? White : Crest>.13 ? Pearl : Rim;
        const double Depth=Tint==White ? .026 : Tint==Pearl ? .024 : .022;
        Metal(Tint,Origin+Turn.GetUpVector()*(Radius*W),FVector(Depth,Span,Thickness)*W,Turn);
    }
}
