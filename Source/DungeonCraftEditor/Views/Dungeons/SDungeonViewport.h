#pragma once

#include "SEditorViewport.h"

class FDungeonLayoutViewportClient;
class FDungeonPreviewScene;
class ADungeonEntityActor;

class SDungeonViewport final : public SEditorViewport
{
public:
    SLATE_BEGIN_ARGS(SDungeonViewport) {}
        SLATE_ARGUMENT(TSharedPtr<FDungeonPreviewScene>, Scene)
        SLATE_EVENT(TDelegate<void(int32)>, OnInstanceSelected)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    virtual ~SDungeonViewport() override;
    void SetActors(const TArray<TWeakObjectPtr<ADungeonEntityActor>>& Actors);
    void SetSelection(int32 Index);
    void FrameAll();
    void FrameSelection();
    FText GetPreviewError() const;

protected:
    virtual TSharedRef<FEditorViewportClient> MakeEditorViewportClient() override;
    virtual void OnFocusViewportToSelection() override;

private:
    TSharedPtr<FDungeonPreviewScene> PreviewScene;
    TSharedPtr<FDungeonLayoutViewportClient> DungeonClient;
    TDelegate<void(int32)> OnInstanceSelected;
};
