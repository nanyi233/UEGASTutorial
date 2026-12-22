#include "Misc/AutomationTest.h"
#include "AbilitySystemGlobals.h"
#include "Characters/AdvancedBossCharacter.h"
#include "Characters/AdvancedPlayerCharacter.h"
#include "Characters/CorruptedSentinelCharacter.h"
#include "Core/AdvancedGameInstance.h"
#include "Core/AdvancedGameMode.h"
#include "World/VillageActors.h"
#include "Core/Demo08GameplayTags.h"
#include "Data/AbilitySetDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GAS/AdvancedEffectContext.h"
#include "GAS/Attributes/AdvancedAttributeSet.h"
#include "GAS/CombatGASComponent.h"
#include "GAS/Effects/Demo08Effects.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	struct FDemo08TestWorld
	{
		UWorld* World = nullptr;
		UGameInstance* GI = nullptr;

		FDemo08TestWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false, FName(TEXT("Demo08TestWorld")));
			FWorldContext& Ctx = GEngine->CreateNewWorldContext(EWorldType::Game);
			Ctx.SetCurrentWorld(World);
			GI = NewObject<UGameInstance>(GEngine);
			GI->AddToRoot();
			Ctx.OwningGameInstance = GI;
			World->SetGameInstance(GI);
			World->GetWorldSettings()->DefaultGameMode = AAdvancedGameMode::StaticClass();
			FURL URL;
			World->InitializeActorsForPlay(URL);
			World->SetGameMode(URL);
			World->BeginPlay();
		}

		~FDemo08TestWorld()
		{
			if (World)
			{
				GEngine->DestroyWorldContext(World);
				World->DestroyWorld(false);
			}
			if (GI) { GI->RemoveFromRoot(); }
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo08DataDrivenAndWeaknessTest,
	"UEGASTutorial.Demo08.DataDrivenAndStaggerBreak",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDemo08DataDrivenAndWeaknessTest::RunTest(const FString& Parameters)
{
	FDemo08TestWorld TW;
	UWorld* W = TW.World;
	TestNotNull(TEXT("World created"), W);

	// 1. Verify Custom UAdvancedAbilitySystemGlobals -> FAdvancedEffectContext
	FGameplayEffectContext* RawCtx = UAbilitySystemGlobals::Get().AllocGameplayEffectContext();
	const bool bIsAdvCtx = (RawCtx && RawCtx->GetScriptStruct() == FAdvancedEffectContext::StaticStruct());
	delete RawCtx;
	TestTrue(TEXT("AbilitySystemGlobals allocates FAdvancedEffectContext"), bIsAdvCtx);

	// 2. Spawn Player & Boss at close combat range
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AAdvancedPlayerCharacter* Player = W->SpawnActor<AAdvancedPlayerCharacter>(AAdvancedPlayerCharacter::StaticClass(), FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, SP);
	AAdvancedGameMode* GM = W->GetAuthGameMode<AAdvancedGameMode>();
	AAdvancedBossCharacter* Boss = GM ? GM->GetActiveBoss() : nullptr;
	TestNotNull(TEXT("Player spawned"), Player);
	TestNotNull(TEXT("Boss spawned by GameMode"), Boss);
	if (!Player || !Boss || !GM) { return false; }

	Boss->SetActorLocation(FVector(240.f, 0.f, 100.f));

	// 3. Verify DataAsset granted 5 abilities and Boss initialized Phase 1 (Weak to Fire)
	TestNotNull(TEXT("Player AbilitySet loaded"), Player->GetActiveAbilitySet());
	TestEqual(TEXT("DataAsset grants 5 active abilities"), Player->GetActiveAbilitySet()->GrantedAbilities.Num(), 5);
	TestEqual(TEXT("Boss starts in Phase 1"), Boss->GetCurrentPhaseIndex(), 1);
	TestEqual(TEXT("Boss Phase 1 weakness is Fire"), Boss->GetCurrentWeakElement(), Demo08Tags::Damage_Element_Fire.GetTag());

	UCombatGASComponent* PASC = Player->GetCombatASC();
	UCombatGASComponent* BASC = Boss->GetCombatASC();
	UAdvancedAttributeSet* PAS = Player->GetAttributeSet();
	UAdvancedAttributeSet* BAS = Boss->GetAttributeSet();

	// 4. Test InputTag -> Frost Wave (applies Frozen) -> Fire Burst (triggers MELT + Phase 1 Fire Weakness!)
	TestTrue(TEXT("InputTag FrostWave activates"), PASC->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_FrostWave));
	TestTrue(TEXT("Boss gains Status.Element.Frozen"), BASC->HasMatchingGameplayTag(Demo08Tags::Status_Element_Frozen));

	const float HPBeforeMelt = BAS->GetHealth();
	TestTrue(TEXT("InputTag FireBurst activates"), PASC->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_FireBurst));
	TestTrue(TEXT("FireBurst deals heavy Melt + Weakness damage (>70)"), (HPBeforeMelt - BAS->GetHealth()) > 70.f);
	TestTrue(TEXT("GameMode recorded Reaction & Weakness hit"), GM->GetReactionsTriggered() >= 1 && GM->GetWeaknessHits() >= 1);

	// 5. Fill Stagger Gauge via Light Combo hits to trigger Event.Boss.StaggerBreak -> UGA_BossStaggered!
	BAS->SetStaggerGauge(90.f);
	TestTrue(TEXT("InputTag LightCombo activates"), PASC->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_LightCombo));
	TestTrue(TEXT("Boss entered State.Boss.Staggered via GameplayEvent"), BASC->HasMatchingGameplayTag(Demo08Tags::State_Boss_Staggered));
	TestEqual(TEXT("GameMode recorded 1 Stagger Break"), GM->GetBossStaggerBreaks(), 1);

	// 6. Test DodgeShield: adds Shield + State.Invulnerable + Cleanses debuff
	PASC->ApplyGameplayEffectSpecToSelf(*PASC->MakeOutgoingSpec(UGE_AdvBurning::StaticClass(), 1.f, PASC->MakeEffectContext()).Data.Get());
	TestTrue(TEXT("Player has Burning before DodgeShield"), PASC->HasMatchingGameplayTag(Demo08Tags::Status_Element_Burning));
	TestTrue(TEXT("InputTag DodgeShield activates"), PASC->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_DodgeShield));
	TestFalse(TEXT("DodgeShield cleansed Burning debuff"), PASC->HasMatchingGameplayTag(Demo08Tags::Status_Element_Burning));
	TestTrue(TEXT("DodgeShield granted Shield (>0) & Invulnerable"), PAS->GetShield() > 0.f && PASC->HasMatchingGameplayTag(Demo08Tags::State_Invulnerable));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo08BossPhasesAndVictoryTest,
	"UEGASTutorial.Demo08.BossPhasesAndVictory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDemo08BossPhasesAndVictoryTest::RunTest(const FString& Parameters)
{
	FDemo08TestWorld TW;
	UWorld* W = TW.World;
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AAdvancedPlayerCharacter* Player = W->SpawnActor<AAdvancedPlayerCharacter>(AAdvancedPlayerCharacter::StaticClass(), FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, SP);
	AAdvancedGameMode* GM = W->GetAuthGameMode<AAdvancedGameMode>();
	AAdvancedBossCharacter* Boss = GM ? GM->GetActiveBoss() : nullptr;
	if (!Player || !Boss || !GM) { return false; }

	Boss->SetActorLocation(FVector(220.f, 0.f, 100.f));
	UCombatGASComponent* PASC = Player->GetCombatASC();
	UCombatGASComponent* BASC = Boss->GetCombatASC();
	UAdvancedAttributeSet* BAS = Boss->GetAttributeSet();

	// Helper: apply direct GAS damage through ExecCalc so phase triggers & death flow cleanly
	auto DealGASBurst = [&](float BaseDmg, const FGameplayTag& ElemTag)
	{
		FGameplayEffectContextHandle Ctx = PASC->MakeEffectContext();
		if (FAdvancedEffectContext* AdvCtx = static_cast<FAdvancedEffectContext*>(const_cast<FGameplayEffectContext*>(Ctx.Get())))
		{
			AdvCtx->SetElementTag(ElemTag);
		}
		FGameplayEffectSpecHandle Spec = PASC->MakeOutgoingSpec(UGE_AdvCombatExec::StaticClass(), 1.f, Ctx);
		Spec.Data->SetSetByCallerMagnitude(Demo08Tags::Data_BaseDamage, BaseDmg);
		Spec.Data->SetSetByCallerMagnitude(Demo08Tags::Data_StaggerDamage, 15.f);
		PASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), BASC);
	};

	// Phase 1 -> Phase 2 (<= 65% of 600 = 390 HP)
	DealGASBurst(230.f, Demo08Tags::Damage_Element_Fire);
	TestEqual(TEXT("Boss transitioned to Phase 2"), Boss->GetCurrentPhaseIndex(), 2);
	TestTrue(TEXT("Boss has State.Boss.Phase2 tag"), BASC->HasMatchingGameplayTag(Demo08Tags::State_Boss_Phase2));
	TestEqual(TEXT("Phase 2 weakness switched to Ice"), Boss->GetCurrentWeakElement(), Demo08Tags::Damage_Element_Ice.GetTag());
	TestTrue(TEXT("Phase 2 granted Phase Shield (>0)"), BAS->GetShield() > 0.f);

	// Break Phase 2 Shield & push to Phase 3 (<= 30% of 600 = 180 HP)
	DealGASBurst(260.f, Demo08Tags::Damage_Element_Ice);
	TestEqual(TEXT("Boss transitioned to Phase 3"), Boss->GetCurrentPhaseIndex(), 3);
	TestTrue(TEXT("Boss has State.Boss.Phase3 tag"), BASC->HasMatchingGameplayTag(Demo08Tags::State_Boss_Phase3));
	TestEqual(TEXT("Phase 3 weakness switched to Lightning"), Boss->GetCurrentWeakElement(), Demo08Tags::Damage_Element_Lightning.GetTag());

	// Finish Boss using Phase 3 Lightning Weakness!
	DealGASBurst(350.f, Demo08Tags::Damage_Element_Lightning);
	TestTrue(TEXT("Boss is Dead"), Boss->IsDead());
	TestTrue(TEXT("Boss has State.Dead tag"), BASC->HasMatchingGameplayTag(Demo08Tags::State_Dead));
	TestEqual(TEXT("GameMode reached Victory state"), GM->GetMatchState(), EAdvMatchState::Victory);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo08VillageIntegrationAndSaveTest,
	"UEGASTutorial.Demo08.VillageIntegrationAndSave",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDemo08VillageIntegrationAndSaveTest::RunTest(const FString& Parameters)
{
	// Create test world backed by real UAdvancedGameInstance to verify village quests, GAS buffs, loot, combat & SaveGame!
	UWorld* W = UWorld::CreateWorld(EWorldType::Game, false, FName(TEXT("Demo08VillageTestWorld")));
	FWorldContext& Ctx = GEngine->CreateNewWorldContext(EWorldType::Game);
	Ctx.SetCurrentWorld(W);
	UAdvancedGameInstance* GI = NewObject<UAdvancedGameInstance>(GEngine);
	GI->AddToRoot();
	GI->ResetProgress();
	Ctx.OwningGameInstance = GI;
	W->SetGameInstance(GI);
	W->GetWorldSettings()->DefaultGameMode = AAdvancedGameMode::StaticClass();
	FURL URL;
	W->InitializeActorsForPlay(URL);
	W->SetGameMode(URL);
	W->BeginPlay();

	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AAdvancedPlayerCharacter* Player = W->SpawnActor<AAdvancedPlayerCharacter>(AAdvancedPlayerCharacter::StaticClass(), FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, SP);
	AVillageNPCActor* Innkeeper = W->SpawnActor<AVillageNPCActor>(AVillageNPCActor::StaticClass(), FVector(120.f, 0.f, 100.f), FRotator::ZeroRotator, SP);
	AVillageNPCActor* Blacksmith = W->SpawnActor<AVillageNPCActor>(AVillageNPCActor::StaticClass(), FVector(220.f, 0.f, 100.f), FRotator::ZeroRotator, SP);
	AVillageTreasureChest* Chest = W->SpawnActor<AVillageTreasureChest>(AVillageTreasureChest::StaticClass(), FVector(100.f, 80.f, 100.f), FRotator::ZeroRotator, SP);
	ACorruptedSentinelCharacter* Sentinel = W->SpawnActor<ACorruptedSentinelCharacter>(ACorruptedSentinelCharacter::StaticClass(), FVector(220.f, 0.f, 100.f), FRotator::ZeroRotator, SP);

	if (Innkeeper) { Innkeeper->NPCRole = EVillageNPCRole::Innkeeper; }
	if (Blacksmith) { Blacksmith->NPCRole = EVillageNPCRole::Blacksmith; }

	bool bOK = true;
	if (!Player || !Innkeeper || !Blacksmith || !Chest || !Sentinel) { bOK = false; }
	else
	{
		UAdvancedAttributeSet* PAS = Player->GetAttributeSet();
		UCombatGASComponent* PASC = Player->GetCombatASC();

		// 1. Loot Hidden Village Chest (+45 Gold, +1 Forge Crystal)
		const int32 GoldStart = GI->GetGold();
		Chest->Interact(Player);
		TestTrue(TEXT("Chest opened & awarded Gold + Forge Crystal"), Chest->IsOpened() && GI->GetGold() > GoldStart && GI->GetForgeCrystals() == 1);

		// 2. Innkeeper Tavern Feast -> applies real GAS UGE_TavernFeastBuff (+30 MaxHP, +6 ATK)
		const float BaseMaxHP = PAS->GetMaxHealth();
		const float BaseATK = PAS->GetAttackPower();
		Innkeeper->Interact(Player);
		Innkeeper->ExecuteDialogueOption(Player, 1);
		TestTrue(TEXT("Innkeeper marked Main Quest talked"), GI->HasTalkedToInnkeeper());
		TestTrue(TEXT("Tavern Feast GAS Buff active (+30 MaxHP, +6 ATK)"),
			PASC->HasMatchingGameplayTag(Demo08Tags::State_Buff_TavernFeast) &&
			PAS->GetMaxHealth() >= BaseMaxHP + 29.f &&
			PAS->GetAttackPower() >= BaseATK + 5.f);

		// 3. Blacksmith Temper Runeblade -> consumes Crystal + Gold, grants permanent GAS Upgrade (+8 ATK, +6 Armor)
		const float PreForgeATK = PAS->GetAttackPower();
		Blacksmith->ExecuteDialogueOption(Player, 1);
		TestEqual(TEXT("Blacksmith upgraded Forge Tier to 1"), GI->GetForgeUpgradeLevel(), 1);
		TestTrue(TEXT("Blacksmith GAS Upgrade increased AttackPower by +8"), PAS->GetAttackPower() >= PreForgeATK + 7.5f);

		// 4. Health Potion restores HP via GAS
		PAS->SetHealth(50.f);
		TestTrue(TEXT("Health Draught consumed"), Player->UseHealthPotion());
		TestTrue(TEXT("Health Draught healed +60 HP via GAS"), PAS->GetHealth() >= 109.f);

		// 5. Defeat Corrupted Sentinel using existing Demo08 GAS combat pipeline -> awards bounty Gold & quest progress
		UCombatGASComponent* SASC = Sentinel->GetCombatASC();
		FGameplayEffectSpecHandle Spec = PASC->MakeOutgoingSpec(UGE_AdvCombatExec::StaticClass(), 1.f, PASC->MakeEffectContext());
		Spec.Data->SetSetByCallerMagnitude(Demo08Tags::Data_BaseDamage, 400.f);
		PASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), SASC);
		TestTrue(TEXT("Corrupted Sentinel slain via Demo08 GAS"), Sentinel->IsDead());
		TestEqual(TEXT("Castle Road Sentinel kill count incremented"), GI->GetSentinelsDefeated(), 1);

		// 6. Save & Reload GameInstance progress from disk!
		const int32 SavedGold = GI->GetGold();
		TestTrue(TEXT("SaveProgress writes SaveGame to disk"), GI->SaveProgress(TEXT("Map_ElderbrookVillage")));
		GI->ResetProgress();
		TestEqual(TEXT("ResetProgress cleared Forge Tier"), GI->GetForgeUpgradeLevel(), 0);
		TestTrue(TEXT("LoadProgress restores SaveGame from disk"), GI->LoadProgress());
		TestEqual(TEXT("Restored Forge Tier == 1"), GI->GetForgeUpgradeLevel(), 1);
		TestEqual(TEXT("Restored Gold matches saved"), GI->GetGold(), SavedGold);
		TestEqual(TEXT("Restored Sentinel count == 1"), GI->GetSentinelsDefeated(), 1);
	}

	GEngine->DestroyWorldContext(W);
	W->DestroyWorld(false);
	GI->RemoveFromRoot();
	return bOK;
}

#endif
