#include "GAS/Abilities/Demo05Abilities.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Characters/ComboCharacterBase.h"
#include "Core/Demo05GameplayTags.h"
#include "Demo05_ComboCombat.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GAS/Effects/Demo05Effects.h"
#include "GAS/Tasks/AbilityTask_ComboPhase.h"

namespace Demo05CombatUtil
{
	int32 PerformComboHitCheck(UGameplayAbility* Ability, UAbilitySystemComponent* SourceASC, AComboCharacterBase* SourceChar, float Damage, float Radius, bool bTriggerHitReact, const FColor& Col)
	{
		UWorld* W = Ability ? Ability->GetWorld() : nullptr;
		if (!W || !SourceASC || !SourceChar) { return 0; }

		const FVector Center = SourceChar->GetActorLocation() + SourceChar->GetActorForwardVector() * 135.f;
		DrawDebugSphere(W, Center, Radius, 12, Col, false, 0.25f, 0, 2.f);

		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams QP; QP.AddIgnoredActor(SourceChar);
		FCollisionObjectQueryParams OP; OP.AddObjectTypesToQuery(ECC_Pawn);

		int32 Hits = 0;
		if (W->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, OP, FCollisionShape::MakeSphere(Radius), QP))
		{
			TSet<AActor*> Seen;
			for (const FOverlapResult& R : Overlaps)
			{
				AComboCharacterBase* Target = Cast<AComboCharacterBase>(R.GetActor());
				if (!Target || Seen.Contains(Target) || Target->GetTeamId() == SourceChar->GetTeamId() || Target->IsDead()) { continue; }
				Seen.Add(Target);

				UAbilitySystemComponent* TargetASC = Target->GetAbilitySystemComponent();
				if (TargetASC->HasMatchingGameplayTag(Demo05Tags::State_Invulnerable))
				{
					SourceChar->PushCombatLog(FString::Printf(TEXT("[DODGED] %s evaded hit with State.Invulnerable!"), *Target->GetDisplayName()));
					continue;
				}

				FGameplayEffectContextHandle Ctx = SourceASC->MakeEffectContext();
				Ctx.AddInstigator(SourceChar, SourceChar);
				FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(UGE_ComboDamage::StaticClass(), 1.f, Ctx);
				Spec.Data->SetSetByCallerMagnitude(Demo05Tags::Data_Damage, Damage);
				SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);

				if (bTriggerHitReact && !Target->IsDead())
				{
					FGameplayEventData EventData;
					EventData.EventTag = Demo05Tags::Event_Combat_HitReact;
					EventData.Instigator = SourceChar;
					EventData.Target = Target;
					EventData.EventMagnitude = Damage;
					UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Target, Demo05Tags::Event_Combat_HitReact, EventData);
				}
				Hits++;
			}
		}
		return Hits;
	}
}

// ============================================================
// UGA_ComboMelee
// ============================================================
UGA_ComboMelee::UGA_ComboMelee()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer Tags;
	Tags.AddTag(Demo05Tags::Ability_Combat);
	Tags.AddTag(Demo05Tags::Ability_Combat_Melee);
	SetAssetTags(Tags);

	ActivationOwnedTags.AddTag(Demo05Tags::State_Attacking);
	ActivationBlockedTags.AddTag(Demo05Tags::State_Dead);
	ActivationBlockedTags.AddTag(Demo05Tags::State_HitStun);
	ActivationBlockedTags.AddTag(Demo05Tags::State_Dodging);
}

void UGA_ComboMelee::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Listen to GameplayEvents for Combo Window Open/Close and Combo Advance
	if (UAbilityTask_WaitGameplayEvent* WaitOpen = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, Demo05Tags::Event_Combo_WindowOpen, nullptr, false, true))
	{
		WaitOpen->EventReceived.AddDynamic(this, &UGA_ComboMelee::OnWindowOpenEvent);
		WaitOpen->ReadyForActivation();
	}
	if (UAbilityTask_WaitGameplayEvent* WaitClose = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, Demo05Tags::Event_Combo_WindowClose, nullptr, false, true))
	{
		WaitClose->EventReceived.AddDynamic(this, &UGA_ComboMelee::OnWindowCloseEvent);
		WaitClose->ReadyForActivation();
	}
	if (UAbilityTask_WaitGameplayEvent* WaitAdv = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, Demo05Tags::Event_Combo_Advance, nullptr, false, true))
	{
		WaitAdv->EventReceived.AddDynamic(this, &UGA_ComboMelee::OnAdvanceEvent);
		WaitAdv->ReadyForActivation();
	}

	StartComboStep(1);
}

