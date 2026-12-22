#include "GAS/Effects/Demo02Effects.h"
#include "Core/Demo02GameplayTags.h"
#include "GAS/Attributes/CostCooldownAttributeSet.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

namespace
{
	void AddSetByCallerMod(TArray<FGameplayModifierInfo>& Modifiers, const FGameplayAttribute& Attr, EGameplayModOp::Type Op, const FGameplayTag& DataTag)
	{
		FGameplayModifierInfo Info;
		Info.Attribute = Attr;
		Info.ModifierOp = Op;
		FSetByCallerFloat SBC;
		SBC.DataTag = DataTag;
		Info.ModifierMagnitude = FGameplayEffectModifierMagnitude(SBC);
		Modifiers.Add(Info);
	}

	void AddScalableMod(TArray<FGameplayModifierInfo>& Modifiers, const FGameplayAttribute& Attr, EGameplayModOp::Type Op, float Value)
	{
		FGameplayModifierInfo Info;
		Info.Attribute = Attr;
		Info.ModifierOp = Op;
		Info.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Value));
		Modifiers.Add(Info);
	}
}

UGE_Demo02InitAttributes::UGE_Demo02InitAttributes()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddSetByCallerMod(Modifiers, UCostCooldownAttributeSet::GetMaxHealthAttribute(), EGameplayModOp::Override, Demo02Tags::Data_Init_MaxHealth);
	AddSetByCallerMod(Modifiers, UCostCooldownAttributeSet::GetHealthAttribute(), EGameplayModOp::Override, Demo02Tags::Data_Init_MaxHealth);
	AddSetByCallerMod(Modifiers, UCostCooldownAttributeSet::GetMaxManaAttribute(), EGameplayModOp::Override, Demo02Tags::Data_Init_MaxMana);
	AddSetByCallerMod(Modifiers, UCostCooldownAttributeSet::GetManaAttribute(), EGameplayModOp::Override, Demo02Tags::Data_Init_MaxMana);
	AddSetByCallerMod(Modifiers, UCostCooldownAttributeSet::GetMaxStaminaAttribute(), EGameplayModOp::Override, Demo02Tags::Data_Init_MaxStamina);
	AddSetByCallerMod(Modifiers, UCostCooldownAttributeSet::GetStaminaAttribute(), EGameplayModOp::Override, Demo02Tags::Data_Init_MaxStamina);
	AddSetByCallerMod(Modifiers, UCostCooldownAttributeSet::GetAttackPowerAttribute(), EGameplayModOp::Override, Demo02Tags::Data_Init_AttackPower);
}

UGE_Demo02Damage::UGE_Demo02Damage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddSetByCallerMod(Modifiers, UCostCooldownAttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::Additive, Demo02Tags::Data_Damage);
}

UGE_Demo02Heal::UGE_Demo02Heal()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddSetByCallerMod(Modifiers, UCostCooldownAttributeSet::GetHealthAttribute(), EGameplayModOp::Additive, Demo02Tags::Data_Heal);
}

UGE_Demo02ManaRestore::UGE_Demo02ManaRestore()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddSetByCallerMod(Modifiers, UCostCooldownAttributeSet::GetManaAttribute(), EGameplayModOp::Additive, Demo02Tags::Data_ManaRestore);
}

UGE_Demo02DeadState::UGE_Demo02DeadState()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("DeadTargetTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo02Tags::State_Dead);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}

UGE_Demo02PassiveRegen::UGE_Demo02PassiveRegen()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Period = FScalableFloat(0.5f);
	bExecutePeriodicEffectOnApplication = false;

	AddScalableMod(Modifiers, UCostCooldownAttributeSet::GetStaminaAttribute(), EGameplayModOp::Additive, 6.f);
	AddScalableMod(Modifiers, UCostCooldownAttributeSet::GetManaAttribute(), EGameplayModOp::Additive, 2.f);
}

UGE_Cost_HeavyCleave::UGE_Cost_HeavyCleave()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddScalableMod(Modifiers, UCostCooldownAttributeSet::GetManaAttribute(), EGameplayModOp::Additive, -30.f);
}

UGE_Cost_Dash::UGE_Cost_Dash()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddScalableMod(Modifiers, UCostCooldownAttributeSet::GetStaminaAttribute(), EGameplayModOp::Additive, -25.f);
}

UGE_Cost_Heal::UGE_Cost_Heal()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddScalableMod(Modifiers, UCostCooldownAttributeSet::GetManaAttribute(), EGameplayModOp::Additive, -25.f);
}

UGE_Cooldown_LightSlash::UGE_Cooldown_LightSlash()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(0.35f));
	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("CooldownLightSlashTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo02Tags::Cooldown_Skill_LightSlash);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}

UGE_Cooldown_HeavyCleave::UGE_Cooldown_HeavyCleave()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(4.0f));
	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("CooldownHeavyCleaveTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo02Tags::Cooldown_Skill_HeavyCleave);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}

UGE_Cooldown_Dash::UGE_Cooldown_Dash()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(2.5f));
	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("CooldownDashTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo02Tags::Cooldown_Skill_Dash);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}

UGE_Cooldown_Heal::UGE_Cooldown_Heal()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(6.0f));
	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("CooldownHealTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo02Tags::Cooldown_Skill_Heal);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}
