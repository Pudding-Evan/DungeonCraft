#include "Presenters/Elements/ElementLibraryPresenter.h"

#include "Presenters/Elements/ElementCreatePresenter.h"
#include "Services/DungeonCraftAssetSubsystem.h"
#include "Services/ElementAssetEditor.h"
#include "Settings/DungeonCraftEditorSettings.h"
#include "UObject/UnrealType.h"

void FElementLibraryPresenter::Initialize()
{
    GetMutableDefault<UDungeonCraftEditorSettings>()->OnSettingChanged()
        .AddSP(this, &FElementLibraryPresenter::OnSettingsChanged);
    FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &FElementLibraryPresenter::OnPropertyChanged);
    FCoreUObjectDelegates::OnObjectTransacted.AddSP(this, &FElementLibraryPresenter::OnObjectTransacted);
    UDungeonCraftAssetSubsystem& Assets = UDungeonCraftAssetSubsystem::Get();
    Assets.OnElementsChanged().AddSP(this, &FElementLibraryPresenter::OnElementsChanged);
    Assets.OnScanCompleted().AddSP(this, &FElementLibraryPresenter::RequestReload);
}

void FElementLibraryPresenter::Reload(bool bRescan)
{
    bReloadRequested = false;
    Library = UDungeonCraftAssetSubsystem::Get().FindElements(bRescan);
}

TSharedRef<FElementCreatePresenter> FElementLibraryPresenter::BeginCreate()
{
    auto Form = MakeShared<FElementCreatePresenter>(Library.Directory, Filter.Tags);
    Form->OnCreated.BindSP(this, &FElementLibraryPresenter::ElementCreated);
    return Form;
}

void FElementLibraryPresenter::ElementCreated(const FSoftObjectPath& Asset, const FText& Message)
{
    Reload(false);
    const auto* Created = Library.Items.FindByPredicate([&Asset](const auto& Item) { return Item->Asset.GetSoftObjectPath() == Asset; });
    if (Created)
    {
        const FDungeonElementListItem& Item = **Created;
        if (!Filter.Tags.IsEmpty() && !Item.Tags.HasAny(Filter.Tags)) { Filter.Tags.Reset(); }
        if (!Filter.MatchesSearch(Item.Name, Item.Tags)) { Filter.SetSearch({}); }
        OnElementCreated.ExecuteIfBound(Asset);
    }
    else
    {
        // The library folder can change while the creation window is open.
        OnLibraryChanged.ExecuteIfBound();
    }
    Status = Message;
}

bool FElementLibraryPresenter::Select(const TArray<FAssetData>& Assets, const TOptional<FText>& PendingName)
{
    UDungeonElement* Next = Assets.Num() == 1 ? Cast<UDungeonElement>(Assets[0].GetAsset()) : nullptr;
    if (Next == SelectedElement.Get()) { return false; }
    if (SelectedElement.IsValid() && PendingName.IsSet())
    {
        FText Error;
        Rename(PendingName.GetValue(), Error);
    }
    SelectedElement.Reset(Next);
    return true;
}

void FElementLibraryPresenter::Rename(const FText& Name, FText& Error)
{
    if (!FElementAssetEditor::SetDisplayName(SelectedElement.Get(), Name, Library.Directory, Error))
    {
        Status = Error;
        return;
    }
    Status = FText::FromString(TEXT("Display name updated."));
    RequestReload();
}

void FElementLibraryPresenter::Save(const TArray<FAssetData>& Assets)
{
    if (FElementAssetEditor::SaveElementsWithDialog(Assets, Library.Directory, Status))
    {
        Status = FText::FromString(TEXT("Selected elements saved."));
    }
    RequestReload();
}

void FElementLibraryPresenter::Delete(const TArray<FAssetData>& Assets)
{
    if (Assets.IsEmpty() || bDeleting) { return; }
    TSet<FSoftObjectPath> Selected;
    for (const FAssetData& Asset : Assets) { Selected.Add(Asset.GetSoftObjectPath()); }
    {
        TGuardValue<bool> Guard(bDeleting, true);
        SelectedElement.Reset();
        BeforeDelete.ExecuteIfBound();
        const int32 DeletedCount = FElementAssetEditor::DeleteElementsWithDialog(Assets, Library.Directory, Status);
        if (Status.IsEmpty())
        {
            Status = DeletedCount == 0 ? FText::FromString(TEXT("No elements were deleted."))
                : FText::Format(FText::FromString(TEXT("Deleted {0} of {1} elements.")), DeletedCount, Assets.Num());
        }
        Reload(false);
    }
    TArray<FSoftObjectPath> Remaining;
    for (const auto& Item : Library.Items)
    {
        const FSoftObjectPath Path = Item->Asset.GetSoftObjectPath();
        if (Selected.Contains(Path)) { Remaining.Add(Path); }
    }
    OnRestoreSelection.ExecuteIfBound(Remaining);
}

void FElementLibraryPresenter::OnSettingsChanged(UObject* Settings, FPropertyChangedEvent& Event)
{
    if (Event.GetMemberPropertyName() == GET_MEMBER_NAME_CHECKED(UDungeonCraftEditorSettings, ElementDirectory))
    {
        RequestReload();
    }
}

void FElementLibraryPresenter::OnElementsChanged(const FDungeonAssetChange& Change)
{
    if (!Change.bAffectsDirectory) { return; }
    if (!Change.OldPath.IsEmpty())
    {
        for (const auto& Item : Library.Items)
        {
            if (Item->Asset.GetSoftObjectPath().ToString() == Change.OldPath)
            {
                Item->Asset = Change.Asset;
            }
        }
    }
    RequestReload();
}

void FElementLibraryPresenter::OnPropertyChanged(UObject* Object, FPropertyChangedEvent& Event)
{
    NotifyElementEdited(Object);
}

void FElementLibraryPresenter::OnObjectTransacted(UObject* Object, const FTransactionObjectEvent& Event)
{
    NotifyElementEdited(Object);
}

void FElementLibraryPresenter::NotifyElementEdited(UObject* Object)
{
    if (UDungeonElement* Element = Cast<UDungeonElement>(Object); Element && Element->IsAsset())
    {
        if (UDungeonCraftAssetSubsystem::IsInDirectory(FAssetData(Element), Library.Directory)) { RequestReload(); }
        OnElementEdited.ExecuteIfBound(Element);
    }
}
