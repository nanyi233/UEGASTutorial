#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace Demo06Tags
{
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Element_Fireball);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Element_FrostNova);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Element_ChainLightning);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Element_Fire);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Element_Ice);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Element_Lightning);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Element_Burning);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Element_Frozen);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Element_Shocked);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Debuff_ResShred);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Reaction_Melt);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Reaction_Overload);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Reaction_Superconduct);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Element_Reaction);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_BaseDamage);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
}
