#include "Views/Entities/SDungeonEntitySettings.h"

#include "Presenters/Entities/EntityPresenter.h"

#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "IDetailCustomization.h"
#include "IDetailGroup.h"
#include "IDetailPropertyRow.h"
#include "DetailWidgetRow.h"
#include "IDetailsView.h"
#include "PropertyHandle.h"
#include "PropertyEditorDelegates.h"
#include "PropertyEditorModule.h"
#include "UObject/UnrealType.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBox.h"
#include "AssetThumbnail.h"
#include "Element/DungeonElement.h"
#include "Generation/DungeonSeed.h"
#include "Views/Entities/SDungeonElementPicker.h"
#include "Views/Entities/Viewport/SDungeonEntityViewport.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Text/STextBlock.h"

class FEntityDecorationDetails : public IDetailCustomization
{
public:
    FEntityDecorationDetails(const TSharedRef<FEntityPresenter>& InPresenter, const TSharedRef<FAssetThumbnailPool>& InPool)
        : Presenter(InPresenter), Pool(InPool) {}

    virtual void CustomizeDetails(IDetailLayoutBuilder& Builder) override
    {
        const TSharedRef<IPropertyHandle> Settings = Builder.GetProperty(GET_MEMBER_NAME_CHECKED(UDungeonEntity, Decorations));
        const auto Entities = Builder.GetObjectsOfTypeBeingCustomized<UDungeonEntity>();
        if (!Settings->IsValidHandle() || Entities.IsEmpty()) { return; }
        Builder.HideProperty(Settings);
        IDetailCategoryBuilder& Category = Builder.EditCategory("DecorationSettings", FText::FromString(TEXT("Decorations")));
        const auto Field = [&Settings](FName Name) { return Settings->GetChildHandle(Name).ToSharedRef(); };
        const auto AddPalette = [&](IDetailGroup& Group, FName Name, FGameplayTag Tag)
        {
            SDungeonElementPicker::AddDecorationRow(Group, Field(Name), Tag, Pool, Presenter);
        };
        Category.AddProperty(Field(GET_MEMBER_NAME_CHECKED(FDungeonRoomDecorations, bEnabled)));

        using FSettings = FDungeonRoomDecorations;
        IDetailGroup& Floor = Category.AddGroup("FloorDecorationSettings", FText::FromString(TEXT("Floor Decorations")));
        Floor.HeaderProperty(Field(GET_MEMBER_NAME_CHECKED(FSettings, bFloor)));
        Floor.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FSettings, VegetationGraph)));
        AddPalette(Floor, GET_MEMBER_NAME_CHECKED(FSettings, Flowers), DungeonCraftTag_FloorDecor);
        AddPalette(Floor, GET_MEMBER_NAME_CHECKED(FSettings, Grass), DungeonCraftTag_FloorDecor);
        const auto FloorEnabled = TAttribute<bool>::CreateLambda([Entity = TWeakObjectPtr<UDungeonEntity>(Entities[0])]
        {
            return Entity.IsValid() && Entity->Decorations.bEnabled && Entity->Decorations.bFloor;
        });
        Floor.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FSettings, GrassDensity))).IsEnabled(FloorEnabled);
        Floor.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FSettings, BrushRadius))).IsEnabled(FloorEnabled);
        Floor.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FSettings, TuftDensity))).IsEnabled(FloorEnabled);
        Floor.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FSettings, FlowerDensity))).IsEnabled(FloorEnabled);
        AddPalette(Floor, GET_MEMBER_NAME_CHECKED(FSettings, Pebbles), DungeonCraftTag_FloorDecor);
        Floor.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FSettings, PebbleDensity)));

        if (!FSettings::SupportsWalls(Entities[0]->GetFamilyTag())) { return; }
        IDetailGroup& Walls = Category.AddGroup("WallDecorationSettings", FText::FromString(TEXT("Wall Decorations")));
        Walls.HeaderProperty(Field(GET_MEMBER_NAME_CHECKED(FSettings, bWalls)));
        AddPalette(Walls, GET_MEMBER_NAME_CHECKED(FSettings, Banners), DungeonCraftTag_WallDecor);
        Walls.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FSettings, MaxBannersPerWall)));
        AddPalette(Walls, GET_MEMBER_NAME_CHECKED(FSettings, WallAccents), DungeonCraftTag_WallDecor);
        AddPalette(Walls, GET_MEMBER_NAME_CHECKED(FSettings, WallFootMoss), DungeonCraftTag_WallDecor);
        Walls.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FSettings, CornerMossChance)));
    }

