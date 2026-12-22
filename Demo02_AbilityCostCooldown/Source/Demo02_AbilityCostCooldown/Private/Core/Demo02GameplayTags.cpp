#include "Core/Demo02GameplayTags.h"

namespace Demo02Tags
{
	UE_DEFINE_GAMEPLAY_TAG(Ability_Skill_LightSlash, "Ability.Skill.LightSlash");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Skill_HeavyCleave, "Ability.Skill.HeavyCleave");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Skill_Dash, "Ability.Skill.Dash");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Skill_Heal, "Ability.Skill.Heal");

	UE_DEFINE_GAMEPLAY_TAG(InputTag_Skill_LightSlash, "InputTag.Skill.LightSlash");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Skill_HeavyCleave, "InputTag.Skill.HeavyCleave");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Skill_Dash, "InputTag.Skill.Dash");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Skill_Heal, "InputTag.Skill.Heal");

	UE_DEFINE_GAMEPLAY_TAG(Cooldown_Skill_LightSlash, "Cooldown.Skill.LightSlash");
	UE_DEFINE_GAMEPLAY_TAG(Cooldown_Skill_HeavyCleave, "Cooldown.Skill.HeavyCleave");
	UE_DEFINE_GAMEPLAY_TAG(Cooldown_Skill_Dash, "Cooldown.Skill.Dash");
	UE_DEFINE_GAMEPLAY_TAG(Cooldown_Skill_Heal, "Cooldown.Skill.Heal");

	UE_DEFINE_GAMEPLAY_TAG(Data_Damage, "Data.Damage");
	UE_DEFINE_GAMEPLAY_TAG(Data_Heal, "Data.Heal");
	UE_DEFINE_GAMEPLAY_TAG(Data_ManaRestore, "Data.ManaRestore");
	UE_DEFINE_GAMEPLAY_TAG(Data_Init_MaxHealth, "Data.Init.MaxHealth");
	UE_DEFINE_GAMEPLAY_TAG(Data_Init_MaxMana, "Data.Init.MaxMana");
	UE_DEFINE_GAMEPLAY_TAG(Data_Init_MaxStamina, "Data.Init.MaxStamina");
	UE_DEFINE_GAMEPLAY_TAG(Data_Init_AttackPower, "Data.Init.AttackPower");

	UE_DEFINE_GAMEPLAY_TAG(State_Attacking, "State.Attacking");
	UE_DEFINE_GAMEPLAY_TAG(State_Dashing, "State.Dashing");
	UE_DEFINE_GAMEPLAY_TAG(State_Channeling, "State.Channeling");
	UE_DEFINE_GAMEPLAY_TAG(State_Dead, "State.Dead");

	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Combat_Hit, "GameplayCue.Combat.Hit");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Skill_Heal, "GameplayCue.Skill.Heal");
}
