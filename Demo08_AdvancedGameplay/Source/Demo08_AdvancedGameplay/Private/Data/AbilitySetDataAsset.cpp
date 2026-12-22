#include "Data/AbilitySetDataAsset.h"
#include "AbilitySystemComponent.h"
#include "Core/Demo08GameplayTags.h"
#include "GAS/Abilities/Demo08Abilities.h"
#include "GAS/Effects/Demo08Effects.h"

void FAbilitySetGrantedHandles::TakeFromAbilitySystem(UAbilitySystemComponent* ASC)
{
	if (!ASC) { return; }
	for (const FGameplayAbilitySpecHandle& H : AbilityHandles)
	{
		if (H.IsValid()) { ASC->ClearAbility(H); }
	}
	for (const FActiveGameplayEffectHandle& H : EffectHandles)
	{
		if (H.IsValid()) { ASC->RemoveActiveGameplayEffect(H); }
	}
	AbilityHandles.Reset();
	EffectHandles.Reset();
}

void UAbilitySetDataAsset::GiveToAbilitySystem(UAbilitySystemComponent* ASC, FAbilitySetGrantedHandles* OutHandles, UObject* SourceObject) const
{
	if (!ASC || !ASC->IsOwnerActorAuthoritative()) { return; }

	for (const FAbilitySetEntry& Entry : GrantedAbilities)
	{
		if (!Entry.AbilityClass) { continue; }
		FGameplayAbilitySpec Spec(Entry.AbilityClass, Entry.AbilityLevel, INDEX_NONE, SourceObject);
		if (Entry.InputTag.IsValid())
		{
			Spec.GetDynamicSpecSourceTags().AddTag(Entry.InputTag);
		}
		const FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(Spec);
		if (OutHandles) { OutHandles->AbilityHandles.Add(Handle); }
	}

	for (const TSubclassOf<UGameplayEffect>& GEClass : StartupEffects)
	{
		if (!GEClass) { continue; }
		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		Ctx.AddSourceObject(SourceObject);
		FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(GEClass, 1.f, Ctx);
		if (Spec.IsValid())
		{
			const FActiveGameplayEffectHandle Handle = ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
			if (OutHandles) { OutHandles->EffectHandles.Add(Handle); }
		}
	}
}

UAbilitySetDataAsset* UBossPhaseDataAsset::CreateDefaultPlayerAbilitySet(UObject* Outer)
{
	UAbilitySetDataAsset* Set = NewObject<UAbilitySetDataAsset>(Outer);
	Set->LoadoutName = TEXT("Spellblade Boss-Slayer Kit");
	Set->GrantedAbilities = {
		{ UGA_AdvLightCombo::StaticClass(), Demo08Tags::InputTag_Adv_LightCombo, 1, TEXT("Light Combo"), FGameplayTag() },
		{ UGA_AdvFireBurst::StaticClass(), Demo08Tags::InputTag_Adv_FireBurst, 1, TEXT("Fire Burst"), Demo08Tags::Cooldown_Adv_FireBurst },
		{ UGA_AdvFrostWave::StaticClass(), Demo08Tags::InputTag_Adv_FrostWave, 1, TEXT("Frost Wave"), Demo08Tags::Cooldown_Adv_FrostWave },
		{ UGA_AdvStormStrike::StaticClass(), Demo08Tags::InputTag_Adv_StormStrike, 1, TEXT("Storm Strike"), Demo08Tags::Cooldown_Adv_StormStrike },
		{ UGA_AdvDodgeShield::StaticClass(), Demo08Tags::InputTag_Adv_DodgeShield, 1, TEXT("Dodge+Shield"), Demo08Tags::Cooldown_Adv_DodgeShield }
	};
	Set->StartupEffects.Add(UGE_AdvPassiveRegen::StaticClass());
	return Set;
}

UBossPhaseDataAsset* UBossPhaseDataAsset::CreateDefaultBossConfig(UObject* Outer)
{
	UBossPhaseDataAsset* Cfg = NewObject<UBossPhaseDataAsset>(Outer);
	Cfg->BossName = TEXT("Archon of the Elements");
	Cfg->BossMaxHealth = 600.f;
	Cfg->MaxStaggerGauge = 100.f;

	FBossPhaseConfig P1;
	P1.PhaseIndex = 1;
	P1.PhaseTitle = TEXT("Phase 1: Frost Sentinel (Weak: FIRE)");
	P1.HealthThresholdPct = 1.0f;
	P1.PhaseTag = Demo08Tags::State_Boss_Phase1;
	P1.WeakElementTag = Demo08Tags::Damage_Element_Fire;
	P1.BonusShieldOnEnter = 0.f;
	P1.AttackPowerValue = 20.f;
	P1.ArmorValue = 20.f;

	FBossPhaseConfig P2;
	P2.PhaseIndex = 2;
	P2.PhaseTitle = TEXT("Phase 2: Storm Sovereign (Weak: ICE)");
	P2.HealthThresholdPct = 0.65f;
	P2.PhaseTag = Demo08Tags::State_Boss_Phase2;
	P2.WeakElementTag = Demo08Tags::Damage_Element_Ice;
	P2.BonusShieldOnEnter = 120.f;
	P2.AttackPowerValue = 28.f;
	P2.ArmorValue = 30.f;

	FBossPhaseConfig P3;
	P3.PhaseIndex = 3;
	P3.PhaseTitle = TEXT("Phase 3: Ashen Overlord (Weak: LIGHTNING)");
	P3.HealthThresholdPct = 0.30f;
	P3.PhaseTag = Demo08Tags::State_Boss_Phase3;
	P3.WeakElementTag = Demo08Tags::Damage_Element_Lightning;
	P3.BonusShieldOnEnter = 150.f;
	P3.AttackPowerValue = 36.f;
	P3.ArmorValue = 40.f;

	Cfg->Phases = { P1, P2, P3 };
	return Cfg;
}
