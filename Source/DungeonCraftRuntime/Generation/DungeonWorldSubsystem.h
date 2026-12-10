#pragma once

#include "Generation/DungeonLayout.h"
#include "Generation/DungeonDefinition.h"
#include "Misc/Optional.h"
#include "Subsystems/WorldSubsystem.h"
#include "DungeonWorldSubsystem.generated.h"

class ADynamicMeshActor;
class ADungeonEntityActor;
class FDungeonWalkGrid;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UExponentialHeightFogComponent;
struct FActorSpawnParameters;
struct FDungeonValley;

UCLASS(Config = DungeonCraft)
class DCR_API UDungeonWorldSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    bool GenerateDungeon(const UDungeonDefinition& Definition, int32 Seed, FText& Error);
    bool SpawnDungeonActors(FText& Error);
    void ClearDungeon();
    bool UpdateCavernFog(const FDungeonCavernSettings& Settings, FText& Error);
    bool MatchesCavernWall(const FDungeonCavernSettings& Settings) const;
    virtual void Deinitialize() override;
    FSimpleMulticastDelegate OnDungeonActorsSpawned;
    FSimpleMulticastDelegate OnDungeonClearing;

    TSharedPtr<const FDungeonLayout> GetLayout() const { return Layout; }
    TSharedPtr<const FDungeonWalkGrid> GetWalkGrid() const { return WalkGrid; }
    const TOptional<FTransform>& GetEntrance() const { return Entrance; }
    const TArray<TWeakObjectPtr<ADungeonEntityActor>>& GetDungeonActors() const { return DungeonActors; }

    static void AddReferencedObjects(UObject* Object, FReferenceCollector& Collector);

protected:
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
    bool SpawnCavern(const FActorSpawnParameters& Parameters, FText& Error);
    bool SpawnCavernFog(ADynamicMeshActor& Cavern, const FDungeonValley& Valley, FText& Error);

    // All dungeon definitions in this project share the background materials.
    UPROPERTY(Config)
    TSoftObjectPtr<UMaterialInterface> CavernMaterial;

    UPROPERTY(Config)
    TSoftObjectPtr<UMaterialInterface> OuterWallMaterial;

    UPROPERTY(Config)
    TSoftObjectPtr<UMaterialInterface> ExteriorFogMaterial;

    UPROPERTY(Config)
    TSoftObjectPtr<UStaticMesh> FogVolumeMesh;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> FogMaterial;

    UPROPERTY(Transient)
    TObjectPtr<UDungeonWorldSettings> WorldSettings;

    FDungeonCavernSettings CavernSettings;

    TSharedPtr<FDungeonLayout> Layout;
    TSharedPtr<const FDungeonWalkGrid> WalkGrid;
    TOptional<FTransform> Entrance;
    TArray<TWeakObjectPtr<ADungeonEntityActor>> DungeonActors;
    TWeakObjectPtr<ADynamicMeshActor> CavernActor;
    TArray<TWeakObjectPtr<UExponentialHeightFogComponent>> SuspendedHeightFog;
    double OuterWallOffset{0.0};
};
