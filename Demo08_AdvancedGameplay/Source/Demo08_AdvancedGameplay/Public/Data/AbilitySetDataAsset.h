#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayAbilitySpecHandle.h"
#include "ActiveGameplayEffectHandle.h"
#include "GameplayTagContainer.h"
#include "AbilitySetDataAsset.generated.h"

class UGameplayAbility;
class UGameplayEffect;
class UAbilitySystemComponent;

USTRUCT(BlueprintType)
struct FAbilitySetEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) TSubclassOf<UGameplayAbility> AbilityClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) FGameplayTag InputTag;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) int32 AbilityLevel = 1;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) FString DisplayName;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) FGameplayTag CooldownTag;
};

USTRUCT(BlueprintType)
struct FAbilitySetGrantedHandles
{
	GENERATED_BODY()

	UPROPERTY() TArray<FGameplayAbilitySpecHandle> AbilityHandles;
	UPROPERTY() TArray<FActiveGameplayEffectHandle> EffectHandles;

	void TakeFromAbilitySystem(UAbilitySystemComponent* ASC);
};

/**
 * Data-Driven GAS Ability Set (Lyra-inspired UPrimaryDataAsset):
 * Designers configure abilities, input tags, and startup effects as reusable assets!
 */
UCLASS(BlueprintType)
class DEMO08_ADVANCEDGAMEPLAY_API UAbilitySetDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Loadout")
	FString LoadoutName = TEXT("Spellblade Default");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Loadout")
	TArray<FAbilitySetEntry> GrantedAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Loadout")
	TArray<TSubclassOf<UGameplayEffect>> StartupEffects;

	void GiveToAbilitySystem(UAbilitySystemComponent* ASC, FAbilitySetGrantedHandles* OutHandles = nullptr, UObject* SourceObject = nullptr) const;
};

USTRUCT(BlueprintType)
struct FBossPhaseConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) int32 PhaseIndex = 1;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) FString PhaseTitle = TEXT("Phase 1: Frost Sentinel");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) float HealthThresholdPct = 1.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) FGameplayTag PhaseTag;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) FGameplayTag WeakElementTag;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) float BonusShieldOnEnter = 0.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) float AttackPowerValue = 22.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) float ArmorValue = 20.f;
};

/**
 * Data-Driven 3-Phase Boss Configuration Asset
 */
UCLASS(BlueprintType)
class DEMO08_ADVANCEDGAMEPLAY_API UBossPhaseDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	FString BossName = TEXT("Archon of the Elements");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	float BossMaxHealth = 600.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	float MaxStaggerGauge = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	TArray<FBossPhaseConfig> Phases;

	static UBossPhaseDataAsset* CreateDefaultBossConfig(UObject* Outer);
	static UAbilitySetDataAsset* CreateDefaultPlayerAbilitySet(UObject* Outer);
};
