#pragma once

#include "CoreMinimal.h"
#include "Characters/AdvancedCharacterBase.h"
#include "Data/AbilitySetDataAsset.h"
#include "InputActionValue.h"
#include "AdvancedPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API AAdvancedPlayerCharacter : public AAdvancedCharacterBase
{
	GENERATED_BODY()
public:
	AAdvancedPlayerCharacter();

	const UAbilitySetDataAsset* GetActiveAbilitySet() const { return AbilitySetAsset; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void SetupCharacterGAS() override;

	void EnsureInputAssets();
	void Input_Move(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	void Input_LightCombo();
	void Input_FireBurst();
	void Input_FrostWave();
	void Input_StormStrike();
	void Input_DodgeShield();
	void Input_Restart();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Data") TObjectPtr<UAbilitySetDataAsset> AbilitySetAsset;
	FAbilitySetGrantedHandles GrantedHandles;

	UPROPERTY() TObjectPtr<UInputMappingContext> DefaultIMC;
	UPROPERTY() TObjectPtr<UInputAction> IA_Move;
	UPROPERTY() TObjectPtr<UInputAction> IA_Look;
	UPROPERTY() TObjectPtr<UInputAction> IA_LightCombo;
	UPROPERTY() TObjectPtr<UInputAction> IA_FireBurst;
	UPROPERTY() TObjectPtr<UInputAction> IA_FrostWave;
	UPROPERTY() TObjectPtr<UInputAction> IA_StormStrike;
	UPROPERTY() TObjectPtr<UInputAction> IA_DodgeShield;
	UPROPERTY() TObjectPtr<UInputAction> IA_Restart;
};
