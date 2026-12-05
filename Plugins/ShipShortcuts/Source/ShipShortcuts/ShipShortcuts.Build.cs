using UnrealBuildTool;

public class ShipShortcuts : ModuleRules
{
	public ShipShortcuts(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"SaveFramework"
		});
	}
}
