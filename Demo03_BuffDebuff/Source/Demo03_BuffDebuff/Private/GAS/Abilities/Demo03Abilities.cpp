#include "GAS/Abilities/Demo03Abilities.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Characters/BuffDebuffCharacterBase.h"
#include "Core/Demo03GameplayTags.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GAS/Attributes/BuffDebuffAttributeSet.h"
#include "GAS/Effects/Demo03Effects.h"

namespace Demo03Util
{
	TArray<ABuffDebuffCharacterBase*> FindOpposingTargets(ABuffDebuffCharacterBase* Source, float ForwardOffset, float Radius, const FColor& DebugColor)
	{
		TArray<ABuffDebuffCharacterBase*> Result;
		UWorld* World = Source ? Source->GetWorld() : nullptr;
		if (!World) { return Result; }

		const FVector Center = Source->GetActorLocation() + Source->GetActorForwardVector() * ForwardOffset;
		DrawDebugSphere(World, Center, Radius, 12, DebugColor, false, 0.35f, 0, 2.f);

		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams QP;
		QP.AddIgnoredActor(Source);
		FCollisionObjectQueryParams OP;
		OP.AddObjectTypesToQuery(ECC_Pawn);

		if (World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, OP, FCollisionShape::MakeSphere(Radius), QP))
		{
			TSet<AActor*> Seen;
			for (const FOverlapResult& R : Overlaps)
			{
				if (ABuffDebuffCharacterBase* Target = Cast<ABuffDebuffCharacterBase>(R.GetActor()))
				{
					if (!Seen.Contains(Target) && Target->GetTeamId() != Source->GetTeamId() && !Target->IsDead())
					{
						Seen.Add(Target);
						Result.Add(Target);
					}
				}
			}
		}
		return Result;
	}
}

UGA_PoisonStrike::UGA_PoisonStrike()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer Tags; Tags.AddTag(Demo03Tags::Ability_Skill_PoisonStrike); SetAssetTags(Tags);
	ActivationBlockedTags.AddTag(Demo03Tags::State_Dead);
}

