using UnrealBuildTool;
using System.Collections.Generic;

public class Demo02_AbilityCostCooldownEditorTarget : TargetRules
{
	public Demo02_AbilityCostCooldownEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo02_AbilityCostCooldown");
	}
}
