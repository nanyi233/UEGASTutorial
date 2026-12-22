#include "GAS/Effects/Demo07Effects.h"
#include "Core/Demo07GameplayTags.h"
#include "GAS/Attributes/MPCombatAttributeSet.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

namespace
{
	void AddMPMod(TArray<FGameplayModifierInfo>& Mods, const FGameplayAttribute& Attr, float Val)
	{
		FGameplayModifierInfo M; M.Attribute = Attr; M.ModifierOp = EGameplayModOp::Additive;
		M.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Val));
		Mods.Add(M);
	}
}

UGE_MPDamage::UGE_MPDamage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayModifierInfo M; M.Attribute = UMPCombatAttributeSet::GetIncomingDamageAttribute(); M.ModifierOp = EGameplayModOp::Additive;
	FSetByCallerFloat SBC; SBC.DataTag = Demo07Tags::Data_Damage; M.ModifierMagnitude = FGameplayEffectModifierMagnitude(SBC);
	Modifiers.Add(M);
}

UGE_MPHeal::UGE_MPHeal()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddMPMod(Modifiers, UMPCombatAttributeSet::GetHealthAttribute(), 40.f);
}

UGE_MPCost_Bolt::UGE_MPCost_Bolt()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddMPMod(Modifiers, UMPCombatAttributeSet::GetManaAttribute(), -15.f);
}

UGE_MPCost_Dash::UGE_MPCost_Dash()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddMPMod(Modifiers, UMPCombatAttributeSet::GetStaminaAttribute(), -25.f);
}

UGE_MPCost_Heal::UGE_MPCost_Heal()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddMPMod(Modifiers, UMPCombatAttributeSet::GetManaAttribute(), -30.f);
}

UGE_MPCooldown_Dash::UGE_MPCooldown_Dash()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(2.0f));
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("DashCDTags"));
	GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo07Tags::Cooldown_MP_Dash);
	TT->SetAndApplyTargetTagChanges(C);
}

UGE_MPCooldown_Heal::UGE_MPCooldown_Heal()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(5.0f));
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("HealCDTags"));
	GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo07Tags::Cooldown_MP_Heal);
	TT->SetAndApplyTargetTagChanges(C);
}

UGE_MPPassiveRegen::UGE_MPPassiveRegen()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Period = FScalableFloat(0.5f);
	bExecutePeriodicEffectOnApplication = false;
	AddMPMod(Modifiers, UMPCombatAttributeSet::GetManaAttribute(), 4.f);
	AddMPMod(Modifiers, UMPCombatAttributeSet::GetStaminaAttribute(), 8.f);
}

UGE_MPDeadState::UGE_MPDeadState()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("DeadTags"));
	GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo07Tags::State_Dead);
	TT->SetAndApplyTargetTagChanges(C);
}
