#include "Views/Entities/SDungeonElementPicker.h"

#include "Services/DungeonAssetMetadata.h"
#include "Services/DungeonCraftAssetSubsystem.h"
#include "Presenters/Entities/EntityPresenter.h"
#include "Services/Entities/EntityPartSlots.h"
#include "Services/Entities/EntityEdit.h"
#include "DetailWidgetRow.h"
#include "IDetailGroup.h"
#include "IDetailPropertyRow.h"
#include "Misc/MessageDialog.h"
#include "PropertyHandle.h"
#include "Shared/Widgets/DungeonAssetView.h"
#include "Styling/AppStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SDungeonElementPicker::Construct(const FArguments& Args, TSharedPtr<FEntityPresenter> InPresenter)
{
    Presenter = InPresenter;
    if (Presenter) { Presenter->OnPaletteChanged.AddSP(this, &SDungeonElementPicker::RefreshTile); }
    Pool = Args._Pool;
    Slot = Args._Slot;
    bMultiSelectRoomFloors = Args._MultiSelectRoomFloors;
    Asset = Args._Asset;
    OnPicked = Args._OnPicked;
    Label = Args._Label;
    DecorationProperty = Args._DecorationProperty;
    DecorationTag = Args._DecorationTag;
    if (DecorationProperty)
    {
        ChildSlot
        [ SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
            [ SNew(SComboButton).OnGetMenuContent(this, &SDungeonElementPicker::MakeMenu)
                .ButtonContent()[ SNew(STextBlock).Text(Label) ] ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 3)
            [ SAssignNew(SelectedTile, SBox) ] ];
        RefreshDecorationTiles();
        return;
    }
    DisplayedAsset = Asset.Get();
    ChildSlot
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
        [ SNew(STextBlock).Text_Lambda([this, Label = Args._Label]
            {
                return bMultiSelectRoomFloors
                    ? FText::Format(FText::FromString(TEXT("{0} ({1})")), Label, FText::AsNumber(Presenter->GetRoomFloorCount()))
                    : Label;
            }) ]
        + SVerticalBox::Slot().AutoHeight()
        [ SNew(SComboButton).OnGetMenuContent(this, &SDungeonElementPicker::MakeMenu)
            .ButtonContent()[ SAssignNew(SelectedTile, SBox)[ MakeTile(DisplayedAsset) ] ] ]
    ];
}

void SDungeonElementPicker::RefreshTile(const FDungeonElementLibrary& Library)
{
    if (DecorationProperty) { RefreshDecorationTiles(); return; }
    DisplayedAsset = Asset.Get();
    SelectedTile->SetContent(MakeTile(DisplayedAsset));
}

void SDungeonElementPicker::Tick(const FGeometry& Geometry, double CurrentTime, float DeltaTime)
{
    SCompoundWidget::Tick(Geometry, CurrentTime, DeltaTime);
    if (DecorationProperty)
    {
        const FDungeonDecorationList* Choices = GetDecorations();
        if (!Choices) { return; }
        if (Choices->Num() != DisplayedDecorations.Num()) { RefreshDecorationTiles(); return; }
        for (int32 Index = 0; Index < Choices->Num(); ++Index)
        {
            if ((*Choices)[Index].Get() != DisplayedDecorations[Index].Get()) { RefreshDecorationTiles(); break; }
        }
        return;
    }
    const FAssetData Current = Asset.Get();
    if (Current.GetSoftObjectPath() != DisplayedAsset.GetSoftObjectPath())
    {
        DisplayedAsset = Current;
        SelectedTile->SetContent(MakeTile(Current));
    }
}

TSharedRef<SWidget> SDungeonElementPicker::MakeTile(const FAssetData& Choice) const
{
    if (!Choice.IsValid()) { return SNew(STextBlock).Margin(6).Text(FText::FromString(TEXT("Choose"))); }
    FDungeonElementListItem Item;
    Item.Asset = Choice;
    Item.Name = FElementAssetMetadata::GetName(Choice);
    return SNew(SBox).WidthOverride(84).ToolTipText(Item.Name)[ FDungeonAssetView::Element(Item, Pool, true, 64) ];
}

void SDungeonElementPicker::RefreshDecorationTiles()
{
    auto Tiles = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4, 4));
    DisplayedDecorations.Reset();
    if (const FDungeonDecorationList* Choices = GetDecorations())
    {
        for (UDungeonElement* Element : *Choices)
        {
            DisplayedDecorations.Add(Element);
            const FAssetData Choice(Element);
            const FText Name = Choice.IsValid() ? FElementAssetMetadata::GetName(Choice) : FText::FromString(TEXT("Missing element"));
            Tiles->AddSlot()
            [ SNew(SButton).ContentPadding(3)
                .ToolTipText(FText::Format(FText::FromString(TEXT("Remove {0}")), Name))
                .OnClicked_Lambda([this, Choice]
                {
                    ToggleDecoration(Choice);
                    return FReply::Handled();
                })
                [ Choice.IsValid() ? MakeTile(Choice) : StaticCastSharedRef<SWidget>(SNew(STextBlock).Text(Name)) ] ];
        }
    }
    SelectedTile->SetContent(Tiles);
}

