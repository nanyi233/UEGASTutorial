#include "GAS/Calculations/ExecCalc_ElementalDamage.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Core/Demo06GameplayTags.h"
#include "Demo06_ElementalCombat.h"
#include "GAS/Attributes/ElementalAttributeSet.h"
#include "GAS/Effects/Demo06Effects.h"
#include "GAS/ElementalEffectContext.h"

struct FElementalDamageStatics
{
	DECLARE_ATTRIBUTE_CAPTUREDEF(ElementalResistance);
	FElementalDamageStatics()
	{
		DEFINE_ATTRIBUTE_CAPTUREDEF(UElementalAttributeSet, ElementalResistance, Target, false);
	}
};

static const FElementalDamageStatics& ElementalDamageStatics()
{
	static FElementalDamageStatics S;
	return S;
}

UExecCalc_ElementalDamage::UExecCalc_ElementalDamage()
{
	RelevantAttributesToCapture.Add(ElementalDamageStatics().ElementalResistanceDef);
}

void UExecCalc_ElementalDamage::Execute_Implementation(
	const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	UAbilitySystemComponent* SourceASC = ExecutionParams.GetSourceAbilitySystemComponent();
	UAbilitySystemComponent* TargetASC = ExecutionParams.GetTargetAbilitySystemComponent();

	FAggregatorEvaluateParameters EvalParams;
	EvalParams.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	EvalParams.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	float Resistance = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(ElementalDamageStatics().ElementalResistanceDef, EvalParams, Resistance);

	const float BaseDamage = FMath::Max(Spec.GetSetByCallerMagnitude(Demo06Tags::Data_BaseDamage, false, 20.f), 1.f);

	FElementalGameplayEffectContext* ElemCtx = nullptr;
	FGameplayEffectContext* RawCtx = const_cast<FGameplayEffectContext*>(Spec.GetEffectContext().Get());
	if (RawCtx && RawCtx->GetScriptStruct() == FElementalGameplayEffectContext::StaticStruct())
	{
		ElemCtx = static_cast<FElementalGameplayEffectContext*>(RawCtx);
	}

	const FGameplayTag IncomingElement = ElemCtx ? ElemCtx->GetElementTag() : FGameplayTag();
	FGameplayTag ReactionTag;
	float ReactionMultiplier = 1.f;
	FGameplayTag AuraToConsume;

	if (TargetASC && IncomingElement.IsValid())
	{
		const bool bBurning = TargetASC->HasMatchingGameplayTag(Demo06Tags::Status_Element_Burning);
		const bool bFrozen = TargetASC->HasMatchingGameplayTag(Demo06Tags::Status_Element_Frozen);
		const bool bShocked = TargetASC->HasMatchingGameplayTag(Demo06Tags::Status_Element_Shocked);

		if (IncomingElement == Demo06Tags::Damage_Element_Fire && bFrozen)
		{
			ReactionTag = Demo06Tags::Reaction_Melt;
			ReactionMultiplier = 2.0f;
			AuraToConsume = Demo06Tags::Status_Element_Frozen;
		}
		else if ((IncomingElement == Demo06Tags::Damage_Element_Fire && bShocked) ||
			(IncomingElement == Demo06Tags::Damage_Element_Lightning && bBurning))
		{
			ReactionTag = Demo06Tags::Reaction_Overload;
			ReactionMultiplier = 1.75f;
			AuraToConsume = bShocked ? Demo06Tags::Status_Element_Shocked : Demo06Tags::Status_Element_Burning;
		}
		else if ((IncomingElement == Demo06Tags::Damage_Element_Lightning && bFrozen) ||
			(IncomingElement == Demo06Tags::Damage_Element_Ice && bShocked))
		{
			ReactionTag = Demo06Tags::Reaction_Superconduct;
			ReactionMultiplier = 1.5f;
			AuraToConsume = bFrozen ? Demo06Tags::Status_Element_Frozen : Demo06Tags::Status_Element_Shocked;
		}
	}

	const float FinalDamage = FMath::Max(BaseDamage * ReactionMultiplier * (1.f - Resistance), 1.f);

	if (ReactionTag.IsValid() && TargetASC)
	{
		if (ElemCtx)
		{
			ElemCtx->SetReactionTag(ReactionTag);
			ElemCtx->SetTriggeredReaction(true);
		}

		// Consume the preexisting elemental aura (e.g., Melt thaws Frozen!)
		if (AuraToConsume.IsValid())
		{
			TargetASC->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(AuraToConsume));
		}

		// Superconduct applies Resistance Shred debuff (-30% Resistance for 6s)
		if (ReactionTag == Demo06Tags::Reaction_Superconduct && SourceASC)
		{
			FGameplayEffectContextHandle ShredCtx = SourceASC->MakeEffectContext();
			SourceASC->ApplyGameplayEffectSpecToTarget(*SourceASC->MakeOutgoingSpec(UGE_Debuff_ResShred::StaticClass(), 1.f, ShredCtx).Data.Get(), TargetASC);
		}

		// Fire GameplayEvent.Element.Reaction so abilities/UI/reactions can hook into it
		if (AActor* TargetAvatar = TargetASC->GetAvatarActor())
		{
			FGameplayEventData EventData;
			EventData.EventTag = Demo06Tags::Event_Element_Reaction;
			EventData.Instigator = SourceASC ? SourceASC->GetAvatarActor() : nullptr;
			EventData.Target = TargetAvatar;
			EventData.EventMagnitude = FinalDamage;
			EventData.InstigatorTags.AddTag(ReactionTag);
			UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(TargetAvatar, Demo06Tags::Event_Element_Reaction, EventData);
		}

		UE_LOG(LogDemo06GAS, Log, TEXT("[REACTION] %s triggered! Base=%.0f x%.2f (Res=%.2f) -> Final=%.1f"),
			*ReactionTag.ToString(), BaseDamage, ReactionMultiplier, Resistance, FinalDamage);
	}
	else if (TargetASC && SourceASC && IncomingElement.IsValid())
	{
		// No reaction -> apply the elemental aura status (Burning / Frozen / Shocked)
		TSubclassOf<UGameplayEffect> AuraGE = nullptr;
		if (IncomingElement == Demo06Tags::Damage_Element_Fire) { AuraGE = UGE_Status_Burning::StaticClass(); }
		else if (IncomingElement == Demo06Tags::Damage_Element_Ice) { AuraGE = UGE_Status_Frozen::StaticClass(); }
		else if (IncomingElement == Demo06Tags::Damage_Element_Lightning) { AuraGE = UGE_Status_Shocked::StaticClass(); }

		if (AuraGE)
		{
			FGameplayEffectContextHandle AuraCtx = SourceASC->MakeEffectContext();
			SourceASC->ApplyGameplayEffectSpecToTarget(*SourceASC->MakeOutgoingSpec(AuraGE, 1.f, AuraCtx).Data.Get(), TargetASC);
		}
	}

	OutExecutionOutput.AddOutputModifier(
		FGameplayModifierEvaluatedData(UElementalAttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::Additive, FinalDamage));
}
