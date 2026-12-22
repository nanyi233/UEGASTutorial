#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InteractableInterface.generated.h"

class AAdvancedPlayerCharacter;

UINTERFACE(MinimalAPI, Blueprintable)
class UInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

class DEMO08_ADVANCEDGAMEPLAY_API IInteractableInterface
{
	GENERATED_BODY()

public:
	virtual FString GetInteractPrompt() const = 0;
	virtual void Interact(AAdvancedPlayerCharacter* Interactor) = 0;
};
