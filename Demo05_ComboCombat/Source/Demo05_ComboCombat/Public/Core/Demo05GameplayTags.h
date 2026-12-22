#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace Demo05Tags
{
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Combat);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Combat_Melee);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Combat_HeavyBranch);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Combat_Dodge);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Combat_HitReact);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combo_WindowOpen);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combo_WindowClose);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combo_Advance);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combat_HitReact);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Attacking);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_ComboWindow);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dodging);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Invulnerable);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_HitStun);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Damage);
}
