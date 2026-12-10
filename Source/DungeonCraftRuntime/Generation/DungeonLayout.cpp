#include "Generation/DungeonLayout.h"

TArray<int32> FDungeonLayoutInstance::GetUnusedOpenings() const
{
    TArray<int32> Unused;
    for (int32 Index = 0; Index < Data.Openings.Num(); ++Index)
    {
        if (!Connections.Contains(Index)) { Unused.Add(Index); }
    }
    return Unused;
}

void FDungeonLayoutInstance::AddOpeningEdges(int32 Index, TSet<FIntPoint>& Edges) const
{
    const FDungeonEntityOpening& Opening = Data.Openings[Index];
    for (int32 Offset = 0; Offset < Opening.WidthInCells; ++Offset)
    {
        const FIntPoint Inside = Opening.GetInsideCell(Offset);
        Edges.Add(GridTransform.TransformPointTwice(FDungeonEntityGrid::EdgeCenterTwice(Inside, Inside + Opening.Outward)));
    }
}

void FDungeonLayout::Connect(FDungeonLayoutEndpoint A, FDungeonLayoutEndpoint B)
{
    Instances[A.Instance].Connections.Add(A.Opening, B);
    Instances[B.Instance].Connections.Add(B.Opening, A);
}

FDungeonLayoutCounts FDungeonLayout::GetCounts() const
{
    FDungeonLayoutCounts Counts;
    int32 Endpoints = 0;
    for (const FDungeonLayoutInstance& Instance : Instances)
    {
        Endpoints += Instance.Connections.Num();
        const FGameplayTag Family = Instance.Data.GetFamilyTag();
        if (Family == DungeonCraftTag_EntityRoom)
        {
            ++Counts.Rooms;
            Counts.ManualRooms += Instance.bManualRoom ? 1 : 0;
        }
        else if (Family == DungeonCraftTag_EntityCorridor) { ++Counts.Corridors; }
        else if (Family == DungeonCraftTag_EntityDoor) { ++Counts.Doors; }
    }
    // A connected graph has one loop for each edge beyond its spanning tree.
    Counts.Loops = Instances.IsEmpty() ? 0 : Endpoints / 2 - Instances.Num() + 1;
    return Counts;
}
