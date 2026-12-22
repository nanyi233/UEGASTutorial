#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BasicCombatGameMode.generated.h"

class ABasicCombatCharacterBase;
class ABasicCombatEnemyCharacter;

UENUM(BlueprintType)
enum class EBasicCombatMatchState : uint8
{
	InProgress,
	Victory,
	Defeat
};

/**
 * Demo01 GameMode:
 * - Tracks enemies in the arena (auto-spawns 3 enemies if none are placed in the map)
 * - Drives Victory (all enemies defeated) and Defeat (player defeated) states
 * - Maintains a live GAS combat event log displayed on HUD
 */
UCLASS()
class DEMO01_BASICCOMBAT_API ABasicCombatGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABasicCombatGameMode();

	virtual void BeginPlay() override;

	void NotifyCharacterDied(ABasicCombatCharacterBase* DeadCharacter);
	void RegisterEnemy(ABasicCombatEnemyCharacter* Enemy);
	void AddCombatLogEntry(const FString& Entry);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void RestartCombat();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	EBasicCombatMatchState GetCombatMatchState() const { return CombatMatchState; }

	UFUNCTION(BlueprintCallable, Category = "Combat")
	int32 GetTotalEnemies() const { return TotalEnemies; }

	UFUNCTION(BlueprintCallable, Category = "Combat")
	int32 GetAliveEnemies() const { return AliveEnemies; }

	const TArray<FString>& GetCombatLog() const { return CombatLog; }

protected:
	void EnsureArenaEnemies();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	TSubclassOf<ABasicCombatEnemyCharacter> EnemyClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	int32 DefaultEnemyCount = 3;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	EBasicCombatMatchState CombatMatchState = EBasicCombatMatchState::InProgress;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	int32 TotalEnemies = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	int32 AliveEnemies = 0;

	UPROPERTY()
	TArray<TWeakObjectPtr<ABasicCombatEnemyCharacter>> TrackedEnemies;

	TArray<FString> CombatLog;
};
