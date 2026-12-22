#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MPCombatGameMode.generated.h"

class AMPCombatCharacter;

UCLASS()
class DEMO07_MULTIPLAYERCOMBAT_API AMPCombatGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AMPCombatGameMode();

	virtual void PostLogin(APlayerController* NewPlayer) override;
	void ServerHandlePlayerKilled(AMPCombatCharacter* Victim, AActor* Killer);
	void ServerRespawnPlayer(AController* ControllerToRespawn);
};
