#pragma once

#include "Models/Entities/DungeonEntityEditorTypes.h"
#include "Widgets/SCompoundWidget.h"

class FAssetThumbnailPool;
class FEntityPresenter;
class IDetailsView;
class SDungeonEntityViewport;

class SDungeonEntitySettings : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonEntitySettings) {}
    SLATE_END_ARGS()
    void Construct(const FArguments& InArgs, const TSharedRef<FEntityPresenter>& InPresenter,
        const TSharedRef<SDungeonEntityViewport>& InPreview);
    void RefreshDetails();

private:
    TSharedRef<SWidget> MakeEntityControls();
    TSharedRef<SWidget> MakeRoomControls();
    TSharedRef<SWidget> MakePreviewControls();
    TSharedRef<SWidget> MakePartPicker(EDungeonEntityElementSlot Slot, const TCHAR* Label,
        const TSharedRef<FAssetThumbnailPool>& Pool, bool bMultiSelectRoomFloors = false);
    FReply EditCorridorPart(int32 Part);

    TSharedPtr<FEntityPresenter> Presenter;
    TSharedPtr<SDungeonEntityViewport> Preview;
    TSharedPtr<IDetailsView> EntityDetailsView;
    TSharedPtr<IDetailsView> DecorationDetailsView;
};
