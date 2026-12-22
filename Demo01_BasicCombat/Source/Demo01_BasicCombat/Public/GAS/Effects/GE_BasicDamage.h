#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_BasicDamage.generated.h"

/**
 * Instant GameplayEffect that adds SetByCaller(Data.Damage) to the IncomingDamage Meta Attribute.
 */
UCLASS()
class DEMO01_BASICCOMBAT_API UGE_BasicDamage : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_BasicDamage();
};
