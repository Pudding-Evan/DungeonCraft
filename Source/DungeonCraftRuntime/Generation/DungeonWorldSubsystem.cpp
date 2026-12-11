#include "Generation/DungeonWorldSubsystem.h"

#include "Algo/MinElement.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicMeshActor.h"
#include "Element/DungeonElement.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityActor.h"
#include "Generation/DungeonGenerator.h"
#include "Generation/DungeonValley.h"
#include "Generation/DungeonWalkGrid.h"
#include "Generation/DungeonWorldSettings.h"
#include "Engine/Texture2D.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/GCObject.h"

static FIntPoint DungeonWorldChooseEntranceCell(const FDungeonLayoutInstance& Room)
{
    const FDungeonCellSet& WalkCells = Room.Data.Grid.WalkCells;
    const FIntRect Bounds = WalkCells.GetBounds();
    const FIntPoint CenterTwice = Bounds.Min + Bounds.Max - FIntPoint(1, 1);
    const FIntPoint& Cell = *Algo::MinElement(WalkCells.Positions, [CenterTwice](FIntPoint A, FIntPoint B)
    {
        const int64 DistanceA = FInt64Point(A * 2 - CenterTwice).SizeSquared();
        const int64 DistanceB = FInt64Point(B * 2 - CenterTwice).SizeSquared();
        if (DistanceA != DistanceB) { return DistanceA < DistanceB; }
        return A.X == B.X ? A.Y < B.Y : A.X < B.X;
    });
    return Room.GridTransform.TransformCell(Cell);
}

static void DungeonWorldDestroyActors(const TArray<TWeakObjectPtr<ADungeonEntityActor>>& Actors)
{
    for (const TWeakObjectPtr<ADungeonEntityActor>& Actor : Actors)
    {
        if (ADungeonEntityActor* Instance = Actor.Get()) { Instance->Destroy(); }
    }
}

static UTexture2D* DungeonWorldCreateFogMask(const FDungeonValley& Valley, int32 CellSize, FLinearColor& WorldToMask)
{
    constexpr int32 Padding = 2;
    constexpr int32 MaxMaskSide = 2048;
    const FIntPoint FirstCell(FMath::RoundToInt(Valley.DungeonBounds.Min.X / CellSize),
        FMath::RoundToInt(Valley.DungeonBounds.Min.Y / CellSize));
    const FVector2D Extent = Valley.DungeonBounds.GetSize() / CellSize;
    const FIntPoint Cells(FMath::RoundToInt(Extent.X), FMath::RoundToInt(Extent.Y));
    const int32 CellsPerPixel = FMath::DivideAndRoundUp(FMath::Max(Cells.X, Cells.Y), MaxMaskSide - 2 * Padding);
    const FIntPoint Size(FMath::DivideAndRoundUp(Cells.X, CellsPerPixel) + 2 * Padding,
        FMath::DivideAndRoundUp(Cells.Y, CellsPerPixel) + 2 * Padding);
    TArray<uint8> Pixels;
    Pixels.Init(0, Size.X * Size.Y);
    for (FIntPoint Cell : Valley.OccupiedCells)
    {
        const FIntPoint Local = Cell - FirstCell;
        const FIntPoint Pixel = Local / CellsPerPixel + FIntPoint(Padding, Padding);
        // Leave a margin outside the room so fog interpolation does not spill across its wall.
        for (int32 Y = Pixel.Y - 1; Y <= Pixel.Y + 1; ++Y)
        {
            for (int32 X = Pixel.X - 1; X <= Pixel.X + 1; ++X)
            {
                Pixels[Y * Size.X + X] = 255;
            }
        }
    }
    UTexture2D* Mask = UTexture2D::CreateTransient(Size.X, Size.Y, PF_G8, NAME_None,
        TConstArrayView64<uint8>(Pixels.GetData(), Pixels.Num()));
    if (!Mask) { return nullptr; }
    Mask->SRGB = false;
    Mask->NeverStream = true;
    Mask->Filter = TF_Nearest;
    Mask->AddressX = TA_Clamp;
    Mask->AddressY = TA_Clamp;
    Mask->UpdateResource();

    const double PixelSize = static_cast<double>(CellSize) * CellsPerPixel;
    const FVector2D Origin = Valley.DungeonBounds.Min - FVector2D(Padding * PixelSize);
    WorldToMask = FLinearColor(Origin.X, Origin.Y, 1.0 / (Size.X * PixelSize), 1.0 / (Size.Y * PixelSize));
    return Mask;
}

