#include "Views/Entities/Viewport/EntitySelectionTool.h"

#include "Views/Entities/Viewport/DungeonEntityViewportClient.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "EngineUtils.h"
#include "Entity/DungeonEntity.h"
#include "GameFramework/Actor.h"
#include "UnrealWidget.h"

void FEntitySelectionTool::ProcessClick(FSceneView& View, HHitProxy* HitProxy, FKey Key, EInputEvent Event, uint32 HitX, uint32 HitY)
{
    if (!Client.CanEditPlacements() || Client.GetTool() != EDungeonEntityTool::Select || Key != EKeys::LeftMouseButton || Client.IsAltPressed() || (HitProxy && HitProxy->IsA(HWidgetAxis::StaticGetType())))
    {
        return;
    }
    SelectAt(HitProxy, Client.IsManualRoom() && Client.IsShiftPressed());
    if (Event == IE_DoubleClick)
    {
        Client.FocusSelection();
    }
}

void FEntitySelectionTool::SelectAt(HHitProxy* HitProxy, bool bAddToSelection)
{
    AActor* HitActor = HitProxy && HitProxy->IsA(HActor::StaticGetType()) ? static_cast<HActor*>(HitProxy)->Actor.Get() : nullptr;
    const int32 Found = Client.GetPreview().FindPlacementForActor(HitActor);
    const bool bToggle = Client.IsCtrlPressed();
    TArray<int32> NewSelection = (bToggle || bAddToSelection) ? Client.GetSelection() : TArray<int32>();
    if (bToggle && NewSelection.Contains(Found))
    {
        NewSelection.RemoveSingle(Found);
    }
    else if (Found != INDEX_NONE)
    {
        NewSelection.AddUnique(Found);
    }
    Client.SelectFromTool(NewSelection);
}

bool FEntitySelectionTool::InputKey(const FInputKeyEventArgs& Args)
{
    if (!Client.Viewport || Client.GetTool() != EDungeonEntityTool::Select || !Client.CanEditPlacements()) { return false; }
    const FIntPoint Mouse(Client.Viewport->GetMouseX(), Client.Viewport->GetMouseY());
    if (SelectionDragStart.IsSet())
    {
        if (Args.Key == EKeys::LeftMouseButton && Args.Event == IE_Released)
        {
            MouseMove(Mouse.X, Mouse.Y);
            if (MoveDragAnchor.IsSet() && bDraggingSelection)
            {
                CancelSelectionDrag();
                FinishTransform();
                return true;
            }
            const bool bBoxSelect = bDraggingSelection;
            const bool bAddToSelection = bShiftAddSelection;
            const FIntRect Rect = GetSelectionRect();
            CancelSelectionDrag();
            if (!bBoxSelect)
            {
                SelectAt(Client.Viewport->GetHitProxy(Mouse.X, Mouse.Y), bAddToSelection);
                return true;
            }
            TSet<AActor*> Actors;
            TSet<UModel*> Models;
            Client.Viewport->GetActorsAndModelsInHitProxy(Rect, Actors, Models);
            TSet<int32> Hits;
            for (AActor* Actor : Actors)
            {
                const int32 Index = Client.GetPreview().FindPlacementForActor(Actor);
                if (Index != INDEX_NONE) { Hits.Add(Index); }
            }
            TArray<int32> NewSelection = (Client.IsCtrlPressed() || bAddToSelection) ? Client.GetSelection() : TArray<int32>();
            for (int32 Index : NewSelection) { Hits.Remove(Index); }
            TArray<int32> SortedHits = Hits.Array();
            SortedHits.Sort();
            NewSelection.Append(SortedHits);
            Client.SelectFromTool(NewSelection);
            return true;
        }
        if (Args.Event == IE_Pressed && (Args.Key == EKeys::LeftShift || Args.Key == EKeys::RightShift))
        {
            if (Client.IsManualRoom() && !IsTransforming())
            {
                bShiftAddSelection = true;
            }
            else if (MoveDragAnchor.IsSet())
            {
                Client.SetSnapEnabled(!Client.IsSnapEnabled());
                MouseMove(Mouse.X, Mouse.Y);
            }
        }
        return true;
    }
    if (Args.Key != EKeys::LeftMouseButton || Args.Event != IE_Pressed || Client.IsAltPressed() || Client.IsCameraNavigationActive())
    {
        return false;
    }
    const HHitProxy* HitProxy = Client.Viewport->GetHitProxy(Mouse.X, Mouse.Y);
    if (HitProxy && HitProxy->IsA(HWidgetAxis::StaticGetType())) { return false; }

    if (Client.GetTransformMode() == UE::Widget::WM_Translate && !Client.IsCtrlPressed() && HitProxy && HitProxy->IsA(HActor::StaticGetType()))
    {
        const int32 Hit = Client.GetPreview().FindPlacementForActor(static_cast<const HActor*>(HitProxy)->Actor.Get());
        FVector Anchor;
        if (Client.GetSelection().Contains(Hit))
        {
            const FVector Pivot = Client.GetWidgetLocation();
            MovePlaneAxis = Client.GetPlacementAxis();
            if (!Client.ProjectToPlane(FVector2D(Mouse), MovePlaneAxis, Pivot[MovePlaneAxis], Anchor))
            {
                // A level or upward-looking ray may never hit the floor. Use the most camera-facing vertical plane.
                const FVector Forward = Client.GetViewRotation().Vector();
                MovePlaneAxis = FMath::Abs(Forward.X) > FMath::Abs(Forward.Y) ? 0 : 1;
                if (!Client.ProjectToPlane(FVector2D(Mouse), MovePlaneAxis, Pivot[MovePlaneAxis], Anchor)) { return true; }
            }
            MoveDragAnchor = Anchor;
        }
    }
    SelectionDragStart = Mouse;
    SelectionDragEnd = Mouse;
    bShiftAddSelection = Client.IsManualRoom() && Client.IsShiftPressed();
    return true;
}

