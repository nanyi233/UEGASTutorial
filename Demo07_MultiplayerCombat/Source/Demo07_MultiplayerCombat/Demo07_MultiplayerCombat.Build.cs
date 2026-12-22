using UnrealBuildTool;
public class Demo07_MultiplayerCombat : ModuleRules
{
	public Demo07_MultiplayerCombat(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"GameplayAbilities", "GameplayTags", "GameplayTasks", "NetCore", "UMG", "Slate", "SlateCore"
		});
	}
}
