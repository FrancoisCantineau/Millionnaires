using UnrealBuildTool;

public class Intercom : ModuleRules
{
	public Intercom(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"GameplayCore",          // event bus, game texts
			"InteractionContracts",  // console buttons are interactable
			"SaveFramework"          // heard voices (ISaveable in a public header)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AssetRegistry"          // caller profiles are discovered, no list to fill
		});
	}
}
