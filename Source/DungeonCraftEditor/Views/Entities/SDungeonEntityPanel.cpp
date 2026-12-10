#include "Views/Entities/SDungeonEntityPanel.h"
#include "SGameplayTagCombo.h"

#include "Views/Elements/SDungeonElementPanel.h"
#include "Views/Entities/Viewport/SDungeonEntityViewport.h"
#include "Views/Entities/SDungeonEntitySettings.h"
#include "Views/Entities/SDungeonPlacementDetails.h"
#include "Views/Entities/SDungeonPlacementTree.h"
#include "Entity/DungeonEntity.h"
#include "UObject/Package.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Shared/Widgets/DungeonAssetView.h"
#include "Styling/AppStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMenuAnchor.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

void SDungeonEntityPanel::Construct(const FArguments& InArgs)
{
    SAssignNew(Preview, SDungeonEntityViewport, Presenter)
        .OnSelectionChanged(this, &SDungeonEntityPanel::SetPlacementSelection)
        .OnSaveEntity(this, &SDungeonEntityPanel::SaveEntity)
        .OnDeleteSelection(Presenter, &FEntityPresenter::Remove)
        .OnDuplicateSelection(Presenter, &FEntityPresenter::Duplicate)
        .OnPlaceElement(Presenter, &FEntityPresenter::Add);

    ChildSlot
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().FillHeight(1.0f)
        [
            SNew(SOverlay)
            + SOverlay::Slot()
            [
                SNew(SSplitter)
                + SSplitter::Slot().Value(0.20f)[ MakeBrowser() ]
                + SSplitter::Slot().Value(0.55f)[ Preview.ToSharedRef() ]
                + SSplitter::Slot().Value(0.25f)[ MakeInspector() ]
            ]

            + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(12.0f)
            [
                MakeElementLibraryButton()
            ]
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(8, 4)
        [
            SNew(SBox)
            .MinDesiredHeight(20.0f)
            .VAlign(VAlign_Center)
            [
                SNew(STextBlock)
                .Text(this, &SDungeonEntityPanel::GetStatusText)
                .AutoWrapText(true)
            ]
        ]
    ];

    Presenter->GetPalette()->OnBrushChanged.BindSP(Preview.ToSharedRef(), &SDungeonEntityViewport::SetBrush);
    Presenter->BeforeEdit.BindSP(Preview.ToSharedRef(), &SDungeonEntityViewport::CancelInteraction);
    Presenter->OnGroupChanged.BindSP(Preview.ToSharedRef(), &SDungeonEntityViewport::SetPlacementGroup);
    Presenter->OnLibraryChanged.BindSP(this, &SDungeonEntityPanel::FilterEntities);
    Presenter->OnEntityChanged.BindSP(this, &SDungeonEntityPanel::ShowEntity);
    Presenter->OnPreviewInvalidated.BindSP(Preview.ToSharedRef(), &SEditorViewport::Invalidate);
    Presenter->OnPreviewChanged.BindSP(this, &SDungeonEntityPanel::RefreshPreview);
    Presenter->OnInspectorChanged.BindSP(this, &SDungeonEntityPanel::RefreshInspector);
    Presenter->OnNameChanged.BindSP(this, &SDungeonEntityPanel::RefreshName);
    Presenter->Initialize();
}

SDungeonEntityPanel::~SDungeonEntityPanel()
{
    if (const TSharedPtr<SWindow> Window = ElementLibraryWindow.Pin()) { Window->RequestDestroyWindow(); }
    Preview->SetEntity(nullptr);
}

