#include "Shared/Widgets/DungeonAssetView.h"
#include "Widgets/Input/SCheckBox.h"

#include "Models/Elements/ElementListItem.h"
#include "Shared/Widgets/SDungeonAssetBrowser.h"
#include "Framework/Application/SlateApplication.h"
#include "Models/Entities/EntityPageItems.h"
#include "Rendering/DrawElements.h"
#include "Services/Entities/EntityAssetEditor.h"
#include "Shared/Widgets/SDungeonElementThumbnail.h"
#include "Styling/AppStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Text/STextBlock.h"

class SDungeonEntityGridThumbnail final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonEntityGridThumbnail) {}
        SLATE_ARGUMENT(TSharedPtr<FDungeonEntityAssetItem>, Item)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args) { Item = Args._Item; }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(54, 48); }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Elements,
        int32 Layer, const FWidgetStyle&, bool) const override
    {
        const FSlateBrush* Brush = FAppStyle::GetBrush("WhiteBrush");
        FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(), Brush, ESlateDrawEffect::None, FLinearColor(0.035f, 0.04f, 0.05f));
        if (Item->Bounds.IsEmpty()) { return Layer; }
        const FVector2D Size = Geometry.GetLocalSize();
        const FVector2D Extent(Item->Bounds.Width(), Item->Bounds.Height());
        const double Scale = FMath::Min((Size.X - 6) / Extent.X, (Size.Y - 6) / Extent.Y);
        if (Scale <= 0) { return Layer; }
        const FVector2D Origin = (Size - Extent * Scale) * 0.5;
        const auto DrawCells = [&](const FDungeonCellSet& Cells, FLinearColor Color)
        {
            for (FIntPoint Cell : Cells.Positions)
            {
                const FVector2D Position(Cell.X - Item->Bounds.Min.X, Item->Bounds.Max.Y - 1 - Cell.Y);
                FSlateDrawElement::MakeBox(Elements, Layer + 1, Geometry.ToPaintGeometry(FVector2D(Scale),
                    FSlateLayoutTransform(Origin + Position * Scale)), Brush, ESlateDrawEffect::None, Color);
            }
        };
        DrawCells(Item->Grid.BorderCells, FLinearColor(0.31f, 0.34f, 0.36f));
        DrawCells(Item->Grid.WalkCells, FLinearColor(0.64f, 0.78f, 0.77f));
        DrawCells(Item->Grid.PlacementCells, FLinearColor(0.65f, 0.44f, 0.27f));
        return Layer + 1;
    }
private:
    TSharedPtr<FDungeonEntityAssetItem> Item;
};

static TSharedRef<SWidget> DungeonAssetCard(const FText& Name, const TSharedRef<SWidget>& Icon, float Size)
{
    return SNew(SVerticalBox).Visibility(EVisibility::HitTestInvisible)
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
        [ SNew(SBox).WidthOverride(Size).HeightOverride(Size)[ Icon ] ]
        + SVerticalBox::Slot().AutoHeight().Padding(2, 3).HAlign(HAlign_Center)
        [ SNew(STextBlock).Text(Name).WrapTextAt(Size + 4).Justification(ETextJustify::Center) ];
}

TSharedRef<SWidget> FDungeonAssetView::Element(const FDungeonElementListItem& Item, const TSharedPtr<FAssetThumbnailPool>& Pool, bool bIcons, float Size)
{
    if (!bIcons) { return SNew(STextBlock).Text(Item.Name).OverflowPolicy(ETextOverflowPolicy::Ellipsis); }
    return DungeonAssetCard(Item.Name, SNew(SDungeonElementThumbnail).Asset(Item.Asset).Pool(Pool), Size);
}