void FEntitySelectionTool::MouseMove(int32 X, int32 Y)
{
    if (!SelectionDragStart.IsSet()) { return; }
    SelectionDragEnd = FIntPoint(X, Y);
    const FIntPoint Delta = SelectionDragEnd - SelectionDragStart.GetValue();
    bDraggingSelection |= FMath::Max(FMath::Abs(Delta.X), FMath::Abs(Delta.Y)) >= 4;
    if (bDraggingSelection && MoveDragAnchor.IsSet())
    {
        const int32 Axis = MovePlaneAxis;
        FVector Current;
        if (Client.ProjectToPlane(FVector2D(X, Y), Axis, MoveDragAnchor.GetValue()[Axis], Current))
        {
            if (!IsTransforming()) { BeginPlacementTransform(); }
            if (!IsTransforming()) { return; }
            RawTranslation = Current - MoveDragAnchor.GetValue();
            ApplyTransform(7 & ~(1 << Axis), FQuat::Identity);
        }
    }
    else if (bDraggingSelection) { Client.Invalidate(false, false); }
}

void FEntitySelectionTool::CancelSelectionDrag()
{
    if (!SelectionDragStart.IsSet()) { return; }
    MoveDragAnchor.Reset();
    SelectionDragStart.Reset();
    bDraggingSelection = false;
    bShiftAddSelection = false;
    Client.Invalidate(false, false);
}

FIntRect FEntitySelectionTool::GetSelectionRect() const
{
    const FIntPoint Start = SelectionDragStart.GetValue();
    const FIntPoint End = SelectionDragEnd;
    const FIntPoint Size = Client.Viewport->GetSizeXY();
    const FIntPoint Min(FMath::Clamp(FMath::Min(Start.X, End.X), 0, Size.X - 1),
        FMath::Clamp(FMath::Min(Start.Y, End.Y), 0, Size.Y - 1));
    const FIntPoint Max(FMath::Clamp(FMath::Max(Start.X, End.X) + 1, Min.X + 1, Size.X),
        FMath::Clamp(FMath::Max(Start.Y, End.Y) + 1, Min.Y + 1, Size.Y));
    return FIntRect(Min, Max);
}

