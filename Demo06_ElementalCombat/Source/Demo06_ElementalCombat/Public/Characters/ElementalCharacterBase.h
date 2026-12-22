#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayEffectTypes.h"
#include "ElementalCharacterBase.generated.h"

class UAbilitySystemComponent;
class UElementalAttributeSet;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API AElementalCharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()
public:
	AElementalCharacterBase();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UElementalAttributeSet* GetAttributeSet() const { return AttributeSet; }

	bool IsDead() const;
	int32 GetTeamId() const { return TeamId; }
	FString GetDisplayName() const { return CharacterDisplayName; }
	FGameplayTag GetLastReactionTag() const { return LastReactionTag; }
	float GetLastDamageTaken() const { return LastDamageTaken; }

	bool TryActivateSkillByTag(const FGameplayTag& Tag);
	void PushCombatLog(const FString& Msg);

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	void InitializeGAS();
	virtual void GrantAbilities();
	void HandleMoveSpeedChanged(const FOnAttributeChangeData& Data);
	void HandleDamageResolved(AActor* InstigatorActor, float Damage, FGameplayTag ElemTag, FGameplayTag ReactTag, float RemainingHP);
	virtual void HandleOutOfHealth(AActor* KillerActor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UElementalAttributeSet> AttributeSet;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals") TObjectPtr<UStaticMeshComponent> BodyMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals") TObjectPtr<UStaticMeshComponent> HeadMesh;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BodyDynamicMat;

	int32 TeamId = 0;
	FString CharacterDisplayName = TEXT("Mage");
	FLinearColor BaseBodyColor = FLinearColor(0.16f, 0.56f, 0.96f, 1.f);
	FGameplayTag LastReactionTag;
	float LastDamageTaken = 0.f;
	bool bGASInitialized = false;
	bool bDeathHandled = false;
};
