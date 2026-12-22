using UnrealBuildTool;
public class Demo04_RPGProgression : ModuleRules
{
	public Demo04_RPGProgression(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"GameplayAbilities", "GameplayTags", "GameplayTasks", "UMG", "Slate", "SlateCore"
		});
	}
}
