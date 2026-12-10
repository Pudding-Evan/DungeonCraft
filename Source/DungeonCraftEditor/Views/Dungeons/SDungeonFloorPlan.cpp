#include "Views/Dungeons/SDungeonFloorPlan.h"

#include "Entity/DungeonEntity.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Shared/Preview/DungeonPreviewScene.h"
#include "Styling/AppStyle.h"

static FBox2D DungeonFloorPlanCellBounds(FIntPoint Cell, const FDungeonLayoutInstance& Instance)
{
    const FIntPoint World = Instance.GridTransform.TransformCell(Cell);
    const FVector2D Corner = FVector2D(World.X, -World.Y) * Instance.Data.CellSize;
    return FBox2D(Corner, Corner + FVector2D(Instance.Data.CellSize, Instance.Data.CellSize));
}

static FLinearColor DungeonFloorPlanInstanceColor(const FDungeonLayoutInstance& Instance)
{
    if (Instance.Data.GetFamilyTag() == DungeonCraftTag_EntityDoor) { return FLinearColor(0.83f, 0.44f, 0.16f); }
    if (Instance.Data.GetFamilyTag() == DungeonCraftTag_EntityCorridor) { return FLinearColor(0.45f, 0.43f, 0.37f); }
    return Instance.bManualRoom ? FLinearColor(0.69f, 0.57f, 0.34f) : FLinearColor(0.46f, 0.60f, 0.62f);
}

void SDungeonFloorPlan::Construct(const FArguments& InArgs)
{
    OnInstanceSelected = InArgs._OnInstanceSelected;
    SetClipping(EWidgetClipping::ClipToBoundsAlways);
}

void SDungeonFloorPlan::SetLayout(const TSharedPtr<const FDungeonLayout>& InLayout)
{
    Layout = InLayout;
    Selected = INDEX_NONE;
    FrameAll();
}

void SDungeonFloorPlan::SetSelection(int32 Index)
{
    Selected = Layout && Layout->Instances.IsValidIndex(Index) ? Index : INDEX_NONE;
    Invalidate(EInvalidateWidgetReason::Paint);
}

void SDungeonFloorPlan::SetShowOpenings(bool bShow) { bShowOpenings = bShow; Invalidate(EInvalidateWidgetReason::Paint); }
void SDungeonFloorPlan::SetShowLabels(bool bShow) { bShowLabels = bShow; Invalidate(EInvalidateWidgetReason::Paint); }
void SDungeonFloorPlan::FrameAll() { bFramePending = true; Invalidate(EInvalidateWidgetReason::Paint); }

void SDungeonFloorPlan::FrameSelection()
{
    if (Selected == INDEX_NONE) { FrameAll(); }
    else { Frame(GetCachedGeometry(), GetBounds(Selected)); }
}

FVector2D SDungeonFloorPlan::ComputeDesiredSize(float LayoutScaleMultiplier) const { return FVector2D(700, 600); }

FBox2D SDungeonFloorPlan::GetBounds(int32 InstanceIndex) const
{
    FBox2D Bounds(ForceInit);
    if (!Layout) { return Bounds; }
    for (int32 Index = 0; Index < Layout->Instances.Num(); ++Index)
    {
        if (InstanceIndex != INDEX_NONE && Index != InstanceIndex) { continue; }
        const FDungeonLayoutInstance& Instance = Layout->Instances[Index];
        auto AddCells = [&](const FDungeonCellSet& Cells)
        {
            for (const FIntPoint& Cell : Cells.Positions) { Bounds += DungeonFloorPlanCellBounds(Cell, Instance); }
        };
        AddCells(Instance.Data.Grid.WalkCells);
        AddCells(Instance.Data.Grid.BorderCells);
        AddCells(Instance.Data.Grid.PlacementCells);
    }
    return Bounds;
}

void SDungeonFloorPlan::Frame(const FGeometry& Geometry, const FBox2D& Bounds)
{
    if (!Bounds.bIsValid || Geometry.GetLocalSize().GetMin() <= 1) { return; }
    const FVector2D Size = Geometry.GetLocalSize();
    const FVector2D Extent = Bounds.GetSize() + FVector2D(200);
    Zoom = FMath::Clamp(FMath::Min((Size.X - 64) / Extent.X, (Size.Y - 64) / Extent.Y), 0.002, 0.6);
    Pan = Size * 0.5 - Bounds.GetCenter() * Zoom;
    bFramePending = false;
    Invalidate(EInvalidateWidgetReason::Paint);
}

void SDungeonFloorPlan::Tick(const FGeometry& Geometry, double CurrentTime, float DeltaTime)
{
    SLeafWidget::Tick(Geometry, CurrentTime, DeltaTime);
    if (bFramePending && Geometry.GetLocalSize().GetMin() > 1)
    {
        Frame(Geometry, GetBounds(INDEX_NONE));
        bFramePending = false;
    }
}

