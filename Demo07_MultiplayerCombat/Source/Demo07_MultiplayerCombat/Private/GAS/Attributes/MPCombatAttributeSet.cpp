#include "GAS/Attributes/MPCombatAttributeSet.h"
#include "Demo07_MultiplayerCombat.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UMPCombatAttributeSet::UMPCombatAttributeSet()
{
	InitMaxHealth(120.f);
	InitHealth(120.f);
	InitMaxMana(100.f);
	InitMana(100.f);
	InitMaxStamina(100.f);
	InitStamina(100.f);
	InitIncomingDamage(0.f);
}

void UMPCombatAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(UMPCombatAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UMPCombatAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UMPCombatAttributeSet, Mana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UMPCombatAttributeSet, MaxMana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UMPCombatAttributeSet, Stamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UMPCombatAttributeSet, MaxStamina, COND_None, REPNOTIFY_Always);
}

void UMPCombatAttributeSet::ResetForRespawn()
{
	bDeathBroadcasted = false;
	SetHealth(GetMaxHealth());
	SetMana(GetMaxMana());
	SetStamina(GetMaxStamina());
}

void UMPCombatAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	if (Attribute == GetHealthAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth()); }
	else if (Attribute == GetManaAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxMana()); }
	else if (Attribute == GetStaminaAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxStamina()); }
}

void UMPCombatAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		const float Damage = GetIncomingDamage();
		SetIncomingDamage(0.f);

		if (Damage > 0.f)
		{
			const float NewHP = FMath::Clamp(GetHealth() - Damage, 0.f, GetMaxHealth());
			SetHealth(NewHP);

			AActor* Instigator = Data.EffectSpec.GetEffectContext().GetInstigator();
			UE_LOG(LogDemo07GAS, Log, TEXT("[ServerAuth Damage] %s took %.0f dmg from %s -> HP=%.0f"),
				*GetNameSafe(Data.Target.GetAvatarActor()), Damage, *GetNameSafe(Instigator), NewHP);

			if (NewHP <= 0.f && !bDeathBroadcasted)
			{
				bDeathBroadcasted = true;
				OnOutOfHealth.Broadcast(Instigator);
			}
		}
	}
	else if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, GetMaxHealth()));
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

void UMPCombatAttributeSet::OnRep_Health(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UMPCombatAttributeSet, Health, OldVal); }
void UMPCombatAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UMPCombatAttributeSet, MaxHealth, OldVal); }
void UMPCombatAttributeSet::OnRep_Mana(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UMPCombatAttributeSet, Mana, OldVal); }
void UMPCombatAttributeSet::OnRep_MaxMana(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UMPCombatAttributeSet, MaxMana, OldVal); }
void UMPCombatAttributeSet::OnRep_Stamina(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UMPCombatAttributeSet, Stamina, OldVal); }
void UMPCombatAttributeSet::OnRep_MaxStamina(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UMPCombatAttributeSet, MaxStamina, OldVal); }
