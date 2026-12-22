using UnrealBuildTool;
using System.Collections.Generic;

public class Demo02_AbilityCostCooldownTarget : TargetRules
{
	public Demo02_AbilityCostCooldownTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo02_AbilityCostCooldown");
	}
}
