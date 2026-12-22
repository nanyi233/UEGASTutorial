using UnrealBuildTool;
using System.Collections.Generic;
public class Demo04_RPGProgressionEditorTarget : TargetRules
{
	public Demo04_RPGProgressionEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo04_RPGProgression");
	}
}
