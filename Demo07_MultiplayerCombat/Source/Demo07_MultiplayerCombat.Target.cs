using UnrealBuildTool;
using System.Collections.Generic;
public class Demo07_MultiplayerCombatTarget : TargetRules
{
	public Demo07_MultiplayerCombatTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo07_MultiplayerCombat");
	}
}
