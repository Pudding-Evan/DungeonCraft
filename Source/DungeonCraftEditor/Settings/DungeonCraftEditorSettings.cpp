#include "Settings/DungeonCraftEditorSettings.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/TextureCube.h"

UDungeonCraftEditorSettings::UDungeonCraftEditorSettings()
{
    CategoryName = TEXT("Plugins");
    SectionName = TEXT("DungeonCraft");
    ElementDirectory.Path = TEXT("/DungeonCraft/Data/element");
    EntityDirectory.Path = TEXT("/DungeonCraft/Data/entity");
    DungeonDirectory.Path = TEXT("/DungeonCraft/Data/dungeon");
}

void UDungeonCraftEditorSettings::SetUpKeyLight(UDirectionalLightComponent& Light) const
{
    Light.SetMobility(EComponentMobility::Movable);
    Light.SetWorldRotation(KeyDirection);
    Light.SetIntensity(KeyIntensity);
    Light.SetLightColor(KeyColor);
    Light.SetLightSourceAngle(KeySourceAngle);
    Light.SetCastShadows(true);
    Light.SetForwardShadingPriority(1);
}

void UDungeonCraftEditorSettings::SetUpSkyLight(USkyLightComponent& Light) const
{
    UTextureCube* Cubemap = PreviewSkyCubemap.LoadSynchronous();
    if (!Cubemap) { return; }
    Light.SetMobility(EComponentMobility::Movable);
    Light.SourceType = SLS_SpecifiedCubemap;
    Light.bLowerHemisphereIsBlack = true;
    Light.SetCubemap(Cubemap);
    Light.SetLightColor(SkyColor);
    Light.SetIntensity(SkyIntensity);
    Light.SetCastShadows(true);
    Light.RecaptureSky();
}
