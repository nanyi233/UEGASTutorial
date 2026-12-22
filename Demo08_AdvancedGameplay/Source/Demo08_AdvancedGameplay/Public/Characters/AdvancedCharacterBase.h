#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "AdvancedCharacterBase.generated.h"

class UCombatGASComponent;
class UAdvancedAttributeSet;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API AAdvancedCharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()
public:
	AAdvancedCharacterBase();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UCombatGASComponent* GetCombatASC() const { return AbilitySystemComponent; }
	UAdvancedAttributeSet* GetAttributeSet() const { return AttributeSet; }

	bool IsDead() const;
	int32 GetTeamId() const { return TeamId; }
	FString GetDisplayName() const { return CharacterDisplayName; }
	void PushCombatLog(const FString& Msg);

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	void InitializeGAS();
	virtual void SetupCharacterGAS();
	virtual void HandleDamageResolved(AActor* InstigatorActor, float TotalDmg, FGameplayTag ReactionTag, bool bHitWeakness, float RemainingHP);
	virtual void HandleOutOfHealth(AActor* KillerActor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UCombatGASComponent> AbilitySystemComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UAdvancedAttributeSet> AttributeSet;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals") TObjectPtr<UStaticMeshComponent> BodyMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals") TObjectPtr<UStaticMeshComponent> HeadMesh;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BodyDynamicMat;

	int32 TeamId = 0;
	FString CharacterDisplayName = TEXT("Combatant");
	FLinearColor BaseBodyColor = FLinearColor(0.16f, 0.56f, 0.96f, 1.f);
	bool bGASInitialized = false;
	bool bDeathHandled = false;
};
