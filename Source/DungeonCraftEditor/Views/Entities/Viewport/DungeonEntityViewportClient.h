#pragma once

#include "Views/Entities/Viewport/EntityViewportActions.h"
#include "Views/Entities/Viewport/EntityViewportPreview.h"
#include "Views/Entities/Viewport/EntitySelectionTool.h"
#include "Views/Entities/Viewport/EntityGridBrushTool.h"
#include "Views/Entities/Viewport/EntityElementBrushTool.h"
#include "Views/Entities/Viewport/EntityRoomBrushTool.h"
#include "Views/Entities/Viewport/EntityOpeningTool.h"

#include "AssetRegistry/AssetData.h"
#include "Models/Entities/DungeonEntityEditorTypes.h"
#include "Views/Entities/Viewport/EntityViewportSnapping.h"
#include "Shared/Preview/DungeonPreviewScene.h"

class UDungeonEntity;

class FDungeonEntityViewportClient final : public FDungeonPreviewViewportClient
{
public:
    FDungeonEntityViewportClient(const TSharedRef<FDungeonPreviewScene>& Scene,
        const TSharedRef<SEditorViewport>& WidgetOwner, const FDungeonEntityViewportActions& InActions);
    virtual ~FDungeonEntityViewportClient() override;
    virtual void AddReferencedObjects(FReferenceCollector& Collector) override;

    void SetEntity(UDungeonEntity* NewEntity, int32 Part = INDEX_NONE, bool bKeepView = false);
    void SetSelection(const TArray<int32>& Indices);
    void UpdatePreview(bool bForceRebuild = false);
    void CancelInteraction();
    void UndoOrRedo(bool bRedo);
    void SetTool(EDungeonEntityTool NewTool);
    bool CanUseTool(EDungeonEntityTool Candidate) const;
    void SetRoomBrushMode(EDungeonRoomBrushMode Mode);
    EDungeonRoomBrushMode GetRoomBrushMode() const { return RoomBrushMode; }
    bool IsPaintTool() const { return Tool == EDungeonEntityTool::RoomBrush && RoomBrushMode == EDungeonRoomBrushMode::Paint; }
    bool IsRoomRectangleTool() const { return Tool == EDungeonEntityTool::RoomBrush && RoomBrushMode == EDungeonRoomBrushMode::Rectangle; }
    bool CanEditPlacements() const { return Preview.CanEditPlacements(); }
    bool IsManualRoom() const { return Preview.IsManualRoom(); }
    UWorld* GetPreviewWorld() const { return SceneOwner->GetWorld(); }
    FText GetBuildError() const { return Preview.GetBuildError(); }
    FText GetPreviewSummary() const { return Preview.GetPreviewSummary(); }
    FText GetOpeningError() const { return OpeningTool.OpeningError; }
    bool IsRemovingOpenings() const { return OpeningTool.bRemoveMode; }
    void SetRemoveOpenings(bool bRemove);
    void SetOpeningWidth(int32 Width) { OpeningTool.OpeningWidth = Width; }
    int32 GetOpeningWidth() const { return OpeningTool.OpeningWidth; }
    void SetBrush(const FAssetData& Asset);
    void SetRoomElement(EDungeonEntityElementSlot Slot, const FAssetData& Asset);
    FAssetData GetRoomElement(EDungeonEntityElementSlot Slot) const;
    FText GetRoomMessage() const { return IsPaintTool() ? ElementBrush.Message : RoomBrush.Message; }
    void SetPlacementGroup(FName GroupName);
    virtual void SetViewportType(ELevelViewportType ViewType) override;
    virtual void RotateViewportType() override;
    bool CanSetView(ELevelViewportType ViewType) const;
    void TogglePerspective();
    void OrbitView(const FVector2D& Delta);
    const FMatrix& GetOrientationMatrix() const { return OrientationMatrix; }
    int32 GetPlacementAxis() const;
    FText GetBrushName() const;
    EDungeonEntityTool GetTool() const { return Tool; }
    bool IsEditing() const { return ActiveTool().IsEditing(); }
    void FocusSelection();
    void FocusAll();
    void ClearCallbacks();

    const FDungeonCellSet& GetWalkCells() const { return Preview.GetWalkCells(); }
    const FDungeonCellSet& GetBorderCells() const { return Preview.GetBorderCells(); }
    const FDungeonCellSet& GetPlacementCells() const { return Preview.GetPlacementCells(); }
    FDungeonCellSet GetOccupiedCells() const { return Preview.GetOccupiedCells(); }
    void SetGridLayer(EDungeonGridLayer Layer);
    EDungeonGridLayer GetGridLayer() const { return GridLayer; }
    FText GetGridMessage() const { return GridBrush.Message; }
    void SetGridWireframe(bool bWireframe);
    bool IsGridWireframe() const { return bGridWireframe; }

    virtual double GetCellSize() const override { return Preview.GetCellSize(); }

