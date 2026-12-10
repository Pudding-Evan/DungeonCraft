#include "Views/Entities/Viewport/DungeonEntityViewportClient.h"

#include "AssetEditorModeManager.h"
#include "CameraController.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Editor.h"
#include "Element/DungeonElement.h"
#include "Engine/Engine.h"
#include "Entity/DungeonEntity.h"
#include "GameFramework/Actor.h"
#include "SceneManagement.h"
#include "Services/DungeonAssetMetadata.h"
#include "Services/Entities/EntityPartSlots.h"
#include "UnrealWidget.h"

FDungeonEntityViewportClient::FDungeonEntityViewportClient(const TSharedRef<FDungeonPreviewScene>& Scene,
    const TSharedRef<SEditorViewport>& WidgetOwner, const FDungeonEntityViewportActions& InActions)
    : FDungeonPreviewViewportClient(Scene, WidgetOwner)
    , Actions(InActions)
{
    GetModeTools()->SetSupportsViewportITF(false);
    // The legacy widget is driven by this client, not a global level-editor mode.
    Widget->SetUsesEditorModeTools(nullptr);
    Widget->SetSnapEnabled(false);
    EngineShowFlags.SetModeWidgets(true);
    bDrawAxes = false;
    SetViewRotation(FRotator(-35, -135, 0));
}

FDungeonEntityViewportClient::~FDungeonEntityViewportClient()
{
    ClearCallbacks();
    CancelInteraction();
}

void FDungeonEntityViewportClient::AddReferencedObjects(FReferenceCollector& Collector)
{
    FDungeonPreviewViewportClient::AddReferencedObjects(Collector);
    Preview.AddReferencedObjects(Collector);
}

FEntityViewportTool& FDungeonEntityViewportClient::ActiveTool()
{
    switch (Tool)
    {
    case EDungeonEntityTool::Grid: return GridBrush;
    case EDungeonEntityTool::Openings: return OpeningTool;
    case EDungeonEntityTool::RoomBrush:
        if (IsRoomRectangleTool()) { return RoomBrush; }
        return ElementBrush;
    default: return Select;
    }
}

const FEntityViewportTool& FDungeonEntityViewportClient::ActiveTool() const
{
    return const_cast<FDungeonEntityViewportClient*>(this)->ActiveTool();
}

void FDungeonEntityViewportClient::SetEntity(UDungeonEntity* NewEntity, int32 Part, bool bKeepView)
{
    CancelInteraction();
    Preview.SetEntity(NewEntity, Part);
    if (bKeepView)
    {
        Selection.Reset();
        Preview.Update(GetPreviewWorld(), false);
        Invalidate();
        return;
    }
    SetRemoveOpenings(false);
    RoomBrush.Message = ElementBrush.Message = FText::GetEmpty();
    if (!IsManualRoom()) { RoomBrushMode = EDungeonRoomBrushMode::Paint; }
    if (!CanUseTool(Tool)) { Tool = EDungeonEntityTool::Select; }
    PlacementGroup = NAME_None;
    Selection.Reset();
    SavedViews.Reset();
    UpdatePreview();
    FocusAll();
}

void FDungeonEntityViewportClient::SetSelection(const TArray<int32>& Indices)
{
    if (!CanEditPlacements() || Selection == Indices)
    {
        return;
    }
    CancelInteraction();
    Selection = Indices;
    Selection.RemoveAll([this](int32 Index) { return !Preview.GetEntity() || !Preview.GetEntity()->GetPlacements(Preview.GetPart()).IsValidIndex(Index); });
    Invalidate();
}

void FDungeonEntityViewportClient::SelectFromTool(const TArray<int32>& Indices)
{
    SetSelection(Indices);
    Actions.OnSelectionChanged.ExecuteIfBound(Selection);
}

