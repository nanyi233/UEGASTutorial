#pragma once

#include "CoreMinimal.h"
#include "Characters/ComboCharacterBase.h"
#include "ComboEnemyCharacter.generated.h"

UCLASS()
class DEMO05_COMBOCOMBAT_API AComboEnemyCharacter : public AComboCharacterBase
{
	GENERATED_BODY()
public:
	AComboEnemyCharacter();
	void SetEnemyIndex(int32 InIndex);
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GrantAbilities() override;
	virtual void HandleOutOfHealth(AActor* KillerActor) override;
	void UpdateAI();

	FTimerHandle AITimerHandle;
	float LastAttackTime = -10.f;
};