TSharedRef<SWidget> SDungeonEntityPanel::MakeElementLibraryButton()
{
    const ISlateStyle* Style = FSlateStyleRegistry::FindSlateStyle(TEXT("DungeonCraft.Toolbar"));
    const FSlateBrush* ClosedFolder = FAppStyle::GetBrush("Icons.FolderClosed");
    const FSlateBrush* OpenFolder = FAppStyle::GetBrush("Icons.FolderOpen");
    const FSlateBrush* ClosedIcon = Style ? Style->GetOptionalBrush(TEXT("ElementLibraryIcon"), nullptr, ClosedFolder) : ClosedFolder;
    const FSlateBrush* OpenIcon = Style ? Style->GetOptionalBrush(TEXT("ElementLibraryOpenIcon"), nullptr, OpenFolder) : OpenFolder;

    return SNew(SBox).WidthOverride(112.0f).HeightOverride(108.0f)
        [
            SNew(SButton).ButtonStyle(FAppStyle::Get(), "NoBorder")
            .ContentPadding(0.0f).HAlign(HAlign_Center).VAlign(VAlign_Center)
            .ToolTipText_Lambda([this]
            {
                return FText::FromString(ElementLibraryWindow.IsValid() ? TEXT("Close Elements") : TEXT("Open Elements"));
            })
            .OnClicked(this, &SDungeonEntityPanel::ToggleElementLibrary)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [
                    SNew(SImage)
                    .Image_Lambda([this, ClosedIcon, OpenIcon] { return ElementLibraryWindow.IsValid() ? OpenIcon : ClosedIcon; })
                ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [
                    SNew(STextBlock)
                    .Text(FText::FromString(TEXT("Element Library")))
                    .Font(FAppStyle::GetFontStyle("BoldFont"))
                ]
            ]
        ];
}

FReply SDungeonEntityPanel::ToggleElementLibrary()
{
    if (const TSharedPtr<SWindow> Window = ElementLibraryWindow.Pin())
    {
        ElementLibraryWindow.Reset();
        Window->RequestDestroyWindow();
    }
    else
    {
        OpenElementLibrary();
    }
    return FReply::Handled();
}

void SDungeonEntityPanel::OpenElementLibrary(const FSoftObjectPath& Asset)
{
    if (const TSharedPtr<SWindow> Window = ElementLibraryWindow.Pin())
    {
        if (!Asset.IsNull()) { StaticCastSharedRef<SDungeonElementPanel>(Window->GetContent())->SelectElement(Asset, true); }
        Window->BringToFront(true);
        return;
    }

    FSlateApplication& Slate = FSlateApplication::Get();
    const FGeometry& Geometry = GetCachedGeometry();
    const bool bHasLayout = Geometry.GetLocalSize().Y > 0.0f;
    const FVector2D InitialSize(872.0, 610.0);
    // Start beside the launcher so it can still close the window on a short editor layout.
    const FVector2D Position = Geometry.LocalToAbsolute(
        FVector2D(132.0, FMath::Max(12.0, static_cast<double>(Geometry.GetLocalSize().Y) - InitialSize.Y - 132.0)));
    const float Scale = bHasLayout ? Geometry.GetAccumulatedLayoutTransform().GetScale() : 1.0f;
    const TSharedRef<SWindow> Window = SNew(SWindow)
        .Title(FText::FromString(TEXT("Elements")))
        .AutoCenter(bHasLayout ? EAutoCenter::None : EAutoCenter::PreferredWorkArea)
        .ScreenPosition(bHasLayout ? Position : FVector2D::ZeroVector)
        .AdjustInitialSizeAndPositionForDPIScale(!bHasLayout)
        .ClientSize(InitialSize * Scale)
        .MinWidth(580.0f)
        .MinHeight(430.0f)
        .SupportsMinimize(false)
        .SupportsMaximize(false);
    const TSharedRef<SDungeonElementPanel> Library = SNew(SDungeonElementPanel)
        .CanPlaceElements(Presenter, &FEntityPresenter::CanEditPlacements)
        .OnElementSelected(Presenter->GetPalette(), &FElementPalettePresenter::Select)
        .OnElementClicked(Preview.ToSharedRef(), &SDungeonEntityViewport::ClickElement);
    const bool bEditAsset = !Asset.IsNull();
    Library->SelectElement(bEditAsset ? Asset : Presenter->GetPalette()->GetSelection(), bEditAsset);
    Window->SetContent(Library);
    ElementLibraryWindow = Window;
    Window->SetOnWindowClosed(FOnWindowClosed::CreateSPLambda(this, [this](const TSharedRef<SWindow>& Closed)
    {
        if (ElementLibraryWindow.Pin() == Closed) { ElementLibraryWindow.Reset(); }
    }));
    if (const TSharedPtr<SWindow> ParentWindow = Slate.FindWidgetWindow(AsShared()))
    {
        Slate.AddWindowAsNativeChild(Window, ParentWindow.ToSharedRef());
    }
    else
    {
        Slate.AddWindow(Window);
    }
}

void SDungeonEntityPanel::CancelInteraction()
{
    Preview->CancelInteraction();
}

