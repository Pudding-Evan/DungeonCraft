#include "Views/Entities/Viewport/SDungeonEntityViewport.h"

#include "AssetThumbnail.h"
#include "Services/Entities/EntityPartSlots.h"
#include "Editor.h"
#include "Element/DungeonElement.h"
#include "Presenters/Entities/EntityPresenter.h"
#include "Views/Entities/SDungeonElementPicker.h"
#include "Views/Entities/Viewport/DungeonEntityViewportClient.h"
#include "Views/Entities/Viewport/SDungeonEntityGridPanel.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/AppStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

TSharedRef<SWidget> SDungeonEntityViewport::MakeToolbar()
{
    TSharedRef<SWrapBox> Modes = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4, 4));
    TSharedRef<SWrapBox> Tools = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6, 4))
        .Visibility_Lambda([this] { return CanEditPlacements() && EntityClient->GetTool() == EDungeonEntityTool::Select ? EVisibility::Visible : EVisibility::Collapsed; });
    TSharedRef<SWrapBox> Placement = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(12, 4))
        .Visibility_Lambda([this] { return CanEditPlacements() && EntityClient->GetTool() != EDungeonEntityTool::Openings
            ? EVisibility::Visible : EVisibility::Collapsed; });
    const TCHAR* ToolLabels[] = { TEXT("Select"), TEXT("Brush"), TEXT("Cells"), TEXT("Openings") };
    const TCHAR* ToolHints[] = { TEXT("Select or box-select (Shift adds in manual rooms)"),
        TEXT("Element and room brushes"), TEXT("Cells (O)"), TEXT("Room openings") };

    for (int32 Index = 0; Index < UE_ARRAY_COUNT(ToolLabels); ++Index)
    {
        const EDungeonEntityTool Tool = static_cast<EDungeonEntityTool>(Index);
        Modes->AddSlot().VAlign(VAlign_Center)
        [ SNew(SCheckBox).Style(FAppStyle::Get(), "ToggleButtonCheckbox").Padding(FMargin(8, 5))
            .ToolTipText(FText::FromString(ToolHints[Index]))
            .Visibility_Lambda([this, Tool] { return CanEditPlacements() && EntityClient->CanUseTool(Tool) ? EVisibility::Visible : EVisibility::Collapsed; })
            .IsChecked_Lambda([this, Tool] { return EntityClient->GetTool() == Tool ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
            .OnCheckStateChanged_Lambda([this, Tool](ECheckBoxState State) { if (State == ECheckBoxState::Checked) { EntityClient->SetTool(Tool); } })
            [ SNew(STextBlock).Text(FText::FromString(ToolLabels[Index])) ] ];
    }
    TSharedRef<SHorizontalBox> BrushModes = SNew(SHorizontalBox)
        .Visibility_Lambda([this] { return EntityClient->GetTool() == EDungeonEntityTool::RoomBrush
            ? EVisibility::Visible : EVisibility::Collapsed; });
    for (const EDungeonRoomBrushMode Mode : {EDungeonRoomBrushMode::Paint, EDungeonRoomBrushMode::Rectangle})
    {
        const bool bPaint = Mode == EDungeonRoomBrushMode::Paint;
        BrushModes->AddSlot().AutoWidth().Padding(0, 0, 6, 0)
        [ SNew(SCheckBox).Style(FAppStyle::Get(), "ToggleButtonCheckbox").Padding(FMargin(8, 5))
            .Visibility_Lambda([this, bPaint] { return bPaint || EntityClient->IsManualRoom() ? EVisibility::Visible : EVisibility::Collapsed; })
            .ToolTipText(FText::FromString(bPaint ? TEXT("Paint (B)") : TEXT("Rectangle (Shift + right drag to erase)")))
            .IsChecked_Lambda([this, Mode] { return EntityClient->GetRoomBrushMode() == Mode ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
            .OnCheckStateChanged_Lambda([this, Mode](ECheckBoxState State)
                { if (State == ECheckBoxState::Checked) { EntityClient->SetRoomBrushMode(Mode); } })
            [ SNew(STextBlock).Text(FText::FromString(bPaint ? TEXT("Paint") : TEXT("Rectangle"))) ] ];
    }
    TSharedRef<SHorizontalBox> OpeningModes = SNew(SHorizontalBox);
    for (bool bRemove : { false, true })
    {
        OpeningModes->AddSlot().AutoWidth().Padding(0, 0, 6, 0)
        [ SNew(SCheckBox).Style(FAppStyle::Get(), "ToggleButtonCheckbox").Padding(FMargin(8, 5))
            .IsChecked_Lambda([this, bRemove] { return EntityClient->IsRemovingOpenings() == bRemove ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
            .OnCheckStateChanged_Lambda([this, bRemove](ECheckBoxState State)
                { if (State == ECheckBoxState::Checked) { EntityClient->SetRemoveOpenings(bRemove); } })
            [ SNew(STextBlock).Text(FText::FromString(bRemove ? TEXT("Remove") : TEXT("Add"))) ] ];
    }
    Modes->AddSlot().VAlign(VAlign_Center).Padding(6, 0)
        [ SNew(SBox).HeightOverride(20)[ SNew(SSeparator).Orientation(Orient_Vertical) ] ];
    Modes->AddSlot().VAlign(VAlign_Center)
        [ SNew(SComboButton).ComboButtonStyle(FAppStyle::Get(), "SimpleComboButtonWithIcon")
            .ToolTipText(FText::FromString(TEXT("View options")))
            .OnGetMenuContent(this, &SDungeonEntityViewport::MakeViewMenu)
            .ButtonContent()[ SNew(SImage).Image(FAppStyle::GetBrush("Icons.Visible")) ] ];
    Modes->AddSlot().VAlign(VAlign_Center)
        [ SNew(SButton).ButtonStyle(FAppStyle::Get(), "SimpleButton").ContentPadding(6)
            .ToolTipText(FText::FromString(TEXT("Frame all (Home)")))
            .OnClicked_Lambda([this] { FocusAll(); return FReply::Handled(); })
            [ SNew(SImage).Image(FAppStyle::GetBrush("Icons.FrameActor")) ] ];
    Modes->AddSlot().VAlign(VAlign_Center)
        [ SNew(SButton).ButtonStyle(FAppStyle::Get(), "SimpleButton").ContentPadding(6)
            .IsFocusable(false).ToolTipText(FText::FromString(TEXT("Undo (Ctrl+Z)")))
            .OnClicked_Lambda([this] { EntityClient->UndoOrRedo(false); return FReply::Handled(); })
            [ SNew(SImage).Image(FAppStyle::GetBrush("GenericCommands.Undo")) ] ];
    Modes->AddSlot().VAlign(VAlign_Center)
        [ SNew(SButton).ButtonStyle(FAppStyle::Get(), "SimpleButton").ContentPadding(6)
            .IsFocusable(false).ToolTipText(FText::FromString(TEXT("Redo (Ctrl+Y)")))
            .OnClicked_Lambda([this] { EntityClient->UndoOrRedo(true); return FReply::Handled(); })
            [ SNew(SImage).Image(FAppStyle::GetBrush("GenericCommands.Redo")) ] ];

    const TCHAR* ModeHints[] = { TEXT("Move selection (W)"), TEXT("Rotate (E)"), TEXT("Scale (R)") };
    const TCHAR* ModeIcons[] = { TEXT("EditorViewport.TranslateMode"), TEXT("EditorViewport.RotateMode"), TEXT("EditorViewport.ScaleMode") };
    const UE::Widget::EWidgetMode WidgetModes[] = { UE::Widget::WM_Translate, UE::Widget::WM_Rotate, UE::Widget::WM_Scale };
    for (int32 Index = 0; Index < 3; ++Index)
    {
        const UE::Widget::EWidgetMode Mode = WidgetModes[Index];
        Tools->AddSlot().VAlign(VAlign_Center)
        [
            SNew(SCheckBox).Style(FAppStyle::Get(), "ToggleButtonCheckbox").Padding(FMargin(6, 4))
            .ToolTipText(FText::FromString(ModeHints[Index]))
            .IsChecked_Lambda([this, Mode] { return EntityClient->GetTool() == EDungeonEntityTool::Select && EntityClient->GetTransformMode() == Mode ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
            .OnCheckStateChanged_Lambda([this, Mode](ECheckBoxState State) { if (State == ECheckBoxState::Checked) { EntityClient->SetWidgetMode(Mode); } })
            [ SNew(SImage).Image(FAppStyle::GetBrush(ModeIcons[Index])) ]
        ];
    }
    Tools->AddSlot().VAlign(VAlign_Center).Padding(8, 0, 0, 0)
        [ SNew(SCheckBox).Style(FAppStyle::Get(), "ToggleButtonCheckbox").Padding(FMargin(6, 4))
        .IsChecked_Lambda([this] { return EntityClient->IsSnapEnabled() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
        .OnCheckStateChanged_Lambda([this](ECheckBoxState State) { EntityClient->SetSnapEnabled(State == ECheckBoxState::Checked); })
        .ToolTipText(FText::FromString(TEXT("Toggle snapping (tap Shift alone, or press Shift during a transform)")))
        [ SNew(SImage).Image(FAppStyle::GetBrush("Icons.Snap")) ] ];
    for (const EDungeonSnapMode Mode : { EDungeonSnapMode::Grid, EDungeonSnapMode::Edges })
    {
        Tools->AddSlot().VAlign(VAlign_Center)[ SNew(SCheckBox).Style(FAppStyle::Get(), "ToggleButtonCheckbox").Padding(FMargin(6, 4))
            .Visibility_Lambda([this] { return EntityClient->GetTransformMode() == UE::Widget::WM_Translate ? EVisibility::Visible : EVisibility::Collapsed; })
            .IsEnabled_Lambda([this] { return EntityClient->IsSnapEnabled(); })
            .IsChecked_Lambda([this, Mode] { return EntityClient->GetSnapMode() == Mode ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
            .OnCheckStateChanged_Lambda([this, Mode](ECheckBoxState State) { if (State == ECheckBoxState::Checked) { EntityClient->SetSnapMode(Mode); } })
            [ SNew(STextBlock).Text(FText::FromString(Mode == EDungeonSnapMode::Grid ? TEXT("Grid") : TEXT("Edges"))) ] ];
    }
    Tools->AddSlot().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(150)
        .Visibility_Lambda([this] { return EntityClient->GetTransformMode() == UE::Widget::WM_Translate
            && EntityClient->GetSnapMode() == EDungeonSnapMode::Edges ? EVisibility::Visible : EVisibility::Collapsed; })
        .IsEnabled_Lambda([this] { return EntityClient->IsSnapEnabled(); })
        [ SNew(SNumericEntryBox<double>).AllowSpin(false).MinValue(0.1).MaxValue(100)
            .Value_Lambda([this] { return TOptional<double>(EntityClient->GetEdgeSnapDistance()); })
            .OnValueCommitted_Lambda([this](double Value, ETextCommit::Type Commit)
                { if (Commit != ETextCommit::OnCleared) { EntityClient->SetEdgeSnapDistance(Value); } })
            .ToolTipText(FText::FromString(TEXT("Edge snap range (cm)")))
            .Label()[ SNew(STextBlock).Text(FText::FromString(TEXT("Range cm"))) ] ] ];
    Placement->AddSlot().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(160)
        [ SNew(SNumericEntryBox<int32>).AllowSpin(false).MinValue(1).MaxValue(10000)
            .Visibility_Lambda([this] { return EntityClient->IsManualRoom() ? EVisibility::Visible : EVisibility::Collapsed; })
            .Value_Lambda([this] { return TOptional<int32>(static_cast<int32>(EntityClient->GetCellSize())); })
            .OnValueCommitted_Lambda([this](int32 Value, ETextCommit::Type Commit)
            {
                if (Commit != ETextCommit::OnCleared)
                {
                    Presenter->SetCellSize(Value);
                }
            })
            .Label()[ SNew(STextBlock).Text(FText::FromString(TEXT("Cell Size cm"))) ] ] ];
    Placement->AddSlot().VAlign(VAlign_Center)[ SNew(SButton).Text(FText::FromString(TEXT("Rotate Brush (R)")))
        .IsFocusable(false)
        .Visibility_Lambda([this] { return IsPaintTool() ? EVisibility::Visible : EVisibility::Collapsed; })
        .OnClicked_Lambda([this] { EntityClient->RotateBrush(); return FReply::Handled(); }) ];
    Placement->AddSlot().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(130)
        .Visibility_Lambda([this] { return IsPaintTool() || (EntityClient->GetTool() == EDungeonEntityTool::Select && EntityClient->GetTransformMode() == UE::Widget::WM_Rotate)
            ? EVisibility::Visible : EVisibility::Collapsed; })
        .IsEnabled_Lambda([this] { return IsPaintTool() || EntityClient->IsSnapEnabled(); })
        [ SNew(SNumericEntryBox<double>).AllowSpin(false).MinValue(1).MaxValue(180)
            .Value_Lambda([this] { return TOptional<double>(EntityClient->GetRotationStep()); })
            .OnValueCommitted_Lambda([this](double Value, ETextCommit::Type Commit)
            {
                if (Commit != ETextCommit::OnCleared)
                {
                    EntityClient->SetRotationStep(Value);
                }
            })
            .Label()[ SNew(STextBlock).Text(FText::FromString(TEXT("Angle °"))) ] ] ];
    Tools->AddSlot().VAlign(VAlign_Center)[ SNew(STextBlock).Text(FText::FromString(TEXT("Step 0.1")))
        .Visibility_Lambda([this] { return EntityClient->IsSnapEnabled() && EntityClient->GetTransformMode() == UE::Widget::WM_Scale
            ? EVisibility::HitTestInvisible : EVisibility::Collapsed; }) ];
    Placement->AddSlot().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(160).Visibility_Lambda([this]
        { return IsGridTool() ? EVisibility::Collapsed : EVisibility::Visible; })
        [ SNew(SNumericEntryBox<double>).AllowSpin(false)
            .Value_Lambda([this] { return TOptional<double>(EntityClient->GetPlacementHeight()); })
            .OnValueCommitted_Lambda([this](double Value, ETextCommit::Type Commit)
            {
                if (Commit != ETextCommit::OnCleared)
                {
                    EntityClient->SetPlacementHeight(Value);
                }
            })
            .ToolTipText(FText::FromString(TEXT("Placement plane offset for this view, in cm.")))
            .Label()[ SNew(STextBlock).Text_Lambda([this] { return FText::FromString(
                EntityClient->GetPlacementAxis() == 2 ? TEXT("Plane Z cm") : EntityClient->GetPlacementAxis() == 1 ? TEXT("Plane Y cm") : TEXT("Plane X cm")); }) ] ] ];
    TSharedRef<SVerticalBox> Room = SNew(SVerticalBox)
        .Visibility_Lambda([this] { return IsRoomRectangleTool() ? EVisibility::Visible : EVisibility::Collapsed; });
    Room->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[ MakeRoomBrushSlots() ];
    return SNew(SBorder).BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder")).Padding(8)
        [ SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[ Modes ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 6)[ SNew(SSeparator) ]
            + SVerticalBox::Slot().AutoHeight()[ BrushModes ]
            + SVerticalBox::Slot().AutoHeight()[ Tools ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)[ Placement ]
            + SVerticalBox::Slot().AutoHeight()
            [ SNew(SDungeonEntityGridPanel).ViewportClient(EntityClient)
                .Visibility_Lambda([this] { return IsGridTool() ? EVisibility::Visible : EVisibility::Collapsed; }) ]
            + SVerticalBox::Slot().AutoHeight()[ Room ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
            [ SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(FLinearColor(1, 0.5f, 0.15f))
                .Visibility_Lambda([this] { return (IsPaintTool() || IsRoomRectangleTool()) && !EntityClient->GetRoomMessage().IsEmpty()
                    ? EVisibility::Visible : EVisibility::Collapsed; })
                .Text_Lambda([this] { return EntityClient->GetRoomMessage(); }) ]
            + SVerticalBox::Slot().AutoHeight()
            [ SNew(SVerticalBox)
                .Visibility_Lambda([this] { return EntityClient->GetTool() == EDungeonEntityTool::Openings
                    ? EVisibility::Visible : EVisibility::Collapsed; })
                + SVerticalBox::Slot().AutoHeight()
                [ SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6, 4))
                    + SWrapBox::Slot()[ OpeningModes ]
                    + SWrapBox::Slot()[ SNew(SBox).WidthOverride(150)
                        .Visibility_Lambda([this] { return EntityClient->IsRemovingOpenings() ? EVisibility::Collapsed : EVisibility::Visible; })
                    [ SNew(SNumericEntryBox<int32>).MinValue(1).MaxValue(64)
                        .Value_Lambda([this] { return TOptional<int32>(EntityClient->GetOpeningWidth()); })
                        .OnValueCommitted_Lambda([this](int32 Value, ETextCommit::Type Commit)
                            { if (Commit != ETextCommit::OnCleared) { EntityClient->SetOpeningWidth(FMath::Clamp(Value, 1, 64)); } })
                        .Label()[ SNew(STextBlock).Text(FText::FromString(TEXT("Width (cells)"))) ] ] ]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [ SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] { return EntityClient->GetOpeningError(); })
                    .Visibility_Lambda([this] { return EntityClient->GetOpeningError().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; }) ] ]
            + SVerticalBox::Slot().AutoHeight()
            [ SNew(STextBlock).Margin(FMargin(0, 6, 0, 0)).AutoWrapText(true)
                .Text_Lambda([this] { return FText::Format(FText::FromString(TEXT("Brush: {0}")), EntityClient->GetBrushName()); })
                .ColorAndOpacity(FLinearColor(0.35f, 0.7f, 1.0f))
                .Visibility_Lambda([this] { return IsPaintTool() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; }) ] ];
}

TSharedRef<SWidget> SDungeonEntityViewport::MakeRoomBrushSlots()
{
    const TSharedRef<FAssetThumbnailPool> Pool = MakeShared<FAssetThumbnailPool>(128);
    TSharedRef<SWrapBox> Slots = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6, 4));
    for (const auto Slot : {EDungeonEntityElementSlot::Floor, EDungeonEntityElementSlot::Wall1m, EDungeonEntityElementSlot::Wall2m,
        EDungeonEntityElementSlot::Corner, EDungeonEntityElementSlot::InnerCorner})
    {
        const bool bFloor = Slot == EDungeonEntityElementSlot::Floor;
        const FText Label = FText::FromString(bFloor ? TEXT("Floors") : Slot == EDungeonEntityElementSlot::Wall1m ? TEXT("Wall 1m")
            : Slot == EDungeonEntityElementSlot::Wall2m ? TEXT("Wall 2m")
            : Slot == EDungeonEntityElementSlot::Corner ? TEXT("Outer Corner") : TEXT("Inner Corner"));
        Slots->AddSlot()
        [ SNew(SDungeonElementPicker, Presenter.ToSharedRef()).Label(Label).Pool(Pool)
            .Asset_Lambda([this, Slot] { return EntityClient->GetRoomElement(Slot); })
            .Slot(Slot)
            .MultiSelectRoomFloors(bFloor)
            .OnPicked_Lambda([this, Slot, bFloor](const FAssetData& Choice)
            {
                if (bFloor) { Presenter->ToggleRoomFloor(Choice, GetPreviewWorld()); }
                else { EntityClient->SetRoomElement(Slot, Choice); }
            }) ];
    }
    return Slots;
}

TSharedRef<SWidget> SDungeonEntityViewport::MakeViewMenu()
{
    return SNew(SBox).WidthOverride(290)
        [ SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(8)
            [ SNew(STextBlock).Text(FText::FromString(TEXT("Viewport Display"))).Font(FAppStyle::GetFontStyle("BoldFont")) ]
            + SVerticalBox::Slot().AutoHeight().Padding(8, 4)
            [ SNew(SButton).Text(FText::FromString(TEXT("Focus Selection / Cells")))
                .ToolTipText(FText::FromString(TEXT("Focus (F)")))
                .OnClicked_Lambda([this]
                    { FSlateApplication::Get().DismissAllMenus(); FocusSelection(); return FReply::Handled(); }) ] ];
}
