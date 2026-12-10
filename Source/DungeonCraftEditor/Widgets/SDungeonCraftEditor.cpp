#include "Widgets/SDungeonCraftEditor.h"

#include "Views/Dungeons/SDungeonPanel.h"
#include "Views/Entities/SDungeonEntityPanel.h"
#include "Widgets/Docking/SDockTab.h"

void SDungeonCraftEditor::Construct(const FArguments& InArgs)
{
    TabManager = FGlobalTabmanager::Get()->NewTabManager(InArgs._OwnerTab.ToSharedRef());
    TabManager->SetCanDoDragOperation(true);
    TabForegrounded = FGlobalTabmanager::Get()->OnTabForegrounded_Subscribe(
        FOnActiveTabChanged::FDelegate::CreateSPLambda(this, [this](TSharedPtr<SDockTab>, TSharedPtr<SDockTab> Previous)
        {
            const auto Panel = EntityPanel.Pin();
            if (Panel && Previous && (Previous == TabManager->GetOwnerTab() || Previous->GetContent() == Panel))
            {
                Panel->CancelInteraction();
            }
        }));

    TabManager->RegisterTabSpawner(EntitiesTabId,
        FOnSpawnTab::CreateSP(this, &SDungeonCraftEditor::SpawnEntitiesTab))
        .SetDisplayName(FText::FromString(TEXT("Entities")));

    TabManager->RegisterTabSpawner(DungeonTabId,
        FOnSpawnTab::CreateSP(this, &SDungeonCraftEditor::SpawnDungeonTab))
        .SetDisplayName(FText::FromString(TEXT("Dungeon")));

    TSharedRef<FTabManager::FLayout> Layout = FTabManager::NewLayout("DungeonCraftEntityEditorLayout")
        ->AddArea(
            FTabManager::NewPrimaryArea()
            ->Split(
                FTabManager::NewStack()
                ->AddTab(EntitiesTabId, ETabState::OpenedTab)
                ->AddTab(DungeonTabId, ETabState::OpenedTab)
                ->SetForegroundTab(EntitiesTabId)));

    ChildSlot
    [
        TabManager->RestoreFrom(Layout, nullptr).ToSharedRef()
    ];
}

SDungeonCraftEditor::~SDungeonCraftEditor()
{
    FGlobalTabmanager::Get()->OnTabForegrounded_Unsubscribe(TabForegrounded);
}

void SDungeonCraftEditor::OpenElementLibrary(const FSoftObjectPath& Asset) const
{
    OpenEntitiesTab();
    if (const TSharedPtr<SDungeonEntityPanel> Panel = EntityPanel.Pin()) { Panel->OpenElementLibrary(Asset); }
}

void SDungeonCraftEditor::OpenEntitiesTab(UDungeonEntity* Entity) const
{
    TabManager->TryInvokeTab(EntitiesTabId);
    if (Entity)
    {
        if (const TSharedPtr<SDungeonEntityPanel> Panel = EntityPanel.Pin())
        {
            Panel->OpenEntity(Entity);
        }
    }
}

void SDungeonCraftEditor::OpenDungeonTab() const
{
    TabManager->TryInvokeTab(DungeonTabId);
}

TSharedRef<SDockTab> SDungeonCraftEditor::SpawnEntitiesTab(const FSpawnTabArgs& SpawnTabArgs)
{
    TSharedRef<SDungeonEntityPanel> Panel = SNew(SDungeonEntityPanel);
    EntityPanel = Panel;
    return SNew(SDockTab)
        .OnCanCloseTab_Lambda([] { return false; })
        [
            Panel
        ];
}

TSharedRef<SDockTab> SDungeonCraftEditor::SpawnDungeonTab(const FSpawnTabArgs& SpawnTabArgs)
{
    TSharedRef<SDungeonPanel> Panel = SNew(SDungeonPanel).OnOpenEntity(this, &SDungeonCraftEditor::OpenEntitiesTab);
    return SNew(SDockTab).OnCanCloseTab_Lambda([] { return false; })[ Panel ];
}
