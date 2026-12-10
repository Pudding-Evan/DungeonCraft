#include "Views/Dungeons/SDungeonViewport.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Entity/DungeonEntityActor.h"
#include "PrimitiveDrawingUtils.h"
#include "Shared/Preview/DungeonPreviewScene.h"

class FDungeonLayoutViewportClient final : public FDungeonPreviewViewportClient
{
public:
    FDungeonLayoutViewportClient(const TSharedRef<FDungeonPreviewScene>& Scene, const TSharedRef<SEditorViewport>& WidgetOwner,
        const TDelegate<void(int32)>& SelectionChanged)
        : FDungeonPreviewViewportClient(Scene, WidgetOwner), OnInstanceSelected(SelectionChanged)
    {
        bDrawAxes = false;
        EngineShowFlags.SetFog(true);
        EngineShowFlags.SetVolumetricFog(true);
    }

    void ClearCallbacks() { OnInstanceSelected.Unbind(); }

    void SetActors(const TArray<TWeakObjectPtr<ADungeonEntityActor>>& Actors)
    {
        ActorOwners.Reset();
        Bounds = FBox(ForceInit);
        Selected = INDEX_NONE;
        PreviewError = FText::GetEmpty();
        GridCellSize = !Actors.IsEmpty() && Actors[0].IsValid() ? Actors[0]->GetInstanceData().CellSize : 100.0;
        InstanceBounds.SetNum(Actors.Num());
        for (int32 Index = 0; Index < Actors.Num(); ++Index)
        {
            ADungeonEntityActor* Actor = Actors[Index].Get();
            const FBox ActorBounds = Actor ? Actor->GetComponentsBoundingBox(true, true) : FBox(ForceInit);
            InstanceBounds[Index] = ActorBounds;
            if (!ActorBounds.IsValid)
            {
                PreviewError = FText::Format(FText::FromString(TEXT("Instance {0} has no component bounds.")), Index + 1);
                continue;
            }
            ActorOwners.Add(Actor, Index);
            Bounds += ActorBounds;
        }
        if (Bounds.IsValid)
        {
            const FBox& EntranceBounds = InstanceBounds[0];
            FBox InitialBounds = Bounds;
            if (EntranceBounds.IsValid)
            {
                // Include about one room of space around the entrance.
                InitialBounds = Bounds.Overlap(EntranceBounds.ExpandBy(EntranceBounds.GetSize().GetMax()));
            }
            if (!IsPerspective()) { SetViewportType(LVT_Perspective); }
            ToggleOrbitCamera(false);
            SetViewRotation(FRotator(-40, -135, 0));
            FocusViewportOnBox(InitialBounds, true);
        }
        Invalidate();
    }

    void SetSelection(int32 Index)
    {
        Selected = InstanceBounds.IsValidIndex(Index) ? Index : INDEX_NONE;
        Invalidate();
    }

    void FrameAll()
    {
        if (Bounds.IsValid) { FocusViewportOnBox(Bounds.ExpandBy(150), true); }
        Invalidate();
    }

    void FrameSelection()
    {
        if (InstanceBounds.IsValidIndex(Selected) && InstanceBounds[Selected].IsValid)
        {
            FocusViewportOnBox(InstanceBounds[Selected].ExpandBy(100), true);
            Invalidate();
        }
        else { FrameAll(); }
    }

    virtual void Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI) override
    {
        FDungeonPreviewViewportClient::Draw(View, PDI);
        if (!PDI->IsHitTesting() && InstanceBounds.IsValidIndex(Selected) && InstanceBounds[Selected].IsValid)
        {
            DrawWireBox(PDI, InstanceBounds[Selected].ExpandBy(5), FLinearColor(1, 0.68f, 0.2f), SDPG_Foreground, 1.5f);
        }
    }

    virtual void ProcessClick(FSceneView& View, HHitProxy* HitProxy, FKey Key, EInputEvent Event, uint32 HitX, uint32 HitY) override
    {
        if (Key != EKeys::LeftMouseButton || IsAltPressed()) { return; }
        int32 Index = INDEX_NONE;
        AActor* Actor = nullptr;
        if (HitProxy && HitProxy->IsA(HInstancedStaticMeshInstance::StaticGetType()))
        {
            const auto* Hit = static_cast<HInstancedStaticMeshInstance*>(HitProxy);
            if (UInstancedStaticMeshComponent* Component = Hit->Component.Get()) { Actor = Component->GetOwner(); }
        }
        else if (HitProxy && HitProxy->IsA(HActor::StaticGetType()))
        {
            Actor = static_cast<HActor*>(HitProxy)->Actor.Get();
        }
        for (int32 Depth = 0; Actor && Depth < 32; ++Depth)
        {
            if (const int32* Owner = ActorOwners.Find(Actor)) { Index = *Owner; break; }
            AActor* Parent = Actor->GetParentActor();
            Actor = Parent ? Parent : Actor->GetOwner();
        }
        SetSelection(Index);
        OnInstanceSelected.ExecuteIfBound(Index);
        if (Event == IE_DoubleClick) { FrameSelection(); }
    }

    FText GetError() const { return PreviewError; }

private:
    TMap<AActor*, int32> ActorOwners;
    TArray<FBox> InstanceBounds;
    FBox Bounds{ForceInit};
    FText PreviewError;
    TDelegate<void(int32)> OnInstanceSelected;
    int32 Selected{INDEX_NONE};
};

void SDungeonViewport::Construct(const FArguments& InArgs)
{
    OnInstanceSelected = InArgs._OnInstanceSelected;
    PreviewScene = InArgs._Scene.ToSharedRef();
    SEditorViewport::Construct(SEditorViewport::FArguments());
}

SDungeonViewport::~SDungeonViewport()
{
    DungeonClient->ClearCallbacks();
}

TSharedRef<FEditorViewportClient> SDungeonViewport::MakeEditorViewportClient()
{
    DungeonClient = MakeShared<FDungeonLayoutViewportClient>(PreviewScene.ToSharedRef(), SharedThis(this), OnInstanceSelected);
    return DungeonClient.ToSharedRef();
}

void SDungeonViewport::SetActors(const TArray<TWeakObjectPtr<ADungeonEntityActor>>& Actors) { DungeonClient->SetActors(Actors); }
void SDungeonViewport::SetSelection(int32 Index) { DungeonClient->SetSelection(Index); }
void SDungeonViewport::FrameAll() { DungeonClient->FrameAll(); }
void SDungeonViewport::FrameSelection() { DungeonClient->FrameSelection(); }
void SDungeonViewport::OnFocusViewportToSelection() { FrameSelection(); }
FText SDungeonViewport::GetPreviewError() const { return DungeonClient->GetError(); }
