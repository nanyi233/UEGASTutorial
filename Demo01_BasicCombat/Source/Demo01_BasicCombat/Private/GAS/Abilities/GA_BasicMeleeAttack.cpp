#include "GAS/Abilities/GA_BasicMeleeAttack.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Characters/BasicCombatCharacterBase.h"
#include "Core/BasicCombatGameplayTags.h"
#include "Demo01_BasicCombat.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GAS/Attributes/BasicCombatAttributeSet.h"
#include "GAS/Effects/GE_BasicDamage.h"

UGA_BasicMeleeAttack::UGA_BasicMeleeAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(Demo01Tags::Ability_Attack_Melee);
	SetAssetTags(AssetTags);

	ActivationOwnedTags.AddTag(Demo01Tags::State_Attacking);
	ActivationBlockedTags.AddTag(Demo01Tags::State_Dead);
	ActivationBlockedTags.AddTag(Demo01Tags::State_Attacking);

	DamageEffectClass = UGE_BasicDamage::StaticClass();
}

void UGA_BasicMeleeAttack::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	if (!AvatarActor || !SourceASC)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	ABasicCombatCharacterBase* SourceChar = Cast<ABasicCombatCharacterBase>(AvatarActor);
	const float DamageValue = SourceASC->GetNumericAttribute(UBasicCombatAttributeSet::GetAttackPowerAttribute());
	const FVector Forward = AvatarActor->GetActorForwardVector();
	const FVector HitCenter = AvatarActor->GetActorLocation() + Forward * (AttackRange * 0.65f);

	if (SourceChar)
	{
		SourceChar->PlayMeleeSwingVisual();
		SourceChar->PushCombatLog(FString::Printf(TEXT("[GA] %s activated GA_BasicMeleeAttack (ATK=%.0f)"),
			*SourceChar->GetDisplayName(), DamageValue));
	}

	UWorld* World = GetWorld();
	int32 HitCount = 0;

	if (World)
	{
		DrawDebugSphere(World, HitCenter, AttackRadius, 12, FColor::Orange, false, 0.25f, 0, 1.5f);

		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(AvatarActor);

		FCollisionObjectQueryParams ObjParams;
		ObjParams.AddObjectTypesToQuery(ECC_Pawn);

		if (World->OverlapMultiByObjectType(Overlaps, HitCenter, FQuat::Identity, ObjParams, FCollisionShape::MakeSphere(AttackRadius), QueryParams))
		{
			TSet<AActor*> ProcessedTargets;
			for (const FOverlapResult& Overlap : Overlaps)
			{
				AActor* HitActor = Overlap.GetActor();
				if (!HitActor || ProcessedTargets.Contains(HitActor))
				{
					continue;
				}
				ProcessedTargets.Add(HitActor);

				ABasicCombatCharacterBase* TargetChar = Cast<ABasicCombatCharacterBase>(HitActor);
				if (SourceChar && TargetChar && SourceChar->GetTeamId() == TargetChar->GetTeamId())
				{
					continue;
				}

				UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor);
				if (!TargetASC || TargetASC->HasMatchingGameplayTag(Demo01Tags::State_Dead))
				{
					continue;
				}

				if (DamageEffectClass)
				{
					FGameplayEffectContextHandle EffectContext = SourceASC->MakeEffectContext();
					EffectContext.AddInstigator(AvatarActor, AvatarActor);
					EffectContext.AddSourceObject(this);

					FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(DamageEffectClass, GetAbilityLevel(), EffectContext);
					if (SpecHandle.IsValid())
					{
						SpecHandle.Data->SetSetByCallerMagnitude(Demo01Tags::Data_Damage, DamageValue);
						SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);

						FGameplayCueParameters CueParams(EffectContext);
						CueParams.Location = HitActor->GetActorLocation();
						CueParams.RawMagnitude = DamageValue;
						TargetASC->ExecuteGameplayCue(Demo01Tags::GameplayCue_Combat_Hit, CueParams);

						HitCount++;
						UE_LOG(LogDemo01GAS, Log, TEXT("[GA_BasicMeleeAttack] %s hit %s for %.1f damage"),
							*GetNameSafe(AvatarActor), *GetNameSafe(HitActor), DamageValue);
					}
				}
			}
		}
	}

	if (SourceChar && HitCount == 0)
	{
		SourceChar->PushCombatLog(FString::Printf(TEXT("[GA] %s swung melee (no target in range)"),
			*SourceChar->GetDisplayName()));
	}

	// Keep State.Attacking active during recovery window (or end immediately if SwingDuration <= 0)
	if (SwingDuration > 0.f && World)
	{
		UAbilityTask_WaitDelay* WaitTask = UAbilityTask_WaitDelay::WaitDelay(this, SwingDuration);
		if (WaitTask)
		{
			WaitTask->OnFinish.AddDynamic(this, &UGA_BasicMeleeAttack::OnSwingRecoveryFinished);
			WaitTask->ReadyForActivation();
			return;
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UGA_BasicMeleeAttack::OnSwingRecoveryFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UGA_BasicMeleeAttack::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	if (ABasicCombatCharacterBase* SourceChar = Cast<ABasicCombatCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		SourceChar->ResetMeleeSwingVisual();
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
