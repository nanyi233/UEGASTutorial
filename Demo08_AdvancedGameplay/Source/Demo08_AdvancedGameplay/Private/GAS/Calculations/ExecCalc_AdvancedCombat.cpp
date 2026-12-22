#include "GAS/Calculations/ExecCalc_AdvancedCombat.h"
#include "AbilitySystemComponent.h"
#include "Characters/AdvancedBossCharacter.h"
#include "Core/Demo08GameplayTags.h"
#include "Demo08_AdvancedGameplay.h"
#include "GAS/AdvancedEffectContext.h"
#include "GAS/Attributes/AdvancedAttributeSet.h"
#include "GAS/Effects/Demo08Effects.h"

struct FAdvCombatStatics
{
	DECLARE_ATTRIBUTE_CAPTUREDEF(AttackPower);
	DECLARE_ATTRIBUTE_CAPTUREDEF(Armor);
	FAdvCombatStatics()
	{
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAdvancedAttributeSet, AttackPower, Source, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAdvancedAttributeSet, Armor, Target, false);
	}
};

static const FAdvCombatStatics& AdvCombatStatics()
{
	static FAdvCombatStatics S;
	return S;
}

UExecCalc_AdvancedCombat::UExecCalc_AdvancedCombat()
{
	RelevantAttributesToCapture.Add(AdvCombatStatics().AttackPowerDef);
	RelevantAttributesToCapture.Add(AdvCombatStatics().ArmorDef);
}

void UExecCalc_AdvancedCombat::Execute_Implementation(
	const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	UAbilitySystemComponent* SourceASC = ExecutionParams.GetSourceAbilitySystemComponent();
	UAbilitySystemComponent* TargetASC = ExecutionParams.GetTargetAbilitySystemComponent();

	FAggregatorEvaluateParameters EvalParams;
	EvalParams.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	EvalParams.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	float ATK = 20.f, Armor = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(AdvCombatStatics().AttackPowerDef, EvalParams, ATK);
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(AdvCombatStatics().ArmorDef, EvalParams, Armor);

	const float BaseSpellDmg = Spec.GetSetByCallerMagnitude(Demo08Tags::Data_BaseDamage, false, ATK);
	float StaggerDmg = Spec.GetSetByCallerMagnitude(Demo08Tags::Data_StaggerDamage, false, 15.f);

	FAdvancedEffectContext* AdvCtx = nullptr;
	FGameplayEffectContext* RawCtx = const_cast<FGameplayEffectContext*>(Spec.GetEffectContext().Get());
	if (RawCtx && RawCtx->GetScriptStruct() == FAdvancedEffectContext::StaticStruct())
	{
		AdvCtx = static_cast<FAdvancedEffectContext*>(RawCtx);
	}

	const FGameplayTag ElemTag = AdvCtx ? AdvCtx->GetElementTag() : Demo08Tags::Damage_Element_Physical.GetTag();
	float ReactionMult = 1.f;
	FGameplayTag ReactionTag;
	FGameplayTag AuraToConsume;

	if (TargetASC && ElemTag.IsValid() && ElemTag != Demo08Tags::Damage_Element_Physical)
	{
		const bool bBurn = TargetASC->HasMatchingGameplayTag(Demo08Tags::Status_Element_Burning);
		const bool bFrz = TargetASC->HasMatchingGameplayTag(Demo08Tags::Status_Element_Frozen);
		const bool bShk = TargetASC->HasMatchingGameplayTag(Demo08Tags::Status_Element_Shocked);

		if (ElemTag == Demo08Tags::Damage_Element_Fire && bFrz)
		{
			ReactionTag = Demo08Tags::Reaction_Melt; ReactionMult = 2.0f; AuraToConsume = Demo08Tags::Status_Element_Frozen;
		}
		else if ((ElemTag == Demo08Tags::Damage_Element_Fire && bShk) || (ElemTag == Demo08Tags::Damage_Element_Lightning && bBurn))
		{
			ReactionTag = Demo08Tags::Reaction_Overload; ReactionMult = 1.75f;
			AuraToConsume = bShk ? Demo08Tags::Status_Element_Shocked : Demo08Tags::Status_Element_Burning;
		}
		else if ((ElemTag == Demo08Tags::Damage_Element_Ice && bShk) || (ElemTag == Demo08Tags::Damage_Element_Lightning && bFrz))
		{
			ReactionTag = Demo08Tags::Reaction_Superconduct; ReactionMult = 1.5f;
			AuraToConsume = bFrz ? Demo08Tags::Status_Element_Frozen : Demo08Tags::Status_Element_Shocked;
		}

		if (ReactionTag.IsValid())
		{
			if (AdvCtx) { AdvCtx->SetReactionTag(ReactionTag); }
			if (AuraToConsume.IsValid()) { TargetASC->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(AuraToConsume)); }
			StaggerDmg *= 1.5f;
		}
		else if (SourceASC)
		{
			TSubclassOf<UGameplayEffect> AuraGE = nullptr;
			if (ElemTag == Demo08Tags::Damage_Element_Fire) { AuraGE = UGE_AdvBurning::StaticClass(); }
			else if (ElemTag == Demo08Tags::Damage_Element_Ice) { AuraGE = UGE_AdvFrozen::StaticClass(); }
			else if (ElemTag == Demo08Tags::Damage_Element_Lightning) { AuraGE = UGE_AdvShocked::StaticClass(); }
			if (AuraGE)
			{
				FGameplayEffectContextHandle ACtx = SourceASC->MakeEffectContext();
				SourceASC->ApplyGameplayEffectSpecToTarget(*SourceASC->MakeOutgoingSpec(AuraGE, 1.f, ACtx).Data.Get(), TargetASC);
			}
		}
	}

	// Boss Weakness & Staggered Vulnerability multipliers
	float WeaknessMult = 1.f;
	if (TargetASC)
	{
		if (AAdvancedBossCharacter* Boss = Cast<AAdvancedBossCharacter>(TargetASC->GetAvatarActor()))
		{
			if (ElemTag.IsValid() && ElemTag == Boss->GetCurrentWeakElement())
			{
				WeaknessMult = 1.5f;
				StaggerDmg *= 2.0f;
				if (AdvCtx) { AdvCtx->SetHitWeakness(true); }
			}
		}
		if (TargetASC->HasMatchingGameplayTag(Demo08Tags::State_Boss_Staggered))
		{
			WeaknessMult *= 1.5f;
		}
	}

	const float ArmorMit = 100.f / (100.f + FMath::Max(Armor, 0.f));
	const float FinalDmg = FMath::Max(BaseSpellDmg * ReactionMult * WeaknessMult * ArmorMit, 1.f);

	OutExecutionOutput.AddOutputModifier(
		FGameplayModifierEvaluatedData(UAdvancedAttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::Additive, FinalDmg));

	if (StaggerDmg > 0.f && TargetASC && TargetASC->GetAvatarActor() && TargetASC->GetAvatarActor()->IsA<AAdvancedBossCharacter>())
	{
		OutExecutionOutput.AddOutputModifier(
			FGameplayModifierEvaluatedData(UAdvancedAttributeSet::GetIncomingStaggerAttribute(), EGameplayModOp::Additive, StaggerDmg));
	}
}
