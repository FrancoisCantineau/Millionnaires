using UnrealBuildTool;

public class CreatureNests : ModuleRules
{
	public CreatureNests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"GameplayCore",   // event bus, game clock, game texts
			"SaveFramework"   // ISaveable in a public header
		});
	}
}
