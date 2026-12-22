#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "AbilityTask_ComboPhase.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FComboPhaseDelegate);

/**
 * Custom AbilityTask driving an action-combat melee timeline (equivalent to Montage AnimNotifyState windows):
 *   Windup -> OnHitFrame -> ComboWindowOpen -> ComboWindowClose -> OnSequenceFinished
 * Automatically cleans up timers in OnDestroy() when the owning Ability ends or is cancelled!
 */
UCLASS()
class DEMO05_COMBOCOMBAT_API UAbilityTask_ComboPhase : public UAbilityTask
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Ability|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "true"))
	static UAbilityTask_ComboPhase* CreateComboPhaseTask(
		UGameplayAbility* OwningAbility,
		float InWindupDuration,
		float InWindowDuration,
		float InRecoveryDuration);

	UPROPERTY(BlueprintAssignable) FComboPhaseDelegate OnHitFrame;
	UPROPERTY(BlueprintAssignable) FComboPhaseDelegate OnComboWindowOpen;
	UPROPERTY(BlueprintAssignable) FComboPhaseDelegate OnComboWindowClose;
	UPROPERTY(BlueprintAssignable) FComboPhaseDelegate OnSequenceFinished;

	/** Deterministic hooks usable in Automation Tests or Montage AnimNotifies */
	void TriggerHitFrameNow();
	void TriggerWindowOpenNow();
	void TriggerWindowCloseNow();

protected:
	virtual void Activate() override;
	virtual void OnDestroy(bool bInOwnerFinished) override;

	float WindupDuration = 0.12f;
	float WindowDuration = 0.30f;
	float RecoveryDuration = 0.22f;

	FTimerHandle HitTimer;
	FTimerHandle WindowCloseTimer;
	FTimerHandle FinishTimer;
};
