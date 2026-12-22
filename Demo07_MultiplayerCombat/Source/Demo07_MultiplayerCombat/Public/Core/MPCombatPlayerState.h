#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "AbilitySystemInterface.h"
#include "MPCombatPlayerState.generated.h"

class UAbilitySystemComponent;
class UMPCombatAttributeSet;

/**
 * Multiplayer GAS PlayerState:
 * - Owns AbilitySystemComponent (ReplicationMode::Mixed) and UMPCombatAttributeSet
 * - Persists across character death & respawn (scores + ASC survive!)
 * - Uses high NetUpdateFrequency (100 Hz) for responsive GAS attribute/tag replication
 */
UCLASS()
class DEMO07_MULTIPLAYERCOMBAT_API AMPCombatPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AMPCombatPlayerState();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UMPCombatAttributeSet* GetAttributeSet() const { return AttributeSet; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "Score") int32 GetKillCount() const { return KillCount; }
	UFUNCTION(BlueprintCallable, Category = "Score") int32 GetDeathCount() const { return DeathCount; }

	void ServerAddKill();
	void ServerAddDeath();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UMPCombatAttributeSet> AttributeSet;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Score")
	int32 KillCount = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Score")
	int32 DeathCount = 0;
};
