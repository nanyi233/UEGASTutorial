using UnrealBuildTool;
using System.Collections.Generic;
public class Demo06_ElementalCombatEditorTarget : TargetRules
{
	public Demo06_ElementalCombatEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo06_ElementalCombat");
	}
}
