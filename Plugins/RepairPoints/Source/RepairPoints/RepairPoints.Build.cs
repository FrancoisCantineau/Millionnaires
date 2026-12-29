using UnrealBuildTool;

public class RepairPoints : ModuleRules
{
	public RepairPoints(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Reusable: only the base plugins (event bus, game texts, interaction contract).
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"GameplayCore",
			"InteractionContracts"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AIModule"
		});
	}
}
