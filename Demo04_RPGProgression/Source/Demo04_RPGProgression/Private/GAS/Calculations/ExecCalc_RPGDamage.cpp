#include "GAS/Calculations/ExecCalc_RPGDamage.h"
#include "Core/Demo04GameplayTags.h"
#include "Demo04_RPGProgression.h"
#include "GAS/Attributes/RPGAttributeSet.h"

struct FRPGDamageStatics
{
	DECLARE_ATTRIBUTE_CAPTUREDEF(AttackPower);
	DECLARE_ATTRIBUTE_CAPTUREDEF(CritChance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(CritMultiplier);
	DECLARE_ATTRIBUTE_CAPTUREDEF(Armor);

	FRPGDamageStatics()
	{
		DEFINE_ATTRIBUTE_CAPTUREDEF(URPGAttributeSet, AttackPower, Source, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(URPGAttributeSet, CritChance, Source, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(URPGAttributeSet, CritMultiplier, Source, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(URPGAttributeSet, Armor, Target, false);
	}
};

static const FRPGDamageStatics& RPGDamageStatics()
{
	static FRPGDamageStatics Statics;
	return Statics;
}

UExecCalc_RPGDamage::UExecCalc_RPGDamage()
{
	RelevantAttributesToCapture.Add(RPGDamageStatics().AttackPowerDef);
	RelevantAttributesToCapture.Add(RPGDamageStatics().CritChanceDef);
	RelevantAttributesToCapture.Add(RPGDamageStatics().CritMultiplierDef);
	RelevantAttributesToCapture.Add(RPGDamageStatics().ArmorDef);
}

void UExecCalc_RPGDamage::Execute_Implementation(
	const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	FAggregatorEvaluateParameters EvalParams;
	EvalParams.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	EvalParams.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	float AttackPower = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(RPGDamageStatics().AttackPowerDef, EvalParams, AttackPower);

	float CritChance = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(RPGDamageStatics().CritChanceDef, EvalParams, CritChance);

	float CritMultiplier = 1.5f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(RPGDamageStatics().CritMultiplierDef, EvalParams, CritMultiplier);

	float TargetArmor = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(RPGDamageStatics().ArmorDef, EvalParams, TargetArmor);
	TargetArmor = FMath::Max(TargetArmor, 0.f);

	const float SkillMult = FMath::Max(Spec.GetSetByCallerMagnitude(Demo04Tags::Data_SkillMultiplier, false, 1.f), 0.1f);
	const float AbilityLevel = FMath::Max(Spec.GetLevel(), 1.f);
	const float LevelScale = 1.f + 0.15f * (AbilityLevel - 1.f);

	const float RawDamage = AttackPower * SkillMult * LevelScale;
	const float ArmorMitigation = 100.f / (100.f + TargetArmor);
	float FinalDamage = RawDamage * ArmorMitigation;

	const bool bForceNoCrit = Spec.GetSetByCallerMagnitude(Demo04Tags::Data_ForceNoCrit, false, 0.f) > 0.5f;
	const bool bIsCrit = !bForceNoCrit && (FMath::FRand() < FMath::Clamp(CritChance, 0.f, 1.f));
	if (bIsCrit)
	{
		FinalDamage *= CritMultiplier;
	}

	FinalDamage = FMath::Max(FinalDamage, 1.f);

	UE_LOG(LogDemo04GAS, Log, TEXT("[ExecCalc] ATK=%.1f Mult=%.2f Lv=%.0f Armor=%.1f Mit=%.2f Crit=%s -> Final=%.1f"),
		AttackPower, SkillMult, AbilityLevel, TargetArmor, ArmorMitigation, bIsCrit ? TEXT("YES") : TEXT("NO"), FinalDamage);

	OutExecutionOutput.AddOutputModifier(
		FGameplayModifierEvaluatedData(URPGAttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::Additive, FinalDamage));
}
