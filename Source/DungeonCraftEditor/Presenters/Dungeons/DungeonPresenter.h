#pragma once

#include "EditorUndoClient.h"
#include "Generation/DungeonDefinition.h"
#include "Generation/DungeonLayout.h"
#include "Models/Dungeons/DungeonPageItems.h"
#include "UObject/StrongObjectPtr.h"

class ADungeonEntityActor;
class FDungeonPreviewScene;
struct FDungeonAssetChange;

class FDungeonPresenter final : public FEditorUndoClient, public TSharedFromThis<FDungeonPresenter>
{
public:
    explicit FDungeonPresenter(const TSharedRef<FDungeonPreviewScene>& Scene);
    virtual ~FDungeonPresenter() override;
    void Initialize();
    void Tick();
    void RequestGenerate();
    void SetSeed(int32 Seed);
    void SaveDungeon();
    void SelectInstance(int32 Index);

    UDungeonDefinition* GetDefinition() const { return EditedDungeon.Get(); }
    bool HasDungeon() const { return EditedDungeon.IsValid(); }
    bool IsGenerating() const { return bGenerating; }
    bool CanGenerate() const { return HasDungeon() && !bGenerating && !bGeneratePending; }
    int32 GetSelectedIndex() const { return Selected; }
    UDungeonEntity* GetSelectedSource() const;
    const TSharedPtr<const FDungeonLayout>& GetLayout() const { return Layout; }
    const TArray<TSharedPtr<FDungeonInstanceListItem>>& GetInstances() const { return Instances; }
    FText GetSummary() const;
    FText GetSelectionText() const;
    FText GetStatus(const FText& ViewportError) const;

    const TArray<TSharedPtr<FDungeonEntityAssetItem>>& GetCandidates() const { return Library; }
    const FText& GetFolderError() const { return FolderError; }
    bool IsIncluded(const FDungeonEntityAssetItem& Item) const;
    void SetIncluded(const FDungeonEntityAssetItem& Item, bool bInclude);
    UDungeonEntity* LoadCandidate(const FDungeonEntityAssetItem& Item) const;

    FSimpleDelegate OnDefinitionChanged;
    FSimpleDelegate OnLibraryChanged;
    TDelegate<void(const TArray<TWeakObjectPtr<ADungeonEntityActor>>&)> OnLayoutChanged;
    FSimpleDelegate OnSelectionChanged;

private:
    void RefreshLibrary();
    void SelectDungeon(UDungeonDefinition* Dungeon);
    void Generate();
    void ClearLayout(const FText& Message);
    bool UsesObject(const UObject* Object) const;
    bool IsFogProperty(FName Property) const;
    bool IsFogTransaction(UObject* Object, const FTransactionObjectEvent& Event) const;
    void OnObjectModified(UObject* Object);
    void OnObjectTransacted(UObject* Object, const FTransactionObjectEvent& Event);
    void OnPropertyChanged(UObject* Object, FPropertyChangedEvent& Event);
    void OnAssetChanged(const FDungeonAssetChange& Change);
    void OnFilesLoaded();
    virtual bool MatchesContext(const FTransactionContext& Context, const TArray<TPair<UObject*, FTransactionObjectEvent>>& Objects) const override;
    virtual void PostUndo(bool bSuccess) override;
    virtual void PostRedo(bool bSuccess) override;

    TSharedRef<FDungeonPreviewScene> PreviewScene;
    TStrongObjectPtr<UDungeonDefinition> EditedDungeon;
    TSharedPtr<const FDungeonLayout> Layout;
    TArray<TSharedPtr<FDungeonInstanceListItem>> Instances;
    TArray<TSharedPtr<FDungeonEntityAssetItem>> Library;
    FText Status;
    FText QueryError;
    FText FolderError;
    FText LayoutSummary;
    FText SpawnError;
    FText FogError;
    int32 Selected{INDEX_NONE};
    bool bGenerating{false};
    bool bGeneratePending{false};
    bool bReloadAssets{false};
    bool bInvalidateLayout{false};
    bool bRefreshFog{false};
    bool bClearDefinition{false};
};
