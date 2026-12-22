#include "GAS/Abilities/Demo07Abilities.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Characters/MPCombatCharacter.h"
#include "Core/Demo07GameplayTags.h"
#include "Demo07_MultiplayerCombat.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GAS/Effects/Demo07Effects.h"

UGA_MPPredictedBolt::UGA_MPPredictedBolt()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	FGameplayTagContainer T; T.AddTag(Demo07Tags::Ability_MP_PredictedBolt); SetAssetTags(T);
	CostGameplayEffectClass = UGE_MPCost_Bolt::StaticClass();
	ActivationBlockedTags.AddTag(Demo07Tags::State_Dead);
}

void UGA_MPPredictedBolt::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AMPCombatCharacter* SourceChar = Cast<AMPCombatCharacter>(GetAvatarActorFromActorInfo());
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	UWorld* W = GetWorld();

	// Both Client (predicted) & Server show visual trace feedback
	if (SourceChar && W)
	{
		const FVector Start = SourceChar->GetActorLocation() + FVector(0.f, 0.f, 40.f);
		const FVector End = Start + SourceChar->GetActorForwardVector() * 700.f;
		DrawDebugLine(W, Start, End, HasAuthority(&ActivationInfo) ? FColor::Red : FColor::Cyan, false, 0.35f, 0, 3.f);
	}

	// STRICT SERVER AUTHORITY for hit adjudication & damage application!
	if (HasAuthority(&ActivationInfo) && SourceChar && SourceASC && W)
	{
		const FVector Center = SourceChar->GetActorLocation() + SourceChar->GetActorForwardVector() * 320.f;
		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams QP; QP.AddIgnoredActor(SourceChar);
		FCollisionObjectQueryParams OP; OP.AddObjectTypesToQuery(ECC_Pawn);

		if (W->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, OP, FCollisionShape::MakeSphere(320.f), QP))
		{
			TSet<AActor*> Seen;
			for (const FOverlapResult& R : Overlaps)
			{
				AActor* HitActor = R.GetActor();
				if (!HitActor || Seen.Contains(HitActor)) { continue; }
				Seen.Add(HitActor);

				UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor);
				if (!TargetASC || TargetASC->HasMatchingGameplayTag(Demo07Tags::State_Dead)) { continue; }

				FGameplayEffectContextHandle Ctx = SourceASC->MakeEffectContext();
				Ctx.AddInstigator(SourceChar, SourceChar);
				Ctx.AddSourceObject(this);

				FGameplayEffectSpecHandle DmgSpec = SourceASC->MakeOutgoingSpec(UGE_MPDamage::StaticClass(), 1.f, Ctx);
				DmgSpec.Data->SetSetByCallerMagnitude(Demo07Tags::Data_Damage, 35.f);
				SourceASC->ApplyGameplayEffectSpecToTarget(*DmgSpec.Data.Get(), TargetASC);

				FGameplayCueParameters CueParams(Ctx);
				CueParams.Location = HitActor->GetActorLocation();
				TargetASC->ExecuteGameplayCue(Demo07Tags::GameplayCue_MP_Impact, CueParams);
			}
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_MPPredictedDash::UGA_MPPredictedDash()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	FGameplayTagContainer T; T.AddTag(Demo07Tags::Ability_MP_PredictedDash); SetAssetTags(T);
	CostGameplayEffectClass = UGE_MPCost_Dash::StaticClass();
	CooldownGameplayEffectClass = UGE_MPCooldown_Dash::StaticClass();
	ActivationBlockedTags.AddTag(Demo07Tags::State_Dead);
}

void UGA_MPPredictedDash::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	if (AMPCombatCharacter* Char = Cast<AMPCombatCharacter>(GetAvatarActorFromActorInfo()))
	{
		Char->LaunchCharacter(Char->GetActorForwardVector() * 1100.f + FVector(0.f, 0.f, 110.f), true, true);
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_MPServerHeal::UGA_MPServerHeal()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	FGameplayTagContainer T; T.AddTag(Demo07Tags::Ability_MP_ServerHeal); SetAssetTags(T);
	CostGameplayEffectClass = UGE_MPCost_Heal::StaticClass();
	CooldownGameplayEffectClass = UGE_MPCooldown_Heal::StaticClass();
	ActivationBlockedTags.AddTag(Demo07Tags::State_Dead);
}

void UGA_MPServerHeal::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	if (HasAuthority(&ActivationInfo))
	{
		if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
		{
			FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
			ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_MPHeal::StaticClass(), 1.f, Ctx).Data.Get());
			UE_LOG(LogDemo07GAS, Log, TEXT("[ServerOnly Heal] %s healed +40 HP on Server"), *GetNameSafe(GetAvatarActorFromActorInfo()));
		}
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
