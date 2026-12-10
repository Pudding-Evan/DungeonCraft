#pragma once

#include "SEditorViewport.h"
#include "Shared/Preview/DungeonElementPreview.h"

class FDungeonPreviewScene;
class UDungeonElement;

class SDungeonElementViewport : public SEditorViewport
{
public:
    SLATE_BEGIN_ARGS(SDungeonElementViewport) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    virtual ~SDungeonElementViewport() override;

    void SetElement(UDungeonElement* Element);

protected:
    virtual TSharedRef<FEditorViewportClient> MakeEditorViewportClient() override;
    virtual void PopulateViewportOverlays(TSharedRef<SOverlay> Overlay) override;
    virtual void OnFocusViewportToSelection() override;

private:
    bool CanPreviewWallBase() const;
    void RefreshPreview();

    TSharedPtr<FDungeonPreviewScene> PreviewScene;
    FDungeonElementPreview Preview;
    TWeakObjectPtr<UDungeonElement> SelectedElement;
    bool bPreviewWallBase{false};
    FText PreviewError;
};
