using UnrealBuildTool;

public class ApexCreature : ModuleRules
{
	public ApexCreature(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"GameplayCore",          // event bus, game clock, game texts
			"SaveFramework",         // ISaveable in a public header
			"InteractionContracts"   // lure lamp
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"NavigationSystem"       // fallback place to appear
		});
	}
}