static void DungeonWorldSetFogParameters(UMaterialInstanceDynamic& Material, const FDungeonCavernSettings& Settings)
{
    // Match the previous height fog density scale. The material takes extinction per meter.
    Material.SetScalarParameterValue(TEXT("Density"), Settings.FloorFogDensity * 0.05f);
    Material.SetScalarParameterValue(TEXT("DoublingDepth"), Settings.FogDensityDoublingDepth * 100.f);
    Material.SetVectorParameterValue(TEXT("FogTint"), Settings.FogColor);
    Material.SetScalarParameterValue(TEXT("Fill"), Settings.FogFill);
}

bool UDungeonWorldSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
    return Super::DoesSupportWorldType(WorldType) || WorldType == EWorldType::EditorPreview;
}

bool UDungeonWorldSubsystem::GenerateDungeon(const UDungeonDefinition& Definition, int32 Seed, FText& Error)
{
    TSharedRef<FDungeonLayout> Pending = MakeShared<FDungeonLayout>();
    if (!FDungeonGenerator::Generate(Definition, Seed, *Pending, Error)) { return false; }

    const FDungeonLayoutInstance& Start = Pending->Instances[0];
    TSharedRef<FDungeonWalkGrid> Grid = MakeShared<FDungeonWalkGrid>();
    Grid->CellSize = Start.Data.CellSize;
    // The solver only joins walk cells from different instances at connected openings.
    for (const FDungeonLayoutInstance& Instance : Pending->Instances)
    {
        for (const FIntPoint Cell : Instance.Data.Grid.WalkCells.Positions)
        {
            Grid->Cells.Add(Instance.GridTransform.TransformCell(Cell));
        }
    }

    ClearDungeon();
    WorldSettings = Definition.WorldSettings;
    CavernSettings = Definition.CavernSettings;
    OuterWallOffset = Definition.OuterWallOffset * 100.0;
    Entrance.Emplace(Start.GetTransform().GetRotation(), Grid->GetCellCenter(DungeonWorldChooseEntranceCell(Start)));
    WalkGrid = MoveTemp(Grid);
    Layout = MoveTemp(Pending);
    return true;
}

bool UDungeonWorldSubsystem::SpawnDungeonActors(FText& Error)
{
    UWorld& World = *GetWorld();
    TArray<TWeakObjectPtr<ADungeonEntityActor>> Pending;
    Pending.Reserve(Layout->Instances.Num());
    FActorSpawnParameters Parameters;
    Parameters.ObjectFlags = RF_Transient;
    Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    for (const FDungeonLayoutInstance& Instance : Layout->Instances)
    {
        ADungeonEntityActor* Actor = World.SpawnActor<ADungeonEntityActor>(ADungeonEntityActor::StaticClass(),
            Instance.GetTransform(), Parameters);
        if (!Actor)
        {
            Error = FText::Format(FText::FromString(TEXT("Could not spawn an actor for '{0}'.")),
                FText::FromString(GetPathNameSafe(Instance.Entity.Get())));
            DungeonWorldDestroyActors(Pending);
            return false;
        }
        Pending.Add(Actor);
        if (!Actor->BuildInstance(Instance.Entity.Get(), Instance.Data, Error))
        {
            DungeonWorldDestroyActors(Pending);
            return false;
        }
    }
    if (World.GetNetMode() != NM_DedicatedServer && !CavernActor.IsValid() && !SpawnCavern(Parameters, Error))
    {
        DungeonWorldDestroyActors(Pending);
        return false;
    }
    DungeonWorldDestroyActors(DungeonActors);
    DungeonActors = MoveTemp(Pending);
    OnDungeonActorsSpawned.Broadcast();
    return true;
}

