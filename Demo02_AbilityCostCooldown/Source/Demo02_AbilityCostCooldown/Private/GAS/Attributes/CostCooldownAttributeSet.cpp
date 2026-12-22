#include "GAS/Attributes/CostCooldownAttributeSet.h"
#include "Demo02_AbilityCostCooldown.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UCostCooldownAttributeSet::UCostCooldownAttributeSet()
{
	InitMaxHealth(120.f);
	InitHealth(120.f);
	InitMaxMana(100.f);
	InitMana(100.f);
	InitMaxStamina(100.f);
	InitStamina(100.f);
	InitAttackPower(22.f);
	InitIncomingDamage(0.f);
}

void UCostCooldownAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UCostCooldownAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCostCooldownAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCostCooldownAttributeSet, Mana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCostCooldownAttributeSet, MaxMana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCostCooldownAttributeSet, Stamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCostCooldownAttributeSet, MaxStamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCostCooldownAttributeSet, AttackPower, COND_None, REPNOTIFY_Always);
}

void UCostCooldownAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetMaxHealthAttribute()) { NewValue = FMath::Max(NewValue, 1.f); }
	else if (Attribute == GetHealthAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth()); }
	else if (Attribute == GetMaxManaAttribute()) { NewValue = FMath::Max(NewValue, 0.f); }
	else if (Attribute == GetManaAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxMana()); }
	else if (Attribute == GetMaxStaminaAttribute()) { NewValue = FMath::Max(NewValue, 0.f); }
	else if (Attribute == GetStaminaAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxStamina()); }
}

void UCostCooldownAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		const float DamageDone = GetIncomingDamage();
		SetIncomingDamage(0.f);

		if (DamageDone > 0.f)
		{
			const float NewHealth = FMath::Clamp(GetHealth() - DamageDone, 0.f, GetMaxHealth());
			SetHealth(NewHealth);

			AActor* Instigator = Data.EffectSpec.GetEffectContext().GetInstigator();
			OnDamageTaken.Broadcast(Instigator, DamageDone, NewHealth);

			if (NewHealth <= 0.f && !bOutOfHealthBroadcasted)
			{
				bOutOfHealthBroadcasted = true;
				OnOutOfHealth.Broadcast(Instigator);
			}
		}
	}
	else if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		const float Clamped = FMath::Clamp(GetHealth(), 0.f, GetMaxHealth());
		SetHealth(Clamped);
		if (Clamped > 0.f) { bOutOfHealthBroadcasted = false; }
	}
	else if (Data.EvaluatedData.Attribute == GetManaAttribute())
	{
		SetMana(FMath::Clamp(GetMana(), 0.f, GetMaxMana()));
	}
	else if (Data.EvaluatedData.Attribute == GetStaminaAttribute())
	{
		SetStamina(FMath::Clamp(GetStamina(), 0.f, GetMaxStamina()));
	}
}

void UCostCooldownAttributeSet::OnRep_Health(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UCostCooldownAttributeSet, Health, OldValue); }
void UCostCooldownAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UCostCooldownAttributeSet, MaxHealth, OldValue); }
void UCostCooldownAttributeSet::OnRep_Mana(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UCostCooldownAttributeSet, Mana, OldValue); }
void UCostCooldownAttributeSet::OnRep_MaxMana(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UCostCooldownAttributeSet, MaxMana, OldValue); }
void UCostCooldownAttributeSet::OnRep_Stamina(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UCostCooldownAttributeSet, Stamina, OldValue); }
void UCostCooldownAttributeSet::OnRep_MaxStamina(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UCostCooldownAttributeSet, MaxStamina, OldValue); }
void UCostCooldownAttributeSet::OnRep_AttackPower(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UCostCooldownAttributeSet, AttackPower, OldValue); }
