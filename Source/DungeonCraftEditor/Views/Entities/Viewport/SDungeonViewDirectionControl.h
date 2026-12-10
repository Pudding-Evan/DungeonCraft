#pragma once

#include "Widgets/SLeafWidget.h"

class FDungeonEntityViewportClient;

class SDungeonViewDirectionControl final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonViewDirectionControl) {}
        SLATE_ARGUMENT(TWeakPtr<FDungeonEntityViewportClient>, ViewportClient)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
    virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
        FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
    virtual void Tick(const FGeometry& Geometry, double Time, float DeltaTime) override;
    virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual void OnMouseLeave(const FPointerEvent& Event) override;
    virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override;

private:
    struct FDirection
    {
        FVector2D Position{FVector2D::ZeroVector};
        double Depth{0};
        int32 Index{INDEX_NONE};
    };
    TArray<FDirection> GetDirections() const;
    int32 HitDirection(const FVector2D& Position) const;
    TWeakPtr<FDungeonEntityViewportClient> Client;
    FVector2D MouseDown{FVector2D::ZeroVector};
    FVector2D LastMouse{FVector2D::ZeroVector};
    int32 Pressed{INDEX_NONE};
    int32 Hovered{INDEX_NONE};
    bool bOrbiting{false};
};