void FDungeonEntityViewportClient::UpdatePreview(bool bForceRebuild)
{
    if (!CanUseTool(Tool)) { SetTool(EDungeonEntityTool::Select); }
    Preview.Update(GetPreviewWorld(), bForceRebuild);
    Selection.RemoveAll([this](int32 Index) { return !Preview.GetItems().IsValidIndex(Index); });
    Invalidate();
}

void FDungeonEntityViewportClient::CancelInteraction()
{
    bSnapOnShiftRelease = false;
    ActiveTool().Cancel();
    ActiveTool().MouseLeave();
    ClearBrushPreview();
}

void FDungeonEntityViewportClient::UndoOrRedo(bool bRedo)
{
    if (IsEditing()) { CancelInteraction(); }
    else if (bRedo) { GEditor->RedoTransaction(); }
    else { GEditor->UndoTransaction(); }
}

void FDungeonEntityViewportClient::SetRemoveOpenings(bool bRemove)
{
    OpeningTool.bRemoveMode = bRemove;
    OpeningTool.OpeningError = FText::GetEmpty();
    Invalidate();
}

void FDungeonEntityViewportClient::RotateBrush()
{
    ElementBrush.RotateBrush();
}

void FDungeonEntityViewportClient::TrackingStopped()
{
    Select.FinishTransform();
}

void FDungeonEntityViewportClient::ProcessClick(FSceneView& View, HHitProxy* HitProxy, FKey Key, EInputEvent Event, uint32 HitX, uint32 HitY)
{
    Select.ProcessClick(View, HitProxy, Key, Event, HitX, HitY);
}

bool FDungeonEntityViewportClient::InputWidgetDelta(FViewport* InViewport, EAxisList::Type CurrentAxis, FVector& Drag, FRotator& Rot, FVector& Scale)
{
    return Select.InputWidgetDelta(CurrentAxis, Drag, Rot, Scale);
}

void FDungeonEntityViewportClient::SetRoomElement(EDungeonEntityElementSlot Slot, const FAssetData& Asset)
{
    if (IsManualRoom()) { Actions.OnSetRoomElement.ExecuteIfBound(Asset, Slot, GetPreviewWorld()); }
}

void FDungeonEntityViewportClient::MouseLeave(FViewport* InViewport)
{
    ActiveTool().MouseLeave();
    ClearBrushPreview();
    FEditorViewportClient::MouseLeave(InViewport);
}

bool FDungeonEntityViewportClient::InputAxis(const FInputKeyEventArgs& Args)
{
    return ActiveTool().CapturesPointer() || FEditorViewportClient::InputAxis(Args);
}

void FDungeonEntityViewportClient::SetBrush(const FAssetData& Asset)
{
    CancelInteraction();
    ElementBrush.SetBrush(Asset);
    RoomBrush.Message = FText::GetEmpty();
    Invalidate();
}

bool FDungeonEntityViewportClient::InputKey(const FInputKeyEventArgs& Args)
{
    const bool bRectangleErase = IsRoomRectangleTool() && IsShiftPressed() && !IsAltPressed() && !IsCtrlPressed()
        && !IsEditing() && Viewport && !Viewport->KeyState(EKeys::LeftMouseButton) && !Viewport->KeyState(EKeys::MiddleMouseButton);
    const bool bAltDrag = (Args.Key == EKeys::LeftAlt || Args.Key == EKeys::RightAlt)
        && IsEditing() && Viewport && Viewport->KeyState(EKeys::LeftMouseButton);
    if (Args.Event == IE_Pressed && (bAltDrag || (Args.Key == EKeys::RightMouseButton && !bRectangleErase)
        || Args.Key == EKeys::MiddleMouseButton || (Args.Key == EKeys::LeftMouseButton && IsAltPressed())))
    {
        CancelInteraction();
        if (bAltDrag && !IsTracking())
        {
            // UE never saw the left press that started the brush stroke.
            FInputKeyEventArgs CameraPress = Args;
            CameraPress.Key = EKeys::LeftMouseButton;
            return FEditorViewportClient::InputKey(CameraPress);
        }
        return FEditorViewportClient::InputKey(Args);
    }
    // The selection tool handles Shift during a direct drag so it can update the snap guide or marquee.
    const bool bDragShift = Select.CapturesPointer() && (Args.Key == EKeys::LeftShift || Args.Key == EKeys::RightShift);
    if (!bDragShift && HandleKey(Args.Key, Args.Event, IsCtrlPressed(), IsShiftPressed(), IsAltPressed())) { return true; }
    if (Tool == EDungeonEntityTool::Select || IsRoomRectangleTool() || !IsCameraNavigationActive())
    {
        if (ActiveTool().InputKey(Args)) { return true; }
    }
    return FEditorViewportClient::InputKey(Args);
}

