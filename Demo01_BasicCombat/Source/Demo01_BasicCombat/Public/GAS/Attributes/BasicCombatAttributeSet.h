#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "BasicCombatAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnCombatDamageTaken, AActor* /*Instigator*/, float /*DamageAmount*/, float /*RemainingHealth*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnCombatOutOfHealth, AActor* /*Killer*/);

/**
 * Demo01 Core AttributeSet:
 * - Health & MaxHealth: replicated vital attributes
 * - AttackPower: melee strike damage source attribute
 * - IncomingDamage: server-only Meta Attribute that funnels all damage through PostGameplayEffectExecute
 */
UCLASS()
class DEMO01_BASICCOMBAT_API UBasicCombatAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UBasicCombatAttributeSet();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "GAS|Attributes")
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(UBasicCombatAttributeSet, Health)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "GAS|Attributes")
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UBasicCombatAttributeSet, MaxHealth)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_AttackPower, Category = "GAS|Attributes")
	FGameplayAttributeData AttackPower;
	ATTRIBUTE_ACCESSORS(UBasicCombatAttributeSet, AttackPower)

	/** Meta Attribute: never replicated; consumed and reset to 0 in PostGameplayEffectExecute */
	UPROPERTY(BlueprintReadOnly, Category = "GAS|MetaAttributes")
	FGameplayAttributeData IncomingDamage;
	ATTRIBUTE_ACCESSORS(UBasicCombatAttributeSet, IncomingDamage)

	mutable FOnCombatDamageTaken OnDamageTaken;
	mutable FOnCombatOutOfHealth OnOutOfHealth;

protected:
	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldHealth);

	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth);

	UFUNCTION()
	void OnRep_AttackPower(const FGameplayAttributeData& OldAttackPower);

private:
	bool bOutOfHealthBroadcasted = false;
};
