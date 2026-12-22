#pragma once

#include "CoreMinimal.h"
#include "Characters/CostCooldownCharacterBase.h"
#include "CostCooldownEnemyCharacter.generated.h"

UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API ACostCooldownEnemyCharacter : public ACostCooldownCharacterBase
{
	GENERATED_BODY()

public:
	ACostCooldownEnemyCharacter();
	void SetEnemyIndex(int32 InIndex);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GrantCharacterAbilities() override;
	virtual void HandleOutOfHealth(AActor* KillerActor) override;

	void UpdateAI();

	FTimerHandle AITimerHandle;
	float LastAttackTime = -10.f;
};
