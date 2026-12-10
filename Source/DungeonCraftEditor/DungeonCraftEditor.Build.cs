using UnrealBuildTool;

public class DungeonCraftEditor : ModuleRules
{
    public DungeonCraftEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateIncludePaths.Add(ModuleDirectory);
        PublicDefinitions.Add("DCE_API=DUNGEONCRAFTEDITOR_API");
        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "EditorSubsystem",
            "DeveloperSettings"
        });
        PrivateDependencyModuleNames.AddRange(new[]
        {
            "PCG",
            "Projects",
            "RenderCore",
            "RHI",
            "AssetDefinition",
            "AssetRegistry",
            "AssetTools",
            "ContentBrowser",
            "ContentBrowserData",
            "ToolWidgets",
            "PropertyEditor",
            "EditorFramework",
            "UnrealEd",
            "GameplayTags",
            "GameplayTagsEditor",
            "InputCore",
            "Slate",
            "SlateCore",
            "ToolMenus",
            "DungeonCraftRuntime"
        });
    }
}
