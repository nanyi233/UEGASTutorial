#include "GAS/Effects/Demo03Effects.h"
#include "Core/Demo03GameplayTags.h"
#include "GAS/Attributes/BuffDebuffAttributeSet.h"
#include "GameplayEffectComponents/AssetTagsGameplayEffectComponent.h"
#include "GameplayEffectComponents/ImmunityGameplayEffectComponent.h"
#include "GameplayEffectComponents/RemoveOtherGameplayEffectComponent.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

UGE_Demo03Damage::UGE_Demo03Damage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayModifierInfo Mod;
	Mod.Attribute = UBuffDebuffAttributeSet::GetIncomingDamageAttribute();
	Mod.ModifierOp = EGameplayModOp::Additive;
	FSetByCallerFloat SBC;
	SBC.DataTag = Demo03Tags::Data_Damage;
	Mod.ModifierMagnitude = FGameplayEffectModifierMagnitude(SBC);
	Modifiers.Add(Mod);
}

UGE_InfiniteAura_Vigor::UGE_InfiniteAura_Vigor()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;

	FGameplayModifierInfo Mod;
	Mod.Attribute = UBuffDebuffAttributeSet::GetMaxHealthAttribute();
	Mod.ModifierOp = EGameplayModOp::Additive;
	Mod.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(20.f));
	Modifiers.Add(Mod);

	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("VigorTargetTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer TagMods;
	TagMods.Added.AddTag(Demo03Tags::Status_Buff_Vigor);
	TargetTags->SetAndApplyTargetTagChanges(TagMods);
}

UGE_Debuff_Poison::UGE_Debuff_Poison()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(6.0f));
	Period = FScalableFloat(1.0f);
	bExecutePeriodicEffectOnApplication = false;

	// Note: In UE 5.8.4, UGameplayEffect::SetStackingType() lacks UE_API export in GameplayEffect.h,
	// so game modules assign StackingType directly inside deprecation warning guards.
	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	StackingType = EGameplayEffectStackingType::AggregateByTarget;
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
	StackLimitCount = 5;
	StackDurationRefreshPolicy = EGameplayEffectStackingDurationPolicy::RefreshOnSuccessfulApplication;
	StackPeriodResetPolicy = EGameplayEffectStackingPeriodPolicy::NeverReset;
	StackExpirationPolicy = EGameplayEffectStackingExpirationPolicy::RemoveSingleStackAndRefreshDuration;

	FGameplayModifierInfo TickDmg;
	TickDmg.Attribute = UBuffDebuffAttributeSet::GetIncomingDamageAttribute();
	TickDmg.ModifierOp = EGameplayModOp::Additive;
	TickDmg.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(6.f));
	Modifiers.Add(TickDmg);

	// Asset Tags (so Cleanse & Immunity can query Effect.Debuff)
	UAssetTagsGameplayEffectComponent* AssetTags = CreateDefaultSubobject<UAssetTagsGameplayEffectComponent>(TEXT("PoisonAssetTags"));
	GEComponents.Add(AssetTags);
	FInheritedTagContainer AssetChanges;
	AssetChanges.Added.AddTag(Demo03Tags::Effect_Debuff);
	AssetChanges.Added.AddTag(Demo03Tags::Effect_Debuff_Poison);
	AssetTags->SetAndApplyAssetTagChanges(AssetChanges);

	// Granted Target Tags
	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("PoisonTargetTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer TargetChanges;
	TargetChanges.Added.AddTag(Demo03Tags::Status_Debuff_Poison);
	TargetTags->SetAndApplyTargetTagChanges(TargetChanges);

	FGameplayEffectCue Cue;
	Cue.GameplayCueTags.AddTag(Demo03Tags::GameplayCue_Status_Poison);
	GameplayCues.Add(Cue);
}

UGE_Debuff_Slow::UGE_Debuff_Slow()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(5.0f));

	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	StackingType = EGameplayEffectStackingType::AggregateByTarget;
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
	StackLimitCount = 1;
	StackDurationRefreshPolicy = EGameplayEffectStackingDurationPolicy::RefreshOnSuccessfulApplication;

	FGameplayModifierInfo SlowMod;
	SlowMod.Attribute = UBuffDebuffAttributeSet::GetMoveSpeedAttribute();
	SlowMod.ModifierOp = EGameplayModOp::Additive;
	SlowMod.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(-180.f));
	Modifiers.Add(SlowMod);

	UAssetTagsGameplayEffectComponent* AssetTags = CreateDefaultSubobject<UAssetTagsGameplayEffectComponent>(TEXT("SlowAssetTags"));
	GEComponents.Add(AssetTags);
	FInheritedTagContainer AssetChanges;
	AssetChanges.Added.AddTag(Demo03Tags::Effect_Debuff);
	AssetChanges.Added.AddTag(Demo03Tags::Effect_Debuff_Slow);
	AssetTags->SetAndApplyAssetTagChanges(AssetChanges);

	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("SlowTargetTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer TargetChanges;
	TargetChanges.Added.AddTag(Demo03Tags::Status_Debuff_Slow);
	TargetTags->SetAndApplyTargetTagChanges(TargetChanges);
}

UGE_Buff_ShieldGrant::UGE_Buff_ShieldGrant()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayModifierInfo Mod;
	Mod.Attribute = UBuffDebuffAttributeSet::GetShieldAttribute();
	Mod.ModifierOp = EGameplayModOp::Additive;
	Mod.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(60.f));
	Modifiers.Add(Mod);
}

UGE_Buff_BattleFury::UGE_Buff_BattleFury()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(8.0f));

	FGameplayModifierInfo Mod;
	Mod.Attribute = UBuffDebuffAttributeSet::GetAttackPowerAttribute();
	Mod.ModifierOp = EGameplayModOp::Additive;
	Mod.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(15.f));
	Modifiers.Add(Mod);

	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("FuryTargetTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo03Tags::Status_Buff_Fury);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}

UGE_CleanseDebuffs::UGE_CleanseDebuffs()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	URemoveOtherGameplayEffectComponent* RemoveComp = CreateDefaultSubobject<URemoveOtherGameplayEffectComponent>(TEXT("CleanseRemoveComp"));
	GEComponents.Add(RemoveComp);

	FGameplayEffectQuery DebuffQuery = FGameplayEffectQuery::MakeQuery_MatchAnyEffectTags(FGameplayTagContainer(Demo03Tags::Effect_Debuff));
	RemoveComp->RemoveGameplayEffectQueries.Add(DebuffQuery);
}

UGE_DebuffImmunity::UGE_DebuffImmunity()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(4.0f));

	UImmunityGameplayEffectComponent* ImmunityComp = CreateDefaultSubobject<UImmunityGameplayEffectComponent>(TEXT("DebuffImmunityComp"));
	GEComponents.Add(ImmunityComp);

	FGameplayEffectQuery DebuffQuery = FGameplayEffectQuery::MakeQuery_MatchAnyEffectTags(FGameplayTagContainer(Demo03Tags::Effect_Debuff));
	ImmunityComp->ImmunityQueries.Add(DebuffQuery);

	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("ImmunityTargetTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo03Tags::Status_Buff_Immune);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}

UGE_Demo03DeadState::UGE_Demo03DeadState()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("DeadTargetTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer Changes;
	Changes.Added.AddTag(Demo03Tags::State_Dead);
	TargetTags->SetAndApplyTargetTagChanges(Changes);
}
