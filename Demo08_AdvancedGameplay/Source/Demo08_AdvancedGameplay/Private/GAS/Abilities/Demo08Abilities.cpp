#include "GAS/Abilities/Demo08Abilities.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Characters/AdvancedBossCharacter.h"
#include "Characters/AdvancedCharacterBase.h"
#include "Core/Demo08GameplayTags.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GAS/AdvancedEffectContext.h"
#include "GAS/Attributes/AdvancedAttributeSet.h"
#include "GAS/Effects/Demo08Effects.h"

int32 UGA_AdvAttackBase::ExecuteTargetedAttack(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayTag& ElementTag,
	float BaseDamage,
	float StaggerDamage,
	float Offset,
	float Radius,
	const FColor& DebugColor)
{
	UWorld* W = GetWorld();
	AAdvancedCharacterBase* SourceChar = Cast<AAdvancedCharacterBase>(GetAvatarActorFromActorInfo());
	if (!W || !SourceChar) { return 0; }

	const FVector Center = SourceChar->GetActorLocation() + SourceChar->GetActorForwardVector() * Offset;
	DrawDebugSphere(W, Center, Radius, 12, DebugColor, false, 0.35f, 0, 2.f);

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QP; QP.AddIgnoredActor(SourceChar);
	FCollisionObjectQueryParams OP; OP.AddObjectTypesToQuery(ECC_Pawn);

	FGameplayAbilityTargetData_ActorArray* Data = new FGameplayAbilityTargetData_ActorArray();
	TSet<AActor*> Seen;
	if (W->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, OP, FCollisionShape::MakeSphere(Radius), QP))
	{
		for (const FOverlapResult& R : Overlaps)
		{
			AAdvancedCharacterBase* Target = Cast<AAdvancedCharacterBase>(R.GetActor());
			if (Target && !Seen.Contains(Target) && Target->GetTeamId() != SourceChar->GetTeamId() && !Target->IsDead())
			{
				Seen.Add(Target);
				Data->TargetActorArray.Add(Target);
			}
		}
	}

	const int32 HitCount = Data->TargetActorArray.Num();
	FGameplayAbilityTargetDataHandle TDHandle;
	TDHandle.Add(Data);

	if (HitCount > 0)
	{
		FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(UGE_AdvCombatExec::StaticClass(), GetAbilityLevel());
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(Demo08Tags::Data_BaseDamage, BaseDamage);
			Spec.Data->SetSetByCallerMagnitude(Demo08Tags::Data_StaggerDamage, StaggerDamage);
			if (FGameplayEffectContext* RawCtx = const_cast<FGameplayEffectContext*>(Spec.Data->GetEffectContext().Get()))
			{
				if (RawCtx->GetScriptStruct() == FAdvancedEffectContext::StaticStruct())
				{
					static_cast<FAdvancedEffectContext*>(RawCtx)->SetElementTag(ElementTag);
				}
			}
			ApplyGameplayEffectSpecToTarget(Handle, ActorInfo, ActivationInfo, Spec, TDHandle);
		}
	}
	return HitCount;
}

UGA_AdvLightCombo::UGA_AdvLightCombo()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer T; T.AddTag(Demo08Tags::Ability_Adv_Combat); T.AddTag(Demo08Tags::Ability_Adv_LightCombo); SetAssetTags(T);
	ActivationBlockedTags.AddTag(Demo08Tags::State_Dead);
}

void UGA_AdvLightCombo::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo)) { EndAbility(Handle, ActorInfo, ActivationInfo, true, true); return; }

	ComboCounter = (ComboCounter % 3) + 1;
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	const float ATK = ASC ? ASC->GetNumericAttribute(UAdvancedAttributeSet::GetAttackPowerAttribute()) : 28.f;
	const float Dmg = ATK * (ComboCounter == 3 ? 1.5f : 1.0f);
	const float Stagger = (ComboCounter == 3) ? 25.f : 12.f;

	const int32 Hits = ExecuteTargetedAttack(Handle, ActorInfo, ActivationInfo, Demo08Tags::Damage_Element_Physical, Dmg, Stagger, 150.f, 180.f, FColor::Yellow);
	if (Hits > 0 && ASC)
	{
		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_AdvManaRestore::StaticClass(), 1.f, Ctx).Data.Get());
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_AdvFireBurst::UGA_AdvFireBurst()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer T; T.AddTag(Demo08Tags::Ability_Adv_Combat); T.AddTag(Demo08Tags::Ability_Adv_FireBurst); SetAssetTags(T);
	CostGameplayEffectClass = UGE_AdvCostMana20::StaticClass();
	CooldownGameplayEffectClass = UGE_AdvCD_Fire::StaticClass();
	ActivationBlockedTags.AddTag(Demo08Tags::State_Dead);
}

void UGA_AdvFireBurst::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo)) { EndAbility(Handle, ActorInfo, ActivationInfo, true, true); return; }
	ExecuteTargetedAttack(Handle, ActorInfo, ActivationInfo, Demo08Tags::Damage_Element_Fire, 45.f, 22.f, 220.f, 320.f, FColor::Red);
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_AdvFrostWave::UGA_AdvFrostWave()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer T; T.AddTag(Demo08Tags::Ability_Adv_Combat); T.AddTag(Demo08Tags::Ability_Adv_FrostWave); SetAssetTags(T);
	CostGameplayEffectClass = UGE_AdvCostMana20::StaticClass();
	CooldownGameplayEffectClass = UGE_AdvCD_Frost::StaticClass();
	ActivationBlockedTags.AddTag(Demo08Tags::State_Dead);
}

