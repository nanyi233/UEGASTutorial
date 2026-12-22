#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "Characters/RPGEnemyCharacter.h"
#include "Characters/RPGPlayerCharacter.h"
#include "Core/Demo04GameplayTags.h"
#include "Core/RPGGameMode.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "GAS/Attributes/RPGAttributeSet.h"
#include "GAS/Effects/Demo04Effects.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace Demo04TestHelper
{
	struct FScopedWorld
	{
		UWorld* World = nullptr;
		UGameInstance* GI = nullptr;
		ARPGGameMode* GM = nullptr;

		FScopedWorld()
		{
			GI = NewObject<UGameInstance>(GEngine);
			GI->AddToRoot();
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("Demo04_TestWorld"));
			FWorldContext& Ctx = GEngine->CreateNewWorldContext(EWorldType::Game);
			Ctx.OwningGameInstance = GI;
			Ctx.SetCurrentWorld(World);
			World->SetGameInstance(GI);
			FURL URL;
			if (AWorldSettings* WS = World->GetWorldSettings()) { WS->DefaultGameMode = ARPGGameMode::StaticClass(); }
			World->InitializeActorsForPlay(URL);
			World->SetGameMode(URL);
			GM = World->GetAuthGameMode<ARPGGameMode>();
			World->BeginPlay();
		}

		~FScopedWorld()
		{
			if (World) { GEngine->DestroyWorldContext(World); World->DestroyWorld(false); }
			if (GI) { GI->RemoveFromRoot(); }
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo04ExecCalcAndBaseVsCurrentTest,
	"UEGASTutorial.Demo04.ExecCalcAndBaseVsCurrent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo04ExecCalcAndBaseVsCurrentTest::RunTest(const FString& Parameters)
{
	Demo04TestHelper::FScopedWorld Env;
	if (!Env.World) { return false; }

	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ARPGPlayerCharacter* Player = Env.World->SpawnActor<ARPGPlayerCharacter>(ARPGPlayerCharacter::StaticClass(), FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, P);
	ARPGEnemyCharacter* Dummy = Env.World->SpawnActor<ARPGEnemyCharacter>(ARPGEnemyCharacter::StaticClass(), FVector(200.f, 0.f, 100.f), FRotator(0.f, 180.f, 0.f), P);
	Dummy->ConfigureStats(1, 500.f, 10.f, 100.f, 0.f, TEXT("ArmoredDummy"), FLinearColor::Red);

	UAbilitySystemComponent* PASC = Player->GetAbilitySystemComponent();
	URPGAttributeSet* PAS = Player->GetAttributeSet();

	// 1. ExecCalc deterministic check: ATK=24, Mult=1.0, Lv=1, Armor=100 -> 24 * (100/200) = 12.0 dmg
	FGameplayEffectContextHandle Ctx = PASC->MakeEffectContext();
	Ctx.AddInstigator(Player, Player);
	FGameplayEffectSpecHandle Spec = PASC->MakeOutgoingSpec(UGE_RPGDamageExec::StaticClass(), 1.f, Ctx);
	Spec.Data->SetSetByCallerMagnitude(Demo04Tags::Data_SkillMultiplier, 1.0f);
	Spec.Data->SetSetByCallerMagnitude(Demo04Tags::Data_ForceNoCrit, 1.0f);
	PASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), Dummy->GetAbilitySystemComponent());
	TestTrue(TEXT("ExecCalc Armor mitigation: 500 - 12 == 488"), FMath::IsNearlyEqual(Dummy->GetAttributeSet()->GetHealth(), 488.f, 0.1f));

	// 2. Base Value vs Current Value via WarCry Duration Buff (+12 Current ATK, Base remains 24)
	TestTrue(TEXT("WarCry activated"), Player->TryActivateSkillByTag(Demo04Tags::Ability_Skill_WarCry));
	TestEqual(TEXT("AttackPower BaseValue unchanged at 24"), PAS->AttackPower.GetBaseValue(), 24.f);
	TestEqual(TEXT("AttackPower CurrentValue boosted to 36"), PAS->GetAttackPower(), 36.f);

	// 3. Buffed damage vs Armor=100: 36 * (100/200) = 18.0 dmg -> 488 - 18 == 470
	FGameplayEffectSpecHandle Spec2 = PASC->MakeOutgoingSpec(UGE_RPGDamageExec::StaticClass(), 1.f, Ctx);
	Spec2.Data->SetSetByCallerMagnitude(Demo04Tags::Data_SkillMultiplier, 1.0f);
	Spec2.Data->SetSetByCallerMagnitude(Demo04Tags::Data_ForceNoCrit, 1.0f);
	PASC->ApplyGameplayEffectSpecToTarget(*Spec2.Data.Get(), Dummy->GetAbilitySystemComponent());
	TestTrue(TEXT("Buffed ExecCalc damage: 488 - 18 == 470"), FMath::IsNearlyEqual(Dummy->GetAttributeSet()->GetHealth(), 470.f, 0.1f));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo04XPAndWaveProgressionTest,
	"UEGASTutorial.Demo04.XPAndWaveProgression",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo04XPAndWaveProgressionTest::RunTest(const FString& Parameters)
{
	Demo04TestHelper::FScopedWorld Env;
	if (!Env.World || !Env.GM) { return false; }

	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ARPGPlayerCharacter* Player = Env.World->SpawnActor<ARPGPlayerCharacter>(ARPGPlayerCharacter::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, P);
	UAbilitySystemComponent* PASC = Player->GetAbilitySystemComponent();
	URPGAttributeSet* PAS = Player->GetAttributeSet();

	const float Lv1BaseATK = PAS->AttackPower.GetBaseValue();
	const float Lv1MaxHP = PAS->GetMaxHealth();
	TestEqual(TEXT("Starts at Wave 1"), Env.GM->GetCurrentWave(), 1);
	TestEqual(TEXT("Starts at Level 1"), PAS->GetLevel(), 1.f);

	auto KillCurrentWave = [&]()
	{
		TArray<ARPGEnemyCharacter*> LiveEnemies;
		for (TActorIterator<ARPGEnemyCharacter> It(Env.World); It; ++It)
		{
			if (IsValid(*It) && !(*It)->IsDead()) { LiveEnemies.Add(*It); }
		}
		for (ARPGEnemyCharacter* E : LiveEnemies)
		{
			FGameplayEffectContextHandle Ctx = PASC->MakeEffectContext();
			Ctx.AddInstigator(Player, Player);
			FGameplayEffectSpecHandle Spec = PASC->MakeOutgoingSpec(UGE_RPGDamageExec::StaticClass(), PAS->GetLevel(), Ctx);
			Spec.Data->SetSetByCallerMagnitude(Demo04Tags::Data_SkillMultiplier, 50.f);
			PASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), E->GetAbilitySystemComponent());
		}
	};

	// Wave 1 (2x65 XP = 130 XP -> Level 2, 30/200 XP)
	KillCurrentWave();
	TestEqual(TEXT("Advanced to Level 2 after Wave 1"), PAS->GetLevel(), 2.f);
	TestTrue(TEXT("Base AttackPower grew permanently on LevelUp"), PAS->AttackPower.GetBaseValue() > Lv1BaseATK);
	TestTrue(TEXT("MMC MaxHealth grew on LevelUp (80 + 14*5 + 2*15 = 180)"), FMath::IsNearlyEqual(PAS->GetMaxHealth(), 180.f, 0.1f));
	TestTrue(TEXT("MaxHealth > Lv1 MaxHealth"), PAS->GetMaxHealth() > Lv1MaxHP);
	TestEqual(TEXT("Advanced to Wave 2"), Env.GM->GetCurrentWave(), 2);

	// Wave 2 (2x110 XP = 220 XP -> Level 3)
	KillCurrentWave();
	TestEqual(TEXT("Advanced to Level 3 after Wave 2"), PAS->GetLevel(), 3.f);
	TestEqual(TEXT("Advanced to Wave 3"), Env.GM->GetCurrentWave(), 3);

	// Wave 3 (Elite Champion -> Victory!)
	KillCurrentWave();
	TestEqual(TEXT("All 3 Waves cleared -> Victory"), static_cast<uint8>(Env.GM->GetMatchState()), static_cast<uint8>(EDemo04MatchState::Victory));
	return true;
}

#endif
