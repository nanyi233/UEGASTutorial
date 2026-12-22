using UnrealBuildTool;
using System.Collections.Generic;

public class Demo01_BasicCombatEditorTarget : TargetRules
{
	public Demo01_BasicCombatEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo01_BasicCombat");
	}
}
