using UnrealBuildTool;

public class ShipLife : ModuleRules
{
	public ShipLife(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"GameplayCore",          // event bus (FEventContext in public headers)
			"InteractionContracts",  // readable documents
			"SaveFramework"          // occurrences per run, documents read (ISaveable in a public header)
		});
	}
}
