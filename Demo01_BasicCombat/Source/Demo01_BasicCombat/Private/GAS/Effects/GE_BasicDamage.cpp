#include "GAS/Effects/GE_BasicDamage.h"
#include "Core/BasicCombatGameplayTags.h"
#include "GAS/Attributes/BasicCombatAttributeSet.h"

UGE_BasicDamage::UGE_BasicDamage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayModifierInfo DamageMod;
	DamageMod.Attribute = UBasicCombatAttributeSet::GetIncomingDamageAttribute();
	DamageMod.ModifierOp = EGameplayModOp::Additive;

	FSetByCallerFloat SetByCaller;
	SetByCaller.DataTag = Demo01Tags::Data_Damage;
	DamageMod.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);

	Modifiers.Add(DamageMod);
}
