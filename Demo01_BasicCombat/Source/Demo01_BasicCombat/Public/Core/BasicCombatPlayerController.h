#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BasicCombatPlayerController.generated.h"

UCLASS()
class DEMO01_BASICCOMBAT_API ABasicCombatPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ABasicCombatPlayerController();

protected:
	virtual void BeginPlay() override;
};
