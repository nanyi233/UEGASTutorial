#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AdvancedGameMode.generated.h"

class AAdvancedCharacterBase;
class AAdvancedBossCharacter;

UENUM(BlueprintType)
enum class EAdvMatchState : uint8
{
	InProgress,
	Victory,
	Defeat
};

UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API AAdvancedGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AAdvancedGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "Match")
	void RestartCombat();

	void AddCombatLogEntry(const FString& Entry);
	const TArray<FString>& GetCombatLog() const { return CombatLog; }

	void RecordPlayerDamage(float Amount, bool bTriggeredReaction, bool bHitWeakness);
	void RecordBossStaggerBreak();
	void NotifyCharacterDied(AAdvancedCharacterBase* DeadChar);

	EAdvMatchState GetMatchState() const { return MatchState; }
	AAdvancedBossCharacter* GetActiveBoss() const;
	bool IsVillageMode() const { return bVillageExplorationMode; }
	FString GetZoneNameForLocation(const FVector& Loc) const;

	float GetTotalDamageDealt() const { return TotalDamageDealt; }
	int32 GetReactionsTriggered() const { return ReactionsTriggered; }
	int32 GetWeaknessHits() const { return WeaknessHits; }
	int32 GetBossStaggerBreaks() const { return BossStaggerBreaks; }
	float GetBattleDuration() const;

protected:
	void EnsureBossSpawned();

	bool bVillageExplorationMode = false;
	EAdvMatchState MatchState = EAdvMatchState::InProgress;
	float MatchStartTime = 0.f;
	float MatchEndTime = 0.f;

	float TotalDamageDealt = 0.f;
	int32 ReactionsTriggered = 0;
	int32 WeaknessHits = 0;
	int32 BossStaggerBreaks = 0;

	TWeakObjectPtr<AAdvancedBossCharacter> ActiveBoss;
	TArray<FString> CombatLog;

	// Optional CLI-only (-AutoTourBenchmark) real GPU screenshot & FPS benchmark runner
	bool bRunAutoTour = false;
	int32 TourStage = 0;
	float TourTimer = 0.f;
	TArray<float> RecordedFrameTimes;
};
