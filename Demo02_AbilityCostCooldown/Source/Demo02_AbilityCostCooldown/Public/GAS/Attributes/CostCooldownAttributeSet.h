#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "CostCooldownAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnDemo02DamageTaken, AActor* /*Instigator*/, float /*Damage*/, float /*RemainingHP*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnDemo02OutOfHealth, AActor* /*Killer*/);

UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UCostCooldownAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UCostCooldownAttributeSet();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "GAS|Vital")
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(UCostCooldownAttributeSet, Health)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "GAS|Vital")
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UCostCooldownAttributeSet, MaxHealth)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Mana, Category = "GAS|Resource")
	FGameplayAttributeData Mana;
	ATTRIBUTE_ACCESSORS(UCostCooldownAttributeSet, Mana)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxMana, Category = "GAS|Resource")
	FGameplayAttributeData MaxMana;
	ATTRIBUTE_ACCESSORS(UCostCooldownAttributeSet, MaxMana)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Stamina, Category = "GAS|Resource")
	FGameplayAttributeData Stamina;
	ATTRIBUTE_ACCESSORS(UCostCooldownAttributeSet, Stamina)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxStamina, Category = "GAS|Resource")
	FGameplayAttributeData MaxStamina;
	ATTRIBUTE_ACCESSORS(UCostCooldownAttributeSet, MaxStamina)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_AttackPower, Category = "GAS|Combat")
	FGameplayAttributeData AttackPower;
	ATTRIBUTE_ACCESSORS(UCostCooldownAttributeSet, AttackPower)

	/** Meta Attribute: server-only damage funnel */
	UPROPERTY(BlueprintReadOnly, Category = "GAS|Meta")
	FGameplayAttributeData IncomingDamage;
	ATTRIBUTE_ACCESSORS(UCostCooldownAttributeSet, IncomingDamage)

	mutable FOnDemo02DamageTaken OnDamageTaken;
	mutable FOnDemo02OutOfHealth OnOutOfHealth;

protected:
	UFUNCTION() void OnRep_Health(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_MaxHealth(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_Mana(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_MaxMana(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_Stamina(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_MaxStamina(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_AttackPower(const FGameplayAttributeData& OldValue);

private:
	bool bOutOfHealthBroadcasted = false;
};
