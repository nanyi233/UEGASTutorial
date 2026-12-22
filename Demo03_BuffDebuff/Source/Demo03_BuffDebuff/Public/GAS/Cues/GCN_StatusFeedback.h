#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
#include "GCN_StatusFeedback.generated.h"

/**
 * C++ GameplayCueNotify_Static demonstrating GameplayCue visual/debug feedback hooks.
 */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGCN_StatusFeedback : public UGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	UGCN_StatusFeedback();

	virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;
};