    void SetSnapEnabled(bool bEnabled);
    void SetSnapMode(EDungeonSnapMode Mode);
    EDungeonSnapMode GetSnapMode() const { return Snapping.GetMode(); }
    void SetEdgeSnapDistance(double Value) { Snapping.SetEdgeDistance(Value); }
    double GetEdgeSnapDistance() const { return Snapping.GetEdgeDistance(); }
    void SetRotationStep(double Value);
    void SetPlacementHeight(double Value);

    bool ProjectToPlacementPlane(const FVector2D& Pixel, FVector& Location);
    FTransform SetBrushPreview(const FAssetData& Asset, const FVector& Location) { return ElementBrush.UpdatePreview(Asset, Location); }
    void ClearBrushPreview() { ElementBrush.ClearPreview(); }
    bool IsCameraNavigationActive() const;
    bool HandleKey(FKey Key, EInputEvent Event, bool bControl, bool bShift, bool bAlt);

    virtual bool CanSetWidgetMode(UE::Widget::EWidgetMode NewMode) const override;
    virtual void SetWidgetMode(UE::Widget::EWidgetMode NewMode) override;
    virtual UE::Widget::EWidgetMode GetWidgetMode() const override;
    virtual FMatrix GetWidgetCoordSystem() const override;
    virtual FMatrix GetLocalCoordinateSystem() const override;
    virtual ECoordSystem GetWidgetCoordSystemSpace() const override;
    virtual FVector GetWidgetLocation() const override;

    virtual void ProcessClick(FSceneView& View, HHitProxy* HitProxy, FKey Key, EInputEvent Event, uint32 HitX, uint32 HitY) override;
    virtual void TrackingStarted(const FInputEventState& InputState, bool bDraggingWidget, bool bNudge) override;
    virtual bool InputWidgetDelta(FViewport* InViewport, EAxisList::Type CurrentAxis, FVector& Drag, FRotator& Rot, FVector& Scale) override;
    virtual void TrackingStopped() override;
    virtual bool InputKey(const FInputKeyEventArgs& Args) override;
    virtual bool InputAxis(const FInputKeyEventArgs& Args) override;
    virtual void MouseMove(FViewport* InViewport, int32 X, int32 Y) override;
    virtual void CapturedMouseMove(FViewport* InViewport, int32 X, int32 Y) override;
    virtual void MouseLeave(FViewport* InViewport) override;
    virtual void Deactivated(FViewport* InViewport, const FWindowActivateEvent& Event) override;
    virtual void LostFocus(FViewport* InViewport) override;
    virtual void Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI) override;
    virtual void DrawCanvas(FViewport& InViewport, FSceneView& View, FCanvas& Canvas) override;

    bool HasEntity() const { return Preview.GetEntity() != nullptr; }
    bool IsSnapEnabled() const { return Snapping.IsEnabled(); }
    UE::Widget::EWidgetMode GetTransformMode() const { return TransformMode; }
    double GetRotationStep() const { return RotationStep; }
    void RotateBrush();
    double GetPlacementHeight() const { return PlacementHeight; }
    int32 GetMissingPreviewCount() const { return Preview.GetMissingPreviewCount(); }

    FEntityViewportSnapping& GetSnapping() { return Snapping; }
    FEntityViewportPreview& GetPreview() { return Preview; }
    const TArray<int32>& GetSelection() const { return Selection; }
    void SelectFromTool(const TArray<int32>& Indices);
    FName GetPlacementGroup() const { return PlacementGroup; }
    bool ProjectToPlane(const FVector2D& Pixel, int32 Axis, double Height, FVector& Location);
    FQuat GetActiveRotation() const;
    using FEditorViewportClient::StopTracking;
    using FEditorViewportClient::ApplyDeltaToRotateWidget;

private:
    FEntityViewportTool& ActiveTool();
    const FEntityViewportTool& ActiveTool() const;
    bool UsesXYPlane() const;
    struct FSavedView
    {
        FVector Location{FVector::ZeroVector};
        FRotator Rotation{FRotator::ZeroRotator};
        FVector LookAt{FVector::ZeroVector};
        float OrthoZoom{0};
    };

    FDungeonEntityViewportActions Actions;
    FEntityViewportPreview Preview;
    FEntityViewportSnapping Snapping;
    bool bSnapOnShiftRelease{false};
    FEntitySelectionTool Select{*this};
    FEntityElementBrushTool ElementBrush{*this};
    FEntityRoomBrushTool RoomBrush{*this, Actions};
    FEntityGridBrushTool GridBrush{*this};
    FEntityOpeningTool OpeningTool{*this, Actions};
    TArray<int32> Selection;
    FName PlacementGroup;
    EDungeonEntityTool Tool{EDungeonEntityTool::Select};
    EDungeonRoomBrushMode RoomBrushMode{EDungeonRoomBrushMode::Paint};

    EDungeonGridLayer GridLayer{EDungeonGridLayer::Walk};
    bool bGridWireframe{false};
    UE::Widget::EWidgetMode TransformMode{UE::Widget::WM_Translate};
    TMap<ELevelViewportType, FSavedView> SavedViews;
    FMatrix OrientationMatrix{FMatrix::Identity};
    ELevelViewportType LastOrthoView{LVT_OrthoXY};
    double RotationStep{90};
    double PlacementHeight{0};
};
