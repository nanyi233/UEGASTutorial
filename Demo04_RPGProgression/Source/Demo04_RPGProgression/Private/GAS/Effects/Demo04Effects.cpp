#include "GAS/Effects/Demo04Effects.h"
#include "Core/Demo04GameplayTags.h"
#include "GAS/Attributes/RPGAttributeSet.h"
#include "GAS/Calculations/ExecCalc_RPGDamage.h"
#include "GAS/Calculations/MMC_LevelScaledMaxHealth.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

namespace
{
	void AddMod(TArray<FGameplayModifierInfo>& Mods, const FGameplayAttribute& Attr, EGameplayModOp::Type Op, float Val)
	{
		FGameplayModifierInfo Info;
		Info.Attribute = Attr;
		Info.ModifierOp = Op;
		Info.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Val));
		Mods.Add(Info);
	}
}

UGE_RPGDamageExec::UGE_RPGDamageExec()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayEffectExecutionDefinition ExecDef;
	ExecDef.CalculationClass = UExecCalc_RPGDamage::StaticClass();
	Executions.Add(ExecDef);
}

UGE_XPReward::UGE_XPReward()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayModifierInfo Mod;
	Mod.Attribute = URPGAttributeSet::GetIncomingXPAttribute();
	Mod.ModifierOp = EGameplayModOp::Additive;
	FSetByCallerFloat SBC;
	SBC.DataTag = Demo04Tags::Data_XP;
	Mod.ModifierMagnitude = FGameplayEffectModifierMagnitude(SBC);
	Modifiers.Add(Mod);
}

UGE_LevelUpGrowth::UGE_LevelUpGrowth()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddMod(Modifiers, URPGAttributeSet::GetLevelAttribute(), EGameplayModOp::Additive, 1.f);
	AddMod(Modifiers, URPGAttributeSet::GetStrengthAttribute(), EGameplayModOp::Additive, 4.f);
	AddMod(Modifiers, URPGAttributeSet::GetAgilityAttribute(), EGameplayModOp::Additive, 3.f);
	AddMod(Modifiers, URPGAttributeSet::GetAttackPowerAttribute(), EGameplayModOp::Additive, 8.f);
	AddMod(Modifiers, URPGAttributeSet::GetArmorAttribute(), EGameplayModOp::Additive, 6.f);
	AddMod(Modifiers, URPGAttributeSet::GetCritChanceAttribute(), EGameplayModOp::Additive, 0.04f);
}

UGE_RecalcMaxHealthMMC::UGE_RecalcMaxHealthMMC()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayModifierInfo Mod;
	Mod.Attribute = URPGAttributeSet::GetMaxHealthAttribute();
	Mod.ModifierOp = EGameplayModOp::Override;

	FCustomCalculationBasedFloat CustomCalc;
	CustomCalc.CalculationClassMagnitude = UMMC_LevelScaledMaxHealth::StaticClass();
	Mod.ModifierMagnitude = FGameplayEffectModifierMagnitude(CustomCalc);
	Modifiers.Add(Mod);
}

UGE_Buff_WarCry::UGE_Buff_WarCry()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(8.0f));

	AddMod(Modifiers, URPGAttributeSet::GetAttackPowerAttribute(), EGameplayModOp::Additive, 12.f);
	AddMod(Modifiers, URPGAttributeSet::GetCritChanceAttribute(), EGameplayModOp::Additive, 0.35f);

	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("WarCryTargetTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo04Tags::Status_Buff_WarCry);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}

UGE_Demo04DeadState::UGE_Demo04DeadState()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("DeadTargetTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo04Tags::State_Dead);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}
