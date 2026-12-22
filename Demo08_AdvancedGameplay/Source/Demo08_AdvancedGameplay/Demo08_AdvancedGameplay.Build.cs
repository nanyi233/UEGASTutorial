using UnrealBuildTool;
public class Demo08_AdvancedGameplay : ModuleRules
{
	public Demo08_AdvancedGameplay(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"GameplayAbilities", "GameplayTags", "GameplayTasks", "NetCore", "UMG", "Slate", "SlateCore"
		});
	}
}
