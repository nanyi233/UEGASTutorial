#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "ComboCharacterBase.generated.h"

class UAbilitySystemComponent;
class UComboAttributeSet;
class UGA_ComboMelee;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class DEMO05_COMBOCOMBAT_API AComboCharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AComboCharacterBase();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UComboAttributeSet* GetAttributeSet() const { return AttributeSet; }

	bool IsDead() const;
	int32 GetTeamId() const { return TeamId; }
	FString GetDisplayName() const { return CharacterDisplayName; }

	int32 GetCurrentComboStep() const { return CurrentComboStep; }
	void SetCurrentComboStep(int32 Step) { CurrentComboStep = Step; }

	bool HasBufferedAttack() const { return bBufferedAttack; }
	void ClearBufferedAttack() { bBufferedAttack = false; }

	/** Smart action-combat entry point: starts combo, advances during window, OR buffers input during windup */
	bool RequestMeleeComboInput();
	bool TryActivateSkillByTag(const FGameplayTag& Tag);
	UGA_ComboMelee* GetActiveComboAbilityInstance() const;
	void PushCombatLog(const FString& Msg);

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	void InitializeGAS();
	virtual void GrantAbilities();
	virtual void HandleOutOfHealth(AActor* KillerActor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UComboAttributeSet> AttributeSet;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals") TObjectPtr<UStaticMeshComponent> BodyMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals") TObjectPtr<UStaticMeshComponent> HeadMesh;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BodyDynamicMat;

	int32 TeamId = 0;
	FString CharacterDisplayName = TEXT("Fighter");
	FLinearColor BaseBodyColor = FLinearColor(0.16f, 0.56f, 0.96f, 1.f);
	int32 CurrentComboStep = 0;
	bool bBufferedAttack = false;
	bool bGASInitialized = false;
	bool bDeathHandled = false;
};
