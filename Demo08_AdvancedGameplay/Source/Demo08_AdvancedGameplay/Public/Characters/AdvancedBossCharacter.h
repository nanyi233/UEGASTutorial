#pragma once

#include "CoreMinimal.h"
#include "Characters/AdvancedCharacterBase.h"
#include "Data/AbilitySetDataAsset.h"
#include "AdvancedBossCharacter.generated.h"

/**
 * Data-Driven 3-Phase Boss Character:
 * - Reads UBossPhaseDataAsset (MaxHealth, StaggerGauge, 3 Phase thresholds, Weaknesses, Shields)
 * - Automatically transitions Phase 1 -> Phase 2 (<=65% HP) -> Phase 3 (<=30% HP) via Health attribute delegate!
 * - Supports Event-Triggered Stagger Break (UGA_BossStaggered) when StaggerGauge fills!
 */
UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API AAdvancedBossCharacter : public AAdvancedCharacterBase
{
	GENERATED_BODY()
public:
	AAdvancedBossCharacter();

	int32 GetCurrentPhaseIndex() const { return CurrentPhaseIndex; }
	FString GetCurrentPhaseTitle() const { return CurrentPhaseTitle; }
	FGameplayTag GetCurrentWeakElement() const { return CurrentWeakElement; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupCharacterGAS() override;
	virtual void HandleDamageResolved(AActor* InstigatorActor, float TotalDmg, FGameplayTag ReactionTag, bool bHitWeakness, float RemainingHP) override;
	virtual void HandleOutOfHealth(AActor* KillerActor) override;

	void EnterPhase(const FBossPhaseConfig& PhaseCfg);
	void EvaluatePhaseTransition();
	void HandleStaggerBreak();
	void UpdateBossAI();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Data")
	TObjectPtr<UBossPhaseDataAsset> BossConfigAsset;

	int32 CurrentPhaseIndex = 0;
	FString CurrentPhaseTitle;
	FGameplayTag CurrentWeakElement;
	FGameplayTag CurrentPhaseTag;

	FTimerHandle AITimerHandle;
	float LastStrikeTime = -10.f;
};
