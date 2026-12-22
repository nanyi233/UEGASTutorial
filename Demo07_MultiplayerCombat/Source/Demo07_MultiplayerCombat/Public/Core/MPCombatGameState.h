#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "MPCombatGameState.generated.h"

UENUM(BlueprintType)
enum class EDemo07MatchState : uint8
{
	InProgress,
	MatchOver
};

UCLASS()
class DEMO07_MULTIPLAYERCOMBAT_API AMPCombatGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AMPCombatGameState();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match") EDemo07MatchState CombatMatchState = EDemo07MatchState::InProgress;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match") int32 TargetKills = 3;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match") FString WinningPlayerName;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match") FString LastServerEvent = TEXT("Waiting for combatants...");
};