void FEntitySelectionTool::BeginPlacementTransform()
{
    if (!IsValid(Client.GetPreview().GetEntity()) || Client.GetSelection().IsEmpty()) { return; }
    StartPivot = Client.GetWidgetLocation();
    StartGridAnchor = StartPivot;
    const int32 ActiveIndex = Client.GetSelection().Last();
    if (Client.GetPreview().GetItems().IsValidIndex(ActiveIndex) && Client.GetPreview().GetEntity()->GetPlacements(Client.GetPreview().GetPart()).IsValidIndex(ActiveIndex))
    {
        StartGridAnchor += FEntityViewportSnapping::GetGridOffset(*Client.GetPreview().GetItems()[ActiveIndex], StartPivot);
    }
    StartRotation = Client.GetActiveRotation();
    RawTranslation = FVector::ZeroVector;
    RawRotation = FRotator::ZeroRotator;
    RawScale = FVector::ZeroVector;
    TransformDrag.Emplace(*Client.GetPreview().GetEntity(), Client.GetPreview().GetPart(), Client.GetSelection());
    if (TransformDrag->GetStartTransforms().IsEmpty()) { TransformDrag.Reset(); return; }
    if (Client.GetTransformMode() == UE::Widget::WM_Translate && Client.GetSnapMode() == EDungeonSnapMode::Edges)
    {
        for (int32 Index : Client.GetSelection())
        {
            if (Client.GetPreview().GetItems().IsValidIndex(Index)) { FDungeonEdgeSnap::GatherFaces(Client.GetPreview().GetItems()[Index]->GetActor(), MovingSnapFaces); }
        }
        Client.GetSnapping().CacheTargets(Client.GetPreview(), Client.GetSelection());
    }
}

bool FEntitySelectionTool::InputWidgetDelta(EAxisList::Type CurrentAxis, FVector& Drag, FRotator& Rot, FVector& Scale)
{
    if (CurrentAxis == EAxisList::None || !Client.GetPreview().GetEntity() || !TransformDrag.IsSet())
    {
        return false;
    }
    if (Drag.IsNearlyZero() && Rot.IsNearlyZero() && Scale.IsNearlyZero())
    {
        return true;
    }
    RawTranslation = Client.IsUsingAbsoluteTranslation() ? Client.GetWidgetLocation() + Drag - StartPivot : RawTranslation + Drag;
    RawRotation += Rot;
    RawScale += Scale;
    const uint8 AxisMask = CurrentAxis == EAxisList::Screen ? (Client.IsOrtho() ? 7 & ~(1 << Client.GetPlacementAxis()) : 7)
        : static_cast<uint8>(CurrentAxis) & 7;
    const FRotator Rotation = Client.IsSnapEnabled() ? RawRotation.GridSnap(FRotator(Client.GetRotationStep(), Client.GetRotationStep(), Client.GetRotationStep())) : RawRotation;
    ApplyTransform(AxisMask, Rotation.Quaternion());
    Client.ApplyDeltaToRotateWidget(Rot);
    return true;
}

