#include "Views/Entities/Viewport/EntityElementBrushTool.h"

#include "Views/Entities/Viewport/DungeonEntityViewportClient.h"
#include "Element/DungeonElement.h"
#include "Entity/DungeonEntity.h"
#include "SceneManagement.h"

bool FEntityElementBrushTool::InputKey(const FInputKeyEventArgs& Args)
{
    if (Args.Key == EKeys::LeftMouseButton && Args.Event == IE_Released && PlacementStroke.IsSet())
    {
        Finish(false);
        return true;
    }
    if (Client.IsPaintTool() && Client.CanEditPlacements() && Args.Key == EKeys::LeftMouseButton && Args.Event == IE_Pressed
        && !Client.IsAltPressed() && !Client.IsCtrlPressed() && !Client.Viewport->KeyState(EKeys::RightMouseButton))
    {
        if (Client.GetPreview().GetEntity() && BrushAsset.IsValid())
        {
            Client.CancelInteraction();
            BrushElement = Cast<UDungeonElement>(BrushAsset.GetAsset());
            if (BrushElement.IsValid())
            {
                if (Client.GetPreview().GetItems().Num() != Client.GetPreview().GetEntity()->GetPlacements(Client.GetPreview().GetPart()).Num()) { Client.UpdatePreview(); }
                PlacementStroke.Emplace(*Client.GetPreview().GetEntity(), Client.GetPreview().GetPart());
                PaintedCells.Reset();
                LastPaintPosition.Reset();
                const int32 Axis = Client.GetPlacementAxis();
                UpdatePreview(BrushAsset, FVector::ZeroVector);
                PaintGridOffset = BrushGridOffset;
                PaintGridOffset[Axis] = 0;
                ClearPreview();
                for (int32 Index = 0; Index < Client.GetPreview().GetItems().Num(); ++Index)
                {
                    const FDungeonElementPlacement& Placement = Client.GetPreview().GetEntity()->GetPlacements(Client.GetPreview().GetPart())[Index];
                    if (Placement.Element != BrushElement.Get()) { continue; }
                    const FVector Pivot = Placement.LocalTransform.GetLocation();
                    FVector Position = Pivot + FEntityViewportSnapping::GetGridOffset(*Client.GetPreview().GetItems()[Index], Pivot);
                    Position[Axis] = Pivot[Axis];
                    if (FMath::IsNearlyEqual(Position[Axis], Client.GetPlacementHeight(), 0.01)
                        && FMath::IsNearlyEqual(Position[(Axis + 1) % 3], FMath::GridSnap(Position[(Axis + 1) % 3], Client.GetCellSize()), 0.01)
                        && FMath::IsNearlyEqual(Position[(Axis + 2) % 3], FMath::GridSnap(Position[(Axis + 2) % 3], Client.GetCellSize()), 0.01))
                    {
                        PaintedCells.Add(FIntPoint(FMath::RoundToInt(Position[(Axis + 1) % 3] / Client.GetCellSize()),
                            FMath::RoundToInt(Position[(Axis + 2) % 3] / Client.GetCellSize())));
                    }
                }
                MouseMove(Client.Viewport->GetMouseX(), Client.Viewport->GetMouseY());
            }
        }
        return true;
    }
    return false;
}

void FEntityElementBrushTool::MouseMove(int32 X, int32 Y)
{
    if (!Client.IsPaintTool() || Client.IsCameraNavigationActive() || !Client.CanEditPlacements() || !BrushAsset.IsValid())
    {
        return;
    }
    FVector Location;
    const FIntPoint Size = Client.Viewport->GetSizeXY();
    if (X < 0 || Y < 0 || X >= Size.X || Y >= Size.Y || !Client.ProjectToPlacementPlane(FVector2D(X, Y), Location))
    {
        LastPaintPosition.Reset();
        ClearPreview();
        return;
    }
    if (PlacementStroke.IsSet())
    {
        Location = FEntityViewportSnapping::SnapToPlaneGrid(Location + PaintGridOffset, Client.GetCellSize(), Client.GetPlacementAxis());
        if (LastPaintPosition.IsSet())
        {
            const FVector Start = LastPaintPosition.GetValue();
            const int32 Steps = FMath::CeilToInt((Location - Start).GetAbsMax() / Client.GetCellSize());
            // A sudden jump near the horizon must not paint too many cells.
            if (Steps <= 256)
            {
                for (int32 Step = 1; Step < Steps; ++Step)
                {
                    const FVector Intermediate = FEntityViewportSnapping::SnapToPlaneGrid(FMath::Lerp(Start, Location, static_cast<double>(Step) / Steps), Client.GetCellSize(), Client.GetPlacementAxis());
                    PaintPlacement(Intermediate);
                }
            }
        }
        PaintPlacement(Location);
        LastPaintPosition = Location;
    }
    else
    {
        UpdatePreview(BrushAsset, Location);
    }
}

