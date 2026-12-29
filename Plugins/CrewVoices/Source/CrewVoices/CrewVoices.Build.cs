using UnrealBuildTool;

public class CrewVoices : ModuleRules
{
	public CrewVoices(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"GameplayCore",   // event bus, game clock
			"SaveFramework"   // what was already said (ISaveable in a public header)
		});
	}
}
