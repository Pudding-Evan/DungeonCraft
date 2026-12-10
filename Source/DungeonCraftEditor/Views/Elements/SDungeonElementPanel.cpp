#include "Views/Elements/SDungeonElementPanel.h"

#include "Services/DungeonAssetMetadata.h"
#include "Presenters/Elements/ElementLibraryPresenter.h"
#include "Presenters/Elements/ElementCreatePresenter.h"
#include "Views/Elements/SDungeonElementCreateDialog.h"
#include "Views/Elements/SDungeonElementViewport.h"
#include "DragAndDrop/AssetDragDropOp.h"
#include "Framework/Application/SlateApplication.h"
#include "IDetailsView.h"
#include "PropertyEditorDelegates.h"
#include "PropertyEditorModule.h"
#include "AssetThumbnail.h"
#include "Shared/Widgets/SDungeonElementThumbnail.h"
#include "Styling/AppStyle.h"
#include "Templates/UnrealTemplate.h"
#include "UObject/UnrealType.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

class FDraggedDungeonElement final : public FAssetDragDropOp
{
public:
    static TSharedRef<FDraggedDungeonElement> New(const FDungeonElementListItem& Item, const TSharedPtr<FAssetThumbnailPool>& Pool)
    {
        const auto Drag = MakeShared<FDraggedDungeonElement>();
        Drag->Label = Item.Name;
        Drag->SetCustomThumbnailWidget(SNew(SDungeonElementThumbnail).Asset(Item.Asset).Pool(Pool));
        Drag->Init({Item.Asset}, {}, TScriptInterface<IAssetFactoryInterface>());
        Drag->Construct();
        return Drag;
    }

protected:
    FText GetFirstItemText() const override { return Label; }
    void InitThumbnail() override {}

private:
    FText Label;
};