void FEntityElementBrushTool::PaintPlacement(const FVector& Location)
{
    if (!Client.GetPreview().GetEntity() || !BrushElement.IsValid()) { return; }
    const int32 Axis = Client.GetPlacementAxis();
    const FIntPoint CellKey(FMath::RoundToInt(Location[(Axis + 1) % 3] / Client.GetCellSize()),
        FMath::RoundToInt(Location[(Axis + 2) % 3] / Client.GetCellSize()));
    if (PaintedCells.Contains(CellKey)) { return; }
    const FTransform Transform(BrushRotation, Location - PaintGridOffset);
    if (!PlacementStroke->Paint(*BrushElement.Get(), Transform, Client.GetPlacementGroup(), Message))
    {
        Client.Invalidate();
        return;
    }
    PaintedCells.Add(CellKey);
    // Only create the newly painted preview; a stroke must not rebuild every Actor.
    Client.GetPreview().Append(Client.GetPreviewWorld(), BrushElement.Get(), Transform);
    Client.Invalidate();
}

void FEntityElementBrushTool::Finish(bool bCancel)
{
    if (!PlacementStroke.IsSet()) { return; }
    FEntityPlacementStroke Stroke = MoveTemp(PlacementStroke.GetValue());
    PlacementStroke.Reset();
    PaintedCells.Reset();
    LastPaintPosition.Reset();
    TArray<int32> NextSelection;
    const bool bChanged = Stroke.Finish(bCancel, NextSelection);
    if (!Stroke.IsEditing(Client.GetPreview().GetEntity(), Client.GetPreview().GetPart())) { return; }
    if (bCancel)
    {
        Client.UpdatePreview();
    }
    else if (bChanged)
    {
        if (Client.GetPreview().IsManualRoom() && Client.GetPreview().GetEntity()->Decorations.bEnabled) { Client.UpdatePreview(); }
        Client.SelectFromTool(NextSelection);
    }
    ClearPreview();
}

void FEntityElementBrushTool::RotateBrush()
{
    if (!Client.IsPaintTool() || !Client.CanEditPlacements() || !BrushAsset.IsValid() || IsEditing()) { return; }
    FVector Axis = FVector::ZeroVector;
    Axis[Client.GetPlacementAxis()] = 1;
    BrushRotation = (FQuat(Axis, FMath::DegreesToRadians(Client.GetRotationStep())) * BrushRotation).GetNormalized();
    ClearPreview();
    if (Client.Viewport) { MouseMove(Client.Viewport->GetMouseX(), Client.Viewport->GetMouseY()); }
}

void FEntityElementBrushTool::SetBrush(const FAssetData& Asset)
{
    if (BrushAsset.GetSoftObjectPath() != Asset.GetSoftObjectPath()) { BrushRotation = FQuat::Identity; }
    BrushAsset = Asset;
    BrushElement.Reset();
    Message = FText::GetEmpty();
}

FTransform FEntityElementBrushTool::UpdatePreview(const FAssetData& Asset, const FVector& Location)
{
    const bool bUseBrushRotation = Client.IsPaintTool() && Asset.GetSoftObjectPath() == BrushAsset.GetSoftObjectPath();
    const FQuat Rotation = bUseBrushRotation ? BrushRotation : FQuat::Identity;
    if (BrushPreviewAsset != Asset.GetSoftObjectPath())
    {
        ClearPreview();
        BrushPreviewAsset = Asset.GetSoftObjectPath();
        if (UDungeonElement* Element = Cast<UDungeonElement>(Asset.GetAsset()))
        {
            BrushPreview.Update(Client.GetPreviewWorld(), Element, FTransform(Rotation));
            BrushGridOffset = FEntityViewportSnapping::GetGridOffset(BrushPreview, FVector::ZeroVector);
        }
        if (!Client.IsPaintTool() && Client.GetSnapMode() == EDungeonSnapMode::Edges)
        {
            FDungeonEdgeSnap::GatherFaces(BrushPreview.GetActor(), BrushSnapFaces);
            Client.GetSnapping().CacheTargets(Client.GetPreview(), {});
        }
    }
    FVector BrushPreviewLocation = Location;
    Client.GetSnapping().ClearGuides();
    if (Client.IsPaintTool() || (Client.IsSnapEnabled() && Client.GetSnapMode() == EDungeonSnapMode::Grid))
    {
        FVector Offset = BrushGridOffset;
        Offset[Client.GetPlacementAxis()] = 0;
        BrushPreviewLocation = FEntityViewportSnapping::SnapToPlaneGrid(Location + Offset, Client.GetCellSize(), Client.GetPlacementAxis()) - Offset;
    }
    else if (Client.IsSnapEnabled() && Client.GetSnapMode() == EDungeonSnapMode::Edges)
    {
        const uint8 AxisMask = 7 & ~(1 << Client.GetPlacementAxis());
        BrushPreviewLocation = Client.GetSnapping().SnapEdges(BrushSnapFaces, Location, AxisMask);
    }
    const FTransform Transform(Rotation, BrushPreviewLocation);
    BrushPreview.SetTransform(Transform);
    Client.Invalidate();
    return Transform;
}

void FEntityElementBrushTool::ClearPreview()
{
    BrushPreview.Reset();
    BrushPreviewAsset.Reset();
    BrushGridOffset = FVector::ZeroVector;
    BrushSnapFaces.Reset();
    Client.GetSnapping().ClearGuides();
    Client.Invalidate();
}

void FEntityElementBrushTool::DrawPreview(FPrimitiveDrawInterface* PDI) const
{
    if (!BrushPreviewAsset.IsNull())
    {
        const FBox& BrushBounds = BrushPreview.GetBounds();
        if (BrushBounds.IsValid)
        {
            DrawWireBox(PDI, BrushBounds, FLinearColor(0, 0.5f, 1), SDPG_Foreground, 2);
        }
    }
}
