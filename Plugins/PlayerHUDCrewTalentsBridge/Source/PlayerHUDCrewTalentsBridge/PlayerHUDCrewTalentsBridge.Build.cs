using UnrealBuildTool;

public class PlayerHUDCrewTalentsBridge : ModuleRules
{
	public PlayerHUDCrewTalentsBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"PlayerHUD"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"CrewTalents",
			"GameplayCore"
		});
	}
}
