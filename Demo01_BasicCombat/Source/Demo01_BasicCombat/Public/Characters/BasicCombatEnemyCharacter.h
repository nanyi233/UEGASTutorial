#pragma once

#include "CoreMinimal.h"
#include "Characters/BasicCombatCharacterBase.h"
#include "BasicCombatEnemyCharacter.generated.h"

/**
 * Demo01 Enemy Character:
 * - Crimson combatant controlled via lightweight timer-driven AI (no Tick polling)
 * - Chases the player when inside AggroRange and activates the exact same GAS UGA_BasicMeleeAttack
 */
UCLASS()
class DEMO01_BASICCOMBAT_API ABasicCombatEnemyCharacter : public ABasicCombatCharacterBase
{
	GENERATED_BODY()

public:
	ABasicCombatEnemyCharacter();

	void SetEnemyIndex(int32 InIndex);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void HandleOutOfHealth(AActor* KillerActor) override;

	void UpdateEnemyAI();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float AggroRange = 1400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float PreferredAttackDistance = 175.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float AttackInterval = 1.6f;

	FTimerHandle AIUpdateTimerHandle;
	float LastAttackTime = -10.f;
};
