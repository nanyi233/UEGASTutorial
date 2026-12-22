#include "GAS/Attributes/BuffDebuffAttributeSet.h"
#include "Demo03_BuffDebuff.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UBuffDebuffAttributeSet::UBuffDebuffAttributeSet()
{
	InitMaxHealth(120.f);
	InitHealth(120.f);
	InitMaxShield(80.f);
	InitShield(0.f);
	InitAttackPower(20.f);
	InitMoveSpeed(500.f);
	InitIncomingDamage(0.f);
}

void UBuffDebuffAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(UBuffDebuffAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBuffDebuffAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBuffDebuffAttributeSet, Shield, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBuffDebuffAttributeSet, MaxShield, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBuffDebuffAttributeSet, AttackPower, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBuffDebuffAttributeSet, MoveSpeed, COND_None, REPNOTIFY_Always);
}

void UBuffDebuffAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	if (Attribute == GetMaxHealthAttribute()) { NewValue = FMath::Max(NewValue, 1.f); }
	else if (Attribute == GetHealthAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth()); }
	else if (Attribute == GetShieldAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxShield()); }
	else if (Attribute == GetMoveSpeedAttribute()) { NewValue = FMath::Clamp(NewValue, 120.f, 1200.f); }
}

void UBuffDebuffAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		const float RawDamage = GetIncomingDamage();
		SetIncomingDamage(0.f);

		if (RawDamage > 0.f)
		{
			// Shield absorbs damage BEFORE Health
			const float CurrentShield = GetShield();
			const float Absorbed = FMath::Min(CurrentShield, RawDamage);
			const float Overflow = RawDamage - Absorbed;

			if (Absorbed > 0.f)
			{
				SetShield(CurrentShield - Absorbed);
			}

			const float NewHealth = FMath::Clamp(GetHealth() - Overflow, 0.f, GetMaxHealth());
			SetHealth(NewHealth);

			AActor* Instigator = Data.EffectSpec.GetEffectContext().GetInstigator();
			OnDamageResolved.Broadcast(Instigator, Absorbed, Overflow, NewHealth);

			if (NewHealth <= 0.f && !bDeathBroadcasted)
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
	else if (Data.EvaluatedData.Attribute == GetShieldAttribute())
	{
		SetShield(FMath::Clamp(GetShield(), 0.f, GetMaxShield()));
	}
}

void UBuffDebuffAttributeSet::OnRep_Health(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UBuffDebuffAttributeSet, Health, OldVal); }
void UBuffDebuffAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UBuffDebuffAttributeSet, MaxHealth, OldVal); }
void UBuffDebuffAttributeSet::OnRep_Shield(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UBuffDebuffAttributeSet, Shield, OldVal); }
void UBuffDebuffAttributeSet::OnRep_MaxShield(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UBuffDebuffAttributeSet, MaxShield, OldVal); }
void UBuffDebuffAttributeSet::OnRep_AttackPower(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UBuffDebuffAttributeSet, AttackPower, OldVal); }
void UBuffDebuffAttributeSet::OnRep_MoveSpeed(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UBuffDebuffAttributeSet, MoveSpeed, OldVal); }
