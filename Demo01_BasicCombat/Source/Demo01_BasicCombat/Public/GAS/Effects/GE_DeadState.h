#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_DeadState.generated.h"

/**
 * Infinite GameplayEffect that grants State.Dead to the target using UE 5.8 UTargetTagsGameplayEffectComponent.
 */
UCLASS()
class DEMO01_BASICCOMBAT_API UGE_DeadState : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_DeadState();
};
