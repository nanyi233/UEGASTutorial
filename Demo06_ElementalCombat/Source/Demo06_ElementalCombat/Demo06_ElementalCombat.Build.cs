using UnrealBuildTool;
public class Demo06_ElementalCombat : ModuleRules
{
	public Demo06_ElementalCombat(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"GameplayAbilities", "GameplayTags", "GameplayTasks", "UMG", "Slate", "SlateCore"
		});
	}
}
