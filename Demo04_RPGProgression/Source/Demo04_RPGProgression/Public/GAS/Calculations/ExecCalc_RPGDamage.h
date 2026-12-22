#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "ExecCalc_RPGDamage.generated.h"

/**
 * Custom Execution Calculation for RPG Damage:
 * Captures Source AttackPower, CritChance, CritMultiplier and Target Armor.
 * Formula: Raw = AttackPower * SkillMultiplier * (1 + 0.15 * (Level - 1))
 *          Final = Raw * (100 / (100 + TargetArmor)) * (Crit ? CritMultiplier : 1)
 */
UCLASS()
class DEMO04_RPGPROGRESSION_API UExecCalc_RPGDamage : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	UExecCalc_RPGDamage();

	virtual void Execute_Implementation(
		const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
