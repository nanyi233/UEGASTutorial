#include "GAS/Effects/Demo08Effects.h"
#include "Core/Demo08GameplayTags.h"
#include "GAS/Attributes/AdvancedAttributeSet.h"
#include "GAS/Calculations/ExecCalc_AdvancedCombat.h"
#include "GameplayEffectComponents/AssetTagsGameplayEffectComponent.h"
#include "GameplayEffectComponents/RemoveOtherGameplayEffectComponent.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

namespace
{
	void AddAdvMod(TArray<FGameplayModifierInfo>& Mods, const FGameplayAttribute& Attr, float Val)
	{
		FGameplayModifierInfo M; M.Attribute = Attr; M.ModifierOp = EGameplayModOp::Additive;
		M.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Val));
		Mods.Add(M);
	}
}

UGE_AdvCombatExec::UGE_AdvCombatExec()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayEffectExecutionDefinition Def;
	Def.CalculationClass = UExecCalc_AdvancedCombat::StaticClass();
	Executions.Add(Def);
}

UGE_AdvPassiveRegen::UGE_AdvPassiveRegen()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Period = FScalableFloat(0.5f);
	bExecutePeriodicEffectOnApplication = false;
	AddAdvMod(Modifiers, UAdvancedAttributeSet::GetManaAttribute(), 4.f);
	AddAdvMod(Modifiers, UAdvancedAttributeSet::GetStaminaAttribute(), 7.f);
}

UGE_AdvManaRestore::UGE_AdvManaRestore() { DurationPolicy = EGameplayEffectDurationType::Instant; AddAdvMod(Modifiers, UAdvancedAttributeSet::GetManaAttribute(), 12.f); }
UGE_AdvCostMana20::UGE_AdvCostMana20() { DurationPolicy = EGameplayEffectDurationType::Instant; AddAdvMod(Modifiers, UAdvancedAttributeSet::GetManaAttribute(), -20.f); }
UGE_AdvCostStamina25::UGE_AdvCostStamina25() { DurationPolicy = EGameplayEffectDurationType::Instant; AddAdvMod(Modifiers, UAdvancedAttributeSet::GetStaminaAttribute(), -25.f); }

UGE_AdvCD_Fire::UGE_AdvCD_Fire()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration; DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(2.5f));
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("CDFireTags")); GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo08Tags::Cooldown_Adv_FireBurst); TT->SetAndApplyTargetTagChanges(C);
}
UGE_AdvCD_Frost::UGE_AdvCD_Frost()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration; DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(3.0f));
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("CDFrostTags")); GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo08Tags::Cooldown_Adv_FrostWave); TT->SetAndApplyTargetTagChanges(C);
}
UGE_AdvCD_Storm::UGE_AdvCD_Storm()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration; DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(3.0f));
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("CDStormTags")); GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo08Tags::Cooldown_Adv_StormStrike); TT->SetAndApplyTargetTagChanges(C);
}
UGE_AdvCD_Dodge::UGE_AdvCD_Dodge()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration; DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(2.5f));
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("CDDodgeTags")); GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo08Tags::Cooldown_Adv_DodgeShield); TT->SetAndApplyTargetTagChanges(C);
}

UGE_AdvDodgeShield::UGE_AdvDodgeShield()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration; DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(0.45f));
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("InvulnTags")); GEComponents.Add(TT);
	FInheritedTagContainer C; C.Added.AddTag(Demo08Tags::State_Invulnerable); TT->SetAndApplyTargetTagChanges(C);
}

UGE_AdvCleanse::UGE_AdvCleanse()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddAdvMod(Modifiers, UAdvancedAttributeSet::GetShieldAttribute(), 40.f);
	URemoveOtherGameplayEffectComponent* Rem = CreateDefaultSubobject<URemoveOtherGameplayEffectComponent>(TEXT("CleanseRem")); GEComponents.Add(Rem);
	Rem->RemoveGameplayEffectQueries.Add(FGameplayEffectQuery::MakeQuery_MatchAnyEffectTags(FGameplayTagContainer(Demo08Tags::Effect_Debuff)));
}

