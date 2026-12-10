#pragma once

#include "EditorViewportClient.h"
#include "Services/Entities/DungeonEdgeSnap.h"
#include "Services/Entities/EntityEditGesture.h"
#include "Views/Entities/Viewport/EntityViewportTool.h"

class FEntitySelectionTool final : public FEntityViewportTool
{
public:
    using FEntityViewportTool::FEntityViewportTool;
    bool InputKey(const FInputKeyEventArgs& Args) override;
    void MouseMove(int32 X, int32 Y) override;
    bool CapturesPointer() const override { return SelectionDragStart.IsSet(); }
    bool IsEditing() const override { return CapturesPointer() || IsTransforming(); }
    bool IsTransforming() const { return TransformDrag.IsSet(); }
    void Cancel() override;
    void ProcessClick(FSceneView& View, HHitProxy* HitProxy, FKey Key, EInputEvent Event, uint32 HitX, uint32 HitY);
    void BeginPlacementTransform();
    void FinishTransform(bool bCancel = false);
    bool InputWidgetDelta(EAxisList::Type CurrentAxis, FVector& Drag, FRotator& Rot, FVector& Scale);
    void DrawMarquee(FCanvas& Canvas) const;

private:
    void SelectAt(HHitProxy* HitProxy, bool bAddToSelection);
    void CancelSelectionDrag();
    FIntRect GetSelectionRect() const;
    void ApplyTransform(uint8 AxisMask, const FQuat& RotationDelta);

    TOptional<FIntPoint> SelectionDragStart;
    FIntPoint SelectionDragEnd{FIntPoint::ZeroValue};
    bool bDraggingSelection{false};
    bool bShiftAddSelection{false};
    TOptional<FVector> MoveDragAnchor;
    int32 MovePlaneAxis{2};
    TOptional<FEntityTransformDrag> TransformDrag;
    FVector StartPivot{FVector::ZeroVector};
    FVector StartGridAnchor{FVector::ZeroVector};
    FQuat StartRotation{FQuat::Identity};
    FVector RawTranslation{FVector::ZeroVector};
    FRotator RawRotation{FRotator::ZeroRotator};
    FVector RawScale{FVector::ZeroVector};
    TArray<FDungeonSnapFace> MovingSnapFaces;
};
