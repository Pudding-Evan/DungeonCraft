#pragma once

#include "PCGDefaultExecutionSource.h"
#include "PCGSettings.h"
#include "DungeonVegetationSampler.generated.h"

class UInstancedStaticMeshComponent;

// Emits local grass and flower transforms for entity floors.
UCLASS(BlueprintType, ClassGroup = (Procedural))
class DCR_API UDungeonVegetationSamplerSettings : public UPCGSettings
{
    GENERATED_BODY()

public:
    static const FName MeshAttribute;
    static const FName BrushCenterAttribute;
    static UPCGDefaultExecutionSource* CreateSource(AActor& Owner, UPCGGraphInterface& Graph, int32 Seed,
        FPCGGenerationPostProcessCallback Callback);
    static void ApplyInstances(AActor& Owner, const FPCGDataCollection& Output,
        TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Components);
    virtual bool UseSeed() const override { return true; }
#if WITH_EDITOR
    virtual FName GetDefaultNodeName() const override { return TEXT("DungeonFloorVegetation"); }
    virtual FText GetDefaultNodeTitle() const override { return NSLOCTEXT("DungeonCraft","VegetationSampler","Sample Dungeon Floor Vegetation"); }
    virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::Sampler; }
#endif

protected:
    virtual TArray<FPCGPinProperties> InputPinProperties() const override { return {}; }
    virtual TArray<FPCGPinProperties> OutputPinProperties() const override { return DefaultPointOutputPinProperties(); }
    virtual FPCGElementPtr CreateElement() const override;
};
