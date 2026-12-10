#pragma once

#include "Models/Elements/ElementListItem.h"
#include "Models/DungeonAssetFilter.h"

#include "UObject/StrongObjectPtr.h"

class FElementCreatePresenter;
class FTransactionObjectEvent;
struct FDungeonAssetChange;

class FElementLibraryPresenter final : public TSharedFromThis<FElementLibraryPresenter>
{
public:
    void Initialize();
    void Reload(bool bRescan);
    bool NeedsReload() const { return bReloadRequested; }
    bool CanCreate() const { return Library.Error.IsEmpty(); }
    const FString& GetDirectory() const { return Library.Directory; }
    const FText& GetStatus() const { return Library.Error.IsEmpty() ? Status : Library.Error; }
    const FDungeonElementLibrary& GetLibrary() const { return Library; }
    const FDungeonAssetFilter& GetFilter() const { return Filter; }
    void SetFilter(const FDungeonAssetFilter& Value) { Filter = Value; }

    TSharedRef<FElementCreatePresenter> BeginCreate();
    bool Select(const TArray<FAssetData>& Assets, const TOptional<FText>& PendingName);
    UDungeonElement* GetSelectedElement() const { return SelectedElement.Get(); }
    void Rename(const FText& Name, FText& Error);
    void Save(const TArray<FAssetData>& Assets);
    void Delete(const TArray<FAssetData>& Assets);

    bool IsDeleting() const { return bDeleting; }
    FSimpleDelegate BeforeDelete;
    FSimpleDelegate OnLibraryChanged;
    TDelegate<void(const TArray<FSoftObjectPath>&)> OnRestoreSelection;
    TDelegate<void(const FSoftObjectPath&)> OnElementCreated;
    TDelegate<void(UDungeonElement*)> OnElementEdited;

private:
    void ElementCreated(const FSoftObjectPath& Asset, const FText& Message);
    void OnSettingsChanged(UObject* Object, FPropertyChangedEvent& Event);
    void OnElementsChanged(const FDungeonAssetChange& Change);
    void OnPropertyChanged(UObject* Object, FPropertyChangedEvent& Event);
    void OnObjectTransacted(UObject* Object, const FTransactionObjectEvent& Event);
    void NotifyElementEdited(UObject* Object);
    void RequestReload() { bReloadRequested = true; }

    TStrongObjectPtr<UDungeonElement> SelectedElement;
    FDungeonElementLibrary Library;
    FDungeonAssetFilter Filter;
    FText Status;
    bool bDeleting{false};
    bool bReloadRequested{false};
};
