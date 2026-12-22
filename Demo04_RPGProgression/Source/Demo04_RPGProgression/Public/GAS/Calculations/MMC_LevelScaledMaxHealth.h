#pragma once

#include "CoreMinimal.h"
#include "GameplayModMagnitudeCalculation.h"
#include "MMC_LevelScaledMaxHealth.generated.h"

/**
 * Custom MMC: MaxHealth = 80 + Strength * 5 + Level * 15
 */
UCLASS()
class DEMO04_RPGPROGRESSION_API UMMC_LevelScaledMaxHealth : public UGameplayModMagnitudeCalculation
{
	GENERATED_BODY()

public:
	UMMC_LevelScaledMaxHealth();

	virtual float CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const override;

private:
	FGameplayEffectAttributeCaptureDefinition StrengthDef;
	FGameplayEffectAttributeCaptureDefinition LevelDef;
};
