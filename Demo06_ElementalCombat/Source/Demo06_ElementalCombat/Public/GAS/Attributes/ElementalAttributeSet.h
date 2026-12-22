#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "ElementalAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

DECLARE_MULTICAST_DELEGATE_FiveParams(FOnElementalDamageResolved, AActor* /*Instigator*/, float /*Damage*/, FGameplayTag /*ElementTag*/, FGameplayTag /*ReactionTag*/, float /*RemainingHP*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnElementalOutOfHealth, AActor* /*Killer*/);

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API UElementalAttributeSet : public UAttributeSet
{
	GENERATED_BODY()
public:
	UElementalAttributeSet();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "GAS|Vital") FGameplayAttributeData Health; ATTRIBUTE_ACCESSORS(UElementalAttributeSet, Health)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "GAS|Vital") FGameplayAttributeData MaxHealth; ATTRIBUTE_ACCESSORS(UElementalAttributeSet, MaxHealth)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ElementalResistance, Category = "GAS|Elemental") FGameplayAttributeData ElementalResistance; ATTRIBUTE_ACCESSORS(UElementalAttributeSet, ElementalResistance)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MoveSpeed, Category = "GAS|Movement") FGameplayAttributeData MoveSpeed; ATTRIBUTE_ACCESSORS(UElementalAttributeSet, MoveSpeed)
	UPROPERTY(BlueprintReadOnly, Category = "GAS|Meta") FGameplayAttributeData IncomingDamage; ATTRIBUTE_ACCESSORS(UElementalAttributeSet, IncomingDamage)

	mutable FOnElementalDamageResolved OnDamageResolved;
	mutable FOnElementalOutOfHealth OnOutOfHealth;

protected:
	UFUNCTION() void OnRep_Health(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxHealth(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_ElementalResistance(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MoveSpeed(const FGameplayAttributeData& OldVal);

private:
	bool bDeathBroadcasted = false;
};
