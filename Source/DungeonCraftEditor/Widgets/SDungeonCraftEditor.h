#pragma once

#include "Framework/Docking/TabManager.h"
#include "Widgets/SCompoundWidget.h"

class SDungeonEntityPanel;
class UDungeonEntity;
struct FSoftObjectPath;

// main tab panel

class SDungeonCraftEditor : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonCraftEditor) {}
        SLATE_ARGUMENT(TSharedPtr<SDockTab>, OwnerTab)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    virtual ~SDungeonCraftEditor() override;
    void OpenElementLibrary(const FSoftObjectPath& Asset) const;
    void OpenEntitiesTab(UDungeonEntity* Entity = nullptr) const;
    void OpenDungeonTab() const;

private:
    TSharedRef<SDockTab> SpawnEntitiesTab(const FSpawnTabArgs& SpawnTabArgs);
    TSharedRef<SDockTab> SpawnDungeonTab(const FSpawnTabArgs& SpawnTabArgs);

    const FName EntitiesTabId{TEXT("DungeonCraftEntities")};
    const FName DungeonTabId{TEXT("DungeonCraftDungeon")};
    FDelegateHandle TabForegrounded;
    TSharedPtr<FTabManager> TabManager;
    TWeakPtr<SDungeonEntityPanel> EntityPanel;
};
