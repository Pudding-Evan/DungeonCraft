#pragma once

#include "Models/Dungeons/DungeonPageItems.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class ADungeonEntityActor;
class IDetailsView;
class FDungeonPresenter;
class SDungeonFloorPlan;
class SDungeonViewport;
class SDungeonEntityChecklist;
class UDungeonEntity;

DECLARE_DELEGATE_OneParam(FOnDungeonSourceRequested, UDungeonEntity*);

class SDungeonPanel final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonPanel) {}
        SLATE_EVENT(FOnDungeonSourceRequested, OnOpenEntity)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    virtual void Tick(const FGeometry& Geometry, double CurrentTime, float DeltaTime) override;
    virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    TSharedRef<SWidget> MakeLibrary();
    TSharedRef<SWidget> MakeToolbar();
    TSharedRef<SWidget> MakeInspector();
    TSharedRef<ITableRow> MakeInstanceRow(TSharedPtr<FDungeonInstanceListItem> Item, const TSharedRef<STableViewBase>& Owner);

    void ShowDefinition();
    void ShowLayout(const TArray<TWeakObjectPtr<ADungeonEntityActor>>& Actors);
    void ShowSelection();
    FText GetStatus() const;
    FReply FrameAll();
    FReply FrameSelection();

    TSharedPtr<FDungeonPresenter> Presenter;
    TSharedPtr<SListView<TSharedPtr<FDungeonInstanceListItem>>> InstanceList;
    TSharedPtr<SDungeonEntityChecklist> EntityChecklist;
    TSharedPtr<IDetailsView> Details;
    TSharedPtr<SDungeonFloorPlan> FloorPlan;
    TSharedPtr<SDungeonViewport> Preview;
    FOnDungeonSourceRequested OnOpenEntity;
    bool bShowPlan{false};
    bool bSelecting{false};
};
