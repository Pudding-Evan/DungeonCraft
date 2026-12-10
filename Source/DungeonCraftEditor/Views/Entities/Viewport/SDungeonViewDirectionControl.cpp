#include "Views/Entities/Viewport/SDungeonViewDirectionControl.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Views/Entities/Viewport/DungeonEntityViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"

static const ELevelViewportType DungeonViewDirection_Views[]{
    LVT_OrthoNegativeYZ, LVT_OrthoYZ, LVT_OrthoXZ, LVT_OrthoNegativeXZ, LVT_OrthoXY, LVT_OrthoNegativeXY };
static const TCHAR* const DungeonViewDirection_Labels[]{ TEXT("X"), TEXT("−X"), TEXT("Y"), TEXT("−Y"), TEXT("Z"), TEXT("−Z") };
static const FLinearColor DungeonViewDirection_Colors[]{ FLinearColor(0.95f, 0.19f, 0.24f), FLinearColor(0.4f, 0.8f, 0.15f), FLinearColor(0.18f, 0.5f, 1.0f) };
static const FVector2D DungeonViewDirection_Center{64, 59};

void SDungeonViewDirectionControl::Construct(const FArguments& InArgs)
{
    Client = InArgs._ViewportClient;
    SetToolTipText(FText::FromString(TEXT("View orientation")));
}

FVector2D SDungeonViewDirectionControl::ComputeDesiredSize(float LayoutScaleMultiplier) const { return FVector2D(128, 150); }

void SDungeonViewDirectionControl::Tick(const FGeometry& Geometry, double Time, float DeltaTime)
{
    SLeafWidget::Tick(Geometry, Time, DeltaTime);
    Invalidate(EInvalidateWidgetReason::Paint);
}

TArray<SDungeonViewDirectionControl::FDirection> SDungeonViewDirectionControl::GetDirections() const
{
    TArray<FDirection> Result;
    const auto ViewportClient = Client.Pin();
    if (!ViewportClient) { return Result; }
    for (int32 Index = 0; Index < 6; ++Index)
    {
        FVector Axis = FVector::ZeroVector;
        Axis[Index / 2] = Index % 2 ? -1 : 1;
        const FVector Projected = ViewportClient->GetOrientationMatrix().TransformVector(Axis);
        Result.Add({DungeonViewDirection_Center + FVector2D(Projected.X, -Projected.Y) * 40, Projected.Z, Index});
    }
    Result.Sort([](const FDirection& A, const FDirection& B) { return A.Depth > B.Depth; });
    return Result;
}

int32 SDungeonViewDirectionControl::HitDirection(const FVector2D& Position) const
{
    if (Position.Y >= 121 && Position.Y <= 147 && Position.X >= 6 && Position.X <= 122) { return 6; }
    const TArray<FDirection> Directions = GetDirections();
    for (int32 Index = Directions.Num() - 1; Index >= 0; --Index)
    {
        if (FVector2D::Distance(Position, Directions[Index].Position) <= 13) { return Directions[Index].Index; }
    }
    return INDEX_NONE;
}

