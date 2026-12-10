#include "Shared/Preview/DungeonPreviewScene.h"

#include "AssetEditorModeManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/World.h"
#include "SceneManagement.h"
#include "Settings/DungeonCraftEditorSettings.h"

FDungeonPreviewScene::FDungeonPreviewScene()
    : FPreviewScene(FPreviewScene::ConstructionValues().SetTransactional(false))
{
    const UDungeonCraftEditorSettings& Settings = *GetDefault<UDungeonCraftEditorSettings>();
    Settings.SetUpKeyLight(*DirectionalLight);
    Settings.SetUpSkyLight(*SkyLight);
}

FLinearColor FDungeonPreviewScene::GetBackgroundColor() const
{
    return FLinearColor(0.06f, 0.06f, 0.06f);
}

FDungeonPreviewViewportClient::FDungeonPreviewViewportClient(const TSharedRef<FDungeonPreviewScene>& Scene,
    const TSharedRef<SEditorViewport>& WidgetOwner)
    : FEditorViewportClient(nullptr, &Scene.Get(), WidgetOwner)
    , SceneOwner(Scene)
{
    static_cast<FAssetEditorModeManager*>(GetModeTools())->SetPreviewScene(&Scene.Get());
    SetViewMode(VMI_Lit);
    SetRealtime(true);
    OverrideNearClipPlane(1);
    ExposureSettings.bFixed = true;
    ExposureSettings.FixedEV100 = 0;
    EngineShowFlags.DisableAdvancedFeatures();
    EngineShowFlags.SetAmbientOcclusion(true);
    EngineShowFlags.SetTemporalAA(true);
    EngineShowFlags.SetMotionBlur(false);
    EngineShowFlags.SetGrid(false);
    EngineShowFlags.SetSelectionOutline(false);
    DrawHelper.bDrawGrid = false;
    DrawHelper.bDrawPivot = false;
    bSetListenerPosition = false;
}

FDungeonPreviewViewportClient::~FDungeonPreviewViewportClient()
{
    static_cast<FAssetEditorModeManager*>(GetModeTools())->SetPreviewScene(nullptr);
}

double FDungeonPreviewScene::GridSpacing(double CellSize, double UnitsPerPixel)
{
    // Keep lines separate when several dungeon cells fit in a few pixels.
    while (CellSize < 8.0 * UnitsPerPixel) { CellSize *= 5.0; }
    return CellSize;
}

FLinearColor FDungeonPreviewScene::GridLineColor(int64 Index)
{
    const float Gray = Index % 5 == 0 ? 0.22f : 0.11f;
    return FLinearColor(Gray, Gray, Gray);
}

void FDungeonPreviewViewportClient::Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI)
{
    FEditorViewportClient::Draw(View, PDI);
    if (PDI->IsHitTesting()) { return; }

    const bool bOrtho = IsOrtho();
    const int32 Pixels = FMath::Max(1, FMath::Max(View->UnscaledViewRect.Width(), View->UnscaledViewRect.Height()));
    const FVector Focus = bOrtho ? GetViewLocation() : GetLookAtLocation();
    const double Cell = GetCellSize();
    const double HalfSpan = bOrtho ? 0.5 * Pixels * GetOrthoUnitsPerPixel(Viewport)
        : FMath::Max(12.0 * Cell, 2.0 * FVector::Distance(GetViewLocation(), Focus));
    const double Step = FDungeonPreviewScene::GridSpacing(Cell, 2.0 * HalfSpan / Pixels);
    const int32 Count = FMath::CeilToInt(HalfSpan / Step) + 1;
    const FVector U = bOrtho ? View->GetViewRight() : FVector::ForwardVector;
    const FVector V = bOrtho ? View->GetViewUp() : FVector::RightVector;
    auto DrawLines = [&](const FVector& Along, const FVector& Across)
    {
        const FVector Center = Along * FMath::GridSnap(FVector::DotProduct(Focus, Along), Step);
        const FVector Length = Along * (Count * Step);
        const int64 Middle = FMath::RoundToInt64(FVector::DotProduct(Focus, Across) / Step);
        for (int64 Index = Middle - Count; Index <= Middle + Count; ++Index)
        {
            const FVector Point = Center + Across * (Index * Step);
            PDI->DrawLine(Point - Length, Point + Length, FDungeonPreviewScene::GridLineColor(Index), SDPG_World);
        }
    };
    DrawLines(U, V);
    DrawLines(V, U);
}

void FDungeonPreviewViewportClient::Tick(float DeltaSeconds)
{
    FEditorViewportClient::Tick(DeltaSeconds);
    if (IsRealtime() && !GIntraFrameDebuggingGameThread)
    {
        SceneOwner->GetWorld()->Tick(LEVELTICK_ViewportsOnly, DeltaSeconds);
    }
    SceneOwner->UpdateCaptureContents();
}
