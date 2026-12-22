#include "GAS/Effects/Demo06Effects.h"
#include "Core/Demo06GameplayTags.h"
#include "GAS/Attributes/ElementalAttributeSet.h"
#include "GAS/Calculations/ExecCalc_ElementalDamage.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

UGE_ElementalDamageExec::UGE_ElementalDamageExec()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayEffectExecutionDefinition Def;
	Def.CalculationClass = UExecCalc_ElementalDamage::StaticClass();
	Executions.Add(Def);
}

UGE_Status_Burning::UGE_Status_Burning()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(6.0f));
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("BurnTags"));
	GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo06Tags::Status_Element_Burning);
	TT->SetAndApplyTargetTagChanges(C);
}

UGE_Status_Frozen::UGE_Status_Frozen()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(5.0f));

	FGameplayModifierInfo FreezeSpeed;
	FreezeSpeed.Attribute = UElementalAttributeSet::GetMoveSpeedAttribute();
	FreezeSpeed.ModifierOp = EGameplayModOp::Override;
	FreezeSpeed.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(80.f));
	Modifiers.Add(FreezeSpeed);

	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("FreezeTags"));
	GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo06Tags::Status_Element_Frozen);
	TT->SetAndApplyTargetTagChanges(C);
}

UGE_Status_Shocked::UGE_Status_Shocked()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(6.0f));
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("ShockTags"));
	GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo06Tags::Status_Element_Shocked);
	TT->SetAndApplyTargetTagChanges(C);
}

UGE_Debuff_ResShred::UGE_Debuff_ResShred()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(6.0f));

	FGameplayModifierInfo Mod;
	Mod.Attribute = UElementalAttributeSet::GetElementalResistanceAttribute();
	Mod.ModifierOp = EGameplayModOp::Additive;
	Mod.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(-0.30f));
	Modifiers.Add(Mod);

	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("ShredTags"));
	GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo06Tags::Status_Debuff_ResShred);
	TT->SetAndApplyTargetTagChanges(C);
}

UGE_Demo06DeadState::UGE_Demo06DeadState()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("DeadTags"));
	GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo06Tags::State_Dead);
	TT->SetAndApplyTargetTagChanges(C);
}
