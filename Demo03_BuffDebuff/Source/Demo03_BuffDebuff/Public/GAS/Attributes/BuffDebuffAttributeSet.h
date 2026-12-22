#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "BuffDebuffAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

DECLARE_MULTICAST_DELEGATE_FourParams(FOnDemo03DamageResolved, AActor* /*Instigator*/, float /*ShieldAbsorbed*/, float /*HealthDamage*/, float /*RemainingHP*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnDemo03OutOfHealth, AActor* /*Killer*/);

UCLASS()
class DEMO03_BUFFDEBUFF_API UBuffDebuffAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UBuffDebuffAttributeSet();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "GAS|Vital") FGameplayAttributeData Health; ATTRIBUTE_ACCESSORS(UBuffDebuffAttributeSet, Health)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "GAS|Vital") FGameplayAttributeData MaxHealth; ATTRIBUTE_ACCESSORS(UBuffDebuffAttributeSet, MaxHealth)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Shield, Category = "GAS|Defense") FGameplayAttributeData Shield; ATTRIBUTE_ACCESSORS(UBuffDebuffAttributeSet, Shield)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxShield, Category = "GAS|Defense") FGameplayAttributeData MaxShield; ATTRIBUTE_ACCESSORS(UBuffDebuffAttributeSet, MaxShield)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_AttackPower, Category = "GAS|Combat") FGameplayAttributeData AttackPower; ATTRIBUTE_ACCESSORS(UBuffDebuffAttributeSet, AttackPower)
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MoveSpeed, Category = "GAS|Movement") FGameplayAttributeData MoveSpeed; ATTRIBUTE_ACCESSORS(UBuffDebuffAttributeSet, MoveSpeed)

	UPROPERTY(BlueprintReadOnly, Category = "GAS|Meta") FGameplayAttributeData IncomingDamage; ATTRIBUTE_ACCESSORS(UBuffDebuffAttributeSet, IncomingDamage)

	mutable FOnDemo03DamageResolved OnDamageResolved;
	mutable FOnDemo03OutOfHealth OnOutOfHealth;

protected:
	UFUNCTION() void OnRep_Health(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxHealth(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_Shield(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MaxShield(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_AttackPower(const FGameplayAttributeData& OldVal);
	UFUNCTION() void OnRep_MoveSpeed(const FGameplayAttributeData& OldVal);

private:
	bool bDeathBroadcasted = false;
};
