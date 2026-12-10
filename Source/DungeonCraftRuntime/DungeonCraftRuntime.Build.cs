using UnrealBuildTool;

public class DungeonCraftRuntime : ModuleRules
{
    public DungeonCraftRuntime(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicIncludePaths.Add(ModuleDirectory);
        PublicDefinitions.Add("DCR_API=DUNGEONCRAFTRUNTIME_API");
        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "GameplayTags",
            "EnhancedInput",
            "PCG"
        });
        PrivateDependencyModuleNames.AddRange(new[]
        {
            "Chaos", "GeometryCore", "GeometryFramework", "PhysicsCore", "RenderCore", "RHI"
        });
    }
}
