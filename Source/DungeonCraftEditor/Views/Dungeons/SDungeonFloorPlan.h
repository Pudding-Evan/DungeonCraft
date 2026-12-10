#pragma once

#include "Generation/DungeonLayout.h"
#include "Widgets/SLeafWidget.h"

class SDungeonFloorPlan final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonFloorPlan) {}
        SLATE_EVENT(TDelegate<void(int32)>, OnInstanceSelected)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    void SetLayout(const TSharedPtr<const FDungeonLayout>& InLayout);
    void SetSelection(int32 Index);
    void SetShowOpenings(bool bShow);
    void SetShowLabels(bool bShow);
    void FrameAll();
    void FrameSelection();

    virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
    virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
        FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
    virtual void Tick(const FGeometry& Geometry, double CurrentTime, float DeltaTime) override;
    virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override;

private:
    FBox2D GetBounds(int32 InstanceIndex) const;
    void Frame(const FGeometry& Geometry, const FBox2D& Bounds);
    int32 HitInstance(const FVector2D& Position) const;

    TSharedPtr<const FDungeonLayout> Layout;
    TDelegate<void(int32)> OnInstanceSelected;
    FVector2D Pan{FVector2D::ZeroVector};
    FVector2D LastMouse{FVector2D::ZeroVector};
    double Zoom{0.08};
    int32 Selected{INDEX_NONE};
    bool bFramePending{false};
    bool bDragging{false};
    bool bShowOpenings{true};
    bool bShowLabels{true};
};
