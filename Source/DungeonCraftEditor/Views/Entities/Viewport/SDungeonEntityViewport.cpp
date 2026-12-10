#include "Views/Entities/Viewport/SDungeonEntityViewport.h"
#include "Presenters/Entities/EntityPresenter.h"

#include "Services/DungeonCraftAssetSubsystem.h"
#include "DragAndDrop/AssetDragDropOp.h"
#include "Editor.h"
#include "Element/DungeonElement.h"
#include "Views/Entities/Viewport/DungeonEntityViewportClient.h"
#include "Views/Entities/Viewport/SDungeonViewDirectionControl.h"
#include "Slate/SceneViewport.h"
#include "Styling/AppStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SViewport.h"
#include "Widgets/Text/STextBlock.h"

void SDungeonEntityViewport::Construct(const FArguments& InArgs, const TSharedRef<FEntityPresenter>& InPresenter)
{
    Actions.OnSelectionChanged = InArgs._OnSelectionChanged;
    Presenter = InPresenter;
    Actions.OnSetRoomElement.BindSP(InPresenter, &FEntityPresenter::SetRuleElement);
    Actions.OnAddOpening.BindSP(InPresenter, &FEntityPresenter::AddOpeningAt);
    Actions.OnRemoveOpening.BindSP(InPresenter, &FEntityPresenter::RemoveOpening);
    Actions.OnApplyRectangle.BindSP(InPresenter, &FEntityPresenter::ApplyRectangle);
    Actions.OnSave = InArgs._OnSaveEntity;
    Actions.OnDelete = InArgs._OnDeleteSelection;
    Actions.OnDuplicate = InArgs._OnDuplicateSelection;
    OnPlaceElement = InArgs._OnPlaceElement;
    PreviewScene = MakeShared<FDungeonPreviewScene>();
    SEditorViewport::Construct(SEditorViewport::FArguments());
    FSlateApplication::Get().OnApplicationActivationStateChanged().AddSPLambda(this, [this](bool bActive)
    {
        if (!bActive) { CancelInteraction(); }
    });
}

SDungeonEntityViewport::~SDungeonEntityViewport()
{
    if (FSlateApplication::IsInitialized()) { FSlateApplication::Get().OnApplicationActivationStateChanged().RemoveAll(this); }
    EntityClient->ClearCallbacks();
    EntityClient->SetEntity(nullptr);
}

TSharedRef<FEditorViewportClient> SDungeonEntityViewport::MakeEditorViewportClient()
{
    EntityClient = MakeShared<FDungeonEntityViewportClient>(PreviewScene.ToSharedRef(), SharedThis(this), Actions);
    return EntityClient.ToSharedRef();
}

void SDungeonEntityViewport::SetEntity(UDungeonEntity* Entity, int32 Part, bool bKeepView)
{
    EntityClient->SetEntity(Entity, Part, bKeepView);
}
void SDungeonEntityViewport::UpdatePreview(bool bForceRebuild)
{
    EntityClient->UpdatePreview(bForceRebuild);
}
void SDungeonEntityViewport::SetSelection(const TArray<int32>& Indices) { EntityClient->SetSelection(Indices); }
void SDungeonEntityViewport::CancelInteraction() { EntityClient->CancelInteraction(); }
void SDungeonEntityViewport::SetBrush(const FAssetData& Asset) { EntityClient->SetBrush(Asset); }
void SDungeonEntityViewport::ClickElement(const FAssetData& Asset)
{
    if (IsRoomRectangleTool()) { Presenter->SetRectangleElement(Asset, GetPreviewWorld()); }
}

void SDungeonEntityViewport::ChooseElement(const FAssetData& Asset)
{
    if (EntityClient->GetTool() == EDungeonEntityTool::Select && CanEditPlacements())
    {
        OnPlaceElement.ExecuteIfBound(Asset, GetPlacementTransform(Asset));
    }
}

void SDungeonEntityViewport::SetPlacementGroup(FName GroupName) { EntityClient->SetPlacementGroup(GroupName); }
bool SDungeonEntityViewport::IsPaintTool() const { return EntityClient->IsPaintTool(); }
bool SDungeonEntityViewport::IsGridTool() const { return EntityClient->GetTool() == EDungeonEntityTool::Grid; }
bool SDungeonEntityViewport::IsRoomRectangleTool() const { return EntityClient->IsRoomRectangleTool(); }
bool SDungeonEntityViewport::CanEditPlacements() const { return EntityClient->CanEditPlacements(); }
UWorld* SDungeonEntityViewport::GetPreviewWorld() const { return EntityClient->GetPreviewWorld(); }
FText SDungeonEntityViewport::GetBuildError() const { return EntityClient->GetBuildError(); }
FText SDungeonEntityViewport::GetPreviewSummary() const { return EntityClient->GetPreviewSummary(); }
void SDungeonEntityViewport::FocusSelection() { EntityClient->FocusSelection(); }
void SDungeonEntityViewport::FocusAll() { EntityClient->FocusAll(); }
bool SDungeonEntityViewport::IsEditing() const { return EntityClient->IsEditing(); }
void SDungeonEntityViewport::OnFocusViewportToSelection() { FocusSelection(); }

