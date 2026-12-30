using UnrealBuildTool;

public class SoundReactions : ModuleRules
{
	public SoundReactions(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",  // USoundReactionsSettings (Project Settings > Game > Sound Reactions)
			"PhysicsCore",        // EPhysicalSurface (footstep surfaces)
			"GameplayCore"        // event bus
		});
	}
}
