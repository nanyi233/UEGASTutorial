#pragma once

#include "CoreMinimal.h"
#include "Characters/BuffDebuffCharacterBase.h"
#include "BuffDebuffEnemyCharacter.generated.h"

UCLASS()
class DEMO03_BUFFDEBUFF_API ABuffDebuffEnemyCharacter : public ABuffDebuffCharacterBase
{
	GENERATED_BODY()

public:
	ABuffDebuffEnemyCharacter();
	void SetEnemyIndex(int32 InIndex);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GrantAbilities() override;
	virtual void HandleOutOfHealth(AActor* KillerActor) override;
	void UpdateAI();

	FTimerHandle AITimerHandle;
	float LastActionTime = -10.f;
	int32 ActionCycle = 0;
};
