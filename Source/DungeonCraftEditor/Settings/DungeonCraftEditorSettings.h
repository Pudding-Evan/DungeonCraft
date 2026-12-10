#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/EngineTypes.h"
#include "UObject/SoftObjectPath.h"
#include "DungeonCraftEditorSettings.generated.h"

class UPCGGraphInterface;
class UTextureCube;
class UMaterialInterface;
class UDirectionalLightComponent;
class USkyLightComponent;

UCLASS(Config = DungeonCraft, DefaultConfig, meta = (DisplayName = "DungeonCraft"))
class DCE_API UDungeonCraftEditorSettings : public UDeveloperSettings
{
    GENERATED_BODY()

public:
    UDungeonCraftEditorSettings();
    UPROPERTY(Config, EditAnywhere, Category = "Data")
    TSoftObjectPtr<UPCGGraphInterface> DefaultVegetationGraph;

    UPROPERTY(Config, EditAnywhere, Category = "Samples")
    TArray<TSoftObjectPtr<UWorld>> ExampleMaps;

    void SetUpKeyLight(UDirectionalLightComponent& Light) const;
    void SetUpSkyLight(USkyLightComponent& Light) const;

    UPROPERTY(Config, EditAnywhere, Category = "Data", meta = (ContentDir, LongPackageName, DisplayName = "Element Folder"))
    FDirectoryPath ElementDirectory;

    UPROPERTY(Config, EditAnywhere, Category = "Data", meta = (ContentDir, LongPackageName, DisplayName = "Entity Folder"))
    FDirectoryPath EntityDirectory;

    UPROPERTY(Config, EditAnywhere, Category = "Data", meta = (ContentDir, LongPackageName, DisplayName = "Dungeon Folder"))
    FDirectoryPath DungeonDirectory;

    UPROPERTY(Config, EditAnywhere, Category = "Preview")
    TSoftObjectPtr<UTextureCube> PreviewSkyCubemap;

    UPROPERTY(Config, EditAnywhere, Category = "Preview")
    TSoftObjectPtr<UMaterialInterface> WallBasePreviewMaterial;

    // Relative paths start at the DungeonCraft plugin directory.
    UPROPERTY(Config, EditAnywhere, Category = "Toolbar", meta = (FilePathFilter = "png", ConfigRestartRequired = true))
    FFilePath ToolbarIcon;

    UPROPERTY(Config, EditAnywhere, Category = "Toolbar", meta = (FilePathFilter = "png", ConfigRestartRequired = true))
    FFilePath ElementLibraryIcon;

    UPROPERTY(Config, EditAnywhere, Category = "Toolbar", meta = (FilePathFilter = "png", ConfigRestartRequired = true))
    FFilePath ElementLibraryOpenIcon;

    UPROPERTY(Config, EditAnywhere, Category = "Lighting")
    FRotator KeyDirection{FRotator::ZeroRotator};

    UPROPERTY(Config, EditAnywhere, Category = "Lighting", meta = (ClampMin = "0"))
    float KeyIntensity{1.0f};

    UPROPERTY(Config, EditAnywhere, Category = "Lighting")
    FLinearColor KeyColor{FLinearColor::White};

    UPROPERTY(Config, EditAnywhere, Category = "Lighting", meta = (ClampMin = "0", Units = "deg"))
    float KeySourceAngle{0.5357f};

    UPROPERTY(Config, EditAnywhere, Category = "Lighting", meta = (ClampMin = "0"))
    float SkyIntensity{1.0f};

    UPROPERTY(Config, EditAnywhere, Category = "Lighting")
    FLinearColor SkyColor{FLinearColor::White};
};
