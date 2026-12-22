#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "CostCooldownASC.generated.h"

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnAbilityActivationRejected, FGameplayTag /*InputTag*/, FString /*Reason*/);

/**
 * Custom ASC for Demo02:
 * - Tag-based Ability Input Routing using UE 5.8 Spec.GetDynamicSpecSourceTags()
 * - Cooldown remaining/total query via FGameplayEffectQuery
 * - Human-readable activation rejection diagnostics (Cost vs Cooldown vs Tag Block)
 */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UCostCooldownASC : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	FGameplayAbilitySpecHandle GiveAbilityWithInputTag(TSubclassOf<UGameplayAbility> AbilityClass, const FGameplayTag& InputTag, int32 Level = 1);

	bool AbilityInputTagPressed(const FGameplayTag& InputTag);

	void CancelAbilitiesByAbilityTag(const FGameplayTag& AbilityTag);

	bool GetCooldownRemainingByTag(const FGameplayTag& CooldownTag, float& OutTimeRemaining, float& OutTotalDuration) const;

	FOnAbilityActivationRejected OnAbilityActivationRejected;
};