void UGA_ComboMelee::StartComboStep(int32 StepIndex)
{
	ClearComboWindowEffect();
	if (ActivePhaseTask)
	{
		ActivePhaseTask->EndTask();
		ActivePhaseTask = nullptr;
	}

	CurrentComboStep = StepIndex;
	if (AComboCharacterBase* Char = Cast<AComboCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		Char->SetCurrentComboStep(CurrentComboStep);
		Char->ClearBufferedAttack();
		Char->PushCombatLog(FString::Printf(TEXT("[Combo Step %d/3] %s started strike!"), CurrentComboStep, *Char->GetDisplayName()));
	}

	ActivePhaseTask = UAbilityTask_ComboPhase::CreateComboPhaseTask(this, 0.12f, 0.38f, 0.22f);
	if (ActivePhaseTask)
	{
		ActivePhaseTask->OnHitFrame.AddDynamic(this, &UGA_ComboMelee::OnHitFrame);
		ActivePhaseTask->OnSequenceFinished.AddDynamic(this, &UGA_ComboMelee::OnPhaseSequenceFinished);
		ActivePhaseTask->ReadyForActivation();
	}
}

void UGA_ComboMelee::OnHitFrame()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	AComboCharacterBase* Char = Cast<AComboCharacterBase>(GetAvatarActorFromActorInfo());
	if (!ASC || !Char) { return; }

	const float Damage = (CurrentComboStep == 1) ? 20.f : ((CurrentComboStep == 2) ? 30.f : 50.f);
	const bool bStagger = (CurrentComboStep >= 3);
	const FColor Col = (CurrentComboStep == 1) ? FColor::Yellow : ((CurrentComboStep == 2) ? FColor::Orange : FColor::Red);

	const int32 Hits = Demo05CombatUtil::PerformComboHitCheck(this, ASC, Char, Damage, 145.f, bStagger, Col);
	if (Hits > 0)
	{
		Char->PushCombatLog(FString::Printf(TEXT("[Combo %d Hit] Dealt %.0f dmg%s"), CurrentComboStep, Damage, bStagger ? TEXT(" + STAGGER!") : TEXT("")));
	}
}

void UGA_ComboMelee::OnWindowOpenEvent(FGameplayEventData Payload)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	AComboCharacterBase* Char = Cast<AComboCharacterBase>(GetAvatarActorFromActorInfo());
	if (!ASC || CurrentComboStep >= 3) { return; }

	// Grant State.ComboWindow tag
	FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
	ComboWindowGEHandle = ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_ComboWindowState::StaticClass(), 1.f, Ctx).Data.Get());

	// Consume buffered attack input immediately if player pressed early!
	if (Char && Char->HasBufferedAttack())
	{
		Char->PushCombatLog(TEXT("[Input Buffer] Consumed buffered attack -> Auto-advancing combo!"));
		StartComboStep(CurrentComboStep + 1);
	}
}

void UGA_ComboMelee::OnWindowCloseEvent(FGameplayEventData Payload)
{
	ClearComboWindowEffect();
}

void UGA_ComboMelee::OnAdvanceEvent(FGameplayEventData Payload)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (ASC && ASC->HasMatchingGameplayTag(Demo05Tags::State_ComboWindow) && CurrentComboStep < 3)
	{
		StartComboStep(CurrentComboStep + 1);
	}
}

void UGA_ComboMelee::OnPhaseSequenceFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UGA_ComboMelee::ClearComboWindowEffect()
{
	if (ComboWindowGEHandle.IsValid())
	{
		if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
		{
			ASC->RemoveActiveGameplayEffect(ComboWindowGEHandle);
		}
		ComboWindowGEHandle.Invalidate();
	}
}

