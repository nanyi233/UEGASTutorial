#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayEffectTypes.h"
#include "BasicCombatCharacterBase.generated.h"

class UAbilitySystemComponent;
class UBasicCombatAttributeSet;
class UGameplayAbility;
class UGameplayEffect;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Shared GAS Combat Character Base for Demo01:
 * - Owns AbilitySystemComponent & BasicCombatAttributeSet
 * - Initializes ASC & Attributes via UGE_InitAttributes
 * - Grants default GameplayAbilities on Authority
 * - Handles death via UGE_DeadState (State.Dead tag) and notifies GameMode
 * - Uses Engine BasicShapes + Dynamic Material Instances for clear visual feedback without external assets
 */
UCLASS()
class DEMO01_BASICCOMBAT_API ABasicCombatCharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ABasicCombatCharacterBase();

	// IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintCallable, Category = "GAS")
	UBasicCombatAttributeSet* GetAttributeSet() const { return AttributeSet; }

	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool IsDead() const;

	UFUNCTION(BlueprintCallable, Category = "Combat")
	int32 GetTeamId() const { return TeamId; }

	UFUNCTION(BlueprintCallable, Category = "Combat")
	FString GetDisplayName() const { return CharacterDisplayName; }

	UFUNCTION(BlueprintCallable, Category = "GAS")
	bool TryActivateMeleeAttack();

	void PlayMeleeSwingVisual();
	void ResetMeleeSwingVisual();
	void PushCombatLog(const FString& Message);

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void InitializeAbilitySystem();
	void ApplyStartupAttributes();
	void GrantStartupAbilities();

	void HandleHealthChanged(const FOnAttributeChangeData& Data);
	void HandleDamageTaken(AActor* InstigatorActor, float DamageAmount, float RemainingHealth);
	virtual void HandleOutOfHealth(AActor* KillerActor);

	void TriggerHitFlash();
	void ClearHitFlash();
	void SetupVisualAppearance(const FLinearColor& BodyColor, const FLinearColor& WeaponColor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UBasicCombatAttributeSet> AttributeSet;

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Setup")
	TSubclassOf<UGameplayEffect> InitAttributesEffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Setup")
	TSubclassOf<UGameplayEffect> DeadStateEffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Setup")
	TArray<TSubclassOf<UGameplayAbility>> StartupAbilities;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Stats")
	float DefaultMaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Stats")
	float DefaultAttackPower = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	int32 TeamId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	FString CharacterDisplayName = TEXT("Combatant");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	FLinearColor BaseBodyColor = FLinearColor(0.15f, 0.55f, 0.95f, 1.f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	FLinearColor BaseWeaponColor = FLinearColor(0.85f, 0.88f, 0.95f, 1.f);

	bool bGASInitialized = false;
	bool bDeathHandled = false;
	FTimerHandle HitFlashTimerHandle;
};
