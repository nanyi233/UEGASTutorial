#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "InputActionValue.h"
#include "MPCombatCharacter.generated.h"

class UAbilitySystemComponent;
class UMPCombatAttributeSet;
class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UInputMappingContext;
class UInputAction;

/**
 * Multiplayer GAS Character:
 * - Does NOT own ASC; links to AMPCombatPlayerState's ASC (Owner = PlayerState, Avatar = Character)
 * - Server initializes in PossessedBy(); Client initializes in OnRep_PlayerState()!
 */
UCLASS()
class DEMO07_MULTIPLAYERCOMBAT_API AMPCombatCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AMPCombatCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UMPCombatAttributeSet* GetAttributeSet() const;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	bool IsDead() const { return bIsDead; }
	bool TryActivateSkillByTag(const FGameplayTag& Tag);

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void InitAbilityActorInfoFromPlayerState();
	void ServerGrantStartupAbilitiesAndEffects();
	void HandleOutOfHealth(AActor* KillerActor);

	UFUNCTION() void OnRep_IsDead();
	void ApplyDeathVisuals();

	void EnsureInputAssets();
	void Input_Move(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	void Input_Bolt();
	void Input_Dash();
	void Input_Heal();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals") TObjectPtr<UStaticMeshComponent> BodyMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals") TObjectPtr<UStaticMeshComponent> HeadMesh;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BodyDynamicMat;

	UPROPERTY(ReplicatedUsing = OnRep_IsDead, BlueprintReadOnly, Category = "Combat")
	bool bIsDead = false;

	bool bAbilitiesGrantedOnServer = false;

	UPROPERTY() TObjectPtr<UInputMappingContext> DefaultIMC;
	UPROPERTY() TObjectPtr<UInputAction> IA_Move;
	UPROPERTY() TObjectPtr<UInputAction> IA_Look;
	UPROPERTY() TObjectPtr<UInputAction> IA_Jump;
	UPROPERTY() TObjectPtr<UInputAction> IA_Bolt;
	UPROPERTY() TObjectPtr<UInputAction> IA_Dash;
	UPROPERTY() TObjectPtr<UInputAction> IA_Heal;
};
