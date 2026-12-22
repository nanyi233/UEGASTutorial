#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "Characters/ElementalEnemyCharacter.h"
#include "Characters/ElementalPlayerCharacter.h"
#include "Core/Demo06GameplayTags.h"
#include "Core/ElementalGameMode.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "GAS/Attributes/ElementalAttributeSet.h"
#include "GAS/ElementalEffectContext.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace Demo06TestHelper
{
	struct FScopedWorld
	{
		UWorld* World = nullptr;
		UGameInstance* GI = nullptr;
		AElementalGameMode* GM = nullptr;

		FScopedWorld()
		{
			GI = NewObject<UGameInstance>(GEngine);
			GI->AddToRoot();
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("Demo06_TestWorld"));
			FWorldContext& Ctx = GEngine->CreateNewWorldContext(EWorldType::Game);
			Ctx.OwningGameInstance = GI;
			Ctx.SetCurrentWorld(World);
			World->SetGameInstance(GI);
			FURL URL;
			if (AWorldSettings* WS = World->GetWorldSettings()) { WS->DefaultGameMode = AElementalGameMode::StaticClass(); }
			World->InitializeActorsForPlay(URL);
			World->SetGameMode(URL);
			GM = World->GetAuthGameMode<AElementalGameMode>();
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
	FDemo06ElementalReactionsTest,
	"UEGASTutorial.Demo06.TargetDataAndElementalReactions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo06ElementalReactionsTest::RunTest(const FString& Parameters)
{
	Demo06TestHelper::FScopedWorld Env;
	if (!Env.World) { return false; }

	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AElementalPlayerCharacter* Player = Env.World->SpawnActor<AElementalPlayerCharacter>(AElementalPlayerCharacter::StaticClass(), FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, P);
	AElementalEnemyCharacter* E1 = Env.World->SpawnActor<AElementalEnemyCharacter>(AElementalEnemyCharacter::StaticClass(), FVector(180.f, -80.f, 100.f), FRotator(0.f, 180.f, 0.f), P);
	AElementalEnemyCharacter* E2 = Env.World->SpawnActor<AElementalEnemyCharacter>(AElementalEnemyCharacter::StaticClass(), FVector(180.f, 80.f, 100.f), FRotator(0.f, 180.f, 0.f), P);

	// Verify Custom UElementalAbilitySystemGlobals allocated FElementalGameplayEffectContext
	FGameplayEffectContextHandle TestCtx = Player->GetAbilitySystemComponent()->MakeEffectContext();
	TestTrue(TEXT("AbilitySystemGlobals allocated custom FElementalGameplayEffectContext"),
		TestCtx.IsValid() && TestCtx.Get()->GetScriptStruct() == FElementalGameplayEffectContext::StaticStruct());

	// 1. Multi-Target FrostNova hits BOTH E1 and E2 via TargetDataHandle -> 20 Ice dmg + Status.Element.Frozen
	TestTrue(TEXT("FrostNova activated"), Player->TryActivateSkillByTag(Demo06Tags::Ability_Element_FrostNova));
	TestEqual(TEXT("E1 HP 180 -> 160"), E1->GetAttributeSet()->GetHealth(), 160.f);
	TestEqual(TEXT("E2 HP 180 -> 160"), E2->GetAttributeSet()->GetHealth(), 160.f);
	TestTrue(TEXT("E1 has Status.Element.Frozen"), E1->GetAbilitySystemComponent()->HasMatchingGameplayTag(Demo06Tags::Status_Element_Frozen));
	TestTrue(TEXT("E2 has Status.Element.Frozen"), E2->GetAbilitySystemComponent()->HasMatchingGameplayTag(Demo06Tags::Status_Element_Frozen));

	// 2. FireballBurst on Frozen targets -> MELT (30 * 2.0 = 60 dmg!) + thaws Frozen!
	TestTrue(TEXT("FireballBurst activated"), Player->TryActivateSkillByTag(Demo06Tags::Ability_Element_Fireball));
	TestEqual(TEXT("E1 took 60 Melt damage (160 -> 100)"), E1->GetAttributeSet()->GetHealth(), 100.f);
	TestEqual(TEXT("E1 LastReactionTag == Reaction.Melt via Custom GE Context"), E1->GetLastReactionTag(), Demo06Tags::Reaction_Melt.GetTag());
	TestFalse(TEXT("E1 Frozen thawed by Melt"), E1->GetAbilitySystemComponent()->HasMatchingGameplayTag(Demo06Tags::Status_Element_Frozen));

	// 3. ChainLightning applies Shocked (24 dmg -> 76 HP), then FrostNova triggers SUPERCONDUCT (20 * 1.5 = 30 dmg -> 46 HP + -30% ResShred!)
	TestTrue(TEXT("ChainLightning applied Shocked"), Player->TryActivateSkillByTag(Demo06Tags::Ability_Element_ChainLightning));
	TestTrue(TEXT("E1 has Status.Element.Shocked"), E1->GetAbilitySystemComponent()->HasMatchingGameplayTag(Demo06Tags::Status_Element_Shocked));

	TestTrue(TEXT("FrostNova triggers Superconduct on Shocked"), Player->TryActivateSkillByTag(Demo06Tags::Ability_Element_FrostNova));
	TestEqual(TEXT("E1 LastReactionTag == Reaction.Superconduct"), E1->GetLastReactionTag(), Demo06Tags::Reaction_Superconduct.GetTag());
	TestTrue(TEXT("E1 received Status.Debuff.ResShred (-0.30 Resistance)"),
		FMath::IsNearlyEqual(E1->GetAttributeSet()->GetElementalResistance(), -0.30f, 0.01f));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo06SquadVictoryTest,
	"UEGASTutorial.Demo06.SquadClearVictory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo06SquadVictoryTest::RunTest(const FString& Parameters)
{
	Demo06TestHelper::FScopedWorld Env;
	if (!Env.World || !Env.GM) { return false; }

	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AElementalPlayerCharacter* Player = Env.World->SpawnActor<AElementalPlayerCharacter>(AElementalPlayerCharacter::StaticClass(), FVector(300.f, 0.f, 100.f), FRotator::ZeroRotator, P);

	// Repeated FrostNova + Fireball Melt combos wipe all 4 Golems!
	for (int32 i = 0; i < 6 && Env.GM->GetMatchState() == EDemo06MatchState::InProgress; ++i)
	{
		Player->TryActivateSkillByTag(Demo06Tags::Ability_Element_FrostNova);
		Player->TryActivateSkillByTag(Demo06Tags::Ability_Element_Fireball);
	}

	TestEqual(TEXT("All 4 Golems defeated via multi-target Melt combos"), Env.GM->GetAliveEnemies(), 0);
	TestEqual(TEXT("MatchState == Victory"), static_cast<uint8>(Env.GM->GetMatchState()), static_cast<uint8>(EDemo06MatchState::Victory));
	return true;
}

#endif
