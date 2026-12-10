using UnrealBuildTool;

public class AtmosphereShipWorldBridge : ModuleRules
{
	public AtmosphereShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"GameplayCore",   // event bus
			"Atmosphere",     // tension, scare command tags
			"ShipWorld"       // ALightBase, AMusicSpeaker
		});
	}
}
