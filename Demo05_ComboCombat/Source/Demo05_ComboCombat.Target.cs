using UnrealBuildTool;
using System.Collections.Generic;
public class Demo05_ComboCombatTarget : TargetRules
{
	public Demo05_ComboCombatTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo05_ComboCombat");
	}
}
