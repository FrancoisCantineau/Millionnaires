using UnrealBuildTool;

public class Onboarding : ModuleRules
{
	public Onboarding(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"UMG",                   // hint widget base class
			"EnhancedInput",         // input actions shown in hints (key names)
			"GameplayCore",          // event bus, input receiver contract, game texts
			"SaveFramework"          // lessons learned (ISaveable in a public header)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AssetRegistry",         // lessons are discovered, no list to fill
			"InputCore",             // key names in hints
			"Slate",
			"SlateCore"
		});
	}
}
