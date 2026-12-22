using UnrealBuildTool;
using System.Collections.Generic;
public class Demo04_RPGProgressionTarget : TargetRules
{
	public Demo04_RPGProgressionTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo04_RPGProgression");
	}
}
