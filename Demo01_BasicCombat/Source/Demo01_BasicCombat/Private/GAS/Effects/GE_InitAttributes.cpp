#include "GAS/Effects/GE_InitAttributes.h"
#include "Core/BasicCombatGameplayTags.h"
#include "GAS/Attributes/BasicCombatAttributeSet.h"

UGE_InitAttributes::UGE_InitAttributes()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	// 1. Override MaxHealth from Data.Init.MaxHealth
	{
		FGameplayModifierInfo MaxHealthMod;
		MaxHealthMod.Attribute = UBasicCombatAttributeSet::GetMaxHealthAttribute();
		MaxHealthMod.ModifierOp = EGameplayModOp::Override;
		FSetByCallerFloat SetByCaller;
		SetByCaller.DataTag = Demo01Tags::Data_Init_MaxHealth;
		MaxHealthMod.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
		Modifiers.Add(MaxHealthMod);
	}

	// 2. Override Health to match MaxHealth
	{
		FGameplayModifierInfo HealthMod;
		HealthMod.Attribute = UBasicCombatAttributeSet::GetHealthAttribute();
		HealthMod.ModifierOp = EGameplayModOp::Override;
		FSetByCallerFloat SetByCaller;
		SetByCaller.DataTag = Demo01Tags::Data_Init_MaxHealth;
		HealthMod.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
		Modifiers.Add(HealthMod);
	}

	// 3. Override AttackPower from Data.Init.AttackPower
	{
		FGameplayModifierInfo AttackMod;
		AttackMod.Attribute = UBasicCombatAttributeSet::GetAttackPowerAttribute();
		AttackMod.ModifierOp = EGameplayModOp::Override;
		FSetByCallerFloat SetByCaller;
		SetByCaller.DataTag = Demo01Tags::Data_Init_AttackPower;
		AttackMod.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
		Modifiers.Add(AttackMod);
	}
}