private:
    TSharedRef<FEntityPresenter> Presenter;
    TSharedRef<FAssetThumbnailPool> Pool;
};

void SDungeonEntitySettings::Construct(const FArguments& InArgs, const TSharedRef<FEntityPresenter>& InPresenter,
    const TSharedRef<SDungeonEntityViewport>& InPreview)
{
    Presenter = InPresenter;
    Preview = InPreview;
    FDetailsViewArgs Args;
    Args.bHideSelectionTip = true;
    Args.bAllowSearch = false;
    Args.bShowOptions = false;
    Args.ColumnWidth = 0.3f;
    Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
    FPropertyEditorModule& Properties = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
    EntityDetailsView = Properties.CreateDetailView(Args);
    DecorationDetailsView = Properties.CreateDetailView(Args);
    DecorationDetailsView->RegisterInstancedCustomPropertyLayout(UDungeonEntity::StaticClass(), FOnGetDetailCustomizationInstance::CreateLambda(
        [InPresenter, Pool = MakeShared<FAssetThumbnailPool>(128)]() -> TSharedRef<IDetailCustomization> { return MakeShared<FEntityDecorationDetails>(InPresenter, Pool); }));
    DecorationDetailsView->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateLambda([](const FPropertyAndParent& Property)
    {
        const FProperty& Root = Property.ParentProperties.IsEmpty() ? Property.Property : *Property.ParentProperties.Last();
        return Root.GetFName() == GET_MEMBER_NAME_CHECKED(UDungeonEntity, Decorations);
    }));
    EntityDetailsView->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateLambda([this](const FPropertyAndParent& Property)
    {
        const FName Name = Property.Property.GetFName();
        const FName Root = Property.ParentProperties.IsEmpty() ? Name : Property.ParentProperties.Last()->GetFName();
        if (!Presenter->GetEntity()) { return false; }
        if (Root == GET_MEMBER_NAME_CHECKED(UDungeonEntity, RoomMode)
            || Root == GET_MEMBER_NAME_CHECKED(UDungeonEntity, PreviewSeed)) { return false; }
        if (Root == GET_MEMBER_NAME_CHECKED(UDungeonEntity, CellOverrides)) { return false; }
        if (Root == GET_MEMBER_NAME_CHECKED(UDungeonEntity, Openings)) { return Presenter->GetEntity()->IsManualRoom(); }
        if (Root == GET_MEMBER_NAME_CHECKED(UDungeonEntity, OpeningRules)) { return Presenter->GetPart() == INDEX_NONE; }
        if (Root == GET_MEMBER_NAME_CHECKED(UDungeonEntity, Decorations)) { return false; }
        if (Root == GET_MEMBER_NAME_CHECKED(UDungeonEntity, RoomGeneration))
        {
            return Presenter->GetEntity()->GetFamilyTag() == DungeonCraftTag_EntityRoom && !Presenter->GetEntity()->IsManualRoom();
        }
        if (Root == GET_MEMBER_NAME_CHECKED(UDungeonEntity, Corridor)
            || Root == GET_MEMBER_NAME_CHECKED(UDungeonEntity, CorridorPreview))
        {
            return Presenter->GetEntity()->GetFamilyTag() == DungeonCraftTag_EntityCorridor && Presenter->GetPart() == INDEX_NONE;
        }
        if (Root == GET_MEMBER_NAME_CHECKED(UDungeonEntity, DoorRules)) { return Presenter->GetEntity()->GetFamilyTag() == DungeonCraftTag_EntityDoor; }
        return Root != GET_MEMBER_NAME_CHECKED(UDungeonEntity, DisplayName)
            && Root != GET_MEMBER_NAME_CHECKED(UDungeonEntity, Placements)
            && Root != GET_MEMBER_NAME_CHECKED(UDungeonEntity, PlacementGroups)
            && (Root != GET_MEMBER_NAME_CHECKED(UDungeonEntity, CellSize) || (!Presenter->GetEntity()->IsManualRoom() && Presenter->GetPart() == INDEX_NONE));
    }));
    EntityDetailsView->SetIsPropertyReadOnlyDelegate(FIsPropertyReadOnly::CreateLambda([this](const FPropertyAndParent& Property)
    {
        return Presenter->IsPropertyReadOnly(Property.Property.GetFName());
    }));

    ChildSlot
    [
        SNew(SScrollBox)
        + SScrollBox::Slot().Padding(0, 0, 0, 6)[ MakeEntityControls() ]
        + SScrollBox::Slot().Padding(0, 0, 0, 6)
        [ SNew(SBox).Visibility_Lambda([this] { return Presenter->HasEntity() ? EVisibility::Visible : EVisibility::Collapsed; })
            [ EntityDetailsView.ToSharedRef() ] ]
        + SScrollBox::Slot()[ MakePreviewControls() ]
    ];
}