void FDungeonEntityViewportClient::MouseMove(FViewport* InViewport, int32 X, int32 Y)
{
    if (!Select.CapturesPointer()) { FEditorViewportClient::MouseMove(InViewport, X, Y); }
    if (!IsCameraNavigationActive()) { ActiveTool().MouseMove(X, Y); }
}

void FDungeonEntityViewportClient::CapturedMouseMove(FViewport* InViewport, int32 X, int32 Y)
{
    if (ActiveTool().CapturesPointer()) { ActiveTool().MouseMove(X, Y); return; }
    FEditorViewportClient::CapturedMouseMove(InViewport, X, Y);
    if (IsPaintTool()) { ElementBrush.MouseMove(X, Y); }
}

void FDungeonEntityViewportClient::Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI)
{
    FDungeonPreviewViewportClient::Draw(View, PDI);
    if (Tool == EDungeonEntityTool::Grid)
    {
        for (EDungeonGridLayer Layer : {EDungeonGridLayer::Walk, EDungeonGridLayer::Border, EDungeonGridLayer::Placement})
        {
            Preview.DrawGrid(View, PDI, Layer, bGridWireframe);
        }
        if (!PDI->IsHitTesting()) { GridBrush.DrawCursor(PDI); }
    }
    RoomBrush.Draw(PDI);
    OpeningTool.DrawOpenings(PDI);
    // Visual overlays must not replace the element and gizmo hit proxies used for picking.
    if (PDI->IsHitTesting())
    {
        return;
    }
    Snapping.Draw(PDI);
    const double AxisLength = FMath::Clamp(GetCellSize() * 0.75, 30.0, 200.0);
    PDI->DrawLine(FVector::ZeroVector, FVector(AxisLength, 0, 0), FLinearColor::Red, SDPG_Foreground, 2);
    PDI->DrawLine(FVector::ZeroVector, FVector(0, AxisLength, 0), FLinearColor::Green, SDPG_Foreground, 2);
    PDI->DrawLine(FVector::ZeroVector, FVector(0, 0, AxisLength), FLinearColor::Blue, SDPG_Foreground, 2);
    DrawWireBox(PDI, FBox(FVector(-3), FVector(3)), FLinearColor::White, SDPG_Foreground);
    for (int32 Index : Selection)
    {
        if (Preview.GetItems().IsValidIndex(Index))
        {
            const FBox SelectedBounds = Preview.GetItems()[Index]->GetBounds();
            if (SelectedBounds.IsValid)
            {
                DrawWireBox(PDI, SelectedBounds, FLinearColor(1, 0.6f, 0.05f), SDPG_Foreground, 1.5f);
            }
        }
    }
    ElementBrush.DrawPreview(PDI);
}