int32 SDungeonFloorPlan::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
    FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
    const FSlateBrush* Brush = FAppStyle::GetBrush("WhiteBrush");
    FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(), Brush, ESlateDrawEffect::None, FLinearColor(0.085f, 0.09f, 0.095f));
    const bool bHasLayout = Layout && !Layout->Instances.IsEmpty();
    const double Cell = bHasLayout ? Layout->Instances[0].Data.CellSize : GetDefault<UDungeonEntity>()->CellSize;
    const double Step = FDungeonPreviewScene::GridSpacing(Cell, 1.0 / Zoom) * Zoom;
    const FVector2D Size = Geometry.GetLocalSize();
    auto DrawLines = [&](int32 Axis)
    {
        const int64 First = FMath::CeilToInt64(-Pan[Axis] / Step);
        const int64 Last = FMath::FloorToInt64((Size[Axis] - Pan[Axis]) / Step);
        for (int64 Index = First; Index <= Last; ++Index)
        {
            FVector2D A = FVector2D::ZeroVector, B = Size;
            A[Axis] = B[Axis] = Pan[Axis] + Index * Step;
            FSlateDrawElement::MakeLines(Elements, Layer, Geometry.ToPaintGeometry(), {A, B},
                ESlateDrawEffect::None, FDungeonPreviewScene::GridLineColor(Index));
        }
    };
    DrawLines(0);
    DrawLines(1);
    if (!bHasLayout) { return Layer; }
    const FSlateFontInfo Font = FAppStyle::GetFontStyle("SmallFont");
    const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    auto DrawText = [&](const FString& Text, const FVector2D& Position, const FLinearColor& Color, int32 TextLayer)
    {
        FSlateDrawElement::MakeText(Elements, TextLayer,
            Geometry.ToPaintGeometry(Measure->Measure(Text, Font), FSlateLayoutTransform(Position)), Text, Font, ESlateDrawEffect::None, Color);
    };

    for (int32 Index = 0; Index < Layout->Instances.Num(); ++Index)
    {
        const FDungeonLayoutInstance& Instance = Layout->Instances[Index];
        const FLinearColor Color = DungeonFloorPlanInstanceColor(Instance);
        const bool bSelected = Index == Selected;
        auto DrawCells = [&](const FDungeonCellSet& Cells, const FLinearColor& Fill, int32 CellLayer)
        {
            for (const FIntPoint& Cell : Cells.Positions)
            {
                const FBox2D Bounds = DungeonFloorPlanCellBounds(Cell, Instance);
                const FVector2D Position = Bounds.Min * Zoom + Pan;
                const FVector2D Size = Bounds.GetSize() * Zoom;
                if (Position.X > Geometry.GetLocalSize().X || Position.Y > Geometry.GetLocalSize().Y
                    || Position.X + Size.X < 0 || Position.Y + Size.Y < 0) { continue; }
                const double Gap = Size.GetMin() >= 7 ? 0.45 : 0;
                FSlateDrawElement::MakeBox(Elements, CellLayer,
                    Geometry.ToPaintGeometry(Size - FVector2D(Gap), FSlateLayoutTransform(Position + FVector2D(Gap * 0.5))),
                    Brush, ESlateDrawEffect::None, Fill);
            }
        };
        DrawCells(Instance.Data.Grid.BorderCells, bSelected ? FLinearColor(0.95f, 0.79f, 0.41f) : Color * 0.36f, Layer + 1);
        DrawCells(Instance.Data.Grid.WalkCells, bSelected ? Color * 1.35f : Color, Layer + 2);
        DrawCells(Instance.Data.Grid.PlacementCells, FLinearColor(0.20f, 0.22f, 0.24f), Layer + 3);

        if (bShowOpenings)
        {
            for (int32 OpeningIndex = 0; OpeningIndex < Instance.Data.Openings.Num(); ++OpeningIndex)
            {
                const FDungeonEntityOpening& Opening = Instance.Data.Openings[OpeningIndex];
                const bool bClosed = !Instance.GetConnections().Contains(OpeningIndex);
                const FIntPoint Center = Instance.GetOpeningFrame(OpeningIndex).CenterTwice;
                const FIntPoint Span = Instance.GridTransform.TransformDirection(Opening.GetSpan());
                const double Scale = 0.5 * Instance.Data.CellSize * Zoom;
                const FVector2D Midpoint = FVector2D(Center.X, -Center.Y) * Scale + Pan;
                const FVector2D Half = FVector2D(Span.X, -Span.Y) * (Opening.WidthInCells * Scale);
                const TArray<FVector2D> Points{Midpoint - Half, Midpoint + Half};
                FSlateDrawElement::MakeLines(Elements, Layer + 4, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None,
                    bClosed ? FLinearColor(0.33f, 0.31f, 0.28f) : FLinearColor(0.94f, 0.89f, 0.65f), true, bClosed ? 2.0f : 3.0f);
            }
        }
        if (bShowLabels && Instance.Data.GetFamilyTag() == DungeonCraftTag_EntityRoom)
        {
            const FBox2D Bounds = GetBounds(Index);
            const FString Name = IsValid(Instance.Entity.Get()) ? Instance.Entity->DisplayName.ToString() : TEXT("Room");
            const FString Label = FString::Printf(TEXT("%d  %s"), Index + 1, *Name);
            const FVector2D TextSize = Measure->Measure(Label, Font);
            if (bSelected || Bounds.GetSize().X * Zoom >= TextSize.X * 0.7)
            {
                const FVector2D Position = Bounds.GetCenter() * Zoom + Pan - TextSize * 0.5;
                FSlateDrawElement::MakeBox(Elements, Layer + 5,
                    Geometry.ToPaintGeometry(TextSize + FVector2D(8, 4), FSlateLayoutTransform(Position - FVector2D(4, 2))),
                    Brush, ESlateDrawEffect::None, FLinearColor(0.04f, 0.05f, 0.06f, 0.82f));
                DrawText(Label, Position, FLinearColor(0.94f, 0.94f, 0.89f), Layer + 6);
            }
        }
    }
    FSlateDrawElement::MakeBox(Elements, Layer + 7,
        Geometry.ToPaintGeometry(FVector2D(Geometry.GetLocalSize().X, 34), FSlateLayoutTransform(FVector2D::ZeroVector)),
        Brush, ESlateDrawEffect::None, FLinearColor(0.06f, 0.065f, 0.07f, 0.92f));
    const TCHAR* Labels[]{TEXT("Manual"), TEXT("Procedural"), TEXT("Corridor"), TEXT("Door")};
    const FLinearColor Colors[]{FLinearColor(0.69f, 0.57f, 0.34f), FLinearColor(0.46f, 0.60f, 0.62f),
        FLinearColor(0.45f, 0.43f, 0.37f), FLinearColor(0.83f, 0.44f, 0.16f)};
    double LegendX = 14;
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Labels); ++Index)
    {
        FSlateDrawElement::MakeBox(Elements, Layer + 8,
            Geometry.ToPaintGeometry(FVector2D(10), FSlateLayoutTransform(FVector2D(LegendX, 12))), Brush, ESlateDrawEffect::None, Colors[Index]);
        DrawText(Labels[Index], FVector2D(LegendX + 16, 10), FLinearColor(0.78f, 0.79f, 0.8f), Layer + 8);
        LegendX += Measure->Measure(Labels[Index], Font).X + 36;
    }
    return Layer + 8;
}

