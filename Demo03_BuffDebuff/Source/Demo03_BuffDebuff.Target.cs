using UnrealBuildTool;
using System.Collections.Generic;

public class Demo03_BuffDebuffTarget : TargetRules
{
	public Demo03_BuffDebuffTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo03_BuffDebuff");
	}
}
