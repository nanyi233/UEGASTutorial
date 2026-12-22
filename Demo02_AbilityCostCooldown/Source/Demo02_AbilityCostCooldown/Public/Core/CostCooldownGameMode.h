#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CostCooldownGameMode.generated.h"

class ACostCooldownCharacterBase;
class ACostCooldownEnemyCharacter;

UENUM(BlueprintType)
enum class EDemo02MatchState : uint8
{
	InProgress,
	Victory,
	Defeat
};

UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API ACostCooldownGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACostCooldownGameMode();
	virtual void BeginPlay() override;

	void NotifyCharacterDied(ACostCooldownCharacterBase* DeadChar);
	void AddCombatLogEntry(const FString& Entry);
	void RestartCombat();

	EDemo02MatchState GetMatchState() const { return MatchState; }
	int32 GetTotalEnemies() const { return TotalEnemies; }
	int32 GetAliveEnemies() const { return AliveEnemies; }
	const TArray<FString>& GetCombatLog() const { return CombatLog; }

protected:
	void EnsureEnemies();

	EDemo02MatchState MatchState = EDemo02MatchState::InProgress;
	int32 TotalEnemies = 0;
	int32 AliveEnemies = 0;
	TArray<TWeakObjectPtr<ACostCooldownEnemyCharacter>> TrackedEnemies;
	TArray<FString> CombatLog;
};
