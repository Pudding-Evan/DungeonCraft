#pragma once

#include "CoreMinimal.h"
#include "DynamicMesh/DynamicMesh3.h"

struct FDungeonLayout;

struct FDungeonValley
{
    UE::Geometry::FDynamicMesh3 Mesh;
    UE::Geometry::FDynamicMesh3 Wall;
    UE::Geometry::FDynamicMesh3 Buttresses;
    FBox2D DungeonBounds{ForceInit};
    TSet<FIntPoint> OccupiedCells;

    void Build(const FDungeonLayout& Layout, double WallOffset, double WallHeight, double WallDepth);
};
