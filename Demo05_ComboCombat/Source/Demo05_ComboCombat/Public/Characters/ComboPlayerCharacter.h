#pragma once

#include "CoreMinimal.h"
#include "Characters/ComboCharacterBase.h"
#include "InputActionValue.h"
#include "ComboPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

UCLASS()
class DEMO05_COMBOCOMBAT_API AComboPlayerCharacter : public AComboCharacterBase
{
	GENERATED_BODY()
public:
	AComboPlayerCharacter();
protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GrantAbilities() override;

	void EnsureInputAssets();
	void Input_Move(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	void Input_ComboAttack();
	void Input_HeavyBranch();
	void Input_Dodge();
	void Input_Restart();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY() TObjectPtr<UInputMappingContext> DefaultIMC;
	UPROPERTY() TObjectPtr<UInputAction> IA_Move;
	UPROPERTY() TObjectPtr<UInputAction> IA_Look;
	UPROPERTY() TObjectPtr<UInputAction> IA_ComboAttack;
	UPROPERTY() TObjectPtr<UInputAction> IA_HeavyBranch;
	UPROPERTY() TObjectPtr<UInputAction> IA_Dodge;
	UPROPERTY() TObjectPtr<UInputAction> IA_Restart;
};
