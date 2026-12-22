#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace Demo01Tags
{
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Attack_Melee);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Damage);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Init_MaxHealth);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Init_AttackPower);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Attacking);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Combat_Hit);
}
