#include "Views/Dungeons/SDungeonPanel.h"

#include "Generation/DungeonSeed.h"
#include "Presenters/Dungeons/DungeonPresenter.h"
#include "Views/Dungeons/SDungeonEntityChecklist.h"
#include "Shared/Preview/DungeonPreviewScene.h"
#include "Views/Dungeons/SDungeonFloorPlan.h"
#include "Views/Dungeons/SDungeonViewport.h"
#include "Editor.h"
#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "IDetailCustomization.h"
#include "IDetailGroup.h"
#include "PropertyHandle.h"
#include "IDetailsView.h"
#include "PropertyEditorDelegates.h"
#include "PropertyEditorModule.h"
#include "Styling/AppStyle.h"
#include "UObject/UnrealType.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

class FCavernDetails : public IDetailCustomization
{
public:
    virtual void CustomizeDetails(IDetailLayoutBuilder& Builder) override
    {
        auto Offset = Builder.GetProperty(GET_MEMBER_NAME_CHECKED(UDungeonDefinition, OuterWallOffset));
        auto Settings = Builder.GetProperty(GET_MEMBER_NAME_CHECKED(UDungeonDefinition, CavernSettings));
        Builder.HideProperty(Offset);
        Builder.HideProperty(Settings);
        auto& Cavern = Builder.EditCategory("Cavern");
        const auto Field = [&Settings](FName Name) { return Settings->GetChildHandle(Name).ToSharedRef(); };
        auto& Wall = Cavern.AddGroup("OuterWall", FText::FromString(TEXT("Outer Wall")), false, true);
        Wall.AddPropertyRow(Offset);
        Wall.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FDungeonCavernSettings, WallHeight)));
        Wall.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FDungeonCavernSettings, WallDepth)));

        auto& Fog = Cavern.AddGroup("DepthFog", FText::FromString(TEXT("Fog")), false, true);
        Fog.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FDungeonCavernSettings, FloorFogDensity)));
        Fog.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FDungeonCavernSettings, FogDensityDoublingDepth)));
        Fog.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FDungeonCavernSettings, FogColor)));
        Fog.AddPropertyRow(Field(GET_MEMBER_NAME_CHECKED(FDungeonCavernSettings, FogFill)));
    }
};

