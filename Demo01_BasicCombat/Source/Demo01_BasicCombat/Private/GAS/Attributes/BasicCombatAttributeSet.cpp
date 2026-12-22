#include "GAS/Attributes/BasicCombatAttributeSet.h"
#include "Demo01_BasicCombat.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UBasicCombatAttributeSet::UBasicCombatAttributeSet()
{
	InitMaxHealth(100.f);
	InitHealth(100.f);
	InitAttackPower(25.f);
	InitIncomingDamage(0.f);
}

void UBasicCombatAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UBasicCombatAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBasicCombatAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBasicCombatAttributeSet, AttackPower, COND_None, REPNOTIFY_Always);
}

void UBasicCombatAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetMaxHealthAttribute())
	{
		NewValue = FMath::Max(NewValue, 1.f);
	}
	else if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	else if (Attribute == GetAttackPowerAttribute())
	{
		NewValue = FMath::Max(NewValue, 0.f);
	}
}

void UBasicCombatAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		const float LocalDamageDone = GetIncomingDamage();
		SetIncomingDamage(0.f);

		if (LocalDamageDone > 0.f)
		{
			const float OldHealth = GetHealth();
			const float NewHealth = FMath::Clamp(OldHealth - LocalDamageDone, 0.f, GetMaxHealth());
			SetHealth(NewHealth);

			AActor* InstigatorActor = Data.EffectSpec.GetEffectContext().GetInstigator();
			AActor* TargetActor = Data.Target.GetAvatarActor();

			UE_LOG(LogDemo01GAS, Log, TEXT("[AttributeSet] %s took %.1f damage from %s (HP: %.1f -> %.1f)"),
				*GetNameSafe(TargetActor),
				LocalDamageDone,
				*GetNameSafe(InstigatorActor),
				OldHealth,
				NewHealth);

			OnDamageTaken.Broadcast(InstigatorActor, LocalDamageDone, NewHealth);

			if (NewHealth <= 0.f && !bOutOfHealthBroadcasted)
			{
				bOutOfHealthBroadcasted = true;
				OnOutOfHealth.Broadcast(InstigatorActor);
			}
		}
	}
	else if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		const float ClampedHealth = FMath::Clamp(GetHealth(), 0.f, GetMaxHealth());
		SetHealth(ClampedHealth);
		if (ClampedHealth > 0.f)
		{
			bOutOfHealthBroadcasted = false;
		}
	}
	else if (Data.EvaluatedData.Attribute == GetMaxHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, GetMaxHealth()));
	}
}

void UBasicCombatAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UBasicCombatAttributeSet, Health, OldHealth);
}

void UBasicCombatAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UBasicCombatAttributeSet, MaxHealth, OldMaxHealth);
}

void UBasicCombatAttributeSet::OnRep_AttackPower(const FGameplayAttributeData& OldAttackPower)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UBasicCombatAttributeSet, AttackPower, OldAttackPower);
}
