#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ComboCombatGameMode.generated.h"

class AComboCharacterBase;
class AComboEnemyCharacter;

UENUM(BlueprintType)
enum class EDemo05MatchState : uint8
{
	InProgress,
	Victory,
	Defeat
};

UCLASS()
class DEMO05_COMBOCOMBAT_API AComboCombatGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AComboCombatGameMode();
	virtual void BeginPlay() override;

	void NotifyCharacterDied(AComboCharacterBase* DeadChar);
	void AddCombatLogEntry(const FString& Entry);
	void RestartCombat();

	EDemo05MatchState GetMatchState() const { return MatchState; }
	int32 GetTotalEnemies() const { return TotalEnemies; }
	int32 GetAliveEnemies() const { return AliveEnemies; }
	const TArray<FString>& GetCombatLog() const { return CombatLog; }

protected:
	void EnsureEnemies();
	EDemo05MatchState MatchState = EDemo05MatchState::InProgress;
	int32 TotalEnemies = 0;
	int32 AliveEnemies = 0;
	TArray<TWeakObjectPtr<AComboEnemyCharacter>> TrackedEnemies;
	TArray<FString> CombatLog;
};
