#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "CombatGASComponent.generated.h"

UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UCombatGASComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	bool AbilityInputTagPressed(const FGameplayTag& InputTag);
	bool GetCooldownRemainingByTag(const FGameplayTag& CooldownTag, float& OutRemaining, float& OutTotal) const;
};
