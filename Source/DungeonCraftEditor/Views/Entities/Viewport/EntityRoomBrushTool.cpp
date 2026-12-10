#include "Views/Entities/Viewport/EntityRoomBrushTool.h"

#include "Views/Entities/Viewport/DungeonEntityViewportClient.h"
#include "Services/Entities/RoomBrush.h"
#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityBuilder.h"
#include "SceneManagement.h"

FIntRect FEntityRoomBrushTool::GetRoomRect() const
{
    const FIntPoint Start = RoomDragStart.Get(RoomHoverCell.Get(FIntPoint::ZeroValue));
    const FIntPoint End = RoomHoverCell.Get(Start);
    return FIntRect(FIntPoint(FMath::Min(Start.X, End.X), FMath::Min(Start.Y, End.Y)),
        FIntPoint(FMath::Max(Start.X, End.X) + 1, FMath::Max(Start.Y, End.Y) + 1));
}

void FEntityRoomBrushTool::MouseMove(int32 X, int32 Y)
{
    if (!Client.IsRoomRectangleTool() || !Client.Viewport) { return; }
    RoomHoverCell.Reset();
    Client.Invalidate();
    const FIntPoint Size = Client.Viewport->GetSizeXY();
    FVector Position;
    if (!Client.IsManualRoom() || X < 0 || Y < 0 || X >= Size.X || Y >= Size.Y
        || !Client.ProjectToPlacementPlane(FVector2D(X, Y), Position)) { return; }
    Position /= Client.GetCellSize();
    if (!FMath::IsFinite(Position.X) || !FMath::IsFinite(Position.Y)
        || Position.X < -FDungeonCellSet::MaxCoordinate + 1 || Position.X >= FDungeonCellSet::MaxCoordinate
        || Position.Y <= -FDungeonCellSet::MaxCoordinate || Position.Y > FDungeonCellSet::MaxCoordinate - 1) { return; }
    RoomHoverCell = FIntPoint(FMath::FloorToInt(Position.X), FMath::CeilToInt(Position.Y));
}

bool FEntityRoomBrushTool::InputKey(const FInputKeyEventArgs& Args)
{
    if (!Client.IsRoomRectangleTool() || !Client.IsManualRoom() || !Client.Viewport) { return false; }
    if (RoomDragStart.IsSet())
    {
        const FKey DragButton = bErasingRoom ? EKeys::RightMouseButton : EKeys::LeftMouseButton;
        const FKey OtherButton = bErasingRoom ? EKeys::LeftMouseButton : EKeys::RightMouseButton;
        if (Args.Key == DragButton && Args.Event == IE_Released)
        {
            MouseMove(Client.Viewport->GetMouseX(), Client.Viewport->GetMouseY());
            EndRectangle(!RoomHoverCell.IsSet());
        }
        else if (Args.Event == IE_Pressed && (Args.Key == EKeys::Escape || Args.Key == OtherButton
            || Args.Key == EKeys::MiddleMouseButton)) { EndRectangle(true); }
        return true;
    }
    if (Args.Event != IE_Pressed || Client.IsAltPressed() || Client.IsCtrlPressed()) { return false; }
    const bool bErase = Args.Key == EKeys::RightMouseButton && Client.IsShiftPressed()
        && !Client.Viewport->KeyState(EKeys::LeftMouseButton) && !Client.Viewport->KeyState(EKeys::MiddleMouseButton);
    const bool bPaint = Args.Key == EKeys::LeftMouseButton && !Client.IsCameraNavigationActive();
    if (!bErase && !bPaint) { return false; }

    Message = FText::GetEmpty();
    if (bPaint && !FDungeonEntityBuilder::ValidateRoomParts(Client.GetPreview().GetEntity()->RoomParts, Client.GetPreview().GetEntity()->CellSize, Message))
    {
        Client.Invalidate();
        return true;
    }
    MouseMove(Client.Viewport->GetMouseX(), Client.Viewport->GetMouseY());
    if (RoomHoverCell.IsSet())
    {
        RoomDragStart = RoomHoverCell;
        bErasingRoom = bErase;
    }
    return true;
}

void FEntityRoomBrushTool::EndRectangle(bool bCancel)
{
    if (!RoomDragStart.IsSet()) { return; }
    const FIntRect Cells = GetRoomRect();
    const bool bErase = bErasingRoom;
    RoomDragStart.Reset();
    bErasingRoom = false;
    if (!bCancel && Client.IsManualRoom() && RoomHoverCell.IsSet())
    {
        Actions.OnApplyRectangle.ExecuteIfBound(Cells, Client.GetPlacementHeight(), bErase, Message);
    }
    Client.Invalidate();
}

void FEntityRoomBrushTool::Draw(FPrimitiveDrawInterface* PDI)
{
    if (!Client.IsRoomRectangleTool() || !Client.IsManualRoom() || PDI->IsHitTesting()) { return; }
    const double Size = Client.GetCellSize();
    if (!RoomHoverCell.IsSet()) { return; }
    const double Z = Client.GetPlacementHeight() + 2;
    const FIntRect Cells = GetRoomRect();
    const FVector Min(Cells.Min.X * Size, (Cells.Min.Y - 1.0) * Size, Z);
    const FVector Max(Cells.Max.X * Size, (Cells.Max.Y - 1.0) * Size, Z);
    const bool bErase = RoomDragStart.IsSet() ? bErasingRoom : Client.IsShiftPressed();
    FDungeonRoomBrushLayout Layout;
    FText Error;
    const bool bValid = !RoomDragStart.IsSet() || bErase || FRoomBrush::BuildLayout(*Client.GetPreview().GetEntity(), Cells,
        Client.GetPlacementHeight(), Client.GetPlacementGroup(), false, Layout, Error);
    DrawWireBox(PDI, FBox(Min, Max), bErase || !bValid ? FLinearColor::Red : FLinearColor(0.1f, 0.8f, 1.0f), SDPG_Foreground, 2);
}

