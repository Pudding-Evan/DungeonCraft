#pragma once

#include "EditorViewportClient.h"
#include "PreviewScene.h"

class FDungeonPreviewScene : public FPreviewScene
{
public:
    FDungeonPreviewScene();
    virtual FLinearColor GetBackgroundColor() const override;

    static double GridSpacing(double CellSize, double UnitsPerPixel);
    static FLinearColor GridLineColor(int64 Index);
};

// Keep the scene alive while the client exists, including when SEditorViewport is destroyed.
class FDungeonPreviewViewportClient : public FEditorViewportClient
{
public:
    FDungeonPreviewViewportClient(const TSharedRef<FDungeonPreviewScene>& Scene,
        const TSharedRef<SEditorViewport>& WidgetOwner);
    virtual ~FDungeonPreviewViewportClient() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI) override;

protected:
    virtual double GetCellSize() const { return GridCellSize; }
    double GridCellSize{100.0};
    TSharedRef<FDungeonPreviewScene> SceneOwner;
};
