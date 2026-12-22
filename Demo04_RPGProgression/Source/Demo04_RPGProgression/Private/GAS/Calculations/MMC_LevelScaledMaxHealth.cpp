#include "GAS/Calculations/MMC_LevelScaledMaxHealth.h"
#include "GAS/Attributes/RPGAttributeSet.h"

UMMC_LevelScaledMaxHealth::UMMC_LevelScaledMaxHealth()
{
	StrengthDef.AttributeToCapture = URPGAttributeSet::GetStrengthAttribute();
	StrengthDef.AttributeSource = EGameplayEffectAttributeCaptureSource::Target;
	StrengthDef.bSnapshot = false;

	LevelDef.AttributeToCapture = URPGAttributeSet::GetLevelAttribute();
	LevelDef.AttributeSource = EGameplayEffectAttributeCaptureSource::Target;
	LevelDef.bSnapshot = false;

	RelevantAttributesToCapture.Add(StrengthDef);
	RelevantAttributesToCapture.Add(LevelDef);
}

float UMMC_LevelScaledMaxHealth::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
	FAggregatorEvaluateParameters EvalParams;
	EvalParams.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	EvalParams.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	float Strength = 0.f;
	GetCapturedAttributeMagnitude(StrengthDef, Spec, EvalParams, Strength);
	float Level = 1.f;
	GetCapturedAttributeMagnitude(LevelDef, Spec, EvalParams, Level);

	return 80.f + Strength * 5.f + Level * 15.f;
}