const FDungeonDecorationList* SDungeonElementPicker::GetDecorations() const
{
    void* Data = nullptr;
    return DecorationProperty->GetValueData(Data) == FPropertyAccess::Success ? static_cast<const FDungeonDecorationList*>(Data) : nullptr;
}

void SDungeonElementPicker::ToggleDecoration(const FAssetData& Choice, bool bClearAll)
{
    if (Presenter)
    {
        Presenter->ToggleDecoration(*DecorationProperty, DecorationTag, Choice, bClearAll);
        return;
    }
    FText Error;
    FEntityEdit::ToggleDecoration(*DecorationProperty, DecorationTag, Choice, bClearAll, Error);
    if (!Error.IsEmpty()) { FMessageDialog::Open(EAppMsgType::Ok, Error); }
}

void SDungeonElementPicker::AddDecorationRow(IDetailGroup& Group, const TSharedRef<IPropertyHandle>& Property, FGameplayTag Tag,
    const TSharedRef<FAssetThumbnailPool>& InPool, TSharedPtr<FEntityPresenter> InPresenter)
{
    auto Enabled = TAttribute<bool>::CreateLambda([InPresenter, Tag]
    {
        if (!InPresenter) { return true; }
        const UDungeonEntity* Entity = InPresenter->GetEntity();
        return Entity && Entity->Decorations.bEnabled && (Tag == DungeonCraftTag_FloorDecor ? Entity->Decorations.bFloor : Entity->Decorations.bWalls);
    });
    Group.AddPropertyRow(Property).IsEnabled(Enabled).ShowPropertyButtons(false).CustomWidget(false).WholeRowContent()
    [ SNew(SDungeonElementPicker, InPresenter).Label(Property->GetPropertyDisplayName()).Pool(InPool)
        .DecorationProperty(Property).DecorationTag(Tag) ];
}

TSharedRef<SWidget> SDungeonElementPicker::MakeMenu()
{
    if (DecorationProperty)
    {
        FDungeonElementLibrary Library = UDungeonCraftAssetSubsystem::Get().FindDecorations(DecorationTag);
        const FName Field = DecorationProperty->GetProperty()->GetFName();
        if (Field == GET_MEMBER_NAME_CHECKED(FDungeonVegetationPalette, Grass) || Field == GET_MEMBER_NAME_CHECKED(FDungeonVegetationPalette, Flowers))
        {
            Library.Items.RemoveAll([](const auto& Item) { return !Item->Asset.IsInstanceOf(UDungeonStaticMeshElement::StaticClass()); });
        }
        const auto Selected = FDungeonAssetView::FIsPicked::CreateSPLambda(this, [this](const FAssetData& Choice)
        {
            const auto* Choices = GetDecorations();
            const auto* Element = Cast<UDungeonElement>(Choice.FastGetAsset());
            return Choices && Element && Choices->Contains(Element);
        });
        const auto Pick = FDungeonAssetView::FPick::CreateSPLambda(this, [this](const FAssetData& Choice) { ToggleDecoration(Choice, !Choice.IsValid()); });
        return FDungeonAssetView::PickElements(Label, DecorationTag, Library.Items, Pool, Library.Error, Pick, {}, Selected);
    }
    const FDungeonElementLibrary& Library = Presenter->GetElementLibrary();
    const auto Choices = Library.Items.FilterByPredicate([this](const auto& Item) { return FEntityPartSlots::MatchesRuleElement(*Item, Slot); });
    const TWeakObjectPtr<UDungeonEntity> Target = Presenter->GetEntity();
    FDungeonAssetView::FIsPicked Selected;
    if (bMultiSelectRoomFloors)
    {
        Selected = FDungeonAssetView::FIsPicked::CreateSPLambda(this, [this, Target](const FAssetData& Choice)
        {
            return Target.IsValid() && Target.Get() == Presenter->GetEntity() && Presenter->IsRoomFloorSelected(Choice);
        });
    }
    auto Pick = FDungeonAssetView::FPick::CreateSPLambda(this, [this, Target](const FAssetData& Choice)
    {
        if (Target.IsValid() && Target.Get() == Presenter->GetEntity()) { OnPicked.ExecuteIfBound(Choice); }
    });
    return FDungeonAssetView::PickElements(Label, DungeonCraftTag_Element, Choices, Pool, Library.Error, Pick, Asset.Get(FAssetData()).GetSoftObjectPath(), Selected);
}
