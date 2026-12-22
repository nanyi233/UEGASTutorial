#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace Demo03Tags
{
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Skill_PoisonStrike);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Skill_FrostSlow);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Skill_ArcaneShield);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Skill_CleanseWard);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Debuff);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Debuff_Poison);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Debuff_Slow);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Buff);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Debuff_Poison);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Debuff_Slow);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Buff_Shielded);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Buff_Fury);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Buff_Immune);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Buff_Vigor);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Damage);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Status_Poison);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Status_Slow);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Status_Shield);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Status_Cleanse);
}
