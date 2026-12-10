using UnrealBuildTool;

public class DeckMap : ModuleRules
{
	public DeckMap(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Only engine modules + GameplayCore (IInputReceiverInterface, so a screen can forward
		// its input to the map). No feature plugin: zones, missions, Dispatch... come in through
		// bridge plugins that push markers and zone states into UDeckMapSubsystem.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"UMG",
			"Slate",
			"SlateCore",
			"InputCore",
			// InputReceiverInterface.h (public header of the screen widget) includes InputActionValue.h.
			"EnhancedInput",
			"GameplayCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Json"
		});
	}
}