bool UDungeonWorldSubsystem::SpawnCavern(const FActorSpawnParameters& Parameters, FText& Error)
{
    FDungeonValley Valley;
    Valley.Build(*Layout, OuterWallOffset, CavernSettings.WallHeight * 100.0, CavernSettings.WallDepth * 100.0);

    UWorld& World = *GetWorld();
    auto* Cavern = World.SpawnActor<ADynamicMeshActor>(ADynamicMeshActor::StaticClass(), FTransform::Identity, Parameters);
    if (!Cavern)
    {
        Error = FText::FromString(TEXT("Could not spawn the dungeon cavern."));
        return false;
    }
    UDynamicMeshComponent* Surface = Cavern->GetDynamicMeshComponent();
    Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Surface->SetCanEverAffectNavigation(false);
    Surface->SetDeferredCollisionUpdatesEnabled(true, false);
    const auto& RockMaterial = WorldSettings && !WorldSettings->CavernMaterial.IsNull() ? WorldSettings->CavernMaterial : CavernMaterial;
    if (UMaterialInterface* Material = RockMaterial.LoadSynchronous())
    {
        Surface->SetMaterial(0, Material);
    }
    else { UE_LOG(LogTemp, Warning, TEXT("Could not load dungeon cavern material '%s'."), *RockMaterial.ToString()); }
    Surface->SetMesh(MoveTemp(Valley.Mesh));

    UMaterialInstanceDynamic* Stone = nullptr;
    const auto& WallMaterial = WorldSettings && !WorldSettings->OuterWallMaterial.IsNull() ? WorldSettings->OuterWallMaterial : OuterWallMaterial;
    if (UMaterialInterface* Material = WallMaterial.LoadSynchronous())
    {
        Stone = UMaterialInstanceDynamic::Create(Material, Cavern);
        Stone->SetVectorParameterValue(TEXT("TileSize"), FLinearColor(540.0f, 600.0f, 0.0f, 1.0f));
        Stone->SetVectorParameterValue(TEXT("Tint"), FLinearColor(0.72f, 0.86f, 1.0f, 1.0f));
        Stone->SetScalarParameterValue(TEXT("BumpStrength"), 0.22f);
    }
    else { UE_LOG(LogTemp, Warning, TEXT("Could not load dungeon outer wall material '%s'."), *WallMaterial.ToString()); }

    const auto AddWallPart = [&](UE::Geometry::FDynamicMesh3&& Mesh, bool bCastShadow)
    {
        auto* Part = NewObject<UDynamicMeshComponent>(Cavern, NAME_None, RF_Transient);
        Part->SetupAttachment(Surface);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetDeferredCollisionUpdatesEnabled(true, false);
        Part->SetCastShadow(bCastShadow);
        Part->SetMaterial(0, Stone);
        Part->SetMesh(MoveTemp(Mesh));
        Cavern->AddInstanceComponent(Part);
        Part->RegisterComponent();
    };
    // The tall wall spans otherwise cast long shadows across adjacent faces.
    AddWallPart(MoveTemp(Valley.Wall), false);
    if (Valley.Buttresses.TriangleCount() != 0) { AddWallPart(MoveTemp(Valley.Buttresses), true); }

    if (!SpawnCavernFog(*Cavern, Valley, Error))
    {
        Cavern->Destroy();
        return false;
    }
    CavernActor = Cavern;
    return true;
}

