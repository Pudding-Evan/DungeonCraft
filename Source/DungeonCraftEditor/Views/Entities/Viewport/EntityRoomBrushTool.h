#pragma once

#include "Views/Entities/Viewport/EntityViewportActions.h"
#include "Views/Entities/Viewport/EntityViewportTool.h"

class FEntityRoomBrushTool final : public FEntityViewportTool
{
public:
    FEntityRoomBrushTool(FDungeonEntityViewportClient& InClient, const FDungeonEntityViewportActions& InActions)
        : FEntityViewportTool(InClient), Actions(InActions) {}
    bool InputKey(const FInputKeyEventArgs& Args) override;
    void MouseMove(int32 X, int32 Y) override;
    void MouseLeave() override { RoomHoverCell.Reset(); }
    bool CapturesPointer() const override { return RoomDragStart.IsSet(); }
    void Cancel() override { EndRectangle(true); }
    void Draw(FPrimitiveDrawInterface* PDI);
    FText Message;

private:
    const FDungeonEntityViewportActions& Actions;
    FIntRect GetRoomRect() const;
    void EndRectangle(bool bCancel);
    TOptional<FIntPoint> RoomDragStart;
    TOptional<FIntPoint> RoomHoverCell;
    bool bErasingRoom{false};
};
