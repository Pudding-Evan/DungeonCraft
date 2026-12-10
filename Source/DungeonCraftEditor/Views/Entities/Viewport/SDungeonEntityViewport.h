#pragma once

#include "Views/Entities/Viewport/EntityViewportActions.h"

#include "AssetRegistry/AssetData.h"
#include "Models/Entities/DungeonEntityEditorTypes.h"
#include "SEditorViewport.h"

class FDungeonEntityViewportClient;
class FEntityPresenter;
class FDungeonPreviewScene;
class UDungeonEntity;

DECLARE_DELEGATE_TwoParams(FOnDungeonElementPlaced, const FAssetData&, const FTransform&);

class SDungeonEntityViewport : public SEditorViewport
{
public:
    SLATE_BEGIN_ARGS(SDungeonEntityViewport) {}
        SLATE_EVENT(FOnDungeonPlacementSelectionChanged, OnSelectionChanged)
        SLATE_EVENT(FSimpleDelegate, OnSaveEntity)
        SLATE_EVENT(FSimpleDelegate, OnDeleteSelection)
        SLATE_EVENT(FSimpleDelegate, OnDuplicateSelection)
        SLATE_EVENT(FOnDungeonElementPlaced, OnPlaceElement)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs, const TSharedRef<FEntityPresenter>& InPresenter);
    virtual ~SDungeonEntityViewport() override;
    void SetEntity(UDungeonEntity* Entity, int32 Part = INDEX_NONE, bool bKeepView = false);
    void UpdatePreview(bool bForceRebuild = false);
    void SetSelection(const TArray<int32>& Indices);
    void CancelInteraction();
    void ClickElement(const FAssetData& Asset);
    void ChooseElement(const FAssetData& Asset);
    void SetBrush(const FAssetData& Asset);
    void SetPlacementGroup(FName GroupName);
    bool IsPaintTool() const;
    bool IsGridTool() const;
    bool IsRoomRectangleTool() const;
    bool CanEditPlacements() const;
    UWorld* GetPreviewWorld() const;
    FText GetBuildError() const;
    FText GetPreviewSummary() const;
    void FocusSelection();
    void FocusAll();
    bool IsEditing() const;

    virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply OnDragOver(const FGeometry& Geometry, const FDragDropEvent& Event) override;
    virtual void OnDragLeave(const FDragDropEvent& Event) override;
    virtual FReply OnDrop(const FGeometry& Geometry, const FDragDropEvent& Event) override;

protected:
    virtual TSharedRef<FEditorViewportClient> MakeEditorViewportClient() override;
    virtual void PopulateViewportOverlays(TSharedRef<SOverlay> Overlay) override;
    virtual void OnFocusViewportToSelection() override;

private:
    TSharedPtr<FEntityPresenter> Presenter;
    TSharedRef<SWidget> MakeToolbar();
    TSharedRef<SWidget> MakeRoomBrushSlots();
    TSharedRef<SWidget> MakeViewMenu();
    FTransform GetPlacementTransform(const FAssetData& Asset) const;
    bool GetDrop(const FDragDropEvent& Event, FAssetData& Asset, FTransform& Transform) const;

    TSharedPtr<FDungeonPreviewScene> PreviewScene;
    TSharedPtr<FDungeonEntityViewportClient> EntityClient;
    FDungeonEntityViewportActions Actions;
    FOnDungeonElementPlaced OnPlaceElement;
};
