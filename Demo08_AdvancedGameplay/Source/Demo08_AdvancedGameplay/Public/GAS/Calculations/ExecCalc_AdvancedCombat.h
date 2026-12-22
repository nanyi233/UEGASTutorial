#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "ExecCalc_AdvancedCombat.generated.h"

/**
 * Unified Capstone Execution Calculation integrating:
 * - Source AttackPower vs Target Armor mitigation (100 / (100 + Armor))
 * - Elemental Reactions (Melt 2.0x, Overload 1.75x, Superconduct 1.5x)
 * - Boss Current-Phase Weakness Bonus (+50% dmg & 2x Stagger Gauge buildup!)
 * - Boss Staggered Vulnerability (1.5x damage while State.Boss.Staggered!)
 */
UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UExecCalc_AdvancedCombat : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()
public:
	UExecCalc_AdvancedCombat();

	virtual void Execute_Implementation(
		const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
