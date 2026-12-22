#include "GAS/Effects/Demo05Effects.h"
#include "Core/Demo05GameplayTags.h"
#include "GAS/Attributes/ComboAttributeSet.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

UGE_ComboDamage::UGE_ComboDamage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayModifierInfo Mod;
	Mod.Attribute = UComboAttributeSet::GetIncomingDamageAttribute();
	Mod.ModifierOp = EGameplayModOp::Additive;
	FSetByCallerFloat SBC;
	SBC.DataTag = Demo05Tags::Data_Damage;
	Mod.ModifierMagnitude = FGameplayEffectModifierMagnitude(SBC);
	Modifiers.Add(Mod);
}

UGE_ComboWindowState::UGE_ComboWindowState()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("ComboWindowTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo05Tags::State_ComboWindow);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}

UGE_InvulnerableState::UGE_InvulnerableState()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(0.35f));
	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("InvulnTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo05Tags::State_Invulnerable);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}

UGE_Demo05DeadState::UGE_Demo05DeadState()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("DeadTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo05Tags::State_Dead);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}
