#include "Core/BasicCombatPlayerController.h"

ABasicCombatPlayerController::ABasicCombatPlayerController()
{
	bShowMouseCursor = false;
}

void ABasicCombatPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
}
