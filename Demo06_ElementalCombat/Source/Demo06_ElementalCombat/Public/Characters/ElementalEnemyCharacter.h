#pragma once

#include "CoreMinimal.h"
#include "Characters/ElementalCharacterBase.h"
#include "ElementalEnemyCharacter.generated.h"

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API AElementalEnemyCharacter : public AElementalCharacterBase
{
	GENERATED_BODY()
public:
	AElementalEnemyCharacter();
	void SetEnemyIndex(int32 Idx);
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GrantAbilities() override;
	virtual void HandleOutOfHealth(AActor* KillerActor) override;
	void UpdateAI();

	FTimerHandle AITimerHandle;
	float LastCastTime = -10.f;
};
