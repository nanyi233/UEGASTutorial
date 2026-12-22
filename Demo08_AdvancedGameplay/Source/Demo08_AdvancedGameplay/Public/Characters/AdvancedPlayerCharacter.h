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
class AVillageNPCActor;
class IInteractableInterface;

UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API AAdvancedPlayerCharacter : public AAdvancedCharacterBase
{
	GENERATED_BODY()
public:
	AAdvancedPlayerCharacter();

	const UAbilitySetDataAsset* GetActiveAbilitySet() const { return AbilitySetAsset; }

	/** Applies persistent Village Forge Upgrade & Tavern Feast GAS Effects from GameInstance */
	void ApplyPersistentVillageBuffs();

	/** Finds nearest IInteractableInterface actor within 320cm */
	AActor* FindNearestInteractable() const;

	/** Interactive Village NPC Dialogue state */
	void OpenNPCDialogue(AVillageNPCActor* NPC);
	void CloseNPCDialogue();
	AVillageNPCActor* GetActiveDialogueNPC() const { return ActiveDialogueNPC.Get(); }
	const FString& GetDialogueFeedback() const { return DialogueFeedback; }

	bool UseHealthPotion();
	bool UseManaElixir();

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
	void Input_Interact();
	void Input_HealthPotion();
	void Input_ManaElixir();
	void Input_QuickSave();
	void Input_CloseDialogue();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Data") TObjectPtr<UAbilitySetDataAsset> AbilitySetAsset;
	FAbilitySetGrantedHandles GrantedHandles;

	TWeakObjectPtr<AVillageNPCActor> ActiveDialogueNPC;
	FString DialogueFeedback;
	int32 AppliedForgeTiers = 0;
	bool bAppliedTavernBuff = false;

	UPROPERTY() TObjectPtr<UInputMappingContext> DefaultIMC;
	UPROPERTY() TObjectPtr<UInputAction> IA_Move;
	UPROPERTY() TObjectPtr<UInputAction> IA_Look;
	UPROPERTY() TObjectPtr<UInputAction> IA_LightCombo;
	UPROPERTY() TObjectPtr<UInputAction> IA_FireBurst;
	UPROPERTY() TObjectPtr<UInputAction> IA_FrostWave;
	UPROPERTY() TObjectPtr<UInputAction> IA_StormStrike;
	UPROPERTY() TObjectPtr<UInputAction> IA_DodgeShield;
	UPROPERTY() TObjectPtr<UInputAction> IA_Restart;
	UPROPERTY() TObjectPtr<UInputAction> IA_Interact;
	UPROPERTY() TObjectPtr<UInputAction> IA_HealthPotion;
	UPROPERTY() TObjectPtr<UInputAction> IA_ManaElixir;
	UPROPERTY() TObjectPtr<UInputAction> IA_QuickSave;
	UPROPERTY() TObjectPtr<UInputAction> IA_CloseDialogue;
};