void SDungeonPanel::Construct(const FArguments& InArgs)
{
    OnOpenEntity = InArgs._OnOpenEntity;
    const TSharedRef<FDungeonPreviewScene> Scene = MakeShared<FDungeonPreviewScene>();
    Presenter = MakeShared<FDungeonPresenter>(Scene);
    FDetailsViewArgs Args;
    Args.bHideSelectionTip = true;
    Args.bAllowSearch = true;
    Args.bShowOptions = false;
    Args.ColumnWidth = 0.6f;
    Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
    Details = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(Args);
    Details->RegisterInstancedCustomPropertyLayout(UDungeonDefinition::StaticClass(), FOnGetDetailCustomizationInstance::CreateLambda(
        []() -> TSharedRef<IDetailCustomization> { return MakeShared<FCavernDetails>(); }));
    Details->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateLambda([](const FPropertyAndParent& Property)
    {
        const FName Root = Property.ParentProperties.IsEmpty() ? Property.Property.GetFName() : Property.ParentProperties.Last()->GetFName();
        return Root == GET_MEMBER_NAME_CHECKED(UDungeonDefinition, OuterWallOffset)
            || Root == GET_MEMBER_NAME_CHECKED(UDungeonDefinition, CavernSettings)
            || Root == GET_MEMBER_NAME_CHECKED(UDungeonDefinition, WorldSettings)
            || Property.Property.GetOwnerStruct() == FDungeonGenerationSettings::StaticStruct()
            || Property.Property.GetFName() == GET_MEMBER_NAME_CHECKED(UDungeonDefinition, Settings);
    }));
    SAssignNew(FloorPlan, SDungeonFloorPlan).OnInstanceSelected(Presenter.ToSharedRef(), &FDungeonPresenter::SelectInstance);
    SAssignNew(Preview, SDungeonViewport).Scene(Scene).OnInstanceSelected(Presenter.ToSharedRef(), &FDungeonPresenter::SelectInstance);
    ChildSlot
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()[ MakeToolbar() ]
        + SVerticalBox::Slot().FillHeight(1)
        [
            SNew(SSplitter)
            + SSplitter::Slot().Value(0.28f)[ MakeLibrary() ]
            + SSplitter::Slot().Value(0.47f)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(10, 6)
                [ SNew(STextBlock).Text(Presenter.ToSharedRef(), &FDungeonPresenter::GetSummary).AutoWrapText(true)
                    .Visibility_Lambda([this] { return Presenter->GetSummary().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; }) ]
                + SVerticalBox::Slot().FillHeight(1)
                [
                    SNew(SWidgetSwitcher).WidgetIndex_Lambda([this] { return bShowPlan ? 1 : 0; })
                    + SWidgetSwitcher::Slot()[ Preview.ToSharedRef() ]
                    + SWidgetSwitcher::Slot()[ FloorPlan.ToSharedRef() ]
                ]
            ]
            + SSplitter::Slot().Value(0.25f)[ MakeInspector() ]
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(10, 6)
        [ SNew(STextBlock).Text(this, &SDungeonPanel::GetStatus).AutoWrapText(true)
            .Visibility_Lambda([this] { return GetStatus().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; }) ]
    ];
    Presenter->OnDefinitionChanged.BindSP(this, &SDungeonPanel::ShowDefinition);
    Presenter->OnLibraryChanged.BindSP(EntityChecklist.ToSharedRef(), &SDungeonEntityChecklist::Refresh);
    Presenter->OnLayoutChanged.BindSP(this, &SDungeonPanel::ShowLayout);
    Presenter->OnSelectionChanged.BindSP(this, &SDungeonPanel::ShowSelection);
    Presenter->Initialize();
}

TSharedRef<SWidget> SDungeonPanel::MakeToolbar()
{
    const auto PlanOptionsVisibility = [this] { return bShowPlan ? EVisibility::Visible : EVisibility::Collapsed; };
    return SNew(SBorder).Padding(8)
    [
        SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6, 6))
        + SWrapBox::Slot()
        [ SNew(SButton).ButtonStyle(FAppStyle::Get(), "PrimaryButton")
            .Text_Lambda([this] { return FText::FromString(Presenter->IsGenerating() ? TEXT("Generating...") : TEXT("Generate")); })
            .IsEnabled_Lambda([this] { return Presenter->CanGenerate(); })
            .OnClicked_Lambda([this] { Presenter->RequestGenerate(); return FReply::Handled(); }) ]
        + SWrapBox::Slot().VAlign(VAlign_Center)[ SNew(STextBlock).Text(FText::FromString(TEXT("Seed"))) ]
        + SWrapBox::Slot()
        [ SNew(SBox).WidthOverride(110)
            [ SNew(SNumericEntryBox<int32>).AllowSpin(false).MinValue(1).IsEnabled(Presenter.ToSharedRef(), &FDungeonPresenter::CanGenerate)
                .Value_Lambda([this]() -> TOptional<int32> { return Presenter->HasDungeon() ? TOptional<int32>(Presenter->GetDefinition()->PreviewSeed) : TOptional<int32>(); })
                .OnValueCommitted_Lambda([this](int32 Value, ETextCommit::Type) { Presenter->SetSeed(Value); }) ] ]
        + SWrapBox::Slot()
        [ SNew(SButton).Text(FText::FromString(TEXT("Random")))
            .ToolTipText(FText::FromString(TEXT("Pick a seed for the next generation.")))
            .IsEnabled(Presenter.ToSharedRef(), &FDungeonPresenter::CanGenerate)
            .OnClicked_Lambda([this] { Presenter->SetSeed(FDungeonSeed::NewRandom()); return FReply::Handled(); }) ]
        + SWrapBox::Slot()
        [ SNew(SButton).Text(FText::FromString(TEXT("Save"))).ToolTipText(FText::FromString(TEXT("Save (Ctrl+S)")))
            .IsEnabled(Presenter.ToSharedRef(), &FDungeonPresenter::HasDungeon).OnClicked_Lambda([this] { Presenter->SaveDungeon(); return FReply::Handled(); }) ]
        + SWrapBox::Slot()
        [ SNew(SButton).Text_Lambda([this] { return FText::FromString(bShowPlan ? TEXT("3D") : TEXT("Plan")); })
            .OnClicked_Lambda([this] { bShowPlan = !bShowPlan; return FReply::Handled(); }) ]
        + SWrapBox::Slot()
        [ SNew(SButton).Text(FText::FromString(TEXT("Focus"))).ToolTipText(FText::FromString(TEXT("Focus selection (F)")))
            .OnClicked(this, &SDungeonPanel::FrameSelection) ]
        + SWrapBox::Slot().VAlign(VAlign_Center)
        [ SNew(SCheckBox).IsChecked(ECheckBoxState::Checked).Visibility_Lambda(PlanOptionsVisibility)
            .ToolTipText(FText::FromString(TEXT("Show room numbers and names.")))
            .OnCheckStateChanged_Lambda([this](ECheckBoxState State) { FloorPlan->SetShowLabels(State == ECheckBoxState::Checked); })
            [ SNew(STextBlock).Text(FText::FromString(TEXT("Room Names"))) ] ]
        + SWrapBox::Slot().VAlign(VAlign_Center)
        [ SNew(SCheckBox).IsChecked(ECheckBoxState::Checked).Visibility_Lambda(PlanOptionsVisibility)
            .ToolTipText(FText::FromString(TEXT("Bright lines mark connected openings. Dark lines mark sealed openings.")))
            .OnCheckStateChanged_Lambda([this](ECheckBoxState State) { FloorPlan->SetShowOpenings(State == ECheckBoxState::Checked); })
            [ SNew(STextBlock).Text(FText::FromString(TEXT("Opening Markers"))) ] ]
    ];
}

