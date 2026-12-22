#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Demo02Abilities.generated.h"

class UGameplayEffect;

/**
 * Skill 1: Light Slash (0 Cost, 0.35s CD) — Fast melee attack that restores +15 Mana on hit.
 */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGA_LightSlash : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_LightSlash();

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UFUNCTION() void OnRecoveryDone();
};

/**
 * Skill 2: Heavy Cleave (30 Mana Cost, 4.0s CD) — Wide AoE heavy strike; cancels LightSlash and Heal.
 */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGA_HeavyCleave : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_HeavyCleave();

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UFUNCTION() void OnRecoveryDone();
};

/**
 * Skill 3: Dash (25 Stamina Cost, 2.5s CD) — Launches forward; cancels LightSlash, HeavyCleave, and Heal.
 */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGA_Dash : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_Dash();

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	UFUNCTION() void OnDashFinished();
};

/**
 * Skill 4: Channel Heal (25 Mana Cost, 6.0s CD) — Channels for 1.5s; heals +45 HP only if NOT cancelled!
 */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGA_ChannelHeal : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_ChannelHeal();

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UFUNCTION() void OnChannelCompleted();

	bool bChannelSucceeded = false;
};