void FDungeonEntityViewportClient::DrawCanvas(FViewport& InViewport, FSceneView& View, FCanvas& Canvas)
{
    FEditorViewportClient::DrawCanvas(InViewport, View, Canvas);
    OrientationMatrix = View.ViewMatrices.GetWorldToView().RemoveTranslation();
    FVector2D Pixel;
    if (View.WorldToPixel(FVector::ZeroVector, Pixel))
    {
        FCanvasTextItem Label(Pixel / Canvas.GetDPIScale() + FVector2D(8, 8), FText::FromString(TEXT("Origin (0, 0, 0)")), GEngine->GetSmallFont(), FLinearColor::White);
        Label.EnableShadow(FLinearColor::Black);
        Canvas.DrawItem(Label);
    }
    Select.DrawMarquee(Canvas);
}

bool FDungeonEntityViewportClient::CanUseTool(EDungeonEntityTool Candidate) const
{
    if (Candidate == EDungeonEntityTool::Select) { return true; }
    if (Candidate == EDungeonEntityTool::Openings) { return IsManualRoom(); }
    return CanEditPlacements();
}

FAssetData FDungeonEntityViewportClient::GetRoomElement(EDungeonEntityElementSlot Slot) const
{
    if (!IsValid(Preview.GetEntity())) { return {}; }
    const FDungeonElementPlacement* Part = FEntityPartSlots::GetRoomPart(Preview.GetEntity()->RoomParts, Slot);
    return Part && IsValid(Part->Element.Get()) ? FAssetData(Part->Element.Get()) : FAssetData();
}

void FDungeonEntityViewportClient::SetTool(EDungeonEntityTool NewTool)
{
    if (Tool != NewTool && CanUseTool(NewTool))
    {
        CancelInteraction();
        Tool = NewTool;
        if (Tool == EDungeonEntityTool::Openings) { SetRemoveOpenings(false); }
        if (Tool == EDungeonEntityTool::Openings || (UsesXYPlane() && IsOrtho() && GetViewportType() != LVT_OrthoXY))
        {
            SetViewportType(LVT_OrthoXY);
        }
        if (Tool == EDungeonEntityTool::Grid)
        {
            UpdatePreview();
        }
        Invalidate();
    }
}

void FDungeonEntityViewportClient::SetRoomBrushMode(EDungeonRoomBrushMode Mode)
{
    if (!CanUseTool(EDungeonEntityTool::RoomBrush) || (Mode == EDungeonRoomBrushMode::Rectangle && !IsManualRoom())) { return; }
    if (RoomBrushMode == Mode)
    {
        SetTool(EDungeonEntityTool::RoomBrush);
        return;
    }
    CancelInteraction();
    RoomBrushMode = Mode;
    RoomBrush.Message = FText::GetEmpty();
    if (Tool != EDungeonEntityTool::RoomBrush) { SetTool(EDungeonEntityTool::RoomBrush); }
    else
    {
        if (UsesXYPlane() && IsOrtho()) { SetViewportType(LVT_OrthoXY); }
        Invalidate();
    }
}

bool FDungeonEntityViewportClient::UsesXYPlane() const
{
    return Tool == EDungeonEntityTool::Grid || IsRoomRectangleTool() || Tool == EDungeonEntityTool::Openings;
}

void FDungeonEntityViewportClient::SetPlacementGroup(FName GroupName)
{
    PlacementGroup = GroupName;
}

FText FDungeonEntityViewportClient::GetBrushName() const
{
    return ElementBrush.GetAsset().IsValid() ? FElementAssetMetadata::GetName(ElementBrush.GetAsset())
        : FText::FromString(TEXT("None"));
}

void FDungeonEntityViewportClient::SetGridLayer(EDungeonGridLayer Layer)
{
    CancelInteraction();
    GridLayer = Layer;
    Invalidate();
}

void FDungeonEntityViewportClient::SetGridWireframe(bool bWireframe)
{
    bGridWireframe = bWireframe;
    Invalidate();
}

void FDungeonEntityViewportClient::ClearCallbacks()
{
    Actions = FDungeonEntityViewportActions();
}

void FDungeonEntityViewportClient::SetSnapEnabled(bool bEnabled)
{
    // Keep the current drag and transaction active when Shift changes snapping.
    Snapping.SetEnabled(bEnabled);
    Invalidate();
}