void SDungeonEntityPanel::Tick(const FGeometry& Geometry, double CurrentTime, float DeltaTime)
{
    SCompoundWidget::Tick(Geometry, CurrentTime, DeltaTime);
    if (Presenter->IsDeleting() || Preview->IsEditing()) { return; }
    Presenter->ApplyPendingUpdates();
    if (bPlacementDetailsPending && !PlacementDetails->IsEditing()) { UpdatePlacementSelection(false); }
}

FReply SDungeonEntityPanel::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (Event.IsControlDown() && Event.GetKey() == EKeys::S)
    {
        SaveEntity();
        return FReply::Handled();
    }
    return SCompoundWidget::OnKeyDown(Geometry, Event);
}

TSharedRef<SWidget> SDungeonEntityPanel::MakeBrowser()
{
    return SNew(SBorder).Padding(8)
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 4, 0)
            [ SAssignNew(NewNameEditor, SEditableTextBox).HintText(FText::FromString(TEXT("New Entity Name"))) ]
            + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
            [ SNew(SGameplayTagCombo)
                .Filter(TEXT("Craft.Entities.Room,Craft.Entities.Corridor,Craft.Entities.Door"))
                .SettingsName(TEXT("DungeonCraft.NewEntity"))
                .Tag_Lambda([this] { return NewEntityTag; })
                .OnTagChanged_Lambda([this](FGameplayTag SelectedTag) { NewEntityTag = SelectedTag; }) ]
            + SHorizontalBox::Slot().AutoWidth()
            [ SAssignNew(RoomModeMenu, SMenuAnchor)
                .OnGetMenuContent(this, &SDungeonEntityPanel::MakeRoomModeMenu)
                [ SNew(SButton).Text(FText::FromString(TEXT("New"))).OnClicked(this, &SDungeonEntityPanel::OnNewEntity) ] ]
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
            [ SNew(SButton).Text(FText::FromString(TEXT("Save"))).IsEnabled(this, &SDungeonEntityPanel::HasEntity)
                .OnClicked_Lambda([this] { SaveEntity(); return FReply::Handled(); }) ]
            + SHorizontalBox::Slot().AutoWidth()
            [ SNew(SComboButton).OnGetMenuContent_Lambda([this] { return MakeEntityMenu().ToSharedRef(); })
                .ButtonContent()[ SNew(STextBlock).Text(FText::FromString(TEXT("Actions"))) ] ]
        ]
        + SVerticalBox::Slot().FillHeight(1)
        [ SAssignNew(EntityBrowser, SDungeonAssetBrowser<FDungeonEntityAssetItem>)
            .Label(FText::FromString(TEXT("Entities"))).SettingsName(TEXT("DungeonCraft.EntityFilter"))
            .RootTag(DungeonCraftTag_Entities).Icons(false)
            .OnFilterChanged_Lambda([this](const FDungeonAssetFilter& Filter)
            {
                Presenter->SetEntityFilter(Filter);
                EntityBrowser->SelectPaths({ FSoftObjectPath(Presenter->GetEntity()) });
            })
            .OnMakeRow(this, &SDungeonEntityPanel::MakeEntityRow)
            .OnSelectionChanged(this, &SDungeonEntityPanel::OnEntitySelected)
            .OnContextMenuOpening(this, &SDungeonEntityPanel::MakeEntityMenu) ]
    ];
}

TSharedPtr<SWidget> SDungeonEntityPanel::MakeEntityMenu()
{
    FMenuBuilder Menu(true, nullptr);
    if (HasEntity())
    {
        Menu.AddMenuEntry(FText::FromString(TEXT("Rename")), FText::GetEmpty(), FSlateIcon(),
            FUIAction(FExecuteAction::CreateLambda([this]
            {
                FSlateApplication::Get().SetKeyboardFocus(NameEditor, EFocusCause::SetDirectly);
            })));
        Menu.AddMenuEntry(FText::FromString(TEXT("Duplicate")), FText::GetEmpty(), FSlateIcon(),
            FUIAction(FExecuteAction::CreateSP(Presenter, &FEntityPresenter::DuplicateEntity)));
        Menu.AddMenuEntry(FText::FromString(TEXT("Delete")), FText::GetEmpty(), FSlateIcon(),
            FUIAction(FExecuteAction::CreateSP(Presenter, &FEntityPresenter::DeleteEntity)));
    }
    Menu.AddMenuEntry(FText::FromString(TEXT("Refresh")), FText::GetEmpty(), FSlateIcon(),
        FUIAction(FExecuteAction::CreateSP(Presenter, &FEntityPresenter::RefreshAssets)));
    return Menu.MakeWidget();
}

