#pragma once

#include "CoreMinimal.h"
#include "Characters/RPGCharacterBase.h"
#include "RPGEnemyCharacter.generated.h"

UCLASS()
class DEMO04_RPGPROGRESSION_API ARPGEnemyCharacter : public ARPGCharacterBase
{
	GENERATED_BODY()
public:
	ARPGEnemyCharacter();
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GrantAbilities() override;
	virtual void HandleOutOfHealth(AActor* KillerActor) override;
	void UpdateAI();

	FTimerHandle AITimerHandle;
	float LastAttackTime = -10.f;
};
