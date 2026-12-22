using UnrealBuildTool;
using System.Collections.Generic;
public class Demo08_AdvancedGameplayTarget : TargetRules
{
	public Demo08_AdvancedGameplayTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo08_AdvancedGameplay");
	}
}
