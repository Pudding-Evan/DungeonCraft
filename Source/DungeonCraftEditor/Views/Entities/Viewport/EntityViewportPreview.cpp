#include "Views/Entities/Viewport/EntityViewportPreview.h"

#include "EditorModes.h"
#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityActor.h"
#include "Engine/World.h"
#include "Entity/DungeonEntityBuilder.h"
#include "GameFramework/Actor.h"
#include "SceneManagement.h"
#include "SceneView.h"
#include "DynamicMeshBuilder.h"
#include "Engine/Engine.h"
#include "Materials/Material.h"
#include "Models/Entities/DungeonEntityEditorTypes.h"
#include "Services/Entities/EntityEdit.h"
#include "UObject/GCObject.h"

FEntityViewportPreview::~FEntityViewportPreview()
{
    if (VegetationPreview.IsValid()) { VegetationPreview->Destroy(); }
}

void FEntityViewportPreview::SetEntity(UDungeonEntity* Target, int32 Part)
{
    if (VegetationPreview.IsValid()) { VegetationPreview->Destroy(); VegetationPreview.Reset(); }
    Previews.Reset();
    DecorationPreviews.Reset();
    BuiltPreview = FDungeonEntityInstanceData();
    GridError = FText::GetEmpty();
    Entity = Target;
    PartIndex = Part;
    InvalidateEditedGrid();
}

void FEntityViewportPreview::Append(UWorld* World, UDungeonElement* Element, const FTransform& Transform)
{
    auto Item = MakeUnique<FDungeonElementPreview>();
    Item->Update(World, Element, Transform);
    if (!Item->GetBounds().IsValid) { ++MissingPreviewCount; }
    Previews.Add(MoveTemp(Item));
    InvalidateEditedGrid();
}

void FEntityViewportPreview::AddReferencedObjects(FReferenceCollector& Collector)
{
    for (FDungeonElementPlacement& Placement : BuiltPreview.Decorations) { Collector.AddReferencedObject(Placement.Element); }
    for (FDungeonElementPlacement& Placement : BuiltPreview.Placements)
    {
        Collector.AddReferencedObject(Placement.Element);
    }
}

void FEntityViewportPreview::Update(UWorld* World, bool bForceRebuild)
{
    BuildError = FText::GetEmpty();
    GridError = FText::GetEmpty();
    BuiltPreview.Decorations.Reset();
    if (Entity.IsValid() && (!CanEditPlacements() || (IsManualRoom() && Entity->Decorations.bEnabled)))
    {
        if (!FEntityEdit::BuildPreview(*Entity.Get(), BuiltPreview, BuildError))
        {
            BuiltPreview = FDungeonEntityInstanceData();
        }
    }
    else if (Entity.IsValid() && PartIndex != INDEX_NONE)
    {
        const FDungeonCorridorRules& Rules = Entity->Corridor;
        const bool bCorner = PartIndex == FDungeonCorridorRules::Corner;
        const int32 Width = FMath::Clamp(Rules.Width, 1, 2);
        const int32 Length = bCorner ? Width : PartIndex == FDungeonCorridorRules::Short ? 1 : 3;
        BuiltPreview.Openings = FDungeonEntityBuilder::MakePassageOpenings(Width, Length, bCorner, Entity->OpeningRules);
    }
    const TArray<FDungeonElementPlacement>& Placements = GetViewPlacements();
    const int32 Count = Placements.Num();
    Previews.SetNum(Count);
    MissingPreviewCount = 0;
    for (int32 Index = 0; Index < Count; ++Index)
    {
        if (!Previews[Index]) { Previews[Index] = MakeUnique<FDungeonElementPreview>(); }
        const FDungeonElementPlacement& Placement = Placements[Index];
        Previews[Index]->Update(World, Placement.Element, Placement.LocalTransform, bForceRebuild);
        if (!Previews[Index]->GetBounds().IsValid) { ++MissingPreviewCount; }
    }
    if (BuildError.IsEmpty() && Entity.IsValid() && PartIndex == INDEX_NONE && Entity->Decorations.bEnabled
        && Entity->Decorations.bFloor && Entity->Decorations.VegetationGraph && World)
    {
        if (!VegetationPreview.IsValid())
        {
            FActorSpawnParameters Params;
            Params.ObjectFlags = RF_Transient;
            VegetationPreview = World->SpawnActor<ADungeonEntityActor>(Params);
        }
        if (VegetationPreview.IsValid()) { VegetationPreview->BuildVegetationPreview(*Entity.Get(),BuiltPreview); }
    }
    else if (VegetationPreview.IsValid()) { VegetationPreview->Destroy(); VegetationPreview.Reset(); }
    DecorationPreviews.SetNum(BuiltPreview.Decorations.Num());
    for (int32 Index = 0; Index < DecorationPreviews.Num(); ++Index)
    {
        if (!DecorationPreviews[Index]) { DecorationPreviews[Index] = MakeUnique<FDungeonElementPreview>(); }
        const auto& Item = BuiltPreview.Decorations[Index];
        DecorationPreviews[Index]->Update(World, Item.Element, Item.LocalTransform, bForceRebuild);
    }
    InvalidateEditedGrid();
}

