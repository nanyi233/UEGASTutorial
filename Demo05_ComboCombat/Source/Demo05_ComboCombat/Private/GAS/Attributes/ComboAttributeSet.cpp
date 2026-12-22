#include "GAS/Attributes/ComboAttributeSet.h"
#include "Core/Demo05GameplayTags.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UComboAttributeSet::UComboAttributeSet()
{
	InitMaxHealth(140.f);
	InitHealth(140.f);
	InitIncomingDamage(0.f);
}

void UComboAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(UComboAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UComboAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
}

void UComboAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	if (Attribute == GetHealthAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth()); }
}

void UComboAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		const float Damage = GetIncomingDamage();
		SetIncomingDamage(0.f);

		// Respect Dodge I-Frames (State.Invulnerable)
		if (Data.Target.HasMatchingGameplayTag(Demo05Tags::State_Invulnerable))
		{
			return;
		}

		if (Damage > 0.f)
		{
			const float NewHP = FMath::Clamp(GetHealth() - Damage, 0.f, GetMaxHealth());
			SetHealth(NewHP);
			AActor* Instigator = Data.EffectSpec.GetEffectContext().GetInstigator();
			OnDamageTaken.Broadcast(Instigator, Damage, NewHP);

			if (NewHP <= 0.f && !bDeathBroadcasted)
			{
				bDeathBroadcasted = true;
				OnOutOfHealth.Broadcast(Instigator);
			}
		}
	}
}

void UComboAttributeSet::OnRep_Health(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UComboAttributeSet, Health, OldVal); }
void UComboAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UComboAttributeSet, MaxHealth, OldVal); }
