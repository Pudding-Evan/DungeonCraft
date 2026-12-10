#pragma once

#include "Views/Entities/Viewport/EntityViewportTool.h"

struct FDungeonEntityViewportActions;

class FEntityOpeningTool final : public FEntityViewportTool
{
public:
    FEntityOpeningTool(FDungeonEntityViewportClient& InClient, const FDungeonEntityViewportActions& InActions)
        : FEntityViewportTool(InClient), Actions(InActions) {}
    bool InputKey(const FInputKeyEventArgs& Args) override;
    void MouseMove(int32 X, int32 Y) override;
    void MouseLeave() override { HoverPoint.Reset(); }
    void DrawOpenings(FPrimitiveDrawInterface* PDI) const;
    FText OpeningError;
    bool bRemoveMode{false};
    int32 OpeningWidth{1};

private:
    const FDungeonEntityViewportActions& Actions;
    TOptional<FVector2D> HoverPoint;
    int32 FindOpening(const FVector2D& Point) const;
    void EditOpening(const FVector2D& Pixel, bool bRemove);
};