bool FEntityViewportPreview::IsManualRoom() const
{
    return Entity.IsValid() && Entity->IsManualRoom();
}

bool FEntityViewportPreview::CanEditPlacements() const
{
    return FEntityEdit::CanEditPlacements(Entity.Get(), PartIndex);
}

double FEntityViewportPreview::GetCellSize() const
{
    const UDungeonEntity* Layout = Entity.Get();
    return Layout ? FMath::Max(1, Layout->CellSize) : 100;
}

FText FEntityViewportPreview::GetPreviewSummary() const
{
    if (!Entity.IsValid() || PartIndex != INDEX_NONE || !Entity->UsesPreviewSeed() || !BuildError.IsEmpty()) { return FText::GetEmpty(); }
    const FDungeonCellSet& Floor = BuiltPreview.Grid.WalkCells;
    const FIntRect Bounds = Floor.GetBounds();
    const FText Summary = FText::Format(FText::FromString(TEXT("Walkable {0} x {1} cells | {2} floor cells | {3} openings")),
        FText::AsNumber(Bounds.Width()), FText::AsNumber(Bounds.Height()), FText::AsNumber(Floor.Positions.Num()),
        FText::AsNumber(BuiltPreview.Openings.Num()));
    if (!Entity->Decorations.bEnabled) { return Summary; }
    return FText::Format(FText::FromString(TEXT("{0} | {1} decorations")), Summary, FText::AsNumber(BuiltPreview.Decorations.Num() + (VegetationPreview.IsValid() ? VegetationPreview->GetVegetationCount() : 0)));
}

const FDungeonEntityGrid& FEntityViewportPreview::GetViewGrid() const
{
    if (!CanEditPlacements()) { return BuiltPreview.Grid; }
    if (bEditedGridDirty)
    {
        bEditedGridDirty = false;
        if (Entity->BuildAutomaticGrid(PartIndex, AutomaticGrid, GridError))
        {
            EditedGrid = AutomaticGrid;
            if (!EditedGrid.ApplyOverrides(Entity->GetCellOverrides(PartIndex), GridError, PartIndex != INDEX_NONE)) { EditedGrid = {}; }
            else if (IsManualRoom()) { FDungeonEntityBuilder::ValidateOpenings(EditedGrid.WalkCells, Entity->Openings, GridError); }
        }
        else
        {
            AutomaticGrid = {};
            EditedGrid = {};
        }
    }
    return EditedGrid;
}

void FEntityViewportPreview::RefreshCellOverride(FIntPoint Cell)
{
    const EDungeonGridLayer* Layer = Entity->GetCellOverrides(PartIndex).Find(Cell);
    EditedGrid.SetLayer(Cell, Layer ? *Layer : AutomaticGrid.GetLayer(Cell));
}

const TArray<FDungeonElementPlacement>& FEntityViewportPreview::GetViewPlacements() const
{
    return CanEditPlacements() ? Entity->GetPlacements(PartIndex) : BuiltPreview.Placements;
}

const TArray<FDungeonEntityOpening>& FEntityViewportPreview::GetViewOpenings() const
{
    return IsManualRoom() ? Entity->Openings : BuiltPreview.Openings;
}

const FDungeonCellSet& FEntityViewportPreview::GetWalkCells() const
{
    return GetViewGrid().WalkCells;
}

const FDungeonCellSet& FEntityViewportPreview::GetBorderCells() const
{
    return GetViewGrid().BorderCells;
}

const FDungeonCellSet& FEntityViewportPreview::GetPlacementCells() const
{
    return GetViewGrid().PlacementCells;
}

FDungeonCellSet FEntityViewportPreview::GetOccupiedCells() const
{
    return GetViewGrid().GetOccupiedCells();
}

