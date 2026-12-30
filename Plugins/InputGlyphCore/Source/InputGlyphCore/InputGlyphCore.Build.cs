using UnrealBuildTool;

public class InputGlyphCore : ModuleRules
{
	public InputGlyphCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				// Public headers use input actions, keys and widgets.
				"InputCore",
				"EnhancedInput",
				"UMG",
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"GameplayCore", // which device the player holds
				"Slate",
				"SlateCore",
			}
		);
	}
}