void UGA_AdvFrostWave::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo)) { EndAbility(Handle, ActorInfo, ActivationInfo, true, true); return; }
	ExecuteTargetedAttack(Handle, ActorInfo, ActivationInfo, Demo08Tags::Damage_Element_Ice, 38.f, 24.f, 0.f, 400.f, FColor::Cyan);
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_AdvStormStrike::UGA_AdvStormStrike()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer T; T.AddTag(Demo08Tags::Ability_Adv_Combat); T.AddTag(Demo08Tags::Ability_Adv_StormStrike); SetAssetTags(T);
	CostGameplayEffectClass = UGE_AdvCostMana20::StaticClass();
	CooldownGameplayEffectClass = UGE_AdvCD_Storm::StaticClass();
	ActivationBlockedTags.AddTag(Demo08Tags::State_Dead);
}

void UGA_AdvStormStrike::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo)) { EndAbility(Handle, ActorInfo, ActivationInfo, true, true); return; }
	ExecuteTargetedAttack(Handle, ActorInfo, ActivationInfo, Demo08Tags::Damage_Element_Lightning, 42.f, 24.f, 240.f, 340.f, FColor::Purple);
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_AdvDodgeShield::UGA_AdvDodgeShield()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer T; T.AddTag(Demo08Tags::Ability_Adv_DodgeShield); SetAssetTags(T);
	CostGameplayEffectClass = UGE_AdvCostStamina25::StaticClass();
	CooldownGameplayEffectClass = UGE_AdvCD_Dodge::StaticClass();
	ActivationBlockedTags.AddTag(Demo08Tags::State_Dead);
	CancelAbilitiesWithTag.AddTag(Demo08Tags::Ability_Adv_Combat);
}

void UGA_AdvDodgeShield::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo)) { EndAbility(Handle, ActorInfo, ActivationInfo, true, true); return; }
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	AAdvancedCharacterBase* Char = Cast<AAdvancedCharacterBase>(GetAvatarActorFromActorInfo());
	if (ASC && Char)
	{
		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_AdvDodgeShield::StaticClass(), 1.f, Ctx).Data.Get());
		ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_AdvCleanse::StaticClass(), 1.f, Ctx).Data.Get());
		Char->LaunchCharacter(Char->GetActorForwardVector() * 1100.f + FVector(0.f, 0.f, 110.f), true, true);
		Char->PushCombatLog(TEXT("[Dodge+Shield] Invulnerable 0.45s + +40 Shield + Debuffs Cleansed!"));
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_BossStrike::UGA_BossStrike()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer T; T.AddTag(Demo08Tags::Ability_Boss_Strike); SetAssetTags(T);
	ActivationBlockedTags.AddTag(Demo08Tags::State_Dead);
	ActivationBlockedTags.AddTag(Demo08Tags::State_Boss_Staggered);
}

void UGA_BossStrike::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo)) { EndAbility(Handle, ActorInfo, ActivationInfo, true, true); return; }

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	AAdvancedBossCharacter* Boss = Cast<AAdvancedBossCharacter>(GetAvatarActorFromActorInfo());
	const float ATK = ASC ? ASC->GetNumericAttribute(UAdvancedAttributeSet::GetAttackPowerAttribute()) : 22.f;

	FGameplayTag BossElem = Demo08Tags::Damage_Element_Ice;
	if (Boss && Boss->GetCurrentPhaseIndex() == 2) { BossElem = Demo08Tags::Damage_Element_Lightning; }
	else if (Boss && Boss->GetCurrentPhaseIndex() >= 3) { BossElem = Demo08Tags::Damage_Element_Fire; }

	ExecuteTargetedAttack(Handle, ActorInfo, ActivationInfo, BossElem, ATK, 0.f, 180.f, 260.f, FColor::Orange);
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_BossStaggered::UGA_BossStaggered()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer T; T.AddTag(Demo08Tags::Ability_Boss_Staggered); SetAssetTags(T);

	FAbilityTriggerData Trigger;
	Trigger.TriggerTag = Demo08Tags::Event_Boss_StaggerBreak;
	Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(Trigger);

	ActivationOwnedTags.AddTag(Demo08Tags::State_Boss_Staggered);
	ActivationBlockedTags.AddTag(Demo08Tags::State_Dead);
	CancelAbilitiesWithTag.AddTag(Demo08Tags::Ability_Boss_Strike);
}

void UGA_BossStaggered::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo)) { EndAbility(Handle, ActorInfo, ActivationInfo, true, true); return; }

	if (AAdvancedCharacterBase* Boss = Cast<AAdvancedCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		Boss->PushCombatLog(TEXT("[STAGGER BREAK!] Boss stunned for 4.0s — takes 1.5x vulnerability damage!"));
	}

	if (UAbilityTask_WaitDelay* Delay = UAbilityTask_WaitDelay::WaitDelay(this, 4.0f))
	{
		Delay->OnFinish.AddDynamic(this, &UGA_BossStaggered::OnStaggerRecovered);
		Delay->ReadyForActivation();
		return;
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UGA_BossStaggered::OnStaggerRecovered()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
