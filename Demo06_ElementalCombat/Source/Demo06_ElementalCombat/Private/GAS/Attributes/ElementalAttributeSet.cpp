#include "GAS/Attributes/ElementalAttributeSet.h"
#include "GameplayEffectExtension.h"
#include "GAS/ElementalEffectContext.h"
#include "Net/UnrealNetwork.h"

UElementalAttributeSet::UElementalAttributeSet()
{
	InitMaxHealth(180.f);
	InitHealth(180.f);
	InitElementalResistance(0.f);
	InitMoveSpeed(500.f);
	InitIncomingDamage(0.f);
}

void UElementalAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(UElementalAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UElementalAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UElementalAttributeSet, ElementalResistance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UElementalAttributeSet, MoveSpeed, COND_None, REPNOTIFY_Always);
}

void UElementalAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	if (Attribute == GetHealthAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth()); }
	else if (Attribute == GetElementalResistanceAttribute()) { NewValue = FMath::Clamp(NewValue, -0.5f, 0.75f); }
	else if (Attribute == GetMoveSpeedAttribute()) { NewValue = FMath::Clamp(NewValue, 60.f, 1200.f); }
}

void UElementalAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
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

			FGameplayTag ElemTag;
			FGameplayTag ReactTag;
			if (const FElementalGameplayEffectContext* ElemCtx = static_cast<const FElementalGameplayEffectContext*>(Data.EffectSpec.GetEffectContext().Get()))
			{
				if (ElemCtx->GetScriptStruct() == FElementalGameplayEffectContext::StaticStruct())
				{
					ElemTag = ElemCtx->GetElementTag();
					ReactTag = ElemCtx->GetReactionTag();
				}
			}

			AActor* Instigator = Data.EffectSpec.GetEffectContext().GetInstigator();
			OnDamageResolved.Broadcast(Instigator, Damage, ElemTag, ReactTag, NewHP);

			if (NewHP <= 0.f && !bDeathBroadcasted)
			{
				bDeathBroadcasted = true;
				OnOutOfHealth.Broadcast(Instigator);
			}
		}
	}
}

void UElementalAttributeSet::OnRep_Health(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UElementalAttributeSet, Health, OldVal); }
void UElementalAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UElementalAttributeSet, MaxHealth, OldVal); }
void UElementalAttributeSet::OnRep_ElementalResistance(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UElementalAttributeSet, ElementalResistance, OldVal); }
void UElementalAttributeSet::OnRep_MoveSpeed(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UElementalAttributeSet, MoveSpeed, OldVal); }
