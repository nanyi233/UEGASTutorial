#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Demo06Abilities.generated.h"

/**
 * Base Multi-Target Elemental Spell using FGameplayAbilityTargetData_ActorArray
 * and custom FElementalGameplayEffectContext!
 */
UCLASS(Abstract)
class DEMO06_ELEMENTALCOMBAT_API UGA_ElementalSpellBase : public UGameplayAbility
{
	GENERATED_BODY()

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	FGameplayAbilityTargetDataHandle GatherTargetsAsTargetData(AActor* Avatar) const;

	FGameplayTag ElementDamageTag;
	float BaseSpellDamage = 25.f;
	float TargetForwardOffset = 220.f;
	float TargetRadius = 320.f;
	FColor DebugSpellColor = FColor::Orange;
	FString SpellDisplayName = TEXT("Elemental Spell");
};

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API UGA_FireballBurst : public UGA_ElementalSpellBase
{
	GENERATED_BODY()
public:
	UGA_FireballBurst();
};

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API UGA_FrostNova : public UGA_ElementalSpellBase
{
	GENERATED_BODY()
public:
	UGA_FrostNova();
};

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API UGA_ChainLightning : public UGA_ElementalSpellBase
{
	GENERATED_BODY()
public:
	UGA_ChainLightning();
};