TSharedRef<SWidget> SDungeonPanel::MakeLibrary()
{
    return SNew(SBorder).Padding(8)
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().FillHeight(0.68f)
        [ SAssignNew(EntityChecklist, SDungeonEntityChecklist).Presenter(Presenter).OnEditEntity(OnOpenEntity) ]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 6)
        [ SNew(STextBlock).Text(FText::FromString(TEXT("Generated instances"))) ]
        + SVerticalBox::Slot().FillHeight(0.32f)
        [ SAssignNew(InstanceList, SListView<TSharedPtr<FDungeonInstanceListItem>>).ListItemsSource(&Presenter->GetInstances())
            .SelectionMode(ESelectionMode::Single).OnGenerateRow(this, &SDungeonPanel::MakeInstanceRow)
            .OnSelectionChanged_Lambda([this](TSharedPtr<FDungeonInstanceListItem> Item, ESelectInfo::Type)
                { if (!bSelecting && Item) { Presenter->SelectInstance(Item->Instance); } })
            .OnMouseButtonDoubleClick_Lambda([this](TSharedPtr<FDungeonInstanceListItem> Item)
                { if (Item) { Presenter->SelectInstance(Item->Instance); FrameSelection(); } }) ]
    ];
}

TSharedRef<SWidget> SDungeonPanel::MakeInspector()
{
    return SNew(SBorder).Padding(8)
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
        [ SNew(STextBlock).Text(FText::FromString(TEXT("Generation settings"))) ]
        + SVerticalBox::Slot().FillHeight(1)[ Details.ToSharedRef() ]
        + SVerticalBox::Slot().AutoHeight()
        [ SNew(SVerticalBox)
            .Visibility_Lambda([this] { return Presenter->GetSelectedIndex() == INDEX_NONE ? EVisibility::Collapsed : EVisibility::Visible; })
            + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 4)
            [ SNew(STextBlock).Text(FText::FromString(TEXT("Selection"))) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
            [ SNew(STextBlock).Text(Presenter.ToSharedRef(), &FDungeonPresenter::GetSelectionText).AutoWrapText(true) ]
            + SVerticalBox::Slot().AutoHeight()
            [ SNew(SButton).Text(FText::FromString(TEXT("Edit Source Entity")))
                .IsEnabled_Lambda([this] { return Presenter->GetSelectedSource() != nullptr; })
                .OnClicked_Lambda([this]
                {
                    if (UDungeonEntity* Source = Presenter->GetSelectedSource()) { OnOpenEntity.ExecuteIfBound(Source); }
                    return FReply::Handled();
                }) ] ]
    ];
}

