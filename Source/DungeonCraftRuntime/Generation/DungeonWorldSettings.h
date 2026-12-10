#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DungeonWorldSettings.generated.h"

class UMaterialInterface;
class UStaticMesh;

UCLASS(BlueprintType)
class DCR_API UDungeonWorldSettings : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Cavern Assets")
    TSoftObjectPtr<UMaterialInterface> CavernMaterial;

    UPROPERTY(EditAnywhere, Category = "Cavern Assets")
    TSoftObjectPtr<UMaterialInterface> OuterWallMaterial;

    UPROPERTY(EditAnywhere, Category = "Cavern Assets")
    TSoftObjectPtr<UMaterialInterface> ExteriorFogMaterial;

    UPROPERTY(EditAnywhere, Category = "Cavern Assets")
    TSoftObjectPtr<UStaticMesh> FogVolumeMesh;
};
