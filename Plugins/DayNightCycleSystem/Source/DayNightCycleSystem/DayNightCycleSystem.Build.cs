using UnrealBuildTool;

public class DayNightCycleSystem : ModuleRules
{
	public DayNightCycleSystem(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"UMG", // UDayNightWidget is a UUserWidget
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"InputCore",
				"Slate",
				"SlateCore",
				"DaySequence",
				"MovieScene",
				"LevelSequence",
			}
		);
	}
}