TSharedRef<SWidget> SDungeonEntityPanel::MakeInspector()
{
    return SNew(SBorder).Padding(8)
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
        [
            SAssignNew(NameEditor, SEditableTextBox).HintText(FText::FromString(TEXT("Entity Name")))
            .IsEnabled(this, &SDungeonEntityPanel::HasEntity)
            .OnTextCommitted(this, &SDungeonEntityPanel::OnNameCommitted)
        ]
        + SVerticalBox::Slot().FillHeight(1.0f).Padding(0, 0, 0, 6)
        [
            SAssignNew(SettingsPanel, SDungeonEntitySettings, Presenter, Preview.ToSharedRef())
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
        [ SNew(STextBlock).Text(FText::FromString(TEXT("Unsaved")))
            .Visibility_Lambda([this]
            {
                const UDungeonEntity* Entity = Presenter->GetEntity();
                return Entity && Entity->GetOutermost()->IsDirty() ? EVisibility::Visible : EVisibility::Collapsed;
            }) ]
        + SVerticalBox::Slot().FillHeight(1.0f)
        [
            SNew(SVerticalBox)
            .Visibility_Lambda([this] { return Presenter->CanEditPlacements() ? EVisibility::Visible : EVisibility::Collapsed; })
            + SVerticalBox::Slot().FillHeight(1.0f)
            [
                SAssignNew(PlacementTree, SDungeonPlacementTree)
                .OnSelectionChanged(this, &SDungeonEntityPanel::SetPlacementSelection)
                .Presenter(Presenter)
                .OnDelete(Presenter, &FEntityPresenter::Remove)
                .OnDuplicate(Presenter, &FEntityPresenter::Duplicate)
                .OnFocus_Lambda([this] { Preview->FocusSelection(); })
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBox)
                .Visibility_Lambda([this]
                {
                    return PlacementDetails->HasSelection() ? EVisibility::Visible : EVisibility::Collapsed;
                })
                .MaxDesiredHeight_Lambda([this]
                {
                    return FOptionalSize(static_cast<float>(GetCachedGeometry().GetLocalSize().Y) * 0.2f);
                })
                .Padding(0.0f, 6.0f, 0.0f, 0.0f)
                [
                    SAssignNew(PlacementDetails, SDungeonPlacementDetails, Presenter)
                    .OnBeforeChange_Lambda([this] { Preview->CancelInteraction(); })
                ]
            ]
        ]
    ];
}

TSharedRef<ITableRow> SDungeonEntityPanel::MakeEntityRow(TSharedPtr<FDungeonEntityAssetItem> Item, const TSharedRef<STableViewBase>& Owner, bool bIcons)
{
    return SNew(STableRow<TSharedPtr<FDungeonEntityAssetItem>>, Owner).Padding(4).ToolTipText(Item->Name)
        [ FDungeonAssetView::Entity(Item, bIcons) ];
}

void SDungeonEntityPanel::FilterEntities()
{
    TGuardValue<bool> Guard(bUpdatingSelection, true);
    EntityBrowser->SetFilter(Presenter->GetEntityFilter());
    EntityBrowser->SetItems(Presenter->GetEntities());
    EntityBrowser->SelectPaths({ FSoftObjectPath(Presenter->GetEntity()) });
}

void SDungeonEntityPanel::RefreshPreview(bool bForce)
{
    PlacementTree->Refresh();
    Preview->UpdatePreview(bForce);
    UpdatePlacementSelection(false);
}

void SDungeonEntityPanel::UpdatePlacementSelection(bool bScroll)
{
    UDungeonEntity* Entity = Presenter->CanEditPlacements() ? Presenter->GetEntity() : nullptr;
    const TArray<int32>& SelectedPlacements = Presenter->GetSelection();
    bPlacementDetailsPending = PlacementDetails->IsEditing();
    if (!bPlacementDetailsPending)
    {
        PlacementDetails->SetSelection(SelectedPlacements.IsEmpty() ? nullptr : Entity, SelectedPlacements, Presenter->GetPart());
    }
    PlacementTree->SetSelection(SelectedPlacements, bScroll);
    Preview->SetSelection(SelectedPlacements);
}

void SDungeonEntityPanel::RefreshName()
{
    NameEditor->SetText(Presenter->GetName());
}