void UGA_ComboMelee::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	ClearComboWindowEffect();
	CurrentComboStep = 0;
	if (AComboCharacterBase* Char = Cast<AComboCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		Char->SetCurrentComboStep(0);
		Char->ClearBufferedAttack();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// ============================================================
// UGA_HeavyBranch
// ============================================================
UGA_HeavyBranch::UGA_HeavyBranch()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer Tags;
	Tags.AddTag(Demo05Tags::Ability_Combat);
	Tags.AddTag(Demo05Tags::Ability_Combat_HeavyBranch);
	SetAssetTags(Tags);

	ActivationRequiredTags.AddTag(Demo05Tags::State_ComboWindow);
	ActivationBlockedTags.AddTag(Demo05Tags::State_Dead);
	ActivationBlockedTags.AddTag(Demo05Tags::State_HitStun);
	CancelAbilitiesWithTag.AddTag(Demo05Tags::Ability_Combat_Melee);
}

void UGA_HeavyBranch::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	AComboCharacterBase* Char = Cast<AComboCharacterBase>(GetAvatarActorFromActorInfo());
	if (ASC && Char)
	{
		const int32 Hits = Demo05CombatUtil::PerformComboHitCheck(this, ASC, Char, 65.f, 190.f, true, FColor::Magenta);
		Char->PushCombatLog(FString::Printf(TEXT("[Heavy Branch] Cancelled Combo -> 65 Heavy Finisher (Hits=%d, STAGGER!)"), Hits));
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// ============================================================
// UGA_DodgeCancel
// ============================================================
UGA_DodgeCancel::UGA_DodgeCancel()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer Tags;
	Tags.AddTag(Demo05Tags::Ability_Combat_Dodge);
	SetAssetTags(Tags);

	ActivationOwnedTags.AddTag(Demo05Tags::State_Dodging);
	ActivationBlockedTags.AddTag(Demo05Tags::State_Dead);
	ActivationBlockedTags.AddTag(Demo05Tags::State_HitStun);
	ActivationBlockedTags.AddTag(Demo05Tags::State_Dodging);
	CancelAbilitiesWithTag.AddTag(Demo05Tags::Ability_Combat_Melee);
}

void UGA_DodgeCancel::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	AComboCharacterBase* Char = Cast<AComboCharacterBase>(GetAvatarActorFromActorInfo());
	if (ASC && Char)
	{
		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_InvulnerableState::StaticClass(), 1.f, Ctx).Data.Get());
		Char->LaunchCharacter(Char->GetActorForwardVector() * 1050.f + FVector(0.f, 0.f, 100.f), true, true);
		Char->PushCombatLog(TEXT("[DodgeCancel] Cancelled melee + 0.35s State.Invulnerable!"));
	}

	if (UAbilityTask_WaitDelay* Delay = UAbilityTask_WaitDelay::WaitDelay(this, 0.35f))
	{
		Delay->OnFinish.AddDynamic(this, &UGA_DodgeCancel::OnDodgeFinished);
		Delay->ReadyForActivation();
		return;
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UGA_DodgeCancel::OnDodgeFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

// ============================================================
// UGA_HitReact (Triggered by GameplayEvent Event.Combat.HitReact)
// ============================================================
UGA_HitReact::UGA_HitReact()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer Tags;
	Tags.AddTag(Demo05Tags::Ability_Combat_HitReact);
	SetAssetTags(Tags);

	FAbilityTriggerData Trigger;
	Trigger.TriggerTag = Demo05Tags::Event_Combat_HitReact;
	Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(Trigger);

	ActivationOwnedTags.AddTag(Demo05Tags::State_HitStun);
	ActivationBlockedTags.AddTag(Demo05Tags::State_Dead);
	CancelAbilitiesWithTag.AddTag(Demo05Tags::Ability_Combat);
}

void UGA_HitReact::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (AComboCharacterBase* Char = Cast<AComboCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		Char->PushCombatLog(FString::Printf(TEXT("[HITREACT INTERRUPT] %s staggered (State.HitStun 0.6s, active attacks cancelled!)"), *Char->GetDisplayName()));
	}

	if (UAbilityTask_WaitDelay* Delay = UAbilityTask_WaitDelay::WaitDelay(this, 0.6f))
	{
		Delay->OnFinish.AddDynamic(this, &UGA_HitReact::OnStunFinished);
		Delay->ReadyForActivation();
		return;
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UGA_HitReact::OnStunFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
