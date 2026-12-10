#pragma once

#include "Misc/NotifyHook.h"
#include "Widgets/SCompoundWidget.h"

class IDetailCustomization;
class IStructureDetailsView;
class FEntityPresenter;
class UDungeonEntity;
class FStructOnScope;

// Built-in transform fields for selected placements. Record edits on the entity.
class SDungeonPlacementDetails : public SCompoundWidget, public FNotifyHook
{
public:
    SLATE_BEGIN_ARGS(SDungeonPlacementDetails) {}
        SLATE_EVENT(FSimpleDelegate, OnBeforeChange)
    SLATE_END_ARGS()

    static TSharedRef<IDetailCustomization> MakeActorDetails();
    void Construct(const FArguments& InArgs, const TSharedRef<FEntityPresenter>& InPresenter);
    virtual ~SDungeonPlacementDetails() override;
    // The panel supplies current placement indices after the native edit finishes.
    void SetSelection(UDungeonEntity* Entity, const TArray<int32>& Indices, int32 Part);
    void ClearSelection();
    bool HasSelection() const { return !SelectionData.IsEmpty(); }
    bool IsEditing() const { return bChangingProperties; }

private:
    virtual FReply OnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual void NotifyPreChange(FProperty* PropertyAboutToChange) override;
    virtual void NotifyPostChange(const FPropertyChangedEvent& Event, FProperty* PropertyThatChanged) override;
    void OnFinishedChangingProperties(const FPropertyChangedEvent& Event);

    bool ShowsCurrentSelection() const;
    TSharedPtr<FEntityPresenter> Presenter;
    TWeakObjectPtr<UDungeonEntity> EditedEntity;
    int32 PartIndex{INDEX_NONE};
    TArray<int32> PlacementIndices;
    // Keep copies so property handles stay valid when the entity's placement array moves in memory.
    TArray<TSharedPtr<FStructOnScope>> SelectionData;
    TSharedPtr<IStructureDetailsView> DetailsView;
    FSimpleDelegate OnBeforeChange;
    bool bChangingProperties{false};
};