TSharedRef<ITableRow> SDungeonPanel::MakeInstanceRow(TSharedPtr<FDungeonInstanceListItem> Item, const TSharedRef<STableViewBase>& Owner)
{
    return SNew(STableRow<TSharedPtr<FDungeonInstanceListItem>>, Owner).Padding(6)
    [ SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(Item->Name) ]
        + SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(Item->Description)
            .ColorAndOpacity(FSlateColor(FLinearColor(0.62f, 0.66f, 0.7f))).Font(FAppStyle::GetFontStyle("SmallFont")) ] ];
}

void SDungeonPanel::ShowDefinition()
{
    Details->SetObject(Presenter->GetDefinition(), true);
}

void SDungeonPanel::ShowLayout(const TArray<TWeakObjectPtr<ADungeonEntityActor>>& Actors)
{
    const TSharedPtr<const FDungeonLayout>& Layout = Presenter->GetLayout();
    FloorPlan->SetLayout(Layout);
    if (Layout) { bShowPlan = Actors.IsEmpty(); }
    Preview->SetActors(Actors);
    InstanceList->RequestListRefresh();
    ShowSelection();
}

void SDungeonPanel::ShowSelection()
{
    const int32 Selected = Presenter->GetSelectedIndex();
    FloorPlan->SetSelection(Selected);
    Preview->SetSelection(Selected);
    TGuardValue<bool> Guard(bSelecting, true);
    InstanceList->ClearSelection();
    const auto& Instances = Presenter->GetInstances();
    if (Instances.IsValidIndex(Selected))
    {
        InstanceList->SetSelection(Instances[Selected]);
        InstanceList->RequestScrollIntoView(Instances[Selected]);
    }
}

FText SDungeonPanel::GetStatus() const
{
    return Presenter->GetStatus(Preview->GetPreviewError());
}

FReply SDungeonPanel::FrameAll()
{
    if (bShowPlan) { FloorPlan->FrameAll(); }
    else { Preview->FrameAll(); }
    return FReply::Handled();
}

FReply SDungeonPanel::FrameSelection()
{
    if (bShowPlan) { FloorPlan->FrameSelection(); }
    else { Preview->FrameSelection(); }
    return FReply::Handled();
}

void SDungeonPanel::Tick(const FGeometry& Geometry, double CurrentTime, float DeltaTime)
{
    SCompoundWidget::Tick(Geometry, CurrentTime, DeltaTime);
    Presenter->Tick();
}

FReply SDungeonPanel::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (Event.IsControlDown() && Event.GetKey() == EKeys::S) { Presenter->SaveDungeon(); return FReply::Handled(); }
    if (!Details->HasFocusedDescendants() && !EntityChecklist->IsSearching())
    {
        if (Event.IsControlDown() && (Event.GetKey() == EKeys::Z || Event.GetKey() == EKeys::Y))
        {
            if (Event.GetKey() == EKeys::Y || Event.IsShiftDown()) { GEditor->RedoTransaction(); }
            else { GEditor->UndoTransaction(); }
            return FReply::Handled();
        }
        if (Event.GetKey() == EKeys::Home) { return FrameAll(); }
        if (Event.GetKey() == EKeys::F && !Event.IsControlDown() && !Event.IsAltDown()) { return FrameSelection(); }
    }
    return SCompoundWidget::OnKeyDown(Geometry, Event);
}
