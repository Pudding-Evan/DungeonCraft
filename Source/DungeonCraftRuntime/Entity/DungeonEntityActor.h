#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Entity/DungeonEntityInstanceData.h"
#include "DungeonEntityActor.generated.h"

class UDungeonEntity;
class UDungeonElement;
class UPCGDefaultExecutionSource;
class UInstancedStaticMeshComponent;
struct FPCGDataCollection;
class USceneComponent;
struct FDungeonEntityBuildParameters;

UCLASS()
class DCR_API ADungeonEntityActor : public AActor
{
    GENERATED_BODY()

public:
    ADungeonEntityActor();

    void Build(UDungeonEntity* InEntity);
    void Build(UDungeonEntity* InEntity, const FDungeonEntityBuildParameters& Parameters);
    bool BuildInstance(UDungeonEntity* InEntity, const FDungeonEntityInstanceData& Data, FText& Error);
    void Clear();
    virtual void Destroyed() override;
    const UDungeonEntity* GetSourceEntity() const { return Entity; }
    void BuildVegetationPreview(UDungeonEntity& Source, const FDungeonEntityInstanceData& Data);
    int32 GetVegetationCount() const;

    const FDungeonEntityInstanceData& GetInstanceData() const { return InstanceData; }
    USceneComponent& GetPlacementComponent(int32 Index) const
    {
        return *GeneratedComponents[Index];
    }
    void ForEachWallDecoration(TFunctionRef<void(USceneComponent&)> Visit) const;

private:
    USceneComponent* CreateElementComponent(const UDungeonElement* Element, EObjectFlags Flags);
    void ClearInstance();
    void StartVegetation();
    void StopVegetation();
    void ApplyVegetation(const FPCGDataCollection& Output);

    UPROPERTY(Transient)
    TObjectPtr<UPCGDefaultExecutionSource> VegetationSource;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> VegetationComponents;

    UPROPERTY(VisibleInstanceOnly, Category = "Entity")
    TObjectPtr<UDungeonEntity> Entity{nullptr};

    UPROPERTY(VisibleInstanceOnly, Category = "Entity")
    FDungeonEntityInstanceData InstanceData;

    UPROPERTY()
    TArray<TObjectPtr<USceneComponent>> GeneratedComponents;

    bool bBuildingInstance{false};
};
