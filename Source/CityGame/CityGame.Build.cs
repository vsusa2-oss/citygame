using UnrealBuildTool;

public class CityGame : ModuleRules
{
	public CityGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "DeveloperSettings" });
		PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore" });
	}
}