int32 SDungeonViewDirectionControl::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
    FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
    const auto ViewportClient = Client.Pin();
    if (!ViewportClient) { return Layer; }
    static const FSlateRoundedBoxBrush Background(FLinearColor::White, 8.0f);
    static const FSlateRoundedBoxBrush Circle(FLinearColor::White, 12.0f);
    const FSlateFontInfo Font = FAppStyle::GetFontStyle("SmallFont");
    const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    auto Text = [&](const FString& Label, FVector2D Position, int32 TextLayer, const FLinearColor& Color)
    {
        const FVector2D Size = Measure->Measure(Label, Font);
        FSlateDrawElement::MakeText(Elements, TextLayer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Position - Size * 0.5)),
            Label, Font, ESlateDrawEffect::None, Color);
    };
    FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(), &Background, ESlateDrawEffect::None, FLinearColor(0.025f, 0.025f, 0.03f, 0.85f));
    for (const FDirection& Direction : GetDirections())
    {
        const int32 Index = Direction.Index;
        const bool bEnabled = ViewportClient->CanSetView(DungeonViewDirection_Views[Index]);
        const bool bSelected = ViewportClient->GetViewportType() == DungeonViewDirection_Views[Index];
        const FLinearColor Color = DungeonViewDirection_Colors[Index / 2] * (bEnabled ? (Index % 2 ? 0.6f : 1.0f) : 0.25f);
        if (!(Index % 2))
        {
            TArray<FVector2D> Points{DungeonViewDirection_Center, Direction.Position};
            FSlateDrawElement::MakeLines(Elements, ++Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, true, 2);
        }
        if (bSelected || (Hovered == Index && bEnabled))
        {
            FSlateDrawElement::MakeBox(Elements, ++Layer, Geometry.ToPaintGeometry(FVector2D(28), FSlateLayoutTransform(Direction.Position - FVector2D(14))),
                &Circle, ESlateDrawEffect::None, bSelected ? FLinearColor::White : FLinearColor(0.5f, 0.5f, 0.5f));
        }
        FSlateDrawElement::MakeBox(Elements, ++Layer, Geometry.ToPaintGeometry(FVector2D(24), FSlateLayoutTransform(Direction.Position - FVector2D(12))),
            &Circle, ESlateDrawEffect::None, Color);
        Text(DungeonViewDirection_Labels[Index], Direction.Position, ++Layer, FLinearColor::White);
    }
    FString ViewName;
    switch (ViewportClient->GetViewportType())
    {
    case LVT_OrthoXY: ViewName = TEXT("Top XY"); break;
    case LVT_OrthoNegativeXY: ViewName = TEXT("Bottom XY"); break;
    case LVT_OrthoXZ: ViewName = TEXT("Front XZ"); break;
    case LVT_OrthoNegativeXZ: ViewName = TEXT("Back XZ"); break;
    case LVT_OrthoYZ: ViewName = TEXT("Side -X"); break;
    case LVT_OrthoNegativeYZ: ViewName = TEXT("Side +X"); break;
    default: ViewName = TEXT("Perspective"); break;
    }
    Text(ViewName, FVector2D(64, 110), ++Layer, FLinearColor(0.8f, 0.8f, 0.8f));
    FSlateDrawElement::MakeBox(Elements, ++Layer, Geometry.ToPaintGeometry(FVector2D(116, 26), FSlateLayoutTransform(FVector2D(6, 121))),
        &Background, ESlateDrawEffect::None, Hovered == 6 ? FLinearColor(0.16f, 0.2f, 0.26f) : FLinearColor(0.08f, 0.08f, 0.09f));
    Text(ViewportClient->IsPerspective() ? TEXT("Orthographic / 5") : TEXT("Perspective / 5"), FVector2D(64, 134), ++Layer, FLinearColor::White);
    return Layer;
}

FReply SDungeonViewDirectionControl::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
    if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
    MouseDown = LastMouse = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
    Pressed = HitDirection(MouseDown);
    bOrbiting = false;
    return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SDungeonViewDirectionControl::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
    const FVector2D Position = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
    Hovered = HitDirection(Position);
    if (HasMouseCapture() && Pressed != 6)
    {
        bOrbiting |= FVector2D::Distance(Position, MouseDown) > 3;
        if (bOrbiting)
        {
            if (const auto ViewportClient = Client.Pin()) { ViewportClient->OrbitView(Position - LastMouse); }
        }
        LastMouse = Position;
    }
    return FReply::Handled();
}

FReply SDungeonViewDirectionControl::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
    if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !HasMouseCapture()) { return FReply::Unhandled(); }
    if (!bOrbiting && Pressed == HitDirection(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())))
    {
        if (const auto ViewportClient = Client.Pin())
        {
            if (Pressed == 6) { ViewportClient->TogglePerspective(); }
            else if (Pressed >= 0 && ViewportClient->CanSetView(DungeonViewDirection_Views[Pressed])) { ViewportClient->SetViewportType(DungeonViewDirection_Views[Pressed]); }
        }
    }
    Pressed = INDEX_NONE;
    bOrbiting = false;
    return FReply::Handled().ReleaseMouseCapture();
}

void SDungeonViewDirectionControl::OnMouseCaptureLost(const FCaptureLostEvent& Event)
{
    Pressed = INDEX_NONE;
    bOrbiting = false;
    SLeafWidget::OnMouseCaptureLost(Event);
}

void SDungeonViewDirectionControl::OnMouseLeave(const FPointerEvent& Event)
{
    Hovered = INDEX_NONE;
    SLeafWidget::OnMouseLeave(Event);
}
