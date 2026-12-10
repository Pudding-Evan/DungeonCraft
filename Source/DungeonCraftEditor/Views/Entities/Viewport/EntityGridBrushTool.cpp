#include "Views/Entities/Viewport/EntityGridBrushTool.h"

#include "Views/Entities/Viewport/DungeonEntityViewportClient.h"
#include "Entity/DungeonEntity.h"
#include "SceneManagement.h"
#include "SceneView.h"

bool FEntityGridBrushTool::InputKey(const FInputKeyEventArgs& Args)
{
    if (Args.Key != EKeys::LeftMouseButton) { return false; }
    if (GridStroke.IsSet() && Args.Event == IE_Released) { Finish(false); return true; }
    if (Client.GetTool() != EDungeonEntityTool::Grid || Args.Event != IE_Pressed
        || !Client.Viewport || Client.IsAltPressed() || Client.Viewport->KeyState(EKeys::RightMouseButton)) { return false; }
    if (Client.GetPreview().GetEntity())
    {
        Client.CancelInteraction();
        GridStroke.Emplace(*Client.GetPreview().GetEntity(), Client.GetPreview().GetPart());
        LastPaintedCell.Reset();
        Message = FText::GetEmpty();
        MouseMove(Client.Viewport->GetMouseX(), Client.Viewport->GetMouseY());
    }
    return true;
}

void FEntityGridBrushTool::MouseMove(int32 X, int32 Y)
{
    if (Client.GetTool() != EDungeonEntityTool::Grid || !Client.GetPreview().GetEntity() || !Client.Viewport) { return; }
    HoveredCell.Reset();
    Client.Invalidate();
    const FIntPoint Size = Client.Viewport->GetSizeXY();
    if (X < 0 || Y < 0 || X >= Size.X || Y >= Size.Y) { LastPaintedCell.Reset(); Client.Invalidate(); return; }
    FSceneViewFamilyContext Family(FSceneViewFamily::ConstructionValues(Client.Viewport, Client.GetScene(), Client.EngineShowFlags));
    const FSceneView* View = Client.CalcSceneView(&Family);
    if (!View) { return; }
    FVector Origin, Direction;
    View->DeprojectFVector2D(FVector2D(X, Y), Origin, Direction);
    if (FMath::IsNearlyZero(Direction.Z)) { LastPaintedCell.Reset(); return; }
    const double Distance = -Origin.Z / Direction.Z;
    if (Distance < 0) { LastPaintedCell.Reset(); return; }
    const FVector Position = (Origin + Direction * Distance) / Client.GetCellSize();
    if (!FMath::IsFinite(Position.X) || !FMath::IsFinite(Position.Y)
        || Position.X < -FDungeonCellSet::MaxCoordinate || Position.X >= FDungeonCellSet::MaxCoordinate + 1
        || Position.Y <= -FDungeonCellSet::MaxCoordinate - 1 || Position.Y > FDungeonCellSet::MaxCoordinate) { LastPaintedCell.Reset(); return; }
    const FIntPoint Target(FMath::FloorToInt(Position.X), FMath::CeilToInt(Position.Y));
    HoveredCell = Target;
    if (GridStroke.IsSet())
    {
        FIntPoint Previous = LastPaintedCell.Get(Target);
        const int32 Steps = FMath::Abs(Target.X - Previous.X) + FMath::Abs(Target.Y - Previous.Y);
        // Connect painted cells along shared edges, even when the mouse moves diagonally.
        if (Steps <= 256)
        {
            for (int32 Index = 0; Index < Steps; ++Index)
            {
                if (FMath::Abs(Target.X - Previous.X) >= FMath::Abs(Target.Y - Previous.Y)) { Previous.X += Target.X > Previous.X ? 1 : -1; }
                else { Previous.Y += Target.Y > Previous.Y ? 1 : -1; }
                PaintGridCell(Previous);
            }
        }
        PaintGridCell(Target);
        LastPaintedCell = Target;
    }
    Client.Invalidate();
}

void FEntityGridBrushTool::PaintGridCell(const FIntPoint& Position)
{
    auto& Preview = Client.GetPreview();
    if (GridStroke->Paint(Position, Client.GetGridLayer(), Preview.GetViewGrid(), Message))
    {
        Preview.RefreshCellOverride(Position);
    }
}

void FEntityGridBrushTool::EraseHoveredCell()
{
    if (GridStroke.IsSet() || !Client.CanEditPlacements() || !Client.Viewport) { return; }
    MouseMove(Client.Viewport->GetMouseX(), Client.Viewport->GetMouseY());
    auto& Preview = Client.GetPreview();
    const auto& Grid = Preview.GetViewGrid();
    if (!HoveredCell.IsSet() || !Grid.IsOccupied(HoveredCell.GetValue())) { return; }

    FEntityGridStroke Stroke(*Preview.GetEntity(), Preview.GetPart());
    if (Stroke.Paint(HoveredCell.GetValue(), EDungeonGridLayer::Empty, Grid, Message))
    {
        Stroke.Finish(false, Message);
        Preview.InvalidateEditedGrid();
    }
    Client.Invalidate();
}

void FEntityGridBrushTool::Finish(bool bCancel)
{
    if (!GridStroke.IsSet()) { return; }
    FEntityGridStroke Stroke = MoveTemp(GridStroke.GetValue());
    GridStroke.Reset();
    LastPaintedCell.Reset();
    Stroke.Finish(bCancel, Message);
    Client.GetPreview().InvalidateEditedGrid();
    Client.Invalidate();
}

void FEntityGridBrushTool::DrawCursor(FPrimitiveDrawInterface* PDI) const
{
    const FVector CellExtent(Client.GetCellSize(), Client.GetCellSize(), 0);
    if (Client.GetTool() == EDungeonEntityTool::Grid && HoveredCell.IsSet())
    {
        const FIntPoint Position = HoveredCell.GetValue();
        const FVector Min(Position.X * Client.GetCellSize(), (Position.Y - 1) * Client.GetCellSize(), 3);
        DrawWireBox(PDI, FBox(Min, Min + CellExtent), Client.GetGridLayer() == EDungeonGridLayer::Empty ? FLinearColor::Red : FLinearColor::Green, SDPG_Foreground, 2);
    }
}
