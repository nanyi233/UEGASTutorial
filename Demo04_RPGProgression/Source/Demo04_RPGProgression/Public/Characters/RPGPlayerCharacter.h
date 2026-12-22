#pragma once

#include "CoreMinimal.h"
#include "Characters/RPGCharacterBase.h"
#include "InputActionValue.h"
#include "RPGPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

UCLASS()
class DEMO04_RPGPROGRESSION_API ARPGPlayerCharacter : public ARPGCharacterBase
{
	GENERATED_BODY()

public:
	ARPGPlayerCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GrantAbilities() override;

	void EnsureInputAssets();
	void Input_Move(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	void Input_Strike();
	void Input_PowerSmash();
	void Input_WarCry();
	void Input_Restart();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY() TObjectPtr<UInputMappingContext> DefaultIMC;
	UPROPERTY() TObjectPtr<UInputAction> IA_Move;
	UPROPERTY() TObjectPtr<UInputAction> IA_Look;
	UPROPERTY() TObjectPtr<UInputAction> IA_Jump;
	UPROPERTY() TObjectPtr<UInputAction> IA_Strike;
	UPROPERTY() TObjectPtr<UInputAction> IA_PowerSmash;
	UPROPERTY() TObjectPtr<UInputAction> IA_WarCry;
	UPROPERTY() TObjectPtr<UInputAction> IA_Restart;
};
