#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Demo07Abilities.generated.h"

/**
 * LocalPredicted Bolt Attack:
 * - Client immediately predicts activation & -15 Mana cost (zero latency feedback)
 * - Only Authority (Server) runs authoritative line/sphere trace & applies UGE_MPDamage + GameplayCue!
 */
UCLASS()
class DEMO07_MULTIPLAYERCOMBAT_API UGA_MPPredictedBolt : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_MPPredictedBolt();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/**
 * LocalPredicted Dash:
 * - Predicts -25 Stamina cost, 2.0s Cooldown.MP.Dash tag, and forward impulse immediately on client
 */
UCLASS()
class DEMO07_MULTIPLAYERCOMBAT_API UGA_MPPredictedDash : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_MPPredictedDash();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/**
 * ServerOnly Heal:
 * - Contrasts LocalPredicted: Client requests activation, ONLY Server executes heal & replicates Health/Mana back
 */
UCLASS()
class DEMO07_MULTIPLAYERCOMBAT_API UGA_MPServerHeal : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_MPServerHeal();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
