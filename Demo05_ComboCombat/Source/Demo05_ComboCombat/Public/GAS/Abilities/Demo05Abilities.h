#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Demo05Abilities.generated.h"

class UAbilityTask_ComboPhase;

/**
 * 3-Hit Light Melee Combo Ability driven by Custom UAbilityTask_ComboPhase + UAbilityTask_WaitGameplayEvent:
 * - Step 1: Slash 1 (20 dmg)
 * - Step 2: Cross Slash (30 dmg)
 * - Step 3: Finisher Slam (50 dmg + sends Event.Combat.HitReact to stagger/interrupt targets!)
 * - Supports Input Buffering: pressing Attack during windup automatically chains when Event.Combo.WindowOpen fires!
 */
UCLASS()
class DEMO05_COMBOCOMBAT_API UGA_ComboMelee : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_ComboMelee();

	int32 GetCurrentComboStep() const { return CurrentComboStep; }
	UAbilityTask_ComboPhase* GetActivePhaseTask() const { return ActivePhaseTask; }

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	void StartComboStep(int32 StepIndex);
	void ClearComboWindowEffect();

	UFUNCTION() void OnHitFrame();
	UFUNCTION() void OnWindowOpenEvent(FGameplayEventData Payload);
	UFUNCTION() void OnWindowCloseEvent(FGameplayEventData Payload);
	UFUNCTION() void OnAdvanceEvent(FGameplayEventData Payload);
	UFUNCTION() void OnPhaseSequenceFinished();

	UPROPERTY() TObjectPtr<UAbilityTask_ComboPhase> ActivePhaseTask;
	FActiveGameplayEffectHandle ComboWindowGEHandle;
	int32 CurrentComboStep = 0;
};

/**
 * Heavy Branch Finisher (RMB / 2):
 * Requires State.ComboWindow (can only branch out of an active melee combo window!),
 * cancels UGA_ComboMelee, deals 65 heavy damage + triggers HitReact interrupt!
 */
UCLASS()
class DEMO05_COMBOCOMBAT_API UGA_HeavyBranch : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_HeavyBranch();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/**
 * Dodge Roll Cancel (Shift / 3):
 * Cancels active melee attacks via CancelAbilitiesWithTag and grants 0.35s State.Invulnerable I-frames.
 */
UCLASS()
class DEMO05_COMBOCOMBAT_API UGA_DodgeCancel : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_DodgeCancel();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	UFUNCTION() void OnDodgeFinished();
};

/**
 * Event-Triggered HitReact Ability (FAbilityTriggerData -> Event.Combat.HitReact):
 * Automatically cancels all active Ability.Combat abilities and holds State.HitStun for 0.6s!
 */
UCLASS()
class DEMO05_COMBOCOMBAT_API UGA_HitReact : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_HitReact();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	UFUNCTION() void OnStunFinished();
};
