using UnrealBuildTool;

public class SaveFramework : ModuleRules
{
	public SaveFramework(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine" // FInstancedStruct (StructUtils/InstancedStruct.h) lives in CoreUObject since UE 5.5
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		// IMPORTANT: never add a dependency on a game module or another gameplay
		// plugin (Inventory, AI, EventSystem, etc.) here. If a future feature
		// needs one, that feature belongs in the game project, not in this plugin.
	}
}
