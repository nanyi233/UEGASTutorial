#include "GAS/Abilities/Demo02Abilities.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Characters/CostCooldownCharacterBase.h"
#include "Core/Demo02GameplayTags.h"
#include "Demo02_AbilityCostCooldown.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GAS/Attributes/CostCooldownAttributeSet.h"
#include "GAS/Effects/Demo02Effects.h"

namespace Demo02CombatUtil
{
	int32 ApplyMeleeSphereDamage(
		UGameplayAbility* Ability,
		UAbilitySystemComponent* SourceASC,
		ACostCooldownCharacterBase* SourceChar,
		float Range,
		float Radius,
		float DamageAmount,
		const FColor& DebugColor)
	{
		UWorld* World = Ability ? Ability->GetWorld() : nullptr;
		if (!World || !SourceASC || !SourceChar)
		{
			return 0;
		}

		const FVector Center = SourceChar->GetActorLocation() + SourceChar->GetActorForwardVector() * (Range * 0.65f);
		DrawDebugSphere(World, Center, Radius, 12, DebugColor, false, 0.3f, 0, 2.f);

		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(SourceChar);
		FCollisionObjectQueryParams ObjParams;
		ObjParams.AddObjectTypesToQuery(ECC_Pawn);

		int32 HitCount = 0;
		if (World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, ObjParams, FCollisionShape::MakeSphere(Radius), QueryParams))
		{
			TSet<AActor*> Seen;
			for (const FOverlapResult& Res : Overlaps)
			{
				AActor* HitActor = Res.GetActor();
				if (!HitActor || Seen.Contains(HitActor))
				{
					continue;
				}
				Seen.Add(HitActor);

				ACostCooldownCharacterBase* TargetChar = Cast<ACostCooldownCharacterBase>(HitActor);
				if (TargetChar && TargetChar->GetTeamId() == SourceChar->GetTeamId())
				{
					continue;
				}

				UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor);
				if (!TargetASC || TargetASC->HasMatchingGameplayTag(Demo02Tags::State_Dead))
				{
					continue;
				}

				FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
				Context.AddInstigator(SourceChar, SourceChar);
				Context.AddSourceObject(Ability);

				FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(UGE_Demo02Damage::StaticClass(), 1.f, Context);
				if (Spec.IsValid())
				{
					Spec.Data->SetSetByCallerMagnitude(Demo02Tags::Data_Damage, DamageAmount);
					SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
					HitCount++;
				}
			}
		}
		return HitCount;
	}
}

// ============================================================
// UGA_LightSlash
// ============================================================
UGA_LightSlash::UGA_LightSlash()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FGameplayTagContainer Tags;
	Tags.AddTag(Demo02Tags::Ability_Skill_LightSlash);
	SetAssetTags(Tags);

	CooldownGameplayEffectClass = UGE_Cooldown_LightSlash::StaticClass();
	ActivationOwnedTags.AddTag(Demo02Tags::State_Attacking);
	ActivationBlockedTags.AddTag(Demo02Tags::State_Dead);
	ActivationBlockedTags.AddTag(Demo02Tags::State_Attacking);
	ActivationBlockedTags.AddTag(Demo02Tags::State_Dashing);
	CancelAbilitiesWithTag.AddTag(Demo02Tags::Ability_Skill_Heal);
}

