#include "Views/Entities/Viewport/EntityOpeningTool.h"

#include "Views/Entities/Viewport/DungeonEntityViewportClient.h"
#include "Entity/DungeonEntity.h"
#include "SceneManagement.h"
#include "Views/Entities/Viewport/EntityViewportActions.h"

void FEntityOpeningTool::EditOpening(const FVector2D& Pixel, bool bRemove)
{
    FVector Position;
    if (!Client.IsManualRoom() || !Client.ProjectToPlacementPlane(Pixel, Position)) { return; }
    OpeningError = FText::GetEmpty();
    const FVector2D Point(Position.X / Client.GetCellSize(), Position.Y / Client.GetCellSize());
    if (Point.ContainsNaN() || Point.GetAbsMax() >= FDungeonCellSet::MaxCoordinate) { return; }
    if (bRemove)
    {
        const int32 Closest = FindOpening(Point);
        if (Closest != INDEX_NONE) { Actions.OnRemoveOpening.ExecuteIfBound(Closest, OpeningError); }
        else { OpeningError = FText::FromString(TEXT("No opening at this position.")); }
    }
    else
    {
        Actions.OnAddOpening.ExecuteIfBound(Point, OpeningWidth, OpeningError);
    }
    Client.Invalidate();
}

int32 FEntityOpeningTool::FindOpening(const FVector2D& Point) const
{
    const auto& Openings = Client.GetPreview().GetViewOpenings();
    int32 Closest = INDEX_NONE;
    double Distance = TNumericLimits<double>::Max();
    for (int32 Index = 0; Index < Openings.Num(); ++Index)
    {
        const auto& Opening = Openings[Index];
        if (!Opening.HasValidGeometry()) { continue; }
        const FVector2D Delta = Point - FVector2D(Opening.GetCenterTwice()) * 0.5;
        const FVector2D Normal(Opening.Outward.X, Opening.Outward.Y);
        if (FMath::Abs(FVector2D::DotProduct(Delta, Normal)) <= 1
            && FMath::Abs(FVector2D::DotProduct(Delta, FVector2D(Opening.GetSpan()))) <= Opening.WidthInCells * 0.5
            && Delta.SizeSquared() < Distance)
        {
            Distance = Delta.SizeSquared();
            Closest = Index;
        }
    }
    return Closest;
}

void FEntityOpeningTool::MouseMove(int32 X, int32 Y)
{
    FVector Position;
    HoverPoint.Reset();
    if (!Client.IsCameraNavigationActive() && Client.ProjectToPlacementPlane(FVector2D(X, Y), Position))
    {
        HoverPoint = FVector2D(Position) / Client.GetCellSize();
    }
    Client.Invalidate();
}

void FEntityOpeningTool::DrawOpenings(FPrimitiveDrawInterface* PDI) const
{
    if (!IsValid(Client.GetPreview().GetEntity()) || PDI->IsHitTesting()) { return; }
    const double Size = Client.GetCellSize();
    const auto& Openings = Client.GetPreview().GetViewOpenings();
    const int32 Target = Client.GetTool() == EDungeonEntityTool::Openings && HoverPoint.IsSet()
        && (bRemoveMode || Client.IsCtrlPressed()) ? FindOpening(*HoverPoint) : INDEX_NONE;
    for (int32 Index = 0; Index < Openings.Num(); ++Index)
    {
        const FDungeonEntityOpening& Opening = Openings[Index];
        if (!Opening.HasValidGeometry()) { continue; }
        const FLinearColor Color = Index == Target ? FLinearColor(1.0f, 0.55f, 0.05f) : Opening.IsValid() ? FLinearColor(0.2f, 1.0f, 0.55f) : FLinearColor::Red;
        const FVector Center(FVector2D(Opening.GetCenterTwice()) * (Size * 0.5), 4);
        const FVector Normal(Opening.Outward.X, Opening.Outward.Y, 0);
        const FVector Span(-Normal.Y, Normal.X, 0);
        const FVector HalfWidth = Span * (Opening.WidthInCells * Size * 0.5);
        const FVector Tip = Center + Normal * (Size * 0.35);
        const FVector ArrowBase = Tip - Normal * (Size * 0.12);
        PDI->DrawLine(Center - HalfWidth, Center + HalfWidth, Color, SDPG_Foreground, Index == Target ? 6 : 3);
        PDI->DrawLine(Center, Tip, Color, SDPG_Foreground, 2);
        PDI->DrawLine(Tip, ArrowBase + Span * (Size * 0.09), Color, SDPG_Foreground, 2);
        PDI->DrawLine(Tip, ArrowBase - Span * (Size * 0.09), Color, SDPG_Foreground, 2);
    }
}

bool FEntityOpeningTool::InputKey(const FInputKeyEventArgs& Args)
{
    if (!Client.Viewport || Args.Key != EKeys::LeftMouseButton || Args.Event != IE_Pressed
        || Client.IsAltPressed() || Client.IsCameraNavigationActive()) { return false; }
    EditOpening(FVector2D(Client.Viewport->GetMouseX(), Client.Viewport->GetMouseY()), bRemoveMode || Client.IsCtrlPressed());
    return true;
}
