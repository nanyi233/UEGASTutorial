#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayEffectTypes.h"
#include "CostCooldownCharacterBase.generated.h"

class UCostCooldownASC;
class UCostCooldownAttributeSet;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API ACostCooldownCharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ACostCooldownCharacterBase();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintCallable, Category = "GAS")
	UCostCooldownASC* GetCostCooldownASC() const { return AbilitySystemComponent; }

	UFUNCTION(BlueprintCallable, Category = "GAS")
	UCostCooldownAttributeSet* GetAttributeSet() const { return AttributeSet; }

	bool IsDead() const;
	int32 GetTeamId() const { return TeamId; }
	FString GetDisplayName() const { return CharacterDisplayName; }

	void PlayActionTint(const FLinearColor& Tint);
	void ResetActionTint();
	void PushCombatLog(const FString& Message);

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void InitializeGAS();
	virtual void GrantCharacterAbilities();
	void HandleHealthChanged(const FOnAttributeChangeData& Data);
	void HandleDamageTaken(AActor* InstigatorActor, float DamageAmount, float RemainingHP);
	virtual void HandleOutOfHealth(AActor* KillerActor);
	void HandleAbilityRejected(FGameplayTag InputTag, FString Reason);

	void TriggerHitFlash();
	void ClearHitFlash();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UCostCooldownASC> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UCostCooldownAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BodyDynamicMat;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> WeaponDynamicMat;

	float DefaultMaxHealth = 120.f;
	float DefaultMaxMana = 100.f;
	float DefaultMaxStamina = 100.f;
	float DefaultAttackPower = 22.f;
	int32 TeamId = 0;
	FString CharacterDisplayName = TEXT("Combatant");
	FLinearColor BaseBodyColor = FLinearColor(0.15f, 0.55f, 0.95f, 1.f);
	FLinearColor BaseWeaponColor = FLinearColor(0.85f, 0.88f, 0.95f, 1.f);

	bool bGASInitialized = false;
	bool bDeathHandled = false;
	FTimerHandle HitFlashTimerHandle;
};
