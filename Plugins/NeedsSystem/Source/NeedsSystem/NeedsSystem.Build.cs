using UnrealBuildTool;

public class NeedsSystem : ModuleRules
{
	public NeedsSystem(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Base plugins only (GameplayCore: ship clock + event bus; SaveFramework: ISaveable).
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",
			"SaveFramework"
		});
	}
}
