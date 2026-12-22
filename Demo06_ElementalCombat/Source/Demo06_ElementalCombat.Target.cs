using UnrealBuildTool;
using System.Collections.Generic;
public class Demo06_ElementalCombatTarget : TargetRules
{
	public Demo06_ElementalCombatTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo06_ElementalCombat");
	}
}