void UGA_PoisonStrike::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	ABuffDebuffCharacterBase* Char = Cast<ABuffDebuffCharacterBase>(GetAvatarActorFromActorInfo());
	if (!ASC || !Char) { EndAbility(Handle, ActorInfo, ActivationInfo, true, true); return; }

	const float ATK = ASC->GetNumericAttribute(UBuffDebuffAttributeSet::GetAttackPowerAttribute());
	const TArray<ABuffDebuffCharacterBase*> Targets = Demo03Util::FindOpposingTargets(Char, 130.f, 130.f, FColor::Green);

	for (ABuffDebuffCharacterBase* Target : Targets)
	{
		UAbilitySystemComponent* TASC = Target->GetAbilitySystemComponent();
		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		Ctx.AddInstigator(Char, Char);

		// 1. Direct Instant Damage
		FGameplayEffectSpecHandle DmgSpec = ASC->MakeOutgoingSpec(UGE_Demo03Damage::StaticClass(), 1.f, Ctx);
		DmgSpec.Data->SetSetByCallerMagnitude(Demo03Tags::Data_Damage, ATK);
		ASC->ApplyGameplayEffectSpecToTarget(*DmgSpec.Data.Get(), TASC);

		// 2. Stackable Periodic Poison DoT (blocked if target has Debuff Immunity)
		FGameplayEffectSpecHandle PoisonSpec = ASC->MakeOutgoingSpec(UGE_Debuff_Poison::StaticClass(), 1.f, Ctx);
		FActiveGameplayEffectHandle ActiveHandle = ASC->ApplyGameplayEffectSpecToTarget(*PoisonSpec.Data.Get(), TASC);

		if (ActiveHandle.WasSuccessfullyApplied())
		{
			const int32 Stacks = TASC->GetGameplayEffectCount(UGE_Debuff_Poison::StaticClass(), nullptr);
			Target->OnGameplayCueVisualFeedback(Demo03Tags::GameplayCue_Status_Poison);
			Char->PushCombatLog(FString::Printf(TEXT("[PoisonStrike] %s -> %s: %.0f dmg + Poison x%d"), *Char->GetDisplayName(), *Target->GetDisplayName(), ATK, Stacks));
		}
		else
		{
			Char->PushCombatLog(FString::Printf(TEXT("[IMMUNE] %s resisted Poison!"), *Target->GetDisplayName()));
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_FrostSlow::UGA_FrostSlow()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer Tags; Tags.AddTag(Demo03Tags::Ability_Skill_FrostSlow); SetAssetTags(Tags);
	ActivationBlockedTags.AddTag(Demo03Tags::State_Dead);
}

void UGA_FrostSlow::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	ABuffDebuffCharacterBase* Char = Cast<ABuffDebuffCharacterBase>(GetAvatarActorFromActorInfo());
	if (!ASC || !Char) { EndAbility(Handle, ActorInfo, ActivationInfo, true, true); return; }

	const TArray<ABuffDebuffCharacterBase*> Targets = Demo03Util::FindOpposingTargets(Char, 180.f, 260.f, FColor::Cyan);
	for (ABuffDebuffCharacterBase* Target : Targets)
	{
		UAbilitySystemComponent* TASC = Target->GetAbilitySystemComponent();
		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		Ctx.AddInstigator(Char, Char);

		FGameplayEffectSpecHandle SlowSpec = ASC->MakeOutgoingSpec(UGE_Debuff_Slow::StaticClass(), 1.f, Ctx);
		FActiveGameplayEffectHandle ActiveHandle = ASC->ApplyGameplayEffectSpecToTarget(*SlowSpec.Data.Get(), TASC);
		if (ActiveHandle.WasSuccessfullyApplied())
		{
			Target->OnGameplayCueVisualFeedback(Demo03Tags::GameplayCue_Status_Slow);
			Char->PushCombatLog(FString::Printf(TEXT("[FrostSlow] Slowed %s (-180 MoveSpeed for 5s)"), *Target->GetDisplayName()));
		}
		else
		{
			Char->PushCombatLog(FString::Printf(TEXT("[IMMUNE] %s resisted Frost Slow!"), *Target->GetDisplayName()));
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_ArcaneShield::UGA_ArcaneShield()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer Tags; Tags.AddTag(Demo03Tags::Ability_Skill_ArcaneShield); SetAssetTags(Tags);
	ActivationBlockedTags.AddTag(Demo03Tags::State_Dead);
}

void UGA_ArcaneShield::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	ABuffDebuffCharacterBase* Char = Cast<ABuffDebuffCharacterBase>(GetAvatarActorFromActorInfo());
	if (ASC && Char)
	{
		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		Ctx.AddSourceObject(this);
		ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_Buff_ShieldGrant::StaticClass(), 1.f, Ctx).Data.Get());
		ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_Buff_BattleFury::StaticClass(), 1.f, Ctx).Data.Get());
		Char->OnGameplayCueVisualFeedback(Demo03Tags::GameplayCue_Status_Shield);
		Char->PushCombatLog(FString::Printf(TEXT("[ArcaneShield] %s gained +60 Shield & Battle Fury (+15 ATK, 8s)"), *Char->GetDisplayName()));
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_CleanseWard::UGA_CleanseWard()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer Tags; Tags.AddTag(Demo03Tags::Ability_Skill_CleanseWard); SetAssetTags(Tags);
	ActivationBlockedTags.AddTag(Demo03Tags::State_Dead);
}

void UGA_CleanseWard::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	ABuffDebuffCharacterBase* Char = Cast<ABuffDebuffCharacterBase>(GetAvatarActorFromActorInfo());
	if (ASC && Char)
	{
		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		Ctx.AddSourceObject(this);
		ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_CleanseDebuffs::StaticClass(), 1.f, Ctx).Data.Get());
		ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_DebuffImmunity::StaticClass(), 1.f, Ctx).Data.Get());
		Char->OnGameplayCueVisualFeedback(Demo03Tags::GameplayCue_Status_Cleanse);
		Char->PushCombatLog(FString::Printf(TEXT("[CleanseWard] %s purged all Debuffs & gained 4s Debuff Immunity!"), *Char->GetDisplayName()));
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
