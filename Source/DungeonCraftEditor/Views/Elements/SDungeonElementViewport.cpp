#include "Views/Elements/SDungeonElementViewport.h"

#include "Components/StaticMeshComponent.h"
#include "Element/DungeonElement.h"
#include "GameFramework/Actor.h"
#include "Settings/DungeonCraftEditorSettings.h"
#include "Shared/Preview/DungeonPreviewScene.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

void SDungeonElementViewport::Construct(const FArguments& InArgs)
{
    PreviewScene = MakeShared<FDungeonPreviewScene>();
    SEditorViewport::Construct(SEditorViewport::FArguments());
}

SDungeonElementViewport::~SDungeonElementViewport()
{
    Preview.Reset();
}

TSharedRef<FEditorViewportClient> SDungeonElementViewport::MakeEditorViewportClient()
{
    auto ElementViewportClient = MakeShared<FDungeonPreviewViewportClient>(PreviewScene.ToSharedRef(), SharedThis(this));
    ElementViewportClient->SetViewRotation(FRotator(-20, -135, 0));
    return ElementViewportClient;
}

void SDungeonElementViewport::PopulateViewportOverlays(TSharedRef<SOverlay> Overlay)
{
    Overlay->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(8.0f)
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("Focus")))
        .IsEnabled_Lambda([this] { return Preview.GetBounds().IsValid != 0; })
        .OnClicked_Lambda([this] { OnFocusViewportToSelection(); return FReply::Handled(); })
    ];
    Overlay->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(8.0f)
    [
        SNew(SButton)
        .Text_Lambda([this] { return FText::FromString(bPreviewWallBase ? TEXT("Preview Full Wall") : TEXT("Preview Wall Base")); })
        .Visibility_Lambda([this] { return CanPreviewWallBase() ? EVisibility::Visible : EVisibility::Collapsed; })
        .OnClicked_Lambda([this] { bPreviewWallBase = !bPreviewWallBase; RefreshPreview(); return FReply::Handled(); })
    ];
    Overlay->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
    [
        SNew(STextBlock)
        .Text_Lambda([this] { return PreviewError; })
        .Visibility_Lambda([this] { return PreviewError.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
    ];
}

void SDungeonElementViewport::OnFocusViewportToSelection()
{
    if (Preview.GetBounds().IsValid)
    {
        GetViewportClient()->FocusViewportOnBox(Preview.GetBounds(), true);
        Invalidate();
    }
}

void SDungeonElementViewport::SetElement(UDungeonElement* Element)
{
    if (SelectedElement.Get() != Element) { bPreviewWallBase = false; }
    SelectedElement = Element;
    bPreviewWallBase = bPreviewWallBase && CanPreviewWallBase();
    RefreshPreview();
}

bool SDungeonElementViewport::CanPreviewWallBase() const
{
    const auto* Element = Cast<UDungeonStaticMeshElement>(SelectedElement.Get());
    return Element && Element->RequiresWallBase() && !GetDefault<UDungeonCraftEditorSettings>()->WallBasePreviewMaterial.IsNull();
}

void SDungeonElementViewport::RefreshPreview()
{
    UDungeonElement* Element = SelectedElement.Get();
    const bool bChanged = Preview.Update(PreviewScene->GetWorld(), Element, FTransform::Identity);
    PreviewError = FText::GetEmpty();
    if (Preview.GetBounds().IsValid)
    {
        const auto* Wall = Cast<UDungeonStaticMeshElement>(Element);
        auto* Mesh = Cast<UStaticMeshComponent>(Preview.GetActor()->GetRootComponent());
        if (Wall && Mesh)
        {
            Mesh->EmptyOverrideMaterials();
            if (bPreviewWallBase)
            {
                TArray<int32> BodySlots;
                UMaterialInterface* Cutaway = GetDefault<UDungeonCraftEditorSettings>()->WallBasePreviewMaterial.LoadSynchronous();
                if (Cutaway && Wall->GetWallBodyMaterialIndices(*Mesh->GetStaticMesh(), BodySlots))
                {
                    for (int32 Slot : BodySlots) { Mesh->SetMaterial(Slot, Cutaway); }
                }
                else
                {
                    PreviewError = FText::FromString(TEXT("Set valid Wall Body Material Slots and a Wall Cutaway Material."));
                }
            }
        }
        if (bChanged)
        {
            OnFocusViewportToSelection();
        }
    }
    else if (Preview.GetActor())
    {
        PreviewError = FText::FromString(TEXT("This Actor has no mesh to preview."));
    }
    else if (Element)
    {
        PreviewError = FText::FromString(TEXT("The element resource is not set or could not be loaded."));
    }
    Invalidate();
}
