#include "GAS/Abilities/Demo06Abilities.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Characters/ElementalCharacterBase.h"
#include "Core/Demo06GameplayTags.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GAS/Effects/Demo06Effects.h"
#include "GAS/ElementalEffectContext.h"

FGameplayAbilityTargetDataHandle UGA_ElementalSpellBase::GatherTargetsAsTargetData(AActor* Avatar) const
{
	FGameplayAbilityTargetDataHandle DataHandle;
	UWorld* W = GetWorld();
	AElementalCharacterBase* SourceChar = Cast<AElementalCharacterBase>(Avatar);
	if (!W || !SourceChar) { return DataHandle; }

	const FVector Center = SourceChar->GetActorLocation() + SourceChar->GetActorForwardVector() * TargetForwardOffset;
	DrawDebugSphere(W, Center, TargetRadius, 14, DebugSpellColor, false, 0.35f, 0, 2.f);

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QP; QP.AddIgnoredActor(SourceChar);
	FCollisionObjectQueryParams OP; OP.AddObjectTypesToQuery(ECC_Pawn);

	FGameplayAbilityTargetData_ActorArray* ActorArrayData = new FGameplayAbilityTargetData_ActorArray();
	TSet<AActor*> Seen;

	if (W->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, OP, FCollisionShape::MakeSphere(TargetRadius), QP))
	{
		for (const FOverlapResult& R : Overlaps)
		{
			AElementalCharacterBase* Target = Cast<AElementalCharacterBase>(R.GetActor());
			if (Target && !Seen.Contains(Target) && Target->GetTeamId() != SourceChar->GetTeamId() && !Target->IsDead())
			{
				Seen.Add(Target);
				ActorArrayData->TargetActorArray.Add(Target);
			}
		}
	}

	DataHandle.Add(ActorArrayData);
	return DataHandle;
}

void UGA_ElementalSpellBase::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	AElementalCharacterBase* SourceChar = Cast<AElementalCharacterBase>(GetAvatarActorFromActorInfo());
	if (!SourceASC || !SourceChar)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FGameplayAbilityTargetDataHandle TargetData = GatherTargetsAsTargetData(SourceChar);

	// MakeOutgoingGameplayEffectSpec allocates our custom FElementalGameplayEffectContext via UElementalAbilitySystemGlobals!
	FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(UGE_ElementalDamageExec::StaticClass(), GetAbilityLevel());
	if (SpecHandle.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(Demo06Tags::Data_BaseDamage, BaseSpellDamage);
		if (FGameplayEffectContext* RawCtx = const_cast<FGameplayEffectContext*>(SpecHandle.Data->GetEffectContext().Get()))
		{
			if (RawCtx->GetScriptStruct() == FElementalGameplayEffectContext::StaticStruct())
			{
				static_cast<FElementalGameplayEffectContext*>(RawCtx)->SetElementTag(ElementDamageTag);
			}
		}

		// Authentic GAS Multi-Target Application via TargetDataHandle!
		TArray<FActiveGameplayEffectHandle> AppliedHandles = ApplyGameplayEffectSpecToTarget(Handle, ActorInfo, ActivationInfo, SpecHandle, TargetData);

		const int32 TargetCount = TargetData.Num() > 0 ? TargetData.Get(0)->GetActors().Num() : 0;
		SourceChar->PushCombatLog(FString::Printf(TEXT("[%s] TargetData hit %d target(s) (%s)"),
			*SpellDisplayName, TargetCount, *ElementDamageTag.ToString()));
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_FireballBurst::UGA_FireballBurst()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer T; T.AddTag(Demo06Tags::Ability_Element_Fireball); SetAssetTags(T);
	ActivationBlockedTags.AddTag(Demo06Tags::State_Dead);
	ElementDamageTag = Demo06Tags::Damage_Element_Fire;
	BaseSpellDamage = 30.f;
	TargetForwardOffset = 220.f;
	TargetRadius = 300.f;
	DebugSpellColor = FColor::Red;
	SpellDisplayName = TEXT("FireballBurst");
}

UGA_FrostNova::UGA_FrostNova()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer T; T.AddTag(Demo06Tags::Ability_Element_FrostNova); SetAssetTags(T);
	ActivationBlockedTags.AddTag(Demo06Tags::State_Dead);
	ElementDamageTag = Demo06Tags::Damage_Element_Ice;
	BaseSpellDamage = 20.f;
	TargetForwardOffset = 0.f; // 360-degree Nova centered on caster
	TargetRadius = 420.f;
	DebugSpellColor = FColor::Cyan;
	SpellDisplayName = TEXT("FrostNova");
}

UGA_ChainLightning::UGA_ChainLightning()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	FGameplayTagContainer T; T.AddTag(Demo06Tags::Ability_Element_ChainLightning); SetAssetTags(T);
	ActivationBlockedTags.AddTag(Demo06Tags::State_Dead);
	ElementDamageTag = Demo06Tags::Damage_Element_Lightning;
	BaseSpellDamage = 24.f;
	TargetForwardOffset = 260.f;
	TargetRadius = 380.f;
	DebugSpellColor = FColor::Purple;
	SpellDisplayName = TEXT("ChainLightning");
}