void FEntitySelectionTool::ApplyTransform(uint8 AxisMask, const FQuat& RotationDelta)
{
    FVector Translation = RawTranslation;
    Client.GetSnapping().ClearGuides();
    const bool bSnapTranslation = Client.IsSnapEnabled() && Client.GetTransformMode() == UE::Widget::WM_Translate && !RawTranslation.IsNearlyZero();
    if (bSnapTranslation && Client.GetSnapMode() == EDungeonSnapMode::Grid)
    {
        // Snap only the axes being moved. Moving X must not change the Z offset.
        for (int32 Axis = 0; Axis < 3; ++Axis)
        {
            if (AxisMask & (1 << Axis))
            {
                Translation[Axis] = FMath::GridSnap(StartGridAnchor[Axis] + Translation[Axis], Client.GetCellSize()) - StartGridAnchor[Axis];
            }
        }
    }
    else if (bSnapTranslation && Client.GetSnapMode() == EDungeonSnapMode::Edges)
    {
        Translation = Client.GetSnapping().SnapEdges(MovingSnapFaces, RawTranslation, AxisMask);
    }
    FVector ScaleFactor = FVector::OneVector + RawScale;
    if (Client.IsSnapEnabled())
    {
        ScaleFactor = ScaleFactor.GridSnap(0.1);
    }
    ScaleFactor = ScaleFactor.ComponentMax(FVector(0.01));
    for (const auto& Pair : TransformDrag->GetStartTransforms())
    {
        FTransform Result = Pair.Value;
        if (Client.GetTransformMode() == UE::Widget::WM_Translate)
        {
            Result.AddToTranslation(Translation);
        }
        if (Client.GetTransformMode() == UE::Widget::WM_Rotate)
        {
            Result.SetLocation(StartPivot + RotationDelta.RotateVector(Result.GetLocation() - StartPivot));
            Result.SetRotation((RotationDelta * Result.GetRotation()).GetNormalized());
        }
        if (Client.GetTransformMode() == UE::Widget::WM_Scale)
        {
            const FVector Offset = StartRotation.UnrotateVector(Result.GetLocation() - StartPivot);
            Result.SetLocation(StartPivot + StartRotation.RotateVector(Offset * ScaleFactor));
            Result.SetScale3D(Pair.Value.GetScale3D() * ScaleFactor);
        }
        if (TransformDrag->SetTransform(Pair.Key, Result) && Client.GetPreview().GetItems().IsValidIndex(Pair.Key))
        {
            Client.GetPreview().GetItems()[Pair.Key]->SetTransform(Result);
        }
    }
    Client.GetPreview().InvalidateEditedGrid();
    Client.Invalidate();
}

void FEntitySelectionTool::FinishTransform(bool bCancel)
{
    if (!TransformDrag.IsSet()) { return; }
    FEntityTransformDrag Drag = MoveTemp(TransformDrag.GetValue());
    TransformDrag.Reset();
    MovingSnapFaces.Reset();
    Client.GetSnapping().ClearGuides();
    Drag.Finish(bCancel);
    if (!Drag.IsEditing(Client.GetPreview().GetEntity(), Client.GetPreview().GetPart())) { return; }
    if (bCancel || (Client.GetPreview().IsManualRoom() && Client.GetPreview().GetEntity()->Decorations.bEnabled))
    {
        Client.UpdatePreview();
    }
}

void FEntitySelectionTool::DrawMarquee(FCanvas& Canvas) const
{
    if (bDraggingSelection && !MoveDragAnchor.IsSet())
    {
        const FIntRect Rect = GetSelectionRect();
        const FVector2D Position = FVector2D(Rect.Min.X, Rect.Min.Y) / Canvas.GetDPIScale();
        const FVector2D Size = FVector2D(Rect.Width(), Rect.Height()) / Canvas.GetDPIScale();
        FCanvasTileItem Fill(Position, Size, FLinearColor(0.2f, 0.55f, 1.0f, 0.16f));
        Fill.BlendMode = SE_BLEND_Translucent;
        Canvas.DrawItem(Fill);
        FCanvasBoxItem Outline(Position, Size);
        Outline.SetColor(FLinearColor(0.2f, 0.55f, 1.0f));
        Canvas.DrawItem(Outline);
    }
}

void FEntitySelectionTool::Cancel()
{
    CancelSelectionDrag();
    const bool bWasTransforming = IsTransforming();
    FinishTransform(true);
    if (bWasTransforming) { Client.StopTracking(); }
}
