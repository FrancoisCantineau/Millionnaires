using UnrealBuildTool;

public class GameplayCore : ModuleRules
{
	public GameplayCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"EnhancedInput",
			"InputCore",
			"DeveloperSettings"
		});

		// The hearing sense, behind the one way to make a noise (Noise/GameplayNoiseSubsystem).
		PrivateDependencyModuleNames.AddRange(new string[] { "AIModule" });
	}
}
