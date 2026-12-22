#include "GAS/Attributes/AdvancedAttributeSet.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Core/Demo08GameplayTags.h"
#include "GameplayEffectExtension.h"
#include "GAS/AdvancedEffectContext.h"
#include "Net/UnrealNetwork.h"

UAdvancedAttributeSet::UAdvancedAttributeSet()
{
	InitMaxHealth(180.f); InitHealth(180.f);
	InitMaxMana(100.f); InitMana(100.f);
	InitMaxStamina(100.f); InitStamina(100.f);
	InitMaxShield(200.f); InitShield(0.f);
	InitMaxStaggerGauge(100.f); InitStaggerGauge(0.f);
	InitAttackPower(28.f);
	InitArmor(15.f);
	InitIncomingDamage(0.f);
	InitIncomingStagger(0.f);
}

void UAdvancedAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(UAdvancedAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAdvancedAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAdvancedAttributeSet, Mana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAdvancedAttributeSet, MaxMana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAdvancedAttributeSet, Stamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAdvancedAttributeSet, MaxStamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAdvancedAttributeSet, Shield, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAdvancedAttributeSet, MaxShield, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAdvancedAttributeSet, StaggerGauge, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAdvancedAttributeSet, MaxStaggerGauge, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAdvancedAttributeSet, AttackPower, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAdvancedAttributeSet, Armor, COND_None, REPNOTIFY_Always);
}

void UAdvancedAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	if (Attribute == GetHealthAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth()); }
	else if (Attribute == GetManaAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxMana()); }
	else if (Attribute == GetStaminaAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxStamina()); }
	else if (Attribute == GetShieldAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxShield()); }
	else if (Attribute == GetStaggerGaugeAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxStaggerGauge()); }
}

void UAdvancedAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		const float RawDamage = GetIncomingDamage();
		SetIncomingDamage(0.f);

		if (Data.Target.HasMatchingGameplayTag(Demo08Tags::State_Invulnerable)) { return; }

		if (RawDamage > 0.f)
		{
			const float Absorbed = FMath::Min(GetShield(), RawDamage);
			const float Overflow = RawDamage - Absorbed;
			if (Absorbed > 0.f) { SetShield(GetShield() - Absorbed); }

			const float NewHP = FMath::Clamp(GetHealth() - Overflow, 0.f, GetMaxHealth());
			SetHealth(NewHP);

			FGameplayTag ReactTag;
			bool bWeak = false;
			if (const FGameplayEffectContext* RawCtx = Data.EffectSpec.GetEffectContext().Get())
			{
				if (RawCtx->GetScriptStruct() == FAdvancedEffectContext::StaticStruct())
				{
					const FAdvancedEffectContext* AdvCtx = static_cast<const FAdvancedEffectContext*>(RawCtx);
					ReactTag = AdvCtx->GetReactionTag();
					bWeak = AdvCtx->DidHitWeakness();
				}
			}

			AActor* Instigator = Data.EffectSpec.GetEffectContext().GetInstigator();
			OnDamageResolved.Broadcast(Instigator, RawDamage, ReactTag, bWeak, NewHP);

			if (NewHP <= 0.f && !bDeathBroadcasted)
			{
				bDeathBroadcasted = true;
				OnOutOfHealth.Broadcast(Instigator);
			}
		}
	}
	else if (Data.EvaluatedData.Attribute == GetIncomingStaggerAttribute())
	{
		const float StaggerAdd = GetIncomingStagger();
		SetIncomingStagger(0.f);

		if (StaggerAdd > 0.f && !Data.Target.HasMatchingGameplayTag(Demo08Tags::State_Boss_Staggered))
		{
			const float NewStagger = FMath::Clamp(GetStaggerGauge() + StaggerAdd, 0.f, GetMaxStaggerGauge());
			SetStaggerGauge(NewStagger);
			if (NewStagger >= GetMaxStaggerGauge() && GetMaxStaggerGauge() > 0.f)
			{
				SetStaggerGauge(0.f);
				OnStaggerBreak.Broadcast();
				if (AActor* Avatar = Data.Target.GetAvatarActor())
				{
					FGameplayEventData EventData;
					EventData.EventTag = Demo08Tags::Event_Boss_StaggerBreak;
					EventData.Target = Avatar;
					UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Avatar, Demo08Tags::Event_Boss_StaggerBreak, EventData);
				}
			}
		}
	}
	else if (Data.EvaluatedData.Attribute == GetManaAttribute()) { SetMana(FMath::Clamp(GetMana(), 0.f, GetMaxMana())); }
	else if (Data.EvaluatedData.Attribute == GetStaminaAttribute()) { SetStamina(FMath::Clamp(GetStamina(), 0.f, GetMaxStamina())); }
	else if (Data.EvaluatedData.Attribute == GetShieldAttribute()) { SetShield(FMath::Clamp(GetShield(), 0.f, GetMaxShield())); }
}

void UAdvancedAttributeSet::OnRep_Health(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAdvancedAttributeSet, Health, OldVal); }
void UAdvancedAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAdvancedAttributeSet, MaxHealth, OldVal); }
void UAdvancedAttributeSet::OnRep_Mana(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAdvancedAttributeSet, Mana, OldVal); }
void UAdvancedAttributeSet::OnRep_MaxMana(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAdvancedAttributeSet, MaxMana, OldVal); }
void UAdvancedAttributeSet::OnRep_Stamina(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAdvancedAttributeSet, Stamina, OldVal); }
void UAdvancedAttributeSet::OnRep_MaxStamina(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAdvancedAttributeSet, MaxStamina, OldVal); }
void UAdvancedAttributeSet::OnRep_Shield(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAdvancedAttributeSet, Shield, OldVal); }
void UAdvancedAttributeSet::OnRep_MaxShield(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAdvancedAttributeSet, MaxShield, OldVal); }
void UAdvancedAttributeSet::OnRep_StaggerGauge(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAdvancedAttributeSet, StaggerGauge, OldVal); }
void UAdvancedAttributeSet::OnRep_MaxStaggerGauge(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAdvancedAttributeSet, MaxStaggerGauge, OldVal); }
void UAdvancedAttributeSet::OnRep_AttackPower(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAdvancedAttributeSet, AttackPower, OldVal); }
void UAdvancedAttributeSet::OnRep_Armor(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAdvancedAttributeSet, Armor, OldVal); }