void SDungeonEntitySettings::RefreshDetails()
{
    UDungeonEntity* Entity = Presenter->GetEntity();
    EntityDetailsView->SetObject(Entity, true);
    const bool bShowDecorations = Entity && Presenter->GetPart() == INDEX_NONE && FDungeonRoomDecorations::SupportsFloor(Entity->GetFamilyTag());
    DecorationDetailsView->SetObject(bShowDecorations ? Entity : nullptr, true);
    DecorationDetailsView->SetVisibility(bShowDecorations ? EVisibility::Visible : EVisibility::Collapsed);
}

TSharedRef<SWidget> SDungeonEntitySettings::MakePartPicker(EDungeonEntityElementSlot Slot, const TCHAR* Label,
    const TSharedRef<FAssetThumbnailPool>& Pool, bool bMultiSelectRoomFloors)
{
    return SNew(SDungeonElementPicker, Presenter.ToSharedRef()).Label(FText::FromString(Label)).Pool(Pool)
        .Slot(Slot)
        .MultiSelectRoomFloors(bMultiSelectRoomFloors)
        .Asset_Lambda([this, Slot]
        {
            const FDungeonElementPlacement* Placement = Presenter->GetRuleSlot(Slot);
            return Placement && IsValid(Placement->Element.Get()) ? FAssetData(Placement->Element.Get()) : FAssetData();
        })
        .OnPicked_Lambda([this, Slot, bMultiSelectRoomFloors](const FAssetData& Asset)
        {
            if (bMultiSelectRoomFloors) { Presenter->ToggleRoomFloor(Asset, Preview->GetPreviewWorld()); }
            else { Presenter->SetRuleElement(Asset, Slot, Preview->GetPreviewWorld()); }
        });
}

FReply SDungeonEntitySettings::EditCorridorPart(int32 Part)
{
    if (Presenter->HasEntity() && Presenter->GetEntity()->GetFamilyTag() == DungeonCraftTag_EntityCorridor) { Presenter->Edit(Presenter->GetEntity(), Part); }
    return FReply::Handled();
}

TSharedRef<SWidget> SDungeonEntitySettings::MakeRoomControls()
{
    const TSharedRef<FAssetThumbnailPool> Pool = MakeShared<FAssetThumbnailPool>(128);
    return SNew(SVerticalBox)
        .Visibility_Lambda([this] { return Presenter->HasEntity() && Presenter->GetEntity()->GetFamilyTag() == DungeonCraftTag_EntityRoom ? EVisibility::Visible : EVisibility::Collapsed; })
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
        [ SNew(STextBlock).Text_Lambda([this]
            {
                const UDungeonEntity* Entity = Presenter->GetEntity();
                if (!Entity) { return FText::GetEmpty(); }
                return FText::FromString(Entity->IsManualRoom() ? TEXT("Mode: Manual") : TEXT("Mode: Procedural"));
            }) ]
        + SVerticalBox::Slot().AutoHeight()
        [ SNew(SVerticalBox)
            .Visibility_Lambda([this] { return Presenter->HasEntity() && !Presenter->GetEntity()->IsManualRoom() ? EVisibility::Visible : EVisibility::Collapsed; })
            + SVerticalBox::Slot().AutoHeight()
            [ SNew(STextBlock).Text(FText::FromString(TEXT("Room Pieces"))).Font(FAppStyle::GetFontStyle("BoldFont")) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 4)
            [ SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6, 4))
                + SWrapBox::Slot()[ MakePartPicker(EDungeonEntityElementSlot::Floor, TEXT("Floors"), Pool, true) ]
                + SWrapBox::Slot()[ MakePartPicker(EDungeonEntityElementSlot::Wall1m, TEXT("Wall 1m"), Pool) ]
                + SWrapBox::Slot()[ MakePartPicker(EDungeonEntityElementSlot::Wall2m, TEXT("Wall 2m"), Pool) ]
                + SWrapBox::Slot()[ MakePartPicker(EDungeonEntityElementSlot::Corner, TEXT("Outer Corner"), Pool) ]
                + SWrapBox::Slot()[ MakePartPicker(EDungeonEntityElementSlot::InnerCorner, TEXT("Inner Corner"), Pool) ] ] ];
}

