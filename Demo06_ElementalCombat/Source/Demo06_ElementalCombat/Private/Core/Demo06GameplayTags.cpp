#include "Core/Demo06GameplayTags.h"

namespace Demo06Tags
{
	UE_DEFINE_GAMEPLAY_TAG(Ability_Element_Fireball, "Ability.Element.Fireball");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Element_FrostNova, "Ability.Element.FrostNova");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Element_ChainLightning, "Ability.Element.ChainLightning");

	UE_DEFINE_GAMEPLAY_TAG(Damage_Element_Fire, "Damage.Element.Fire");
	UE_DEFINE_GAMEPLAY_TAG(Damage_Element_Ice, "Damage.Element.Ice");
	UE_DEFINE_GAMEPLAY_TAG(Damage_Element_Lightning, "Damage.Element.Lightning");

	UE_DEFINE_GAMEPLAY_TAG(Status_Element_Burning, "Status.Element.Burning");
	UE_DEFINE_GAMEPLAY_TAG(Status_Element_Frozen, "Status.Element.Frozen");
	UE_DEFINE_GAMEPLAY_TAG(Status_Element_Shocked, "Status.Element.Shocked");
	UE_DEFINE_GAMEPLAY_TAG(Status_Debuff_ResShred, "Status.Debuff.ResShred");

	UE_DEFINE_GAMEPLAY_TAG(Reaction_Melt, "Reaction.Melt");
	UE_DEFINE_GAMEPLAY_TAG(Reaction_Overload, "Reaction.Overload");
	UE_DEFINE_GAMEPLAY_TAG(Reaction_Superconduct, "Reaction.Superconduct");
	UE_DEFINE_GAMEPLAY_TAG(Event_Element_Reaction, "Event.Element.Reaction");

	UE_DEFINE_GAMEPLAY_TAG(Data_BaseDamage, "Data.BaseDamage");
	UE_DEFINE_GAMEPLAY_TAG(State_Dead, "State.Dead");
}