void FDungeonEntityViewportClient::SetRotationStep(double Value)
{
    if (!FMath::IsFinite(Value))
    {
        return;
    }
    CancelInteraction();
    RotationStep = FMath::Clamp(Value, 1.0, 180.0);
}

void FDungeonEntityViewportClient::SetPlacementHeight(double Value)
{
    if (!FMath::IsFinite(Value))
    {
        return;
    }
    CancelInteraction();
    PlacementHeight = Value;
    Invalidate();
}

bool FDungeonEntityViewportClient::ProjectToPlacementPlane(const FVector2D& Pixel, FVector& Location)
{
    return ProjectToPlane(Pixel, GetPlacementAxis(), Tool == EDungeonEntityTool::Openings ? 0 : PlacementHeight, Location);
}

bool FDungeonEntityViewportClient::ProjectToPlane(const FVector2D& Pixel, int32 Axis, double Height, FVector& Location)
{
    if (!Viewport || Viewport->GetSizeXY().X <= 0 || Viewport->GetSizeXY().Y <= 0)
    {
        return false;
    }
    FSceneViewFamilyContext Family(FSceneViewFamily::ConstructionValues(Viewport, GetScene(), EngineShowFlags));
    const FSceneView* View = CalcSceneView(&Family);
    if (!View)
    {
        return false;
    }
    FVector Origin, Direction;
    View->DeprojectFVector2D(Pixel, Origin, Direction);
    if (FMath::Abs(Direction[Axis]) < 0.001)
    {
        return false;
    }
    const double Distance = (Height - Origin[Axis]) / Direction[Axis];
    if (Distance < 0)
    {
        return false;
    }
    Location = Origin + Direction * Distance;
    Location[Axis] = Height;
    return true;
}

bool FDungeonEntityViewportClient::IsCameraNavigationActive() const
{
    if (!Viewport || IsEditing()) { return false; }
    // Modifier keys must not turn a camera drag into an editing shortcut.
    return Viewport->KeyState(EKeys::RightMouseButton) || Viewport->KeyState(EKeys::MiddleMouseButton)
        || (Viewport->KeyState(EKeys::LeftMouseButton) && (IsAltPressed() || IsTracking()))
        || (IsPerspective() && IsFlightCameraActive());
}

