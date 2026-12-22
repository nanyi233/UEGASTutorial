#pragma once

#include "CoreMinimal.h"
#include "Characters/AdvancedCharacterBase.h"
#include "CorruptedSentinelCharacter.generated.h"

/**
 * Castle Road Patrol Enemy (Subclasses existing Demo08 AAdvancedCharacterBase):
 * Uses 100% of Demo08's GAS Combat Pipeline (Elemental Reactions, ExecCalc, Stagger, Death)
 * and awards Gold + advances Captain Rowan's "Clear the Castle Road" village quest!
 */
UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API ACorruptedSentinelCharacter : public AAdvancedCharacterBase
{
	GENERATED_BODY()

public:
	ACorruptedSentinelCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupCharacterGAS() override;
	virtual void HandleOutOfHealth(AActor* KillerActor) override;
	void UpdatePatrolAI();

	FVector HomeLocation = FVector::ZeroVector;
	FTimerHandle SentinelAITimer;
	float LastAttackTime = -10.f;
};
