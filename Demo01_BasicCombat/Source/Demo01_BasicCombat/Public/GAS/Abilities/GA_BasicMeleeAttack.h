#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GA_BasicMeleeAttack.generated.h"

class UGameplayEffect;

/**
 * Basic Melee Attack GameplayAbility:
 * - Reads attacker's AttackPower attribute from ASC
 * - Sweeps an overlap sphere in front of the avatar to find opposing targets
 * - Applies UGE_BasicDamage with SetByCaller(Data.Damage) to each hit target's ASC
 * - Holds State.Attacking for SwingDuration via UAbilityTask_WaitDelay before calling EndAbility
 */
UCLASS()
class DEMO01_BASICCOMBAT_API UGA_BasicMeleeAttack : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UGA_BasicMeleeAttack();

protected:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;

	UFUNCTION()
	void OnSwingRecoveryFinished();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Combat")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Combat")
	float AttackRange = 200.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Combat")
	float AttackRadius = 110.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Combat")
	float SwingDuration = 0.35f;
};