int32 SDungeonFloorPlan::HitInstance(const FVector2D& Position) const
{
    if (!Layout) { return INDEX_NONE; }
    const FVector2D Point = (Position - Pan) / Zoom;
    for (int32 Index = Layout->Instances.Num() - 1; Index >= 0; --Index)
    {
        const FDungeonLayoutInstance& Instance = Layout->Instances[Index];
        const FVector Local = Instance.GetTransform().InverseTransformPosition(FVector(Point.X, -Point.Y, 0));
        const FIntPoint Cell(FMath::FloorToInt(Local.X / Instance.Data.CellSize), FMath::CeilToInt(Local.Y / Instance.Data.CellSize));
        if (Instance.Data.Grid.IsOccupied(Cell)) { return Index; }
    }
    return INDEX_NONE;
}

FReply SDungeonFloorPlan::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
    LastMouse = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
    if (Event.GetEffectingButton() == EKeys::MiddleMouseButton || Event.GetEffectingButton() == EKeys::RightMouseButton)
    {
        bDragging = true;
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
    {
        const int32 Index = HitInstance(LastMouse);
        SetSelection(Index);
        OnInstanceSelected.ExecuteIfBound(Index);
        return FReply::Handled();
    }
    return FReply::Unhandled();
}

FReply SDungeonFloorPlan::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
    if (bDragging && (Event.GetEffectingButton() == EKeys::MiddleMouseButton || Event.GetEffectingButton() == EKeys::RightMouseButton))
    {
        bDragging = false;
        return FReply::Handled().ReleaseMouseCapture();
    }
    return FReply::Unhandled();
}

FReply SDungeonFloorPlan::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
    const FVector2D Position = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
    if (bDragging && HasMouseCapture())
    {
        Pan += Position - LastMouse;
        LastMouse = Position;
        Invalidate(EInvalidateWidgetReason::Paint);
        return FReply::Handled();
    }
    return FReply::Unhandled();
}

FReply SDungeonFloorPlan::OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event)
{
    const FVector2D Position = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
    const FVector2D Before = (Position - Pan) / Zoom;
    Zoom = FMath::Clamp(Zoom * FMath::Pow(1.18, Event.GetWheelDelta()), 0.002, 0.8);
    Pan = Position - Before * Zoom;
    bFramePending = false;
    Invalidate(EInvalidateWidgetReason::Paint);
    return FReply::Handled();
}

void SDungeonFloorPlan::OnMouseCaptureLost(const FCaptureLostEvent& Event) { bDragging = false; }
