#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "MPCombatAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMPOutOfHealth, AActor* /*Killer*/);

UCLASS()
class DEMO07_MULTIPLAYERCOMBAT_API UMPCombatAttributeSet : public UAttributeSet
{
	GENERATED_BODY()
public:
	UMPCombatAttributeSet();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "GAS|Vital") FGameplayAttributeData Health; ATTRIBUTE_ACCESSORS(UMPCombatAttributeSet, Health)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "GAS|Vital") FGameplayAttributeData MaxHealth; ATTRIBUTE_ACCESSORS(UMPCombatAttributeSet, MaxHealth)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Mana, Category = "GAS|Resource") FGameplayAttributeData Mana; ATTRIBUTE_ACCESSORS(UMPCombatAttributeSet, Mana)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxMana, Category = "GAS|Resource") FGameplayAttributeData MaxMana; ATTRIBUTE_ACCESSORS(UMPCombatAttributeSet, MaxMana)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Stamina, Category = "GAS|Resource") FGameplayAttributeData Stamina; ATTRIBUTE_ACCESSORS(UMPCombatAttributeSet, Stamina)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxStamina, Category = "GAS|Resource") FGameplayAttributeData MaxStamina; ATTRIBUTE_ACCESSORS(UMPCombatAttributeSet, MaxStamina)
	UPROPERTY(BlueprintReadOnly, Category = "GAS|Meta") FGameplayAttributeData IncomingDamage; ATTRIBUTE_ACCESSORS(UMPCombatAttributeSet, IncomingDamage)

	void ResetForRespawn();

	mutable FOnMPOutOfHealth OnOutOfHealth;

protected:
	UFUNCTION() void OnRep_Health(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxHealth(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_Mana(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxMana(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_Stamina(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxStamina(const FGameplayAttributeData& OldVal);

private:
	bool bDeathBroadcasted = false;
};
