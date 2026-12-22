#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "RPGCharacterBase.generated.h"

class UAbilitySystemComponent;
class URPGAttributeSet;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class DEMO04_RPGPROGRESSION_API ARPGCharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ARPGCharacterBase();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	URPGAttributeSet* GetAttributeSet() const { return AttributeSet; }

	bool IsDead() const;
	int32 GetTeamId() const { return TeamId; }
	FString GetDisplayName() const { return CharacterDisplayName; }
	float GetXPReward() const { return XPRewardOnDeath; }

	void ConfigureStats(int32 InLevel, float InMaxHP, float InATK, float InArmor, float InXPReward, const FString& InName, const FLinearColor& InColor);
	bool TryActivateSkillByTag(const FGameplayTag& Tag);
	void PushCombatLog(const FString& Msg);

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	void InitializeGAS();
	virtual void GrantAbilities();
	void HandleDamageTaken(AActor* InstigatorActor, float Damage, float RemainingHP);
	void HandleLevelUp(int32 OldLvl, int32 NewLvl);
	virtual void HandleOutOfHealth(AActor* KillerActor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<URPGAttributeSet> AttributeSet;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals") TObjectPtr<UStaticMeshComponent> BodyMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals") TObjectPtr<UStaticMeshComponent> HeadMesh;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BodyDynamicMat;

	int32 TeamId = 0;
	float XPRewardOnDeath = 60.f;
	FString CharacterDisplayName = TEXT("Hero");
	FLinearColor BaseBodyColor = FLinearColor(0.16f, 0.56f, 0.96f, 1.f);
	bool bGASInitialized = false;
	bool bDeathHandled = false;
};