TSharedRef<SWidget> FDungeonAssetView::Entity(const TSharedPtr<FDungeonEntityAssetItem>& Item, bool bIcons)
{
    if (bIcons)
    {
        FEntityAssetEditor::PreparePreview(*Item);
        return DungeonAssetCard(Item->Name, SNew(SDungeonEntityGridThumbnail).Item(Item), 96);
    }
    const FGameplayTag Family = FDungeonCraftTags::GetEntityFamily(Item->Tags);
    const FText Kind = Item->RoomMode.IsSet()
        ? FText::FromString(Item->RoomMode.GetValue() == EDungeonRoomMode::Manual ? TEXT("Manual Room") : TEXT("Procedural Room"))
        : FText::FromName(Family.IsValid() ? Family.GetTagLeafName() : NAME_None);
    return SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
        [ SNew(STextBlock).Text(Item->Name).OverflowPolicy(ETextOverflowPolicy::Ellipsis) ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4, 0)
        [ SNew(STextBlock).Text(Kind).Font(FAppStyle::GetFontStyle("SmallFont")) ];
}

template <typename ItemType, typename MakeContent>
static TSharedRef<SWidget> DungeonAssetPicker(const FText& Label, FGameplayTag Root, const TArray<TSharedPtr<ItemType>>& Choices,
    const FText& Error, FDungeonAssetView::FPick Pick, const FSoftObjectPath& Selected, FDungeonAssetView::FIsPicked IsPicked, MakeContent Content)
{
    using FItem = TSharedPtr<ItemType>;
    using FBrowser = SDungeonAssetBrowser<ItemType>;
    TSharedRef<FBrowser> Browser = SNew(FBrowser)
        .Label(Label).SettingsName(TEXT("DungeonCraft.Picker.") + Root.ToString()).RootTag(Root)
        .Error(Error).SelectionMode(IsPicked.IsBound() ? ESelectionMode::None : ESelectionMode::Single)
        .OnMakeRow_Lambda([Pick, IsPicked, Content](FItem Item, const TSharedRef<STableViewBase>& Owner, bool bIcons)
        {
            TSharedRef<SWidget> Body = Content(Item, bIcons);
            if (IsPicked.IsBound())
            {
                Body = SNew(SCheckBox).Style(FAppStyle::Get(), "ToggleButtonCheckbox")
                    .IsChecked_Lambda([IsPicked, Item] { return IsPicked.IsBound() && IsPicked.Execute(Item->Asset) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
                    .OnCheckStateChanged_Lambda([Pick, Item](ECheckBoxState) { Pick.ExecuteIfBound(Item->Asset); })
                    [ Body ];
            }
            return SNew(STableRow<FItem>, Owner).Padding(3).ToolTipText(Item->Name)[ Body ];
        })
        .OnClicked_Lambda([Pick, IsPicked](FItem Item)
        {
            if (!IsPicked.IsBound() && Item)
            {
                Pick.ExecuteIfBound(Item->Asset);
                FSlateApplication::Get().DismissAllMenus();
            }
        });
    Browser->SetItems(Choices);
    if (!IsPicked.IsBound() && !Selected.IsNull()) { Browser->SelectPaths({Selected}); }
    return SNew(SBox).WidthOverride(480).HeightOverride(390)
        [ SNew(SVerticalBox)
            + SVerticalBox::Slot().FillHeight(1)[ Browser ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 4)
            [ SNew(SButton).Text(FText::FromString(TEXT("Clear selection")))
                .OnClicked_Lambda([Pick]
                {
                    Pick.ExecuteIfBound(FAssetData());
                    FSlateApplication::Get().DismissAllMenus();
                    return FReply::Handled();
                }) ] ];
}

TSharedRef<SWidget> FDungeonAssetView::PickElements(const FText& Label, FGameplayTag Root,
    const TArray<TSharedPtr<FDungeonElementListItem>>& Choices, const TSharedPtr<FAssetThumbnailPool>& Pool,
    const FText& Error, FPick Pick, const FSoftObjectPath& Selected, FIsPicked IsPicked)
{
    return DungeonAssetPicker(Label, Root, Choices, Error, Pick, Selected, IsPicked,
        [Pool](const auto& Item, bool bIcons) { return Element(*Item, Pool, bIcons); });
}
