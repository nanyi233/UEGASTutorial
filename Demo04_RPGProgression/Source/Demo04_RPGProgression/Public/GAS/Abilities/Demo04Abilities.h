#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Demo04Abilities.generated.h"

/** Basic RPG Strike (1.0x SkillMultiplier, scales with Character Level) */
UCLASS()
class DEMO04_RPGPROGRESSION_API UGA_RPGStrike : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_RPGStrike();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** Heavy Power Smash (1.8x SkillMultiplier, AoE 200cm, scales with Character Level) */
UCLASS()
class DEMO04_RPGPROGRESSION_API UGA_PowerSmash : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_PowerSmash();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** WarCry Buff (8s Duration: +12 Current AttackPower, +35% Current CritChance without touching BaseValue) */
UCLASS()
class DEMO04_RPGPROGRESSION_API UGA_WarCry : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_WarCry();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
