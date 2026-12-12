#pragma once
#include "CoreMinimal.h"
#include "Chaos/TriangleMeshImplicitObject.h"

// The flight study uses the same small hull for rendering, shield contact and breakup.
struct FAquilaFighterHull
{
    struct FFace { FVector A, B, C; int32 Piece; };
    TArray<FFace> Faces;
    TArray<Chaos::FTriangleMeshImplicitObjectPtr> StudioSurface;
    explicit FAquilaFighterHull(bool bGlacier);
    static const FAquilaFighterHull& ForShip(bool bGlacier);
    double Entry(const FVector& From, const FVector& To) const;
};
