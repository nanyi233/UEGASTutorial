#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RPGGameMode.generated.h"

class ARPGCharacterBase;
class ARPGEnemyCharacter;

UENUM(BlueprintType)
enum class EDemo04MatchState : uint8
{
	InProgress,
	Victory,
	Defeat
};

UCLASS()
class DEMO04_RPGPROGRESSION_API ARPGGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARPGGameMode();
	virtual void BeginPlay() override;

	void NotifyCharacterDied(ARPGCharacterBase* DeadChar);
	void AddCombatLogEntry(const FString& Entry);
	void RestartCombat();

	EDemo04MatchState GetMatchState() const { return MatchState; }
	int32 GetCurrentWave() const { return CurrentWave; }
	int32 GetTotalWaves() const { return TotalWaves; }
	int32 GetAliveEnemies() const { return AliveEnemies; }
	const TArray<FString>& GetCombatLog() const { return CombatLog; }

protected:
	void SpawnWave(int32 WaveNumber);

	EDemo04MatchState MatchState = EDemo04MatchState::InProgress;
	int32 CurrentWave = 0;
	int32 TotalWaves = 3;
	int32 AliveEnemies = 0;
	TArray<TWeakObjectPtr<ARPGEnemyCharacter>> WaveEnemies;
	TArray<FString> CombatLog;
};
