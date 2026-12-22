using UnrealBuildTool;
public class Demo05_ComboCombat : ModuleRules
{
	public Demo05_ComboCombat(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"GameplayAbilities", "GameplayTags", "GameplayTasks", "UMG", "Slate", "SlateCore"
		});
	}
}
