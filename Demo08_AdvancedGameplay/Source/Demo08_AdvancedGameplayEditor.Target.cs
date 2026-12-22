using UnrealBuildTool;
using System.Collections.Generic;
public class Demo08_AdvancedGameplayEditorTarget : TargetRules
{
	public Demo08_AdvancedGameplayEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo08_AdvancedGameplay");
	}
}