bool FDungeonEntityViewportClient::HandleKey(FKey Key, EInputEvent Event, bool bControl, bool bShift, bool bAlt)
{
    const bool bShiftKey = Key == EKeys::LeftShift || Key == EKeys::RightShift;
    if (bShiftKey && Event == IE_Released && bSnapOnShiftRelease)
    {
        if (!bShift)
        {
            bSnapOnShiftRelease = false;
            SetSnapEnabled(!IsSnapEnabled());
        }
        return true;
    }
    if (Event != IE_Pressed && Event != IE_DoubleClick) { return false; }
    bSnapOnShiftRelease = false;
    if (Key.IsMouseButton() || Event == IE_DoubleClick || IsCameraNavigationActive()) { return false; }
    if (!bAlt && !bShift && (Key == EKeys::NumPadOne || Key == EKeys::NumPadThree || Key == EKeys::NumPadSeven || Key == EKeys::NumPadFive))
    {
        if (Key == EKeys::NumPadFive) { TogglePerspective(); }
        else if (Key == EKeys::NumPadOne) { SetViewportType(bControl ? LVT_OrthoNegativeXZ : LVT_OrthoXZ); }
        else if (Key == EKeys::NumPadThree) { SetViewportType(bControl ? LVT_OrthoYZ : LVT_OrthoNegativeYZ); }
        else { SetViewportType(bControl ? LVT_OrthoNegativeXY : LVT_OrthoXY); }
        return true;
    }
    if (bShiftKey && !bControl && !bAlt)
    {
        if (Tool == EDungeonEntityTool::Select && IsManualRoom() && !Select.IsTransforming())
        {
            // A mouse or key press consumes the pending tap when Shift is used as a modifier.
            bSnapOnShiftRelease = true;
        }
        else if (!UsesXYPlane())
        {
            SetSnapEnabled(!IsSnapEnabled());
        }
        return true;
    }
    if (Key == EKeys::Escape && IsEditing())
    {
        CancelInteraction();
        return true;
    }
    if (Key == EKeys::Escape && UsesXYPlane())
    {
        SetTool(EDungeonEntityTool::Select);
        return true;
    }
    if (bControl)
    {
        if (Key == EKeys::Z || Key == EKeys::Y)
        {
            UndoOrRedo(Key == EKeys::Y || bShift);
            return true;
        }
        if (Key == EKeys::D)
        {
            if (Tool == EDungeonEntityTool::Grid) { return true; }
            CancelInteraction();
            Actions.OnDuplicate.ExecuteIfBound();
            return true;
        }
        if (Key == EKeys::S)
        {
            CancelInteraction();
            Actions.OnSave.ExecuteIfBound();
            return true;
        }
    }
    if (bControl || bShift || bAlt) { return false; }
    if (Key == EKeys::Delete)
    {
        if (Tool == EDungeonEntityTool::Grid) { GridBrush.EraseHoveredCell(); return true; }
        CancelInteraction();
        Actions.OnDelete.ExecuteIfBound();
        return true;
    }
    if (Key == EKeys::F)
    {
        FocusSelection();
        return true;
    }
    if (Key == EKeys::Home)
    {
        FocusAll();
        return true;
    }
    if (!CanEditPlacements()) { return false; }
    if (Key == EKeys::O)
    {
        SetTool(EDungeonEntityTool::Grid);
        return true;
    }
    if (Key == EKeys::B)
    {
        SetRoomBrushMode(EDungeonRoomBrushMode::Paint);
        return true;
    }
    if (Key == EKeys::R && IsPaintTool())
    {
        RotateBrush();
        return true;
    }
    if (Tool == EDungeonEntityTool::Select && (Key == EKeys::W || Key == EKeys::E || Key == EKeys::R))
    {
        const auto Mode = Key == EKeys::W ? UE::Widget::WM_Translate : Key == EKeys::E ? UE::Widget::WM_Rotate : UE::Widget::WM_Scale;
        if (TransformMode != Mode) { SetWidgetMode(Mode); }
        return true;
    }
    return false;
}

bool FDungeonEntityViewportClient::CanSetWidgetMode(UE::Widget::EWidgetMode NewMode) const
{
    return NewMode == UE::Widget::WM_Translate || NewMode == UE::Widget::WM_Rotate || NewMode == UE::Widget::WM_Scale;
}

void FDungeonEntityViewportClient::SetWidgetMode(UE::Widget::EWidgetMode NewMode)
{
    if (CanSetWidgetMode(NewMode))
    {
        CancelInteraction();
        SetTool(EDungeonEntityTool::Select);
        TransformMode = NewMode;
        Invalidate();
    }
}

UE::Widget::EWidgetMode FDungeonEntityViewportClient::GetWidgetMode() const
{
    return Tool == EDungeonEntityTool::Select && Preview.GetEntity() && !Selection.IsEmpty() ? TransformMode : UE::Widget::WM_None;
}

FMatrix FDungeonEntityViewportClient::GetWidgetCoordSystem() const
{
    return TransformMode == UE::Widget::WM_Scale ? GetLocalCoordinateSystem() : FMatrix::Identity;
}

FMatrix FDungeonEntityViewportClient::GetLocalCoordinateSystem() const { return FTransform(GetActiveRotation()).ToMatrixNoScale(); }

ECoordSystem FDungeonEntityViewportClient::GetWidgetCoordSystemSpace() const
{
    return TransformMode == UE::Widget::WM_Scale ? COORD_Local : COORD_World;
}

