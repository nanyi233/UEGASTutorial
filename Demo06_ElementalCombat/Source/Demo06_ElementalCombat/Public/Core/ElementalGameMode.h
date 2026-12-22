#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ElementalGameMode.generated.h"

class AElementalCharacterBase;
class AElementalEnemyCharacter;

UENUM(BlueprintType)
enum class EDemo06MatchState : uint8
{
	InProgress,
	Victory,
	Defeat
};

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API AElementalGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AElementalGameMode();
	virtual void BeginPlay() override;
	void NotifyCharacterDied(AElementalCharacterBase* DeadChar);
	void AddCombatLogEntry(const FString& Entry);
	void RestartCombat();

	EDemo06MatchState GetMatchState() const { return MatchState; }
	int32 GetTotalEnemies() const { return TotalEnemies; }
	int32 GetAliveEnemies() const { return AliveEnemies; }
	const TArray<FString>& GetCombatLog() const { return CombatLog; }

protected:
	void EnsureEnemies();
	EDemo06MatchState MatchState = EDemo06MatchState::InProgress;
	int32 TotalEnemies = 0;
	int32 AliveEnemies = 0;
	TArray<TWeakObjectPtr<AElementalEnemyCharacter>> TrackedEnemies;
	TArray<FString> CombatLog;
};
