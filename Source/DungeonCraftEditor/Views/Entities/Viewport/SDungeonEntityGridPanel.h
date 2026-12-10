#pragma once

#include "Widgets/SCompoundWidget.h"
#include "Models/Entities/DungeonEntityEditorTypes.h"

class FDungeonEntityViewportClient;

class SDungeonEntityGridPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonEntityGridPanel) {}
        SLATE_ARGUMENT(TSharedPtr<FDungeonEntityViewportClient>, ViewportClient)
    SLATE_END_ARGS()
    void Construct(const FArguments& InArgs);

private:
    TSharedRef<SWidget> MakeLayerButton(EDungeonGridLayer Layer, const FText& Label);
    TSharedRef<SWidget> MakeDisplayButton(bool bWireframe);
    FText GetSummary() const;
    FText GetDimensions() const;
    TWeakPtr<FDungeonEntityViewportClient> ViewportClient;
};
