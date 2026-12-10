#pragma once

#include "Services/Entities/EntityEditGesture.h"
#include "Views/Entities/Viewport/EntityViewportTool.h"

class FEntityGridBrushTool final : public FEntityViewportTool
{
public:
    using FEntityViewportTool::FEntityViewportTool;
    bool InputKey(const FInputKeyEventArgs& Args) override;
    void MouseMove(int32 X, int32 Y) override;
    void EraseHoveredCell();
    void MouseLeave() override { LastPaintedCell.Reset(); HoveredCell.Reset(); }
    bool CapturesPointer() const override { return GridStroke.IsSet(); }
    void Cancel() override { Finish(true); }
    void DrawCursor(FPrimitiveDrawInterface* PDI) const;
    FText Message;

private:
    void Finish(bool bCancel);
    void PaintGridCell(const FIntPoint& Position);
    TOptional<FEntityGridStroke> GridStroke;
    TOptional<FIntPoint> HoveredCell;
    TOptional<FIntPoint> LastPaintedCell;
};
