#pragma once

#include "EditorUndoClient.h"
#include "Presenters/Entities/ElementPalettePresenter.h"
#include "Models/DungeonAssetFilter.h"
#include "Models/Entities/DungeonEntityEditorTypes.h"
#include "Models/Entities/EntityPageItems.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

struct FDungeonAssetChange;
class UWorld;

class IPropertyHandle;

class FEntityPresenter final : public FEditorUndoClient, public TSharedFromThis<FEntityPresenter>
{
public:
    virtual ~FEntityPresenter() override;
    void Initialize();
    void ApplyPendingUpdates();
    void Edit(UDungeonEntity* Entity, int32 Part = INDEX_NONE, bool bReveal = false);
    bool HasEntity() const { return GetEntity() && !bDeleting; }
    bool IsDeleting() const { return bDeleting; }
    bool IsPreviewPending() const { return bRefreshPreview; }
    FText GetName() const;
    const FText& GetStatus() const { return QueryError.IsEmpty() ? StatusText : QueryError; }
    const TArray<TSharedPtr<FDungeonEntityAssetItem>>& GetEntities() const { return Entities; }
    const FDungeonAssetFilter& GetEntityFilter() const { return EntityFilter; }
    void SetEntityFilter(const FDungeonAssetFilter& Value) { EntityFilter = Value; }

    FText CreateEntity(const FString& Name, FGameplayTag TypeTag, EDungeonRoomMode RoomMode);
    void DuplicateEntity();
    void DeleteEntity();
    void SaveEntity();
    FText Rename(const FString& Name);
    void RefreshAssets();
    void RefreshPreview();
    bool IsPropertyReadOnly(FName Name) const;
    const FDungeonElementPlacement* GetRuleSlot(EDungeonEntityElementSlot Slot) const;
    int32 GetRoomFloorCount() const;
    bool IsRoomFloorSelected(const FAssetData& Asset) const;
    void ToggleDecoration(IPropertyHandle& Property, FGameplayTag RequiredTag, const FAssetData& Asset, bool bClearAll = false);
    void ToggleRoomFloor(const FAssetData& Asset, UWorld* World);
    void SetRuleElement(const FAssetData& Asset, EDungeonEntityElementSlot Slot, UWorld* World);
    void SetCellSize(int32 Size);
    void SetRectangleElement(const FAssetData& Asset, UWorld* World);
    void ApplyRectangle(const FIntRect& Cells, double Height, bool bErase, FText& Error);
    void SetPreviewSeed(int32 Seed);

    UDungeonEntity* GetEntity() const { return EditedEntity.Get(); }
    int32 GetPart() const { return PartIndex; }
    const TArray<int32>& GetSelection() const { return Selection; }
    void SetSelection(const TArray<int32>& Indices);
    FName GetGroup() const { return Group; }
    void SetGroup(FName NewGroup);
    bool ValidateGroupName(const FString& Name, bool bRename, FName OldGroup, FText& Error) const;
    bool EditGroup(FName NewGroup, bool bRename, FName OldGroup, FText& Error);
    bool RemoveGroup();
    bool AssignGroup(const TArray<int32>& Indices, FName TargetGroup);
    bool CanEditPlacements() const;
    void Add(const FAssetData& Asset, const FTransform& Transform);
    void AddOpeningAt(const FVector2D& GridPoint, int32 Width, FText& Error);
    void RemoveOpening(int32 Index, FText& Error);
    void BeginPlacementEdit();
    void ApplyPlacementDetails(const TArray<FDungeonElementPlacement*>& Values, EPropertyChangeType::Type ChangeType);
    void Duplicate();
    void Remove();

    FSimpleDelegate BeforeEdit;
    FSimpleDelegate OnLibraryChanged;
    const FDungeonElementLibrary& GetElementLibrary() const { return Palette->GetLibrary(); }
    const TSharedRef<FElementPalettePresenter>& GetPalette() const { return Palette; }
    DECLARE_MULTICAST_DELEGATE_OneParam(FOnPaletteChanged, const FDungeonElementLibrary&);
    FOnPaletteChanged OnPaletteChanged;
    TDelegate<void(bool)> OnEntityChanged;
    TDelegate<void(bool)> OnPreviewChanged;
    FSimpleDelegate OnPreviewInvalidated;
    FSimpleDelegate OnInspectorChanged;
    FSimpleDelegate OnNameChanged;
    TDelegate<void(FName)> OnGroupChanged;

private:
    void EditRuleElement(const FAssetData& Asset, EDungeonEntityElementSlot Slot, UWorld* World, bool bToggleRoomFloor);
    void ReconcileSelection();
    void UpdatePreviewElements();
    TSet<FSoftObjectPath> PreviewElements;
    TSharedRef<FElementPalettePresenter> Palette{MakeShared<FElementPalettePresenter>()};
    void ReloadEntities(bool bRescan = false);
    void ReloadPalette(bool bRescan = false);
    void OnPropertyChanged(UObject* Object, FPropertyChangedEvent& Event);
    void OnEntitiesChanged(const FDungeonAssetChange& Change);
    void OnElementsChanged(const FDungeonAssetChange& Change);
    void OnFilesLoaded();
    virtual bool MatchesContext(const FTransactionContext& Context, const TArray<TPair<UObject*, FTransactionObjectEvent>>& Objects) const override;
    virtual void PostUndo(bool bSuccess) override;
    virtual void PostRedo(bool bSuccess) override;

    TArray<TSharedPtr<FDungeonEntityAssetItem>> Entities;
    FDungeonAssetFilter EntityFilter;
    FString EntityDirectory;
    FText StatusText;
    FText QueryError;
    bool bReloadEntities{false};
    bool bReloadPalette{false};
    bool bRefreshPreview{false};
    bool bForcePreviewRebuild{false};
    bool bDeleting{false};
    TStrongObjectPtr<UDungeonEntity> EditedEntity;
    FGameplayTag EditedFamily;
    int32 PartIndex{INDEX_NONE};
    FName Group;
    TArray<int32> Selection;
};
