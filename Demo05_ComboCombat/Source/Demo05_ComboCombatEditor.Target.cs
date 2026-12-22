using UnrealBuildTool;
using System.Collections.Generic;
public class Demo05_ComboCombatEditorTarget : TargetRules
{
	public Demo05_ComboCombatEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo05_ComboCombat");
	}
}
