#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "ExecCalc_ElementalDamage.generated.h"

/**
 * Elemental Reaction Execution Calculation:
 * Reads incoming ElementTag from FElementalGameplayEffectContext and compares against Target's
 * active Elemental Status Tags (Burning / Frozen / Shocked):
 *   - Fire + Frozen  -> MELT (2.0x damage, thaws Frozen!)
 *   - Fire + Shocked OR Lightning + Burning -> OVERLOAD (1.75x damage, purges aura!)
 *   - Ice + Shocked OR Lightning + Frozen -> SUPERCONDUCT (1.5x damage + -30% Resistance Shred!)
 * Writes ReactionTag back into FElementalGameplayEffectContext and sends Event.Element.Reaction!
 */
UCLASS()
class DEMO06_ELEMENTALCOMBAT_API UExecCalc_ElementalDamage : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()
public:
	UExecCalc_ElementalDamage();

	virtual void Execute_Implementation(
		const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
