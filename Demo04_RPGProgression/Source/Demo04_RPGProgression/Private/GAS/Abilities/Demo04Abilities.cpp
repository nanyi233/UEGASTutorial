#include "GAS/Abilities/Demo04Abilities.h"
#include "AbilitySystemComponent.h"
#include "Characters/RPGCharacterBase.h"
#include "Core/Demo04GameplayTags.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GAS/Attributes/RPGAttributeSet.h"
#include "GAS/Effects/Demo04Effects.h"

namespace Demo04Combat
{
	int32 ExecuteRPGStrike(UGameplayAbility* Ability, UAbilitySystemComponent* ASC, ARPGCharacterBase* Char, float Offset, float Radius, float SkillMult, const FColor& Col)
	{
		UWorld* W = Ability ? Ability->GetWorld() : nullptr;
		if (!W || !ASC || !Char) { return 0; }

		const float CharLevel = FMath::Max(ASC->GetNumericAttribute(URPGAttributeSet::GetLevelAttribute()), 1.f);
		const FVector Center = Char->GetActorLocation() + Char->GetActorForwardVector() * Offset;
		DrawDebugSphere(W, Center, Radius, 12, Col, false, 0.3f, 0, 2.f);

		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams QP; QP.AddIgnoredActor(Char);
		FCollisionObjectQueryParams OP; OP.AddObjectTypesToQuery(ECC_Pawn);

		int32 Hits = 0;
		if (W->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, OP, FCollisionShape::MakeSphere(Radius), QP))
		{
			TSet<AActor*> Seen;
			for (const FOverlapResult& R : Overlaps)
			{
				ARPGCharacterBase* Target = Cast<ARPGCharacterBase>(R.GetActor());
				if (!Target || Seen.Contains(Target) || Target->GetTeamId() == Char->GetTeamId() || Target->IsDead()) { continue; }
				Seen.Add(Target);

				FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
				Ctx.AddInstigator(Char, Char);
				Ctx.AddSourceObject(Ability);

				FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(UGE_RPGDamageExec::StaticClass(), CharLevel, Ctx);
				if (Spec.IsValid())
				{
					Spec.Data->SetSetByCallerMagnitude(Demo04Tags::Data_SkillMultiplier, SkillMult);
					ASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), Target->GetAbilitySystemComponent());
					Hits++;
				}
			}
		}
		return Hits;
	}
}

UGA_RPGStrike::UGA_RPGStrike()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer Tags; Tags.AddTag(Demo04Tags::Ability_Skill_Strike); SetAssetTags(Tags);
	ActivationBlockedTags.AddTag(Demo04Tags::State_Dead);
}

void UGA_RPGStrike::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo)) { EndAbility(Handle, ActorInfo, ActivationInfo, true, true); return; }
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	ARPGCharacterBase* Char = Cast<ARPGCharacterBase>(GetAvatarActorFromActorInfo());
	const int32 Hits = Demo04Combat::ExecuteRPGStrike(this, ASC, Char, 130.f, 135.f, 1.0f, FColor::Yellow);
	if (Char && Hits > 0) { Char->PushCombatLog(FString::Printf(TEXT("[Strike Lv%.0f] Hit %d target(s) via ExecCalc_RPGDamage"), ASC->GetNumericAttribute(URPGAttributeSet::GetLevelAttribute()), Hits)); }
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_PowerSmash::UGA_PowerSmash()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer Tags; Tags.AddTag(Demo04Tags::Ability_Skill_PowerSmash); SetAssetTags(Tags);
	ActivationBlockedTags.AddTag(Demo04Tags::State_Dead);
}

void UGA_PowerSmash::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo)) { EndAbility(Handle, ActorInfo, ActivationInfo, true, true); return; }
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	ARPGCharacterBase* Char = Cast<ARPGCharacterBase>(GetAvatarActorFromActorInfo());
	const int32 Hits = Demo04Combat::ExecuteRPGStrike(this, ASC, Char, 170.f, 210.f, 1.8f, FColor::Orange);
	if (Char) { Char->PushCombatLog(FString::Printf(TEXT("[PowerSmash 1.8x] Hit %d target(s)"), Hits)); }
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_WarCry::UGA_WarCry()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer Tags; Tags.AddTag(Demo04Tags::Ability_Skill_WarCry); SetAssetTags(Tags);
	ActivationBlockedTags.AddTag(Demo04Tags::State_Dead);
}

void UGA_WarCry::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo)) { EndAbility(Handle, ActorInfo, ActivationInfo, true, true); return; }
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
	{
		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		Ctx.AddSourceObject(this);
		ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_Buff_WarCry::StaticClass(), 1.f, Ctx).Data.Get());
		if (ARPGCharacterBase* Char = Cast<ARPGCharacterBase>(GetAvatarActorFromActorInfo()))
		{
			Char->PushCombatLog(TEXT("[WarCry] +12 Current ATK, +35% Current Crit (8s) — BaseValue unchanged!"));
		}
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