TSharedRef<SWidget> SDungeonEntitySettings::MakePreviewControls()
{
    return SNew(SVerticalBox)
        .Visibility_Lambda([this]
        {
            const UDungeonEntity* Entity = Presenter->GetEntity();
            return Entity && Presenter->GetPart() == INDEX_NONE && Entity->UsesPreviewSeed() ? EVisibility::Visible : EVisibility::Collapsed;
        })
        + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 4)
        [ SNew(STextBlock).Text(FText::FromString(TEXT("Preview"))).Font(FAppStyle::GetFontStyle("BoldFont")) ]
        + SVerticalBox::Slot().AutoHeight()
        [ SNew(SNumericEntryBox<int32>).AllowSpin(false)
            .Value_Lambda([this] { return Presenter->HasEntity() ? TOptional<int32>(Presenter->GetEntity()->PreviewSeed) : TOptional<int32>(); })
            .OnValueCommitted_Lambda([this](int32 Value, ETextCommit::Type Commit)
            {
                if (Presenter->HasEntity() && Commit != ETextCommit::OnCleared)
                {
                    Presenter->SetPreviewSeed(Value);
                }
            })
            .Label()[ SNew(STextBlock).Text(FText::FromString(TEXT("Seed"))) ] ]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 4)
        [ SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 4, 0)
            [ SNew(SButton).Text(FText::FromString(TEXT("New Seed"))).HAlign(HAlign_Center)
                .OnClicked_Lambda([this]
                {
                    if (Presenter->HasEntity())
                    {
                        Presenter->SetPreviewSeed(FDungeonSeed::NewRandom());
                        Presenter->RefreshPreview();
                        Preview->FocusAll();
                    }
                    return FReply::Handled();
                }) ]
            + SHorizontalBox::Slot().FillWidth(1)
            [ SNew(SButton).Text(FText::FromString(TEXT("Preview Seed"))).HAlign(HAlign_Center)
                .OnClicked_Lambda([this] { Presenter->RefreshPreview(); Preview->FocusAll(); return FReply::Handled(); }) ] ]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 4)
        [ SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] { return Preview->GetPreviewSummary(); })
            .Visibility_Lambda([this] { return Preview->GetBuildError().IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; }) ];
}

TSharedRef<SWidget> SDungeonEntitySettings::MakeEntityControls()
{
    const auto Show = [this](FGameplayTag Family)
    {
        return Presenter->HasEntity() && Presenter->GetEntity()->GetFamilyTag() == Family ? EVisibility::Visible : EVisibility::Collapsed;
    };
    const TSharedRef<FAssetThumbnailPool> Pool = MakeShared<FAssetThumbnailPool>(128);
    const TCHAR* PartNames[] = {TEXT("1 Cell"), TEXT("3 Cells"), TEXT("Corner")};
    TSharedRef<SHorizontalBox> Parts = SNew(SHorizontalBox);
    for (int32 Index = 0; Index < FDungeonCorridorRules::PartCount; ++Index)
    {
        Parts->AddSlot().FillWidth(1).Padding(0, 0, 4, 0)
        [ SNew(SButton).Text(FText::FromString(PartNames[Index]))
            .HAlign(HAlign_Center).IsEnabled_Lambda([this, Index] { return Presenter->GetPart() != Index; })
            .OnClicked(this, &SDungeonEntitySettings::EditCorridorPart, Index) ];
    }
    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()[ MakeRoomControls() ]
        + SVerticalBox::Slot().AutoHeight()
        [ SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6, 4))
            .Visibility_Lambda([Show] { return Show(DungeonCraftTag_EntityDoor); })
            + SWrapBox::Slot()[ MakePartPicker(EDungeonEntityElementSlot::Door, TEXT("Door"), Pool) ]
            + SWrapBox::Slot()[ MakePartPicker(EDungeonEntityElementSlot::Floor, TEXT("Floor"), Pool) ] ]
        + SVerticalBox::Slot().AutoHeight()
        [ SNew(SVerticalBox)
            .Visibility_Lambda([Show] { return Show(DungeonCraftTag_EntityCorridor); })
            + SVerticalBox::Slot().AutoHeight()[ Parts ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
            [ SNew(SButton).Text(FText::FromString(TEXT("Preview")))
                .Visibility_Lambda([this] { return Presenter->GetPart() == INDEX_NONE ? EVisibility::Collapsed : EVisibility::Visible; })
                .OnClicked_Lambda([this] { return EditCorridorPart(INDEX_NONE); }) ] ]
        + SVerticalBox::Slot().AutoHeight()[ DecorationDetailsView.ToSharedRef() ];
}
