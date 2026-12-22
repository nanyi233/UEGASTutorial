#pragma once

#include "CoreMinimal.h"
#include "Characters/BuffDebuffCharacterBase.h"
#include "InputActionValue.h"
#include "BuffDebuffPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

UCLASS()
class DEMO03_BUFFDEBUFF_API ABuffDebuffPlayerCharacter : public ABuffDebuffCharacterBase
{
	GENERATED_BODY()

public:
	ABuffDebuffPlayerCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GrantAbilities() override;

	void EnsureInputAssets();
	void Input_Move(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	void Input_PoisonStrike();
	void Input_FrostSlow();
	void Input_ArcaneShield();
	void Input_CleanseWard();
	void Input_Restart();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY() TObjectPtr<UInputMappingContext> DefaultIMC;
	UPROPERTY() TObjectPtr<UInputAction> IA_Move;
	UPROPERTY() TObjectPtr<UInputAction> IA_Look;
	UPROPERTY() TObjectPtr<UInputAction> IA_Jump;
	UPROPERTY() TObjectPtr<UInputAction> IA_PoisonStrike;
	UPROPERTY() TObjectPtr<UInputAction> IA_FrostSlow;
	UPROPERTY() TObjectPtr<UInputAction> IA_ArcaneShield;
	UPROPERTY() TObjectPtr<UInputAction> IA_CleanseWard;
	UPROPERTY() TObjectPtr<UInputAction> IA_Restart;
};
