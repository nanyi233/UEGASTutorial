#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "AdvancedAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

DECLARE_MULTICAST_DELEGATE_FiveParams(FOnAdvDamageResolved, AActor* /*Instigator*/, float /*TotalDmg*/, FGameplayTag /*ReactionTag*/, bool /*bHitWeakness*/, float /*RemainingHP*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnAdvOutOfHealth, AActor* /*Killer*/);
DECLARE_MULTICAST_DELEGATE(FOnAdvStaggerBreak);

UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UAdvancedAttributeSet : public UAttributeSet
{
	GENERATED_BODY()
public:
	UAdvancedAttributeSet();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "GAS|Vital") FGameplayAttributeData Health; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, Health)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "GAS|Vital") FGameplayAttributeData MaxHealth; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, MaxHealth)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Mana, Category = "GAS|Resource") FGameplayAttributeData Mana; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, Mana)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxMana, Category = "GAS|Resource") FGameplayAttributeData MaxMana; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, MaxMana)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Stamina, Category = "GAS|Resource") FGameplayAttributeData Stamina; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, Stamina)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxStamina, Category = "GAS|Resource") FGameplayAttributeData MaxStamina; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, MaxStamina)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Shield, Category = "GAS|Defense") FGameplayAttributeData Shield; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, Shield)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxShield, Category = "GAS|Defense") FGameplayAttributeData MaxShield; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, MaxShield)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_StaggerGauge, Category = "GAS|Boss") FGameplayAttributeData StaggerGauge; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, StaggerGauge)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxStaggerGauge, Category = "GAS|Boss") FGameplayAttributeData MaxStaggerGauge; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, MaxStaggerGauge)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_AttackPower, Category = "GAS|Combat") FGameplayAttributeData AttackPower; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, AttackPower)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Armor, Category = "GAS|Combat") FGameplayAttributeData Armor; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, Armor)

	/** Meta Attributes */
	UPROPERTY(BlueprintReadOnly, Category = "GAS|Meta") FGameplayAttributeData IncomingDamage; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, IncomingDamage)
	UPROPERTY(BlueprintReadOnly, Category = "GAS|Meta") FGameplayAttributeData IncomingStagger; ATTRIBUTE_ACCESSORS(UAdvancedAttributeSet, IncomingStagger)

	mutable FOnAdvDamageResolved OnDamageResolved;
	mutable FOnAdvOutOfHealth OnOutOfHealth;
	mutable FOnAdvStaggerBreak OnStaggerBreak;

protected:
	UFUNCTION() void OnRep_Health(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxHealth(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_Mana(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxMana(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_Stamina(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxStamina(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_Shield(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxShield(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_StaggerGauge(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxStaggerGauge(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_AttackPower(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_Armor(const FGameplayAttributeData& OldVal);

private:
	bool bDeathBroadcasted = false;
};
