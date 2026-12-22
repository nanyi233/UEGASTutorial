#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayEffectTypes.h"
#include "BuffDebuffCharacterBase.generated.h"

class UAbilitySystemComponent;
class UBuffDebuffAttributeSet;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class DEMO03_BUFFDEBUFF_API ABuffDebuffCharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ABuffDebuffCharacterBase();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UBuffDebuffAttributeSet* GetAttributeSet() const { return AttributeSet; }

	bool IsDead() const;
	int32 GetTeamId() const { return TeamId; }
	FString GetDisplayName() const { return CharacterDisplayName; }
	int32 GetPoisonStackCount() const;
	int32 GetGameplayCueTriggerCount() const { return GameplayCueTriggerCount; }

	void OnGameplayCueVisualFeedback(const FGameplayTag& CueTag);
	void PushCombatLog(const FString& Msg);
	bool TryActivateSkillByTag(const FGameplayTag& AbilityTag);

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void InitializeGAS();
	virtual void GrantAbilities();
	void HandleMoveSpeedChanged(const FOnAttributeChangeData& Data);
	void HandleDamageResolved(AActor* InstigatorActor, float ShieldAbsorbed, float HealthDmg, float RemainingHP);
	virtual void HandleOutOfHealth(AActor* KillerActor);
	void RestoreBodyColor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UBuffDebuffAttributeSet> AttributeSet;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals") TObjectPtr<UStaticMeshComponent> BodyMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals") TObjectPtr<UStaticMeshComponent> HeadMesh;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BodyDynamicMat;

	int32 TeamId = 0;
	FString CharacterDisplayName = TEXT("Combatant");
	FLinearColor BaseBodyColor = FLinearColor(0.15f, 0.55f, 0.95f, 1.f);
	bool bApplyInfiniteVigor = false;
	bool bGASInitialized = false;
	bool bDeathHandled = false;
	int32 GameplayCueTriggerCount = 0;
	FTimerHandle CueFlashTimerHandle;
};
