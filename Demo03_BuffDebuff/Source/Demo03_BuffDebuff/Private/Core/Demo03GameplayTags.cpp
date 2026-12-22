#include "Core/Demo03GameplayTags.h"

namespace Demo03Tags
{
	UE_DEFINE_GAMEPLAY_TAG(Ability_Skill_PoisonStrike, "Ability.Skill.PoisonStrike");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Skill_FrostSlow, "Ability.Skill.FrostSlow");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Skill_ArcaneShield, "Ability.Skill.ArcaneShield");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Skill_CleanseWard, "Ability.Skill.CleanseWard");

	UE_DEFINE_GAMEPLAY_TAG(Effect_Debuff, "Effect.Debuff");
	UE_DEFINE_GAMEPLAY_TAG(Effect_Debuff_Poison, "Effect.Debuff.Poison");
	UE_DEFINE_GAMEPLAY_TAG(Effect_Debuff_Slow, "Effect.Debuff.Slow");
	UE_DEFINE_GAMEPLAY_TAG(Effect_Buff, "Effect.Buff");

	UE_DEFINE_GAMEPLAY_TAG(Status_Debuff_Poison, "Status.Debuff.Poison");
	UE_DEFINE_GAMEPLAY_TAG(Status_Debuff_Slow, "Status.Debuff.Slow");
	UE_DEFINE_GAMEPLAY_TAG(Status_Buff_Shielded, "Status.Buff.Shielded");
	UE_DEFINE_GAMEPLAY_TAG(Status_Buff_Fury, "Status.Buff.Fury");
	UE_DEFINE_GAMEPLAY_TAG(Status_Buff_Immune, "Status.Buff.Immune");
	UE_DEFINE_GAMEPLAY_TAG(Status_Buff_Vigor, "Status.Buff.Vigor");
	UE_DEFINE_GAMEPLAY_TAG(State_Dead, "State.Dead");

	UE_DEFINE_GAMEPLAY_TAG(Data_Damage, "Data.Damage");

	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Status_Poison, "GameplayCue.Status.Poison");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Status_Slow, "GameplayCue.Status.Slow");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Status_Shield, "GameplayCue.Status.Shield");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Status_Cleanse, "GameplayCue.Status.Cleanse");
}
