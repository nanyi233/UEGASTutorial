#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BuffDebuffGameMode.generated.h"

class ABuffDebuffCharacterBase;
class ABuffDebuffEnemyCharacter;

UENUM(BlueprintType)
enum class EDemo03MatchState : uint8
{
	InProgress,
	Victory,
	Defeat
};

UCLASS()
class DEMO03_BUFFDEBUFF_API ABuffDebuffGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABuffDebuffGameMode();
	virtual void BeginPlay() override;

	void NotifyCharacterDied(ABuffDebuffCharacterBase* DeadChar);
	void AddCombatLogEntry(const FString& Entry);
	void RestartCombat();

	EDemo03MatchState GetMatchState() const { return MatchState; }
	int32 GetTotalEnemies() const { return TotalEnemies; }
	int32 GetAliveEnemies() const { return AliveEnemies; }
	const TArray<FString>& GetCombatLog() const { return CombatLog; }

protected:
	void EnsureEnemies();
	EDemo03MatchState MatchState = EDemo03MatchState::InProgress;
	int32 TotalEnemies = 0;
	int32 AliveEnemies = 0;
	TArray<TWeakObjectPtr<ABuffDebuffEnemyCharacter>> TrackedEnemies;
	TArray<FString> CombatLog;
};
