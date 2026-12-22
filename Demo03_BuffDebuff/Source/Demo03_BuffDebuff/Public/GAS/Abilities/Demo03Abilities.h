#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Demo03Abilities.generated.h"

/** LMB / 1: Melee hit + applies stackable Periodic Poison DoT (up to 5 stacks) */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGA_PoisonStrike : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_PoisonStrike();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** RMB / 2: AoE Frost Blast applying 5s Slow (-180 MoveSpeed) */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGA_FrostSlow : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_FrostSlow();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** Q / 3: Grants +60 Shield + 8s Battle Fury (+15 AttackPower) */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGA_ArcaneShield : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_ArcaneShield();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** E / 4: Purges all Debuffs (RemoveOtherGE) + grants 4s Debuff Immunity (ImmunityGE) */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGA_CleanseWard : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_CleanseWard();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