void SDungeonElementPanel::Construct(const FArguments& InArgs)
{
    CanPlaceElements = InArgs._CanPlaceElements;
    OnElementSelected = InArgs._OnElementSelected;
    OnElementClicked = InArgs._OnElementClicked;
    Presenter = MakeShared<FElementLibraryPresenter>();
    Presenter->OnLibraryChanged.BindSP(this, &SDungeonElementPanel::ApplyFilters);
    Presenter->BeforeDelete.BindSP(this, &SDungeonElementPanel::ClearSelectionForDelete);
    Presenter->OnRestoreSelection.BindSP(this, &SDungeonElementPanel::RebuildVisibleList);
    Presenter->OnElementCreated.BindSP(this, &SDungeonElementPanel::ShowCreatedElement);
    Presenter->OnElementEdited.BindSP(this, &SDungeonElementPanel::OnElementEdited);
    ThumbnailPool = MakeShared<FAssetThumbnailPool>(128);
    CreateDetailsView();
    ChildSlot
    [
        SNew(SBorder).BorderImage(FAppStyle::GetBrush("Brushes.Panel")).Padding(12.0f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
            [ MakeToolbar() ]
            + SVerticalBox::Slot().FillHeight(1.0f)
            [
                SNew(SSplitter)
                + SSplitter::Slot().Value(0.60f)[ MakeAssetList() ]
                + SSplitter::Slot().Value(0.40f)
                [
                    SNew(SBorder)
                    .BorderImage(FAppStyle::GetBrush("Brushes.Recessed"))
                    .Padding(10.0f)
                    .Visibility_Lambda([this]
                    {
                        return bDetailsOpen && Presenter->GetSelectedElement() ? EVisibility::Visible : EVisibility::Collapsed;
                    })
                    [ MakeDetailsPanel() ]
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
            [
                SNew(STextBlock).AutoWrapText(true)
                .Text_Lambda([this] { return Presenter->GetStatus(); })
                .Visibility_Lambda([this] { return Presenter->GetStatus().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
            ]
        ]
    ];
    ReloadElements({});
    Presenter->Initialize();
}

void SDungeonElementPanel::CreateDetailsView()
{
    FDetailsViewArgs DetailsArgs;
    DetailsArgs.bHideSelectionTip = true;
    DetailsArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
    DetailsView = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(DetailsArgs);
    DetailsView->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateLambda([](const FPropertyAndParent& PropertyAndParent)
    {
        const FName Name = PropertyAndParent.Property.GetFName();
        return Name != GET_MEMBER_NAME_CHECKED(UDungeonElement, DisplayName)
            && Name != GET_MEMBER_NAME_CHECKED(UDungeonElement, LocalBounds);
    }));
}

TSharedRef<SWidget> SDungeonElementPanel::MakeToolbar()
{
    return SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
        [
            SNew(SButton).ButtonStyle(FAppStyle::Get(), "PrimaryButton").Text(FText::FromString(TEXT("New Element")))
            .ToolTipText_Lambda([this] { return FText::FromString(Presenter->GetDirectory()); })
            .IsEnabled_Lambda([this] { return Presenter->CanCreate(); })
            .OnClicked(this, &SDungeonElementPanel::AddElement)
        ]
        + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
        [
            SNew(SButton).Text(FText::FromString(TEXT("Save")))
            .IsEnabled(this, &SDungeonElementPanel::HasSelection)
            .OnClicked(this, &SDungeonElementPanel::SaveElements)
        ]
        + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
        [
            SNew(SButton).Text(FText::FromString(TEXT("Delete")))
            .IsEnabled(this, &SDungeonElementPanel::HasSelection)
            .OnClicked(this, &SDungeonElementPanel::DeleteElements)
        ]
        + SHorizontalBox::Slot().AutoWidth()
        [
            SNew(SButton).Text(FText::FromString(TEXT("Refresh")))
            .OnClicked(this, &SDungeonElementPanel::RefreshElements)
        ];
}

TSharedRef<SWidget> SDungeonElementPanel::MakeAssetList()
{
    return SAssignNew(Browser, SDungeonAssetBrowser<FDungeonElementListItem>)
        .Label(FText::FromString(TEXT("Elements"))).SettingsName(TEXT("DungeonCraft.ElementFilter"))
        .RootTag(DungeonCraftTag_Element).Icons(true)
        .TileSize(FVector2D(100.0, 100.0)).SelectionMode(ESelectionMode::Multi)
        .Error_Lambda([this] { return Presenter->GetLibrary().Error; })
        .OnMakeRow(this, &SDungeonElementPanel::MakeElementRow)
        .OnFilterChanged_Lambda([this](const FDungeonAssetFilter& Filter) { Presenter->SetFilter(Filter); UpdateSelection(); })
        .OnClicked_Lambda([this](TSharedPtr<FDungeonElementListItem> Item)
        {
            if (!Item) { return; }
            if (CanPlaceElements.Get()) { OnElementClicked.ExecuteIfBound(Item->Asset); }
            const FModifierKeysState Modifiers = FSlateApplication::Get().GetModifierKeys();
            if (!Modifiers.IsControlDown() && !Modifiers.IsShiftDown()) { ShowDetails(Item); }
        })
        .OnSelectionChanged_Lambda([this](TSharedPtr<FDungeonElementListItem>, ESelectInfo::Type) { UpdateSelection(); });
}

TSharedRef<SWidget> SDungeonElementPanel::MakeDetailsPanel()
{
    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
            [ SNew(STextBlock).Text(FText::FromString(TEXT("Element Details"))).Font(FAppStyle::GetFontStyle("BoldFont")) ]
            + SHorizontalBox::Slot().AutoWidth()
            [
                SNew(SButton).ButtonStyle(FAppStyle::Get(), "SimpleButton").ContentPadding(4.0f)
                .ToolTipText(FText::FromString(TEXT("Close Element Details")))
                .OnClicked_Lambda([this] { CloseDetails(); return FReply::Handled(); })
                [ SNew(SImage).Image(FAppStyle::GetBrush("Icons.X")) ]
            ]
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
        [
            SAssignNew(NameEditor, SEditableTextBox).RevertTextOnEscape(true)
            .ToolTipText(FText::FromString(TEXT("Display Name")))
            .OnTextCommitted(this, &SDungeonElementPanel::OnNameCommitted)
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
        [ SAssignNew(PreviewHost, SBox).HeightOverride(210.0f) ]
        + SVerticalBox::Slot().FillHeight(1.0f)[ DetailsView.ToSharedRef() ];
}

SDungeonElementPanel::~SDungeonElementPanel()
{
    if (const TSharedPtr<SWindow> Window = CreateWindow.Pin())
    {
        Window->RequestDestroyWindow();
    }
}

void SDungeonElementPanel::Tick(const FGeometry& AllottedGeometry, double InCurrentTime, float InDeltaTime)
{
    SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
    if (Presenter->IsDeleting())
    {
        return;
    }
    if (Presenter->NeedsReload())
    {
        ReloadElements(GetSelectedPaths());
    }
    if (bPreviewRefreshRequested)
    {
        bPreviewRefreshRequested = false;
        if (bDetailsOpen && Preview) { Preview->SetElement(Presenter->GetSelectedElement()); }
    }
}

TSharedRef<ITableRow> SDungeonElementPanel::MakeElementRow(TSharedPtr<FDungeonElementListItem> Item,
    const TSharedRef<STableViewBase>& OwnerTable, bool)
{
    return SNew(STableRow<TSharedPtr<FDungeonElementListItem>>, OwnerTable)
        .Padding(5)
        .bAllowPreselectedItemActivation(true)
        .ToolTipText(FText::Format(FText::FromString(TEXT("{0}\n{1}")), Item->Name, FText::FromString(Item->Tags.ToStringSimple())))
        .OnDragDetected(this, &SDungeonElementPanel::DragElement, Item)
        [
            SNew(SDungeonElementThumbnail).Asset(Item->Asset).Pool(ThumbnailPool)
            .Visibility(EVisibility::HitTestInvisible)
        ];
}

FReply SDungeonElementPanel::DragElement(const FGeometry&, const FPointerEvent& Event, TSharedPtr<FDungeonElementListItem> Item)
{
    if (CanPlaceElements.Get() && Item->Asset.IsValid() && Event.IsMouseButtonDown(EKeys::LeftMouseButton))
    {
        return FReply::Handled().BeginDragDrop(FDraggedDungeonElement::New(*Item, ThumbnailPool));
    }
    return FReply::Unhandled();
}

void SDungeonElementPanel::SelectElement(const FSoftObjectPath& Asset, bool bOpenDetails)
{
    const auto* Found = Presenter->GetLibrary().Items.FindByPredicate(
        [&Asset](const auto& Item) { return Item->Asset.GetSoftObjectPath() == Asset; });
    if (!Found) { return; }

    const TSharedPtr<FDungeonElementListItem> Item = *Found;
    FDungeonAssetFilter Filter = Presenter->GetFilter();
    if (!Filter.Tags.IsEmpty() && !Item->Tags.HasAny(Filter.Tags)) { Filter.Tags.Reset(); }
    if (!Filter.MatchesSearch(Item->Name, Item->Tags)) { Filter.SetSearch({}); }
    Presenter->SetFilter(Filter);
    Browser->SetFilter(Filter);
    if (bOpenDetails) { ShowDetails(Item); }
    else
    {
        Browser->SelectPaths({Asset});
        UpdateSelection();
    }
    Browser->GetView()->RequestScrollIntoView(Item);
}

void SDungeonElementPanel::ShowDetails(TSharedPtr<FDungeonElementListItem> Item)
{
    if (!Item || Presenter->IsDeleting()) { return; }
    Browser->SelectPaths({Item->Asset.GetSoftObjectPath()});
    UpdateSelection();
    UDungeonElement* Element = Presenter->GetSelectedElement();
    if (!Element) { return; }

    if (!Preview)
    {
        PreviewHost->SetContent(SAssignNew(Preview, SDungeonElementViewport));
    }
    bDetailsOpen = true;
    Preview->SetElement(Element);
}

void SDungeonElementPanel::CloseDetails()
{
    bDetailsOpen = false;
    if (Preview) { Preview->SetElement(nullptr); }
}

void SDungeonElementPanel::ReloadElements(const TArray<FSoftObjectPath>& Selection, bool bRescan)
{
    Presenter->Reload(bRescan);
    RebuildVisibleList(Selection);
}

void SDungeonElementPanel::ApplyFilters()
{
    if (!Presenter->IsDeleting())
    {
        RebuildVisibleList(GetSelectedPaths());
    }
}

void SDungeonElementPanel::RebuildVisibleList(const TArray<FSoftObjectPath>& Selection)
{
    Browser->SetFilter(Presenter->GetFilter());
    Browser->SetItems(Presenter->GetLibrary().Items);
    Browser->SelectPaths(Selection);
    UpdateSelection();
}

void SDungeonElementPanel::UpdateSelection()
{
    if (Presenter->IsDeleting())
    {
        return;
    }
    const TOptional<FText> PendingName = NameEditor->HasKeyboardFocus() ? TOptional<FText>(NameEditor->GetText()) : TOptional<FText>();
    const TArray<FAssetData> Assets = GetSelectedAssets();
    const bool bChanged = Presenter->Select(Assets, PendingName);
    UDungeonElement* Element = Presenter->GetSelectedElement();
    if (bChanged)
    {
        DetailsView->SetObject(Element);
        NameEditor->SetError(FText::GetEmpty());
        bPreviewRefreshRequested = false;
        OnElementSelected.ExecuteIfBound(Element ? Assets[0] : FAssetData());
        if (bDetailsOpen && Preview) { Preview->SetElement(Element); }
        NameEditor->SetText(FElementAssetMetadata::GetName(Element));
    }
    else if (Element && !NameEditor->HasKeyboardFocus())
    {
        NameEditor->SetText(FElementAssetMetadata::GetName(Element));
    }
}

bool SDungeonElementPanel::HasSelection() const
{
    return Browser.IsValid() && Browser->GetView()->GetNumItemsSelected() > 0;
}

TArray<FAssetData> SDungeonElementPanel::GetSelectedAssets() const
{
    TArray<FAssetData> Assets;
    if (Browser.IsValid())
    {
        for (const auto& Item : Browser->GetView()->GetSelectedItems())
        {
            Assets.Add(Item->Asset);
        }
    }
    return Assets;
}

TArray<FSoftObjectPath> SDungeonElementPanel::GetSelectedPaths() const
{
    return Browser->GetSelectedPaths();
}

FReply SDungeonElementPanel::AddElement()
{
    if (const TSharedPtr<SWindow> ExistingWindow = CreateWindow.Pin())
    {
        ExistingWindow->BringToFront(true);
        return FReply::Handled();
    }

    TSharedRef<SWindow> Window = SNew(SWindow)
        .Title(FText::FromString(TEXT("New Element")))
        .ClientSize(FVector2D(620, 560))
        .SupportsMinimize(false)
        .SupportsMaximize(false);
    const TSharedRef<FElementCreatePresenter> Form = Presenter->BeginCreate();
    Window->SetContent(SNew(SDungeonElementCreateDialog).OwnerWindow(Window).Presenter(Form));
    CreateWindow = Window;
    Window->SetOnWindowClosed(FOnWindowClosed::CreateSP(this, &SDungeonElementPanel::OnCreateWindowClosed));

    FSlateApplication& Slate = FSlateApplication::Get();
    if (const TSharedPtr<SWindow> ParentWindow = Slate.FindWidgetWindow(AsShared()))
    {
        Slate.AddWindowAsNativeChild(Window, ParentWindow.ToSharedRef());
    }
    else
    {
        Slate.AddWindow(Window);
    }
    return FReply::Handled();
}

FReply SDungeonElementPanel::SaveElements()
{
    Presenter->Save(GetSelectedAssets());
    return FReply::Handled();
}

FReply SDungeonElementPanel::DeleteElements()
{
    Presenter->Delete(GetSelectedAssets());
    return FReply::Handled();
}

void SDungeonElementPanel::ClearSelectionForDelete()
{
    OnElementSelected.ExecuteIfBound(FAssetData());
    DetailsView->SetObject(nullptr);
    if (Preview) { Preview->SetElement(nullptr); }
    bPreviewRefreshRequested = false;
    NameEditor->SetText(FText::GetEmpty());
    NameEditor->SetError(FText::GetEmpty());
    Browser->GetView()->ClearSelection();
}

FReply SDungeonElementPanel::RefreshElements()
{
    ReloadElements(GetSelectedPaths(), true);
    return FReply::Handled();
}

void SDungeonElementPanel::OnNameCommitted(const FText& Text, ETextCommit::Type CommitType)
{
    if (!IsValid(Presenter->GetSelectedElement()) || CommitType == ETextCommit::OnCleared)
    {
        return;
    }
    FText Error;
    Presenter->Rename(Text, Error);
    NameEditor->SetError(Error);
    NameEditor->SetText(FElementAssetMetadata::GetName(Presenter->GetSelectedElement()));
}

void SDungeonElementPanel::ShowCreatedElement(const FSoftObjectPath& Asset)
{
    RebuildVisibleList({ Asset });
    if (const auto Selected = Browser->GetView()->GetSelectedItems(); !Selected.IsEmpty()) { Browser->GetView()->RequestScrollIntoView(Selected[0]); }
}

void SDungeonElementPanel::OnCreateWindowClosed(const TSharedRef<SWindow>& Window)
{
    if (CreateWindow.Pin() == Window)
    {
        CreateWindow.Reset();
    }
}

void SDungeonElementPanel::OnElementEdited(UDungeonElement* Element)
{
    bPreviewRefreshRequested |= Element == Presenter->GetSelectedElement();
}
