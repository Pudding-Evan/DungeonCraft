#include "Views/Entities/Viewport/SDungeonEntityGridPanel.h"

#include "Views/Entities/Viewport/DungeonEntityViewportClient.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SDungeonEntityGridPanel::Construct(const FArguments& InArgs)
{
    ViewportClient = InArgs._ViewportClient;
    ChildSlot
    [
        SNew(SVerticalBox).IsEnabled_Lambda([this]
            { const auto Client = ViewportClient.Pin(); return Client && Client->HasEntity(); })
        + SVerticalBox::Slot().AutoHeight().Padding(0, 4)
        [ SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(12, 4))
            + SWrapBox::Slot()
            [ SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()[ MakeLayerButton(EDungeonGridLayer::Walk, FText::FromString(TEXT("Walk"))) ]
                + SHorizontalBox::Slot().AutoWidth()[ MakeLayerButton(EDungeonGridLayer::Border, FText::FromString(TEXT("Border"))) ]
                + SHorizontalBox::Slot().AutoWidth()[ MakeLayerButton(EDungeonGridLayer::Placement, FText::FromString(TEXT("Placement"))) ]
                + SHorizontalBox::Slot().AutoWidth()[ MakeLayerButton(EDungeonGridLayer::Empty, FText::FromString(TEXT("Empty"))) ] ]
            + SWrapBox::Slot()
            [ SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()[ MakeDisplayButton(false) ]
                + SHorizontalBox::Slot().AutoWidth()[ MakeDisplayButton(true) ] ] ]
        + SVerticalBox::Slot().AutoHeight()
        [ SNew(STextBlock).Text(this, &SDungeonEntityGridPanel::GetSummary).AutoWrapText(true) ]
        + SVerticalBox::Slot().AutoHeight()
        [ SNew(STextBlock).Text(this, &SDungeonEntityGridPanel::GetDimensions).AutoWrapText(true) ]
        + SVerticalBox::Slot().AutoHeight()
        [ SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(FLinearColor(1, 0.55f, 0.2f))
            .Text_Lambda([this]
                { const auto Client = ViewportClient.Pin(); return Client ? Client->GetGridMessage() : FText::GetEmpty(); }) ]
    ];
}

TSharedRef<SWidget> SDungeonEntityGridPanel::MakeDisplayButton(bool bWireframe)
{
    return SNew(SCheckBox).Style(FAppStyle::Get(), "ToggleButtonCheckbox").Padding(FMargin(8, 5))
        .IsChecked_Lambda([this, bWireframe]
        {
            const auto Client = ViewportClient.Pin();
            return Client && Client->IsGridWireframe() == bWireframe ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
        })
        .OnCheckStateChanged_Lambda([this, bWireframe](ECheckBoxState State)
        {
            if (const auto Client = ViewportClient.Pin(); Client && State == ECheckBoxState::Checked)
            {
                Client->SetGridWireframe(bWireframe);
            }
        })
        [ SNew(STextBlock).Text(FText::FromString(bWireframe ? TEXT("Wireframe") : TEXT("Filled Cells"))) ];
}

TSharedRef<SWidget> SDungeonEntityGridPanel::MakeLayerButton(EDungeonGridLayer Layer, const FText& Label)
{
    return SNew(SCheckBox).Style(FAppStyle::Get(), "ToggleButtonCheckbox").Padding(FMargin(8, 5))
        .ToolTipText(Layer == EDungeonGridLayer::Empty
            ? FText::FromString(TEXT("Paint to clear cell occupancy. Delete clears the cell under the cursor."))
            : FText::Format(FText::FromString(TEXT("Paint to replace the cell type with {0}. Delete clears the cell under the cursor.")), Label))
        .IsChecked_Lambda([this, Layer]
        {
            const auto Client = ViewportClient.Pin();
            return Client && Client->GetGridLayer() == Layer ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
        })
        .OnCheckStateChanged_Lambda([this, Layer](ECheckBoxState State)
        {
            if (const auto Client = ViewportClient.Pin(); Client && State == ECheckBoxState::Checked) { Client->SetGridLayer(Layer); }
        })
        [ SNew(STextBlock).Text(Label) ];
}

FText SDungeonEntityGridPanel::GetSummary() const
{
    const auto Client = ViewportClient.Pin();
    if (!Client) { return FText::GetEmpty(); }
    return FText::Format(FText::FromString(TEXT("Walk: {0} / Border: {1} / Placement: {2} / Occupied: {3}")),
        FText::AsNumber(Client->GetWalkCells().Positions.Num()), FText::AsNumber(Client->GetBorderCells().Positions.Num()),
        FText::AsNumber(Client->GetPlacementCells().Positions.Num()), FText::AsNumber(Client->GetOccupiedCells().Positions.Num()));
}

FText SDungeonEntityGridPanel::GetDimensions() const
{
    const auto Client = ViewportClient.Pin();
    if (!Client) { return FText::GetEmpty(); }
    const FDungeonCellSet Cells = Client->GetOccupiedCells();
    if (Cells.Positions.IsEmpty()) { return FText::GetEmpty(); }
    const FIntRect Bounds = Cells.GetBounds();
    return FText::Format(FText::FromString(TEXT("Bounds: {0} x {1} cells   X [{2}, {3}]   Y [{4}, {5}]")),
        FText::AsNumber(Bounds.Width()), FText::AsNumber(Bounds.Height()), FText::AsNumber(Bounds.Min.X),
        FText::AsNumber(Bounds.Max.X - 1), FText::AsNumber(Bounds.Min.Y), FText::AsNumber(Bounds.Max.Y - 1));
}