FVector FDungeonEntityViewportClient::GetWidgetLocation() const
{
    if (Preview.GetEntity())
    {
        // Use the active placement as the pivot so grouped pieces stay on the same grid.
        for (int32 Offset = Selection.Num() - 1; Offset >= 0; --Offset)
        {
            const int32 Index = Selection[Offset];
            if (Preview.GetEntity()->GetPlacements(Preview.GetPart()).IsValidIndex(Index))
            {
                return Preview.GetEntity()->GetPlacements(Preview.GetPart())[Index].LocalTransform.GetLocation();
            }
        }
    }
    return FVector::ZeroVector;
}

void FDungeonEntityViewportClient::TrackingStarted(const FInputEventState& InputState, bool bDraggingWidget, bool bNudge)
{
    if (Tool != EDungeonEntityTool::Select || !bDraggingWidget || !Preview.GetEntity() || Selection.IsEmpty())
    {
        return;
    }
    CancelInteraction();
    Select.BeginPlacementTransform();
}

FQuat FDungeonEntityViewportClient::GetActiveRotation() const
{
    if (Preview.GetEntity() && !Selection.IsEmpty() && Preview.GetEntity()->GetPlacements(Preview.GetPart()).IsValidIndex(Selection.Last()))
    {
        return Preview.GetEntity()->GetPlacements(Preview.GetPart())[Selection.Last()].LocalTransform.GetRotation();
    }
    return FQuat::Identity;
}

void FDungeonEntityViewportClient::FocusSelection()
{
    CancelInteraction();
    if (Tool == EDungeonEntityTool::Grid && !Preview.GetOccupiedCells().Positions.IsEmpty())
    {
        const FIntRect Range = Preview.GetOccupiedCells().GetBounds();
        const FBox Bounds(FVector(Range.Min.X * GetCellSize(), (Range.Min.Y - 1) * GetCellSize(), 0),
            FVector(Range.Max.X * GetCellSize(), (Range.Max.Y - 1) * GetCellSize(), 0));
        FocusViewportOnBox(Bounds.ExpandBy(GetCellSize() * 0.5), true);
        Invalidate();
        return;
    }
    if (Selection.IsEmpty())
    {
        FocusAll();
        return;
    }
    const FBox Bounds = Preview.GetBounds(&Selection);
    if (Bounds.IsValid)
    {
        FocusViewportOnBox(Bounds.ExpandBy(GetCellSize() * 0.25), true);
        Invalidate();
    }
}

void FDungeonEntityViewportClient::FocusAll()
{
    CancelInteraction();
    FBox Bounds = Preview.GetBounds();
    Bounds += FVector::ZeroVector;
    if (Tool == EDungeonEntityTool::Grid && !Preview.GetOccupiedCells().Positions.IsEmpty())
    {
        const FIntRect Range = Preview.GetOccupiedCells().GetBounds();
        Bounds += FVector(Range.Min.X * GetCellSize(), (Range.Min.Y - 1) * GetCellSize(), 0);
        Bounds += FVector(Range.Max.X * GetCellSize(), (Range.Max.Y - 1) * GetCellSize(), 0);
    }
    FocusViewportOnBox(Bounds.ExpandBy(GetCellSize()), true);
    Invalidate();
}

bool FDungeonEntityViewportClient::CanSetView(ELevelViewportType ViewType) const
{
    return !UsesXYPlane() || ViewType == LVT_Perspective || ViewType == LVT_OrthoXY;
}

void FDungeonEntityViewportClient::TogglePerspective()
{
    if (IsPerspective())
    {
        SetViewportType(CanSetView(LastOrthoView) ? LastOrthoView : LVT_OrthoXY);
    }
    else
    {
        LastOrthoView = GetViewportType();
        SetViewportType(LVT_Perspective);
    }
}

