#include "GAS/Attributes/RPGAttributeSet.h"
#include "Demo04_RPGProgression.h"
#include "GameplayEffectExtension.h"
#include "GAS/Effects/Demo04Effects.h"
#include "Net/UnrealNetwork.h"

URPGAttributeSet::URPGAttributeSet()
{
	InitLevel(1.f);
	InitXP(0.f);
	InitXPToNextLevel(100.f);
	InitStrength(10.f);
	InitAgility(8.f);
	InitMaxHealth(120.f);
	InitHealth(120.f);
	InitAttackPower(24.f);
	InitArmor(15.f);
	InitCritChance(0.15f);
	InitCritMultiplier(1.75f);
	InitIncomingDamage(0.f);
	InitIncomingXP(0.f);
}

void URPGAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(URPGAttributeSet, Level, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(URPGAttributeSet, XP, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(URPGAttributeSet, XPToNextLevel, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(URPGAttributeSet, Strength, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(URPGAttributeSet, Agility, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(URPGAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(URPGAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(URPGAttributeSet, AttackPower, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(URPGAttributeSet, Armor, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(URPGAttributeSet, CritChance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(URPGAttributeSet, CritMultiplier, COND_None, REPNOTIFY_Always);
}

void URPGAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	if (Attribute == GetMaxHealthAttribute()) { NewValue = FMath::Max(NewValue, 1.f); }
	else if (Attribute == GetHealthAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth()); }
	else if (Attribute == GetCritChanceAttribute()) { NewValue = FMath::Clamp(NewValue, 0.f, 1.f); }
	else if (Attribute == GetArmorAttribute()) { NewValue = FMath::Max(NewValue, 0.f); }
}

void URPGAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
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
			OnDamageTaken.Broadcast(Instigator, Damage, NewHP);

			if (NewHP <= 0.f && !bDeathBroadcasted)
			{
				bDeathBroadcasted = true;
				OnOutOfHealth.Broadcast(Instigator);
			}
		}
	}
	else if (Data.EvaluatedData.Attribute == GetIncomingXPAttribute())
	{
		const float GainedXP = GetIncomingXP();
		SetIncomingXP(0.f);

		if (GainedXP > 0.f)
		{
			float CurrentXP = GetXP() + GainedXP;
			int32 OldLvl = FMath::RoundToInt(GetLevel());
			int32 CurLvl = OldLvl;

			UAbilitySystemComponent* TargetASC = GetOwningAbilitySystemComponent();
			while (CurrentXP >= GetXPToNextLevel())
			{
				CurrentXP -= GetXPToNextLevel();
				CurLvl++;
				SetXPToNextLevel(100.f * CurLvl);

				// Apply GameplayEffect-driven LevelUp growth (permanently modifies BaseValues!)
				if (TargetASC)
				{
					FGameplayEffectContextHandle Ctx = TargetASC->MakeEffectContext();
					Ctx.AddSourceObject(TargetASC->GetAvatarActor());
					FGameplayEffectSpecHandle LevelSpec = TargetASC->MakeOutgoingSpec(UGE_LevelUpGrowth::StaticClass(), CurLvl, Ctx);
					if (LevelSpec.IsValid())
					{
						TargetASC->ApplyGameplayEffectSpecToSelf(*LevelSpec.Data.Get());
					}

					// Recalculate MaxHealth via MMC GameplayEffect and full heal
					FGameplayEffectSpecHandle MaxHPSpec = TargetASC->MakeOutgoingSpec(UGE_RecalcMaxHealthMMC::StaticClass(), CurLvl, Ctx);
					if (MaxHPSpec.IsValid())
					{
						TargetASC->ApplyGameplayEffectSpecToSelf(*MaxHPSpec.Data.Get());
					}
					SetHealth(GetMaxHealth());
				}
			}

			SetXP(CurrentXP);

			if (CurLvl > OldLvl)
			{
				UE_LOG(LogDemo04GAS, Log, TEXT("[LevelUp] Level %d -> %d | STR=%.0f AGI=%.0f MaxHP=%.0f ATK=%.0f Armor=%.0f"),
					OldLvl, CurLvl, GetStrength(), GetAgility(), GetMaxHealth(), GetAttackPower(), GetArmor());
				OnLevelUp.Broadcast(OldLvl, CurLvl);
			}
		}
	}
	else if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, GetMaxHealth()));
	}
}

void URPGAttributeSet::OnRep_Level(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(URPGAttributeSet, Level, OldVal); }
void URPGAttributeSet::OnRep_XP(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(URPGAttributeSet, XP, OldVal); }
void URPGAttributeSet::OnRep_XPToNextLevel(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(URPGAttributeSet, XPToNextLevel, OldVal); }
void URPGAttributeSet::OnRep_Strength(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(URPGAttributeSet, Strength, OldVal); }
void URPGAttributeSet::OnRep_Agility(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(URPGAttributeSet, Agility, OldVal); }
void URPGAttributeSet::OnRep_Health(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(URPGAttributeSet, Health, OldVal); }
void URPGAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(URPGAttributeSet, MaxHealth, OldVal); }
void URPGAttributeSet::OnRep_AttackPower(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(URPGAttributeSet, AttackPower, OldVal); }
void URPGAttributeSet::OnRep_Armor(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(URPGAttributeSet, Armor, OldVal); }
void URPGAttributeSet::OnRep_CritChance(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(URPGAttributeSet, CritChance, OldVal); }
void URPGAttributeSet::OnRep_CritMultiplier(const FGameplayAttributeData& OldVal) { GAMEPLAYATTRIBUTE_REPNOTIFY(URPGAttributeSet, CritMultiplier, OldVal); }
