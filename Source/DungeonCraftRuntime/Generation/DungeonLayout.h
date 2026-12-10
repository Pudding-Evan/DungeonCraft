#pragma once

#include "CoreMinimal.h"
#include "Entity/DungeonEntityInstanceData.h"
#include "Generation/DungeonSeed.h"

class UDungeonEntity;

struct FDungeonLayoutEndpoint
{
    int32 Instance{INDEX_NONE};
    int32 Opening{INDEX_NONE};
};

struct DCR_API FDungeonLayoutInstance
{
    TObjectPtr<UDungeonEntity> Entity{nullptr};
    FDungeonEntityInstanceData Data;
    FDungeonGridTransform GridTransform;
    int32 Seed{FDungeonSeed::Default};
    bool bManualRoom{false};
    int32 Depth{0};

    const TMap<int32, FDungeonLayoutEndpoint>& GetConnections() const { return Connections; }
    TArray<int32> GetUnusedOpenings() const;
    FDungeonOpeningFrame GetOpeningFrame(int32 Opening) const { return Data.Openings[Opening].GetFrame().Transformed(GridTransform); }
    void AddOpeningEdges(int32 Index, TSet<FIntPoint>& Edges) const;
    FTransform GetTransform() const { return GridTransform.ToWorldTransform(Data.CellSize); }

private:
    friend struct FDungeonLayout;
    // Only the layout writes connections so both openings always change together.
    TMap<int32, FDungeonLayoutEndpoint> Connections;
};

struct FDungeonLayoutCounts
{
    int32 Rooms{0};
    int32 ManualRooms{0};
    int32 Corridors{0};
    int32 Doors{0};
    int32 Loops{0};
};

// A solved layout is an in-memory result. Map actors store their entity instance data.
struct DCR_API FDungeonLayout
{
    int32 Seed{FDungeonSeed::Default};
    int32 Attempts{0};
    int32 WingPairs{0};
    TArray<FDungeonLayoutInstance> Instances;
    TArray<FText> Warnings;

    FDungeonLayoutCounts GetCounts() const;

private:
    friend class FDungeonLayoutSolver;
    void Connect(FDungeonLayoutEndpoint A, FDungeonLayoutEndpoint B);
};