void SDungeonEntityPanel::RefreshInspector()
{
    PlacementDetails->ClearSelection();
    RefreshName();
    SettingsPanel->RefreshDetails();
    PlacementTree->SetEntity(Presenter->CanEditPlacements() ? Presenter->GetEntity() : nullptr, Presenter->GetPart());
}

void SDungeonEntityPanel::ShowEntity(bool bKeepView)
{
    NameEditor->SetError(FText::GetEmpty());
    Preview->SetEntity(Presenter->GetEntity(), Presenter->GetPart(), bKeepView);
    RefreshInspector();
    UpdatePlacementSelection(false);
}

void SDungeonEntityPanel::OpenEntity(UDungeonEntity* Entity)
{
    if (!Presenter->IsDeleting()) { Presenter->Edit(Entity, INDEX_NONE, true); }
}

void SDungeonEntityPanel::SetPlacementSelection(const TArray<int32>& Indices)
{
    if (bUpdatingSelection) { return; }
    Presenter->SetSelection(Indices);
    // A finished brush stroke can select new rows before the next tick.
    if (Presenter->IsPreviewPending()) { PlacementTree->Refresh(); }
    UpdatePlacementSelection(true);
}

FText SDungeonEntityPanel::GetStatusText() const
{
    const FText& Status = Presenter->GetStatus();
    return Status.IsEmpty() ? Preview->GetBuildError() : Status;
}

bool SDungeonEntityPanel::HasEntity() const { return Presenter->HasEntity(); }

FReply SDungeonEntityPanel::OnNewEntity()
{
    if (FDungeonCraftTags::GetEntityFamily(FGameplayTagContainer(NewEntityTag)) == DungeonCraftTag_EntityRoom)
    {
        RoomModeMenu->SetIsOpen(true);
    }
    else
    {
        CreateEntity(EDungeonRoomMode::Manual);
    }
    return FReply::Handled();
}

TSharedRef<SWidget> SDungeonEntityPanel::MakeRoomModeMenu()
{
    FMenuBuilder Menu(true, nullptr, nullptr, true, &FAppStyle::Get(), false);
    Menu.AddMenuEntry(FText::FromString(TEXT("Manual")), FText::GetEmpty(), FSlateIcon(),
        FUIAction(FExecuteAction::CreateSP(this, &SDungeonEntityPanel::CreateEntity, EDungeonRoomMode::Manual)));
    Menu.AddMenuEntry(FText::FromString(TEXT("Procedural")), FText::GetEmpty(), FSlateIcon(),
        FUIAction(FExecuteAction::CreateSP(this, &SDungeonEntityPanel::CreateEntity, EDungeonRoomMode::Procedural)));
    return Menu.MakeWidget();
}

void SDungeonEntityPanel::CreateEntity(EDungeonRoomMode RoomMode)
{
    const FString Name = NewNameEditor->GetText().ToString().TrimStartAndEnd();
    const FText Error = Presenter->CreateEntity(Name, NewEntityTag, RoomMode);
    NewNameEditor->SetError(Error);
    if (Error.IsEmpty())
    {
        NewNameEditor->SetText(FText::GetEmpty());
        NewEntityTag = {};
    }
}

void SDungeonEntityPanel::SaveEntity()
{
    CommitName(NameEditor->GetText(), true);
}

void SDungeonEntityPanel::OnNameCommitted(const FText& Text, ETextCommit::Type CommitType)
{
    if (CommitType == ETextCommit::OnEnter || CommitType == ETextCommit::OnUserMovedFocus)
    {
        CommitName(Text, false);
    }
}

void SDungeonEntityPanel::CommitName(const FText& Text, bool bSaveAfterRename)
{
    // Asset dialogs can take focus from the name field while a rename or save is in progress.
    if (bCommittingName) { return; }
    TGuardValue<bool> Guard(bCommittingName, true);
    const FText Error = Presenter->Rename(Text.ToString().TrimStartAndEnd());
    NameEditor->SetError(Error);
    if (bSaveAfterRename && Error.IsEmpty()) { Presenter->SaveEntity(); }
}

void SDungeonEntityPanel::OnEntitySelected(TSharedPtr<FDungeonEntityAssetItem> Item, ESelectInfo::Type SelectInfo)
{
    if (!bUpdatingSelection && !Presenter->IsDeleting())
    {
        Presenter->Edit(Item ? Cast<UDungeonEntity>(Item->Asset.GetAsset()) : nullptr);
    }
}
