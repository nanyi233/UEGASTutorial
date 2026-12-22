#pragma once

#include "CoreMinimal.h"
#include "Characters/ElementalCharacterBase.h"
#include "InputActionValue.h"
#include "ElementalPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API AElementalPlayerCharacter : public AElementalCharacterBase
{
	GENERATED_BODY()
public:
	AElementalPlayerCharacter();
protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GrantAbilities() override;
	void EnsureInputAssets();
	void Input_Move(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	void Input_Fireball();
	void Input_FrostNova();
	void Input_ChainLightning();
	void Input_Restart();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY() TObjectPtr<UInputMappingContext> DefaultIMC;
	UPROPERTY() TObjectPtr<UInputAction> IA_Move;
	UPROPERTY() TObjectPtr<UInputAction> IA_Look;
	UPROPERTY() TObjectPtr<UInputAction> IA_Fireball;
	UPROPERTY() TObjectPtr<UInputAction> IA_FrostNova;
	UPROPERTY() TObjectPtr<UInputAction> IA_ChainLightning;
	UPROPERTY() TObjectPtr<UInputAction> IA_Restart;
};
