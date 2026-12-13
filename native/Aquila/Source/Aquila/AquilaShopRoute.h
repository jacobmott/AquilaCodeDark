#pragma once
#include "AquilaCarrierLayout.h"

// Metres relative to the existing boarding deck. Depth increases from the port sill inboard.
struct FAquilaShopRoute
{
    static constexpr double OriginX=-122., AisleX=-36.5, Crossing=186., Toe=-43., Crest=-85.;
    static constexpr double StandX=-60.5, StandDepth=154.;
    static constexpr double GalleryY=-31., Elevation=8., Counter=-17.;
    static constexpr double Ceiling=25.4;
    bool Delta;
    double Sill() const { return Delta ? 155. : 197.; }
    double Depth() const { return Delta ? 129. : 154.; }
    double Lane() const { return Depth()+GalleryY; }
    FVector At(double X,double D,double Z=0.) const { return {X,Sill()-D,Z}; }
    FTransform ShopPose() const { return FTransform(FRotator(0,180,0),At(OriginX,Depth())*100.); }
    FVector Station() const { return {0.,Delta ? -72. : -18.,0.}; }
    TArray<FVector> Stops() const
    {
        return {Station(), At(0,Crossing), At(AisleX,Crossing), At(AisleX,Lane()), At(Toe,Lane()),
            At(Crest,Lane(),Elevation), At(OriginX-Counter,Lane(),Elevation)};
    }
    // The carrier liner consists of two triangles per span. The lowest corner is a
    // conservative lower bound for both planes. Leave room for the ribs and lamps.
    bool FitsHall(double& Headroom) const
    {
        const auto Rows=AquilaCarrier::Profile(Delta);
        Headroom=1000.;
        auto Fits=[&](double Left,double Right,double Outer,double Inner)
        {
            if (Left<Rows[0].X || Right>Rows.Last().X) return false;
            for (int32 I=1; I<Rows.Num(); ++I)
            {
                const auto& A=Rows[I-1];
                const auto& B=Rows[I];
                if (A.X>=Right || B.X<=Left) continue;
                for (const double X : {FMath::Max(Left,A.X),FMath::Min(Right,B.X)})
                {
                    const auto Section=AquilaCarrier::Section(Rows,X);
                    if (Outer<Section.Outboard+0.5 || Inner>Section.Inboard-1.) return false;
                }
                const double Roof=FMath::Min(FMath::Min(A.OuterRoof,A.InnerRoof),FMath::Min(B.OuterRoof,B.InnerRoof));
                Headroom=FMath::Min(Headroom,Roof-1.5-Ceiling);
            }
            return true;
        };
        return Fits(OriginX-100.,OriginX+36.,Depth()-38.,Depth()+38.) &&
               Fits(OriginX-100.,OriginX-31.,Depth()+38.,Depth()+79.) && Headroom>=0.;
    }
};
