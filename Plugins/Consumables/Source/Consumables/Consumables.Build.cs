using UnrealBuildTool;

public class Consumables : ModuleRules
{
    public Consumables(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                "GameplayTags",
                // Never add dependencies here please
            }
        );
    }
}