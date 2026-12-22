#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Demo08Abilities.generated.h"

UCLASS(Abstract)
class DEMO08_ADVANCEDGAMEPLAY_API UGA_AdvAttackBase : public UGameplayAbility
{
	GENERATED_BODY()
protected:
	int32 ExecuteTargetedAttack(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayTag& ElementTag,
		float BaseDamage,
		float StaggerDamage,
		float Offset,
		float Radius,
		const FColor& DebugColor);
};

/** LMB / 1: Combo melee strike restoring +12 Mana on hit + Stagger buildup */
UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UGA_AdvLightCombo : public UGA_AdvAttackBase
{
	GENERATED_BODY()
public:
	UGA_AdvLightCombo();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	int32 ComboCounter = 0;
};

/** RMB / 2: Multi-Target Fire Burst (20 Mana, 2.5s CD) — Phase 1 Boss Weakness + Melt trigger */
UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UGA_AdvFireBurst : public UGA_AdvAttackBase
{
	GENERATED_BODY()
public:
	UGA_AdvFireBurst();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** Q / 3: 360-degree Frost Wave (20 Mana, 3.0s CD) — Phase 2 Boss Weakness */
UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UGA_AdvFrostWave : public UGA_AdvAttackBase
{
	GENERATED_BODY()
public:
	UGA_AdvFrostWave();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** E / 4: Storm Strike (20 Mana, 3.0s CD) — Phase 3 Boss Weakness + Overload/Superconduct trigger */
UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UGA_AdvStormStrike : public UGA_AdvAttackBase
{
	GENERATED_BODY()
public:
	UGA_AdvStormStrike();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** Shift / 5: Dodge Cancel + 0.45s Invulnerable + +40 Shield + Debuff Cleanse (25 Stamina, 2.5s CD) */
UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UGA_AdvDodgeShield : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_AdvDodgeShield();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** Boss Melee/Elemental Strike Ability */
UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UGA_BossStrike : public UGA_AdvAttackBase
{
	GENERATED_BODY()
public:
	UGA_BossStrike();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** Event-Triggered Boss Stagger Break (Event.Boss.StaggerBreak -> 4s State.Boss.Staggered, 1.5x vuln!) */
UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UGA_BossStaggered : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_BossStaggered();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	UFUNCTION() void OnStaggerRecovered();
};