bool UDungeonWorldSubsystem::SpawnCavernFog(ADynamicMeshActor& Cavern, const FDungeonValley& Valley, FText& Error)
{
    const auto& VolumeMaterial = WorldSettings && !WorldSettings->ExteriorFogMaterial.IsNull()
        ? WorldSettings->ExteriorFogMaterial : ExteriorFogMaterial;
    const auto& VolumeMesh = WorldSettings && !WorldSettings->FogVolumeMesh.IsNull() ? WorldSettings->FogVolumeMesh : FogVolumeMesh;
    UMaterialInterface* Material = VolumeMaterial.LoadSynchronous();
    UStaticMesh* Mesh = VolumeMesh.LoadSynchronous();
    if (!Material || Material->GetMaterial()->MaterialDomain != MD_Volume || !Mesh || Mesh->GetBounds().BoxExtent.GetMin() <= 0.0)
    {
        Error = FText::FromString(TEXT("Cavern fog needs a volume material and a fog mesh with three-dimensional bounds."));
        return false;
    }
    FLinearColor WorldToMask;
    UTexture2D* Mask = DungeonWorldCreateFogMask(Valley, WalkGrid->GetCellSize(), WorldToMask);
    if (!Mask)
    {
        Error = FText::FromString(TEXT("Could not create the cavern fog footprint texture."));
        return false;
    }

    // Extend past the wall and pillar ends so their bases can disappear into the fog.
    const FBox2D FogBounds = Valley.DungeonBounds.ExpandBy(OuterWallOffset + 220.0);
    const double Bottom = -FMath::Max(6000.0, CavernSettings.WallDepth * 100.0 + 2000.0);
    const double Top = FMath::Max(600.0, CavernSettings.WallHeight * 100.0);
    const FVector Center(FogBounds.GetCenter(), (Top + Bottom) * 0.5);
    const FVector Extent(FogBounds.GetExtent(), (Top - Bottom) * 0.5);
    const FVector Scale = Extent / Mesh->GetBounds().BoxExtent;
    auto* Volume = NewObject<UStaticMeshComponent>(&Cavern, NAME_None, RF_Transient);
    Volume->SetMobility(EComponentMobility::Movable);
    Volume->SetupAttachment(Cavern.GetRootComponent());
    Volume->SetRelativeTransform(FTransform(FQuat::Identity, Center - Mesh->GetBounds().Origin * Scale, Scale));
    Volume->SetStaticMesh(Mesh);
    Volume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Volume->SetCanEverAffectNavigation(false);
    Volume->SetCastShadow(false);
    Volume->SetVisibleInRayTracing(false);
    FogMaterial = UMaterialInstanceDynamic::Create(Material, Volume);
    FogMaterial->SetTextureParameterValue(TEXT("DungeonFootprint"), Mask);
    FogMaterial->SetVectorParameterValue(TEXT("WorldToMask"), WorldToMask);
    DungeonWorldSetFogParameters(*FogMaterial, CavernSettings);
    Volume->SetMaterial(0, FogMaterial);
    Cavern.AddInstanceComponent(Volume);
    Volume->RegisterComponent();

    // Unreal takes the first registered height fog. Suspend level fog for this generated layout.
    for (AExponentialHeightFog* Actor : TActorRange<AExponentialHeightFog>(GetWorld()))
    {
        if (UExponentialHeightFogComponent* Fog = Actor->GetComponent(); Fog && Fog->GetVisibleFlag())
        {
            Fog->SetVisibility(false);
            SuspendedHeightFog.Add(Fog);
        }
    }
    auto* Fog = NewObject<UExponentialHeightFogComponent>(&Cavern, NAME_None, RF_Transient);
    Fog->SetupAttachment(Cavern.GetRootComponent());
    // Register the volumetric renderer. All visible fog comes from the masked volume.
    Fog->SetFogDensity(0.000001f);
    Fog->SetFogMaxOpacity(0.0001f);
    Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogExtinctionScale(0.f);
    Fog->SetVolumetricFogScatteringDistribution(0.1f);
    Fog->SetVolumetricFogDistance(FMath::Max(15000.0, Extent.Length() * 2.0));
    Cavern.AddInstanceComponent(Fog);
    Fog->RegisterComponent();
    return true;
}

bool UDungeonWorldSubsystem::UpdateCavernFog(const FDungeonCavernSettings& Settings, FText& Error)
{
    if (!Settings.ValidateFog(Error)) { return false; }
    if (FogMaterial) { DungeonWorldSetFogParameters(*FogMaterial, Settings); }
    return true;
}

bool UDungeonWorldSubsystem::MatchesCavernWall(const FDungeonCavernSettings& Settings) const
{
    return CavernSettings.WallHeight == Settings.WallHeight && CavernSettings.WallDepth == Settings.WallDepth;
}

void UDungeonWorldSubsystem::Deinitialize()
{
    ClearDungeon();
    Super::Deinitialize();
}

void UDungeonWorldSubsystem::ClearDungeon()
{
    OnDungeonClearing.Broadcast();
    WorldSettings = nullptr;
    CavernSettings = {};
    FogMaterial = nullptr;
    OuterWallOffset = 0.0;
    DungeonWorldDestroyActors(DungeonActors);
    DungeonActors.Reset();
    if (AActor* Cavern = CavernActor.Get()) { Cavern->Destroy(); }
    CavernActor.Reset();
    for (const TWeakObjectPtr<UExponentialHeightFogComponent>& Entry : SuspendedHeightFog)
    {
        if (UExponentialHeightFogComponent* Fog = Entry.Get()) { Fog->SetVisibility(true); }
    }
    SuspendedHeightFog.Reset();
    Entrance.Reset();
    WalkGrid.Reset();
    Layout.Reset();
}

void UDungeonWorldSubsystem::AddReferencedObjects(UObject* Object, FReferenceCollector& Collector)
{
    auto* Subsystem = static_cast<UDungeonWorldSubsystem*>(Object);
    if (Subsystem->Layout)
    {
        for (FDungeonLayoutInstance& Instance : Subsystem->Layout->Instances)
        {
            Collector.AddReferencedObject(Instance.Entity);
            for (FDungeonElementPlacement& Placement : Instance.Data.Decorations) { Collector.AddReferencedObject(Placement.Element); }
            for (FDungeonElementPlacement& Placement : Instance.Data.Placements) { Collector.AddReferencedObject(Placement.Element); }
        }
    }
    Super::AddReferencedObjects(Object, Collector);
}
