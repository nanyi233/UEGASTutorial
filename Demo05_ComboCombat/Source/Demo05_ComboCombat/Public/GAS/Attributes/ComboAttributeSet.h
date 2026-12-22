#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "ComboAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnComboDamageTaken, AActor* /*Instigator*/, float /*Damage*/, float /*RemainingHP*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnComboOutOfHealth, AActor* /*Killer*/);

UCLASS()
class DEMO05_COMBOCOMBAT_API UComboAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UComboAttributeSet();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "GAS|Vital") FGameplayAttributeData Health; ATTRIBUTE_ACCESSORS(UComboAttributeSet, Health)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "GAS|Vital") FGameplayAttributeData MaxHealth; ATTRIBUTE_ACCESSORS(UComboAttributeSet, MaxHealth)
	UPROPERTY(BlueprintReadOnly, Category = "GAS|Meta") FGameplayAttributeData IncomingDamage; ATTRIBUTE_ACCESSORS(UComboAttributeSet, IncomingDamage)

	mutable FOnComboDamageTaken OnDamageTaken;
	mutable FOnComboOutOfHealth OnOutOfHealth;

protected:
	UFUNCTION() void OnRep_Health(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxHealth(const FGameplayAttributeData& OldVal);

private:
	bool bDeathBroadcasted = false;
};