int32 FEntityViewportPreview::FindPlacementForActor(AActor* HitActor) const
{
    for (int32 Depth = 0; HitActor && Depth < 32; ++Depth)
    {
        const int32 Found = Previews.IndexOfByPredicate([HitActor](const auto& Preview) { return Preview->GetActor() == HitActor; });
        if (Found != INDEX_NONE)
        {
            return Found;
        }
        AActor* Parent = HitActor->GetParentActor();
        if (!Parent)
        {
            Parent = HitActor->GetAttachParentActor();
        }
        if (!Parent)
        {
            Parent = HitActor->GetOwner();
        }
        if (Parent == HitActor)
        {
            break;
        }
        HitActor = Parent;
    }
    return INDEX_NONE;
}

FBox FEntityViewportPreview::GetBounds(const TArray<int32>* Selection) const
{
    FBox Bounds(ForceInit);
    const auto& Placements = GetViewPlacements();
    for (int32 Index = 0; Index < Previews.Num(); ++Index)
    {
        if (const auto* Actor = Previews[Index]->GetActor(); Actor && Actor->IsTemporarilyHiddenInEditor()) { continue; }
        if (Selection && !Selection->Contains(Index))
        {
            continue;
        }
        const FBox& PreviewBounds = Previews[Index]->GetBounds();
        if (PreviewBounds.IsValid)
        {
            Bounds += PreviewBounds;
        }
        if (Placements.IsValidIndex(Index)) { Bounds += Placements[Index].LocalTransform.GetLocation(); }
    }
    return Bounds;
}

void FEntityViewportPreview::DrawGrid(const FSceneView* View, FPrimitiveDrawInterface* PDI, EDungeonGridLayer GridLayer, bool bGridWireframe) const
{
    if (PDI->IsHitTesting()) { return; }
    const FDungeonCellSet* Layer = GetViewGrid().GetCells(GridLayer);
    if (!Layer) { return; }
    const auto& Cells = Layer->Positions;
    const FLinearColor Color = GridLayer == EDungeonGridLayer::Walk ? FLinearColor(0.1f, 0.55f, 1.0f) : GridLayer == EDungeonGridLayer::Border ? FLinearColor(1.0f, 0.55f, 0.1f)
        : GridLayer == EDungeonGridLayer::Placement ? FLinearColor(0.9f, 0.2f, 0.3f) : FLinearColor::Gray;
    const FVector CellExtent(GetCellSize(), GetCellSize(), 0);
    FDynamicMeshBuilder Mesh(View->GetFeatureLevel());
    const bool bFill = !bGridWireframe && !Cells.IsEmpty() && GEngine && GEngine->ConstraintLimitMaterial;
    if (bFill) { Mesh.ReserveVertices(Cells.Num() * 4); Mesh.ReserveTriangles(Cells.Num() * 2); }
    for (const FIntPoint& Position : Cells)
    {
        const FVector Min(Position.X * GetCellSize(), (Position.Y - 1) * GetCellSize(), 2);
        const FVector Max = Min + CellExtent;
        const FVector Corners[] = { Min, FVector(Max.X, Min.Y, 2), Max, FVector(Min.X, Max.Y, 2) };
        if (bFill)
        {
            const int32 Base = Mesh.AddVertex(FVector3f(Corners[0]), FVector2f(0, 0), FVector3f(1, 0, 0), FVector3f(0, 1, 0), FVector3f(0, 0, 1), FColor::White);
            for (int32 Index = 1; Index < 4; ++Index)
            {
                Mesh.AddVertex(FVector3f(Corners[Index]), FVector2f(0, 0), FVector3f(1, 0, 0), FVector3f(0, 1, 0), FVector3f(0, 0, 1), FColor::White);
            }
            Mesh.AddTriangle(Base, Base + 1, Base + 2);
            Mesh.AddTriangle(Base, Base + 2, Base + 3);
        }
        const FIntPoint Neighbors[] = { FIntPoint(0, -1), FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0) };
        for (int32 Edge = 0; Edge < 4; ++Edge)
        {
            const bool bBorder = !Cells.Contains(Position + Neighbors[Edge]);
            if (bBorder || Edge == 1 || Edge == 2)
            {
                PDI->DrawLine(Corners[Edge], Corners[(Edge + 1) % 4], bBorder ? Color : Color * 0.45f,
                    SDPG_Foreground, bBorder ? 2.0f : 0.5f);
            }
        }
    }
    if (bFill)
    {
        auto* Material = new FDynamicColoredMaterialRenderProxy(GEngine->ConstraintLimitMaterial->GetRenderProxy(),
            FLinearColor(Color.R, Color.G, Color.B, 0.08f));
        PDI->RegisterDynamicResource(Material);
        Mesh.Draw(PDI, FMatrix::Identity, Material, SDPG_Foreground, true, false);
    }
}
