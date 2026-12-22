using UnrealBuildTool;
using System.Collections.Generic;
public class Demo07_MultiplayerCombatEditorTarget : TargetRules
{
	public Demo07_MultiplayerCombatEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Demo07_MultiplayerCombat");
	}
}
