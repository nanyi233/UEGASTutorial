#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "RPGAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnRPGDamageTaken, AActor* /*Instigator*/, float /*Damage*/, float /*RemainingHP*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnRPGOutOfHealth, AActor* /*Killer*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnRPGLevelUp, int32 /*OldLevel*/, int32 /*NewLevel*/);

UCLASS()
class DEMO04_RPGPROGRESSION_API URPGAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	URPGAttributeSet();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Level, Category = "GAS|Progression") FGameplayAttributeData Level; ATTRIBUTE_ACCESSORS(URPGAttributeSet, Level)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_XP, Category = "GAS|Progression") FGameplayAttributeData XP; ATTRIBUTE_ACCESSORS(URPGAttributeSet, XP)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_XPToNextLevel, Category = "GAS|Progression") FGameplayAttributeData XPToNextLevel; ATTRIBUTE_ACCESSORS(URPGAttributeSet, XPToNextLevel)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Strength, Category = "GAS|Primary") FGameplayAttributeData Strength; ATTRIBUTE_ACCESSORS(URPGAttributeSet, Strength)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Agility, Category = "GAS|Primary") FGameplayAttributeData Agility; ATTRIBUTE_ACCESSORS(URPGAttributeSet, Agility)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "GAS|Vital") FGameplayAttributeData Health; ATTRIBUTE_ACCESSORS(URPGAttributeSet, Health)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "GAS|Vital") FGameplayAttributeData MaxHealth; ATTRIBUTE_ACCESSORS(URPGAttributeSet, MaxHealth)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_AttackPower, Category = "GAS|Combat") FGameplayAttributeData AttackPower; ATTRIBUTE_ACCESSORS(URPGAttributeSet, AttackPower)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Armor, Category = "GAS|Combat") FGameplayAttributeData Armor; ATTRIBUTE_ACCESSORS(URPGAttributeSet, Armor)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_CritChance, Category = "GAS|Combat") FGameplayAttributeData CritChance; ATTRIBUTE_ACCESSORS(URPGAttributeSet, CritChance)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_CritMultiplier, Category = "GAS|Combat") FGameplayAttributeData CritMultiplier; ATTRIBUTE_ACCESSORS(URPGAttributeSet, CritMultiplier)

	/** Meta Attributes */
	UPROPERTY(BlueprintReadOnly, Category = "GAS|Meta") FGameplayAttributeData IncomingDamage; ATTRIBUTE_ACCESSORS(URPGAttributeSet, IncomingDamage)
	UPROPERTY(BlueprintReadOnly, Category = "GAS|Meta") FGameplayAttributeData IncomingXP; ATTRIBUTE_ACCESSORS(URPGAttributeSet, IncomingXP)

	mutable FOnRPGDamageTaken OnDamageTaken;
	mutable FOnRPGOutOfHealth OnOutOfHealth;
	mutable FOnRPGLevelUp OnLevelUp;

protected:
	UFUNCTION() void OnRep_Level(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_XP(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_XPToNextLevel(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_Strength(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_Agility(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_Health(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxHealth(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_AttackPower(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_Armor(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_CritChance(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_CritMultiplier(const FGameplayAttributeData& OldVal);

private:
	bool bDeathBroadcasted = false;
};