FTransform SDungeonEntityViewport::GetPlacementTransform(const FAssetData& Asset) const
{
    FVector Location = EntityClient->GetLookAtLocation();
    if (EntityClient->Viewport)
    {
        const FIntPoint Size = EntityClient->Viewport->GetSizeXY();
        EntityClient->ProjectToPlacementPlane(FVector2D(Size.X * 0.5, Size.Y * 0.5), Location);
    }
    Location[EntityClient->GetPlacementAxis()] = EntityClient->GetPlacementHeight();
    const FTransform Transform = EntityClient->SetBrushPreview(Asset, Location);
    EntityClient->ClearBrushPreview();
    return Transform;
}

void SDungeonEntityViewport::PopulateViewportOverlays(TSharedRef<SOverlay> Overlay)
{
    Overlay->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(8)
    [ SNew(SBox).WidthOverride_Lambda([this] { return FOptionalSize(FMath::Max(200.0f,
            FMath::Min(600.0f, static_cast<float>(GetCachedGeometry().GetLocalSize().X) - 152.0f))); })
        [ MakeToolbar() ] ];
    Overlay->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(8)
    [ SNew(SDungeonViewDirectionControl).ViewportClient(EntityClient) ];
    Overlay->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(8)
    [ SNew(STextBlock).Text_Lambda([this] { return FText::Format(FText::FromString(TEXT("{0} elements have no resource to preview")), FText::AsNumber(EntityClient->GetMissingPreviewCount())); })
        .Visibility_Lambda([this] { return EntityClient->GetMissingPreviewCount() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; }) ];
}

FReply SDungeonEntityViewport::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    // SceneViewport already sent navigation input to the client. Skip Slate editing commands.
    if (EntityClient->IsCameraNavigationActive()) { return FReply::Handled(); }
    if (!Event.IsRepeat() && EntityClient->HandleKey(Event.GetKey(), IE_Pressed, Event.IsControlDown(), Event.IsShiftDown(), Event.IsAltDown()))
    {
        return FReply::Handled();
    }
    return SEditorViewport::OnKeyDown(Geometry, Event);
}

FReply SDungeonEntityViewport::OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (EntityClient->HandleKey(Event.GetKey(), IE_Released, Event.IsControlDown(), Event.IsShiftDown(), Event.IsAltDown()))
    {
        return FReply::Handled();
    }
    return SEditorViewport::OnKeyUp(Geometry, Event);
}

bool SDungeonEntityViewport::GetDrop(const FDragDropEvent& Event, FAssetData& Asset, FTransform& Transform) const
{
    const auto Operation = Event.GetOperationAs<FAssetDragDropOp>();
    if (!CanEditPlacements() || (EntityClient->GetTool() != EDungeonEntityTool::Select && !IsPaintTool()) || !Operation || Operation->GetAssets().Num() != 1)
    {
        return false;
    }
    Asset = Operation->GetAssets()[0];
    if (!UDungeonCraftAssetSubsystem::IsLibraryElement(Asset)) { return false; }
    const FGeometry& ViewGeometry = ViewportWidget->GetCachedGeometry();
    const FVector2D LocalSize = ViewGeometry.GetLocalSize();
    if (LocalSize.X <= 0 || LocalSize.Y <= 0 || !EntityClient->Viewport)
    {
        return false;
    }
    const FVector2D Local = ViewGeometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
    if (Local.X < 0 || Local.Y < 0 || Local.X >= LocalSize.X || Local.Y >= LocalSize.Y)
    {
        return false;
    }
    const FIntPoint Size = EntityClient->Viewport->GetSizeXY();
    const FVector2D Pixel(Local.X * Size.X / LocalSize.X, Local.Y * Size.Y / LocalSize.Y);
    FVector Location;
    if (!EntityClient->ProjectToPlacementPlane(Pixel, Location)) { return false; }
    Transform = EntityClient->SetBrushPreview(Asset, Location);
    return true;
}

FReply SDungeonEntityViewport::OnDragOver(const FGeometry& Geometry, const FDragDropEvent& Event)
{
    FAssetData Asset;
    FTransform Transform;
    if (!GetDrop(Event, Asset, Transform))
    {
        EntityClient->ClearBrushPreview();
        return FReply::Unhandled();
    }
    return FReply::Handled();
}

void SDungeonEntityViewport::OnDragLeave(const FDragDropEvent& Event) { EntityClient->ClearBrushPreview(); }

FReply SDungeonEntityViewport::OnDrop(const FGeometry& Geometry, const FDragDropEvent& Event)
{
    FAssetData Asset;
    FTransform Transform;
    const bool bValid = GetDrop(Event, Asset, Transform);
    EntityClient->ClearBrushPreview();
    if (!bValid)
    {
        return FReply::Unhandled();
    }
    OnPlaceElement.ExecuteIfBound(Asset, Transform);
    return FReply::Handled().SetUserFocus(ViewportWidget.ToSharedRef());
}
