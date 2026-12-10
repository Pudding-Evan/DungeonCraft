#pragma once

#include "CoreMinimal.h"

class AActor;

// A flat mesh face in entity or world space. Axis is the axis perpendicular to the face.
struct FDungeonSnapFace
{
    FBox Bounds{ForceInit};
    int32 Axis{0};
};

struct FDungeonSnapGuide
{
    FVector Source{FVector::ZeroVector};
    FVector Target{FVector::ZeroVector};
    int32 Axis{0};
};

class FDungeonEdgeSnap
{
public:
    // Static meshes use actual axis-aligned faces, including inner corners.
    // Other primitive types use their own world-space bounds.
    static void GatherFaces(AActor* Actor, TArray<FDungeonSnapFace>& OutFaces);
    static FVector Snap(const TArray<FDungeonSnapFace>& Moving, const TArray<FDungeonSnapFace>& Targets,
        const FVector& Translation, uint8 AxisMask, double Distance, TArray<FDungeonSnapGuide>& OutGuides);
};