void FDungeonEntityViewportClient::OrbitView(const FVector2D& Delta)
{
    CancelInteraction();
    if (!IsPerspective())
    {
        LastOrthoView = GetViewportType();
        const FVector Target = GetViewLocation();
        const FMatrix Basis = OrientationMatrix;
        SetViewportType(LVT_Perspective);
        SetLookAtLocation(Target);
        // View space +Z points into the scene in UE's projection matrices.
        SetViewRotation(Basis.InverseTransformVector(FVector(0, 0, 1)).Rotation());
    }
    ToggleOrbitCamera(false);
    const FVector Target = GetLookAtLocation();
    const double Distance = FMath::Max(100.0, FVector::Distance(GetViewLocation(), Target));
    FRotator Rotation = GetViewRotation();
    Rotation.Yaw += Delta.X * 0.5;
    Rotation.Pitch = FMath::Clamp(Rotation.Pitch - Delta.Y * 0.5, -89.9, 89.9);
    Rotation.Roll = 0;
    SetViewRotation(Rotation);
    SetViewLocation(Target - Rotation.Vector() * Distance);
    SetLookAtLocation(Target);
    Invalidate();
}

void FDungeonEntityViewportClient::SetViewportType(ELevelViewportType ViewType)
{
    if (ViewType == GetViewportType()
        || !CanSetView(ViewType))
    {
        return;
    }
    CancelInteraction();
    StopTracking();

    // Orbit mode stores a different rotation; save a regular camera transform before switching.
    ToggleOrbitCamera(false);
    SavedViews.Add(GetViewportType(), FSavedView{ GetViewLocation(), GetViewRotation(), GetLookAtLocation(), GetOrthoZoom() });
    GetCameraController()->ResetVelocity();
    FEditorViewportClient::SetViewportType(ViewType);
    if (ViewType != LVT_Perspective) { LastOrthoView = ViewType; }
    if (const FSavedView* SavedView = SavedViews.Find(ViewType))
    {
        SetViewLocation(SavedView->Location);
        SetViewRotation(SavedView->Rotation);
        SetLookAtLocation(SavedView->LookAt);
        SetOrthoZoom(SavedView->OrthoZoom);
    }
    else
    {
        // Frame each view once for this entity, then keep its pan and zoom.
        FocusAll();
    }
    Invalidate();
}

void FDungeonEntityViewportClient::RotateViewportType()
{
    if (UsesXYPlane())
    {
        SetViewportType(IsPerspective() ? LVT_OrthoXY : LVT_Perspective);
        return;
    }
    const ELevelViewportType Views[] = { LVT_Perspective, LVT_OrthoXY, LVT_OrthoXZ, LVT_OrthoYZ };
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Views); ++Index)
    {
        if (GetViewportType() == Views[Index])
        {
            SetViewportType(Views[(Index + 1) % UE_ARRAY_COUNT(Views)]);
            return;
        }
    }
    SetViewportType(LVT_Perspective);
}

int32 FDungeonEntityViewportClient::GetPlacementAxis() const
{
    if (UsesXYPlane()) { return 2; }
    if (GetViewportType() == LVT_OrthoXZ || GetViewportType() == LVT_OrthoNegativeXZ) { return 1; }
    if (GetViewportType() == LVT_OrthoYZ || GetViewportType() == LVT_OrthoNegativeYZ) { return 0; }
    return 2;
}

void FDungeonEntityViewportClient::SetSnapMode(EDungeonSnapMode Mode)
{
    CancelInteraction();
    Snapping.SetMode(Mode);
    Invalidate();
}

void FDungeonEntityViewportClient::Deactivated(FViewport* InViewport, const FWindowActivateEvent& Event)
{
    CancelInteraction();
    FEditorViewportClient::Deactivated(InViewport, Event);
}

void FDungeonEntityViewportClient::LostFocus(FViewport* InViewport)
{
    CancelInteraction();
    FEditorViewportClient::LostFocus(InViewport);
}