UGE_AdvBurning::UGE_AdvBurning()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration; DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(6.0f));
	UAssetTagsGameplayEffectComponent* AT = CreateDefaultSubobject<UAssetTagsGameplayEffectComponent>(TEXT("BurnAT")); GEComponents.Add(AT);
	FInheritedTagContainer AC; AC.Added.AddTag(Demo08Tags::Effect_Debuff); AT->SetAndApplyAssetTagChanges(AC);
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("BurnTT")); GEComponents.Add(TT);
	FInheritedTagContainer TC; TC.Added.AddTag(Demo08Tags::Status_Element_Burning); TT->SetAndApplyTargetTagChanges(TC);
}

UGE_AdvFrozen::UGE_AdvFrozen()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration; DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(5.0f));
	UAssetTagsGameplayEffectComponent* AT = CreateDefaultSubobject<UAssetTagsGameplayEffectComponent>(TEXT("FrzAT")); GEComponents.Add(AT);
	FInheritedTagContainer AC; AC.Added.AddTag(Demo08Tags::Effect_Debuff); AT->SetAndApplyAssetTagChanges(AC);
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("FrzTT")); GEComponents.Add(TT);
	FInheritedTagContainer TC; TC.Added.AddTag(Demo08Tags::Status_Element_Frozen); TT->SetAndApplyTargetTagChanges(TC);
}

UGE_AdvShocked::UGE_AdvShocked()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration; DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(6.0f));
	UAssetTagsGameplayEffectComponent* AT = CreateDefaultSubobject<UAssetTagsGameplayEffectComponent>(TEXT("ShkAT")); GEComponents.Add(AT);
	FInheritedTagContainer AC; AC.Added.AddTag(Demo08Tags::Effect_Debuff); AT->SetAndApplyAssetTagChanges(AC);
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("ShkTT")); GEComponents.Add(TT);
	FInheritedTagContainer TC; TC.Added.AddTag(Demo08Tags::Status_Element_Shocked); TT->SetAndApplyTargetTagChanges(TC);
}

UGE_AdvDeadState::UGE_AdvDeadState()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("DeadTT")); GEComponents.Add(TT);
	FInheritedTagContainer TC; TC.Added.AddTag(Demo08Tags::State_Dead); TT->SetAndApplyTargetTagChanges(TC);
}

UGE_TavernFeastBuff::UGE_TavernFeastBuff()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	AddAdvMod(Modifiers, UAdvancedAttributeSet::GetMaxHealthAttribute(), 30.f);
	AddAdvMod(Modifiers, UAdvancedAttributeSet::GetAttackPowerAttribute(), 6.f);
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("TavernTT")); GEComponents.Add(TT);
	FInheritedTagContainer TC; TC.Added.AddTag(Demo08Tags::State_Buff_TavernFeast); TT->SetAndApplyTargetTagChanges(TC);
}

UGE_BlacksmithUpgrade::UGE_BlacksmithUpgrade()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	AddAdvMod(Modifiers, UAdvancedAttributeSet::GetAttackPowerAttribute(), 8.f);
	AddAdvMod(Modifiers, UAdvancedAttributeSet::GetArmorAttribute(), 6.f);
	UTargetTagsGameplayEffectComponent* TT = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("ForgeTT")); GEComponents.Add(TT);
	FInheritedTagContainer TC; TC.Added.AddTag(Demo08Tags::State_Buff_ForgeTempered); TT->SetAndApplyTargetTagChanges(TC);
}

UGE_HealthPotion::UGE_HealthPotion()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddAdvMod(Modifiers, UAdvancedAttributeSet::GetHealthAttribute(), 60.f);
}

UGE_ManaElixir::UGE_ManaElixir()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddAdvMod(Modifiers, UAdvancedAttributeSet::GetManaAttribute(), 50.f);
}
