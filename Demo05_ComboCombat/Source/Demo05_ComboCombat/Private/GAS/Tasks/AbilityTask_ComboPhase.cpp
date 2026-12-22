#include "GAS/Tasks/AbilityTask_ComboPhase.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Core/Demo05GameplayTags.h"
#include "Engine/World.h"
#include "TimerManager.h"

UAbilityTask_ComboPhase* UAbilityTask_ComboPhase::CreateComboPhaseTask(
	UGameplayAbility* OwningAbility,
	float InWindupDuration,
	float InWindowDuration,
	float InRecoveryDuration)
{
	UAbilityTask_ComboPhase* Task = NewAbilityTask<UAbilityTask_ComboPhase>(OwningAbility);
	Task->WindupDuration = FMath::Max(InWindupDuration, 0.01f);
	Task->WindowDuration = FMath::Max(InWindowDuration, 0.05f);
	Task->RecoveryDuration = FMath::Max(InRecoveryDuration, 0.05f);
	return Task;
}

void UAbilityTask_ComboPhase::Activate()
{
	UWorld* W = GetWorld();
	if (!W)
	{
		EndTask();
		return;
	}

	W->GetTimerManager().SetTimer(HitTimer, this, &UAbilityTask_ComboPhase::TriggerHitFrameNow, WindupDuration, false);
}

void UAbilityTask_ComboPhase::TriggerHitFrameNow()
{
	if (!ShouldBroadcastAbilityTaskDelegates()) { return; }
	OnHitFrame.Broadcast();

	// Immediately open combo chain window right after the hit connects
	TriggerWindowOpenNow();

	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().SetTimer(WindowCloseTimer, this, &UAbilityTask_ComboPhase::TriggerWindowCloseNow, WindowDuration, false);
	}
}

void UAbilityTask_ComboPhase::TriggerWindowOpenNow()
{
	if (!ShouldBroadcastAbilityTaskDelegates()) { return; }
	if (AActor* Avatar = GetAvatarActor())
	{
		FGameplayEventData Payload;
		Payload.EventTag = Demo05Tags::Event_Combo_WindowOpen;
		Payload.Instigator = Avatar;
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Avatar, Demo05Tags::Event_Combo_WindowOpen, Payload);
	}
	OnComboWindowOpen.Broadcast();
}

void UAbilityTask_ComboPhase::TriggerWindowCloseNow()
{
	if (!ShouldBroadcastAbilityTaskDelegates()) { return; }
	if (AActor* Avatar = GetAvatarActor())
	{
		FGameplayEventData Payload;
		Payload.EventTag = Demo05Tags::Event_Combo_WindowClose;
		Payload.Instigator = Avatar;
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Avatar, Demo05Tags::Event_Combo_WindowClose, Payload);
	}
	OnComboWindowClose.Broadcast();

	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().SetTimer(FinishTimer, [this]()
		{
			if (ShouldBroadcastAbilityTaskDelegates())
			{
				OnSequenceFinished.Broadcast();
			}
			EndTask();
		}, RecoveryDuration, false);
	}
}

void UAbilityTask_ComboPhase::OnDestroy(bool bInOwnerFinished)
{
	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().ClearTimer(HitTimer);
		W->GetTimerManager().ClearTimer(WindowCloseTimer);
		W->GetTimerManager().ClearTimer(FinishTimer);
	}
	Super::OnDestroy(bInOwnerFinished);
}
