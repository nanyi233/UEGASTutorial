using UnrealBuildTool;
using System.Collections.Generic;

public class Demo03_BuffDebuffEditorTarget : TargetRules
{
	public Demo03_BuffDebuffEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo03_BuffDebuff");
	}
}
