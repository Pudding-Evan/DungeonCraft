#pragma once

#include "Entity/DungeonEntityInstanceData.h"
#include "Shared/Preview/DungeonElementPreview.h"

enum class EDungeonGridLayer : uint8;
class FSceneView;
class FPrimitiveDrawInterface;
class UDungeonEntity;
class ADungeonEntityActor;

class FEntityViewportPreview
{
public:
    ~FEntityViewportPreview();
    void SetEntity(UDungeonEntity* Target, int32 Part);
    void Update(UWorld* World, bool bForceRebuild);
    void Append(UWorld* World, UDungeonElement* Element, const FTransform& Transform);
    void AddReferencedObjects(FReferenceCollector& Collector);


    UDungeonEntity* GetEntity() const { return Entity.Get(); }
    int32 GetPart() const { return PartIndex; }
    bool IsManualRoom() const;
    bool CanEditPlacements() const;
    double GetCellSize() const;
    const FText& GetBuildError() const { GetViewGrid(); return GridError.IsEmpty() ? BuildError : GridError; }
    int32 GetMissingPreviewCount() const { return MissingPreviewCount; }
    FText GetPreviewSummary() const;
    const TArray<TUniquePtr<FDungeonElementPreview>>& GetItems() const { return Previews; }
    const TArray<FDungeonElementPlacement>& GetViewPlacements() const;
    const TArray<FDungeonEntityOpening>& GetViewOpenings() const;
    const FDungeonCellSet& GetWalkCells() const;
    const FDungeonCellSet& GetBorderCells() const;
    const FDungeonCellSet& GetPlacementCells() const;
    FDungeonCellSet GetOccupiedCells() const;
    const FDungeonEntityGrid& GetViewGrid() const;
    void RefreshCellOverride(FIntPoint Cell);
    void InvalidateEditedGrid() { bEditedGridDirty = true; }
    int32 FindPlacementForActor(AActor* HitActor) const;
    FBox GetBounds(const TArray<int32>* Selection = nullptr) const;
    void DrawGrid(const FSceneView* View, FPrimitiveDrawInterface* PDI, EDungeonGridLayer GridLayer, bool bGridWireframe) const;

private:
    TWeakObjectPtr<ADungeonEntityActor> VegetationPreview;
    TWeakObjectPtr<UDungeonEntity> Entity;
    int32 PartIndex{INDEX_NONE};
    FDungeonEntityInstanceData BuiltPreview;
    FText BuildError;
    mutable FText GridError;
    mutable bool bEditedGridDirty{true};
    mutable FDungeonEntityGrid AutomaticGrid;
    mutable FDungeonEntityGrid EditedGrid;
    TArray<TUniquePtr<FDungeonElementPreview>> Previews;
    TArray<TUniquePtr<FDungeonElementPreview>> DecorationPreviews;
    int32 MissingPreviewCount{0};
};