void UGA_LightSlash::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	ACostCooldownCharacterBase* SourceChar = Cast<ACostCooldownCharacterBase>(GetAvatarActorFromActorInfo());
	if (!SourceASC || !SourceChar)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	SourceChar->PlayActionTint(FLinearColor(1.f, 0.85f, 0.2f, 1.f));
	const float Dmg = SourceASC->GetNumericAttribute(UCostCooldownAttributeSet::GetAttackPowerAttribute());
	const int32 Hits = Demo02CombatUtil::ApplyMeleeSphereDamage(this, SourceASC, SourceChar, 200.f, 115.f, Dmg, FColor::Yellow);

	if (Hits > 0)
	{
		FGameplayEffectContextHandle Ctx = SourceASC->MakeEffectContext();
		Ctx.AddSourceObject(this);
		FGameplayEffectSpecHandle ManaSpec = SourceASC->MakeOutgoingSpec(UGE_Demo02ManaRestore::StaticClass(), 1.f, Ctx);
		if (ManaSpec.IsValid())
		{
			ManaSpec.Data->SetSetByCallerMagnitude(Demo02Tags::Data_ManaRestore, 15.f * Hits);
			SourceASC->ApplyGameplayEffectSpecToSelf(*ManaSpec.Data.Get());
		}
		SourceChar->PushCombatLog(FString::Printf(TEXT("[LightSlash] Hit %d target(s) for %.0f dmg (+%.0f Mana)"), Hits, Dmg, 15.f * Hits));
	}
	else
	{
		SourceChar->PushCombatLog(TEXT("[LightSlash] Swung (no target hit)"));
	}

	if (UAbilityTask_WaitDelay* Delay = UAbilityTask_WaitDelay::WaitDelay(this, 0.25f))
	{
		Delay->OnFinish.AddDynamic(this, &UGA_LightSlash::OnRecoveryDone);
		Delay->ReadyForActivation();
		return;
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UGA_LightSlash::OnRecoveryDone()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UGA_LightSlash::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (ACostCooldownCharacterBase* SourceChar = Cast<ACostCooldownCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		SourceChar->ResetActionTint();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// ============================================================
// UGA_HeavyCleave
// ============================================================
UGA_HeavyCleave::UGA_HeavyCleave()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FGameplayTagContainer Tags;
	Tags.AddTag(Demo02Tags::Ability_Skill_HeavyCleave);
	SetAssetTags(Tags);

	CostGameplayEffectClass = UGE_Cost_HeavyCleave::StaticClass();
	CooldownGameplayEffectClass = UGE_Cooldown_HeavyCleave::StaticClass();

	ActivationOwnedTags.AddTag(Demo02Tags::State_Attacking);
	ActivationBlockedTags.AddTag(Demo02Tags::State_Dead);
	ActivationBlockedTags.AddTag(Demo02Tags::State_Dashing);

	CancelAbilitiesWithTag.AddTag(Demo02Tags::Ability_Skill_LightSlash);
	CancelAbilitiesWithTag.AddTag(Demo02Tags::Ability_Skill_Heal);
}

void UGA_HeavyCleave::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	ACostCooldownCharacterBase* SourceChar = Cast<ACostCooldownCharacterBase>(GetAvatarActorFromActorInfo());
	if (!SourceASC || !SourceChar)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	SourceChar->PlayActionTint(FLinearColor(1.f, 0.35f, 0.1f, 1.f));
	const float Dmg = SourceASC->GetNumericAttribute(UCostCooldownAttributeSet::GetAttackPowerAttribute()) * 2.7f;
	const int32 Hits = Demo02CombatUtil::ApplyMeleeSphereDamage(this, SourceASC, SourceChar, 240.f, 220.f, Dmg, FColor::Red);

	SourceChar->PushCombatLog(FString::Printf(TEXT("[HeavyCleave] -30 Mana, 4.0s CD | Hit %d target(s) for %.0f AoE dmg"), Hits, Dmg));

	if (UAbilityTask_WaitDelay* Delay = UAbilityTask_WaitDelay::WaitDelay(this, 0.4f))
	{
		Delay->OnFinish.AddDynamic(this, &UGA_HeavyCleave::OnRecoveryDone);
		Delay->ReadyForActivation();
		return;
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UGA_HeavyCleave::OnRecoveryDone()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UGA_HeavyCleave::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (ACostCooldownCharacterBase* SourceChar = Cast<ACostCooldownCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		SourceChar->ResetActionTint();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// ============================================================
// UGA_Dash
// ============================================================
UGA_Dash::UGA_Dash()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FGameplayTagContainer Tags;
	Tags.AddTag(Demo02Tags::Ability_Skill_Dash);
	SetAssetTags(Tags);

	CostGameplayEffectClass = UGE_Cost_Dash::StaticClass();
	CooldownGameplayEffectClass = UGE_Cooldown_Dash::StaticClass();

	ActivationOwnedTags.AddTag(Demo02Tags::State_Dashing);
	ActivationBlockedTags.AddTag(Demo02Tags::State_Dead);
	ActivationBlockedTags.AddTag(Demo02Tags::State_Dashing);

	// Dash interrupts attacks & channeling
	CancelAbilitiesWithTag.AddTag(Demo02Tags::Ability_Skill_LightSlash);
	CancelAbilitiesWithTag.AddTag(Demo02Tags::Ability_Skill_HeavyCleave);
	CancelAbilitiesWithTag.AddTag(Demo02Tags::Ability_Skill_Heal);
}

void UGA_Dash::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (ACostCooldownCharacterBase* Char = Cast<ACostCooldownCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		const FVector DashVel = Char->GetActorForwardVector() * 1150.f + FVector(0.f, 0.f, 120.f);
		Char->LaunchCharacter(DashVel, true, true);
		Char->PushCombatLog(TEXT("[Dash] -25 Stamina, 2.5s CD | Cancelled active attacks/channeling"));
	}

	if (UAbilityTask_WaitDelay* Delay = UAbilityTask_WaitDelay::WaitDelay(this, 0.25f))
	{
		Delay->OnFinish.AddDynamic(this, &UGA_Dash::OnDashFinished);
		Delay->ReadyForActivation();
		return;
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UGA_Dash::OnDashFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

// ============================================================
// UGA_ChannelHeal
// ============================================================
UGA_ChannelHeal::UGA_ChannelHeal()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FGameplayTagContainer Tags;
	Tags.AddTag(Demo02Tags::Ability_Skill_Heal);
	SetAssetTags(Tags);

	CostGameplayEffectClass = UGE_Cost_Heal::StaticClass();
	CooldownGameplayEffectClass = UGE_Cooldown_Heal::StaticClass();

	ActivationOwnedTags.AddTag(Demo02Tags::State_Channeling);
	ActivationBlockedTags.AddTag(Demo02Tags::State_Dead);
	ActivationBlockedTags.AddTag(Demo02Tags::State_Dashing);
	ActivationBlockedTags.AddTag(Demo02Tags::State_Channeling);
}

void UGA_ChannelHeal::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	bChannelSucceeded = false;
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (ACostCooldownCharacterBase* Char = Cast<ACostCooldownCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		Char->PlayActionTint(FLinearColor(0.2f, 1.f, 0.45f, 1.f));
		Char->PushCombatLog(TEXT("[Heal] Channeling 1.5s (-25 Mana, 6.0s CD)... Press E or Dash to cancel!"));
	}

	if (UAbilityTask_WaitDelay* Delay = UAbilityTask_WaitDelay::WaitDelay(this, 1.5f))
	{
		Delay->OnFinish.AddDynamic(this, &UGA_ChannelHeal::OnChannelCompleted);
		Delay->ReadyForActivation();
		return;
	}
	OnChannelCompleted();
}

void UGA_ChannelHeal::OnChannelCompleted()
{
	bChannelSucceeded = true;
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	ACostCooldownCharacterBase* Char = Cast<ACostCooldownCharacterBase>(GetAvatarActorFromActorInfo());

	if (ASC)
	{
		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		Ctx.AddSourceObject(this);
		FGameplayEffectSpecHandle HealSpec = ASC->MakeOutgoingSpec(UGE_Demo02Heal::StaticClass(), 1.f, Ctx);
		if (HealSpec.IsValid())
		{
			HealSpec.Data->SetSetByCallerMagnitude(Demo02Tags::Data_Heal, 45.f);
			ASC->ApplyGameplayEffectSpecToSelf(*HealSpec.Data.Get());
		}
	}

	if (Char)
	{
		Char->PushCombatLog(TEXT("[Heal] Channel completed! Restored +45 HP."));
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UGA_ChannelHeal::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (ACostCooldownCharacterBase* Char = Cast<ACostCooldownCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		Char->ResetActionTint();
		if (bWasCancelled && !bChannelSucceeded)
		{
			Char->PushCombatLog(TEXT("[Heal] CANCELLED before completion (0 HP restored; Cost/CD spent)"));
		}
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
