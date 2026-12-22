#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_InitAttributes.generated.h"

/**
 * Instant GameplayEffect that initializes MaxHealth, Health, and AttackPower
 * via SetByCaller tags (Data.Init.MaxHealth, Data.Init.AttackPower).
 */
UCLASS()
class DEMO01_BASICCOMBAT_API UGE_InitAttributes : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_InitAttributes();
};
