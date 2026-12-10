#pragma once

#include "AssetRegistry/AssetData.h"

#include "Services/Entities/DungeonEdgeSnap.h"
#include "Shared/Preview/DungeonElementPreview.h"
#include "Services/Entities/EntityEditGesture.h"
#include "Views/Entities/Viewport/EntityViewportTool.h"

class FEntityElementBrushTool final : public FEntityViewportTool
{
public:
    using FEntityViewportTool::FEntityViewportTool;
    bool InputKey(const FInputKeyEventArgs& Args) override;
    void MouseMove(int32 X, int32 Y) override;
    void MouseLeave() override { LastPaintPosition.Reset(); }
    bool CapturesPointer() const override { return PlacementStroke.IsSet(); }
    void Cancel() override { Finish(true); }
    void SetBrush(const FAssetData& Asset);
    void RotateBrush();
    FTransform UpdatePreview(const FAssetData& Asset, const FVector& Location);
    void ClearPreview();
    void DrawPreview(FPrimitiveDrawInterface* PDI) const;
    const FAssetData& GetAsset() const { return BrushAsset; }
    const FQuat& GetRotation() const { return BrushRotation; }
    FText Message;

private:
    void Finish(bool bCancel);
    void PaintPlacement(const FVector& Location);
    FDungeonElementPreview BrushPreview;
    FSoftObjectPath BrushPreviewAsset;
    FVector BrushGridOffset{FVector::ZeroVector};
    TArray<FDungeonSnapFace> BrushSnapFaces;
    FAssetData BrushAsset;
    TWeakObjectPtr<UDungeonElement> BrushElement;
    FQuat BrushRotation{FQuat::Identity};
    TOptional<FEntityPlacementStroke> PlacementStroke;
    TSet<FIntPoint> PaintedCells;
    FVector PaintGridOffset{FVector::ZeroVector};
    TOptional<FVector> LastPaintPosition;
};
