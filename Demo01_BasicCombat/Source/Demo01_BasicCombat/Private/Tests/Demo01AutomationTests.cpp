#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "Characters/BasicCombatEnemyCharacter.h"
#include "Characters/BasicCombatPlayerCharacter.h"
#include "Core/BasicCombatGameMode.h"
#include "Core/BasicCombatGameplayTags.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "GAS/Attributes/BasicCombatAttributeSet.h"
#include "GAS/Effects/GE_BasicDamage.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace Demo01TestHelper
{
	struct FScopedTestWorld
	{
		UWorld* World = nullptr;
		UGameInstance* GameInstance = nullptr;
		ABasicCombatGameMode* GameMode = nullptr;

		FScopedTestWorld()
		{
			GameInstance = NewObject<UGameInstance>(GEngine);
			GameInstance->AddToRoot();

			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("Demo01_TestWorld"));
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.OwningGameInstance = GameInstance;
			Context.SetCurrentWorld(World);
			World->SetGameInstance(GameInstance);

			FURL URL;
			if (AWorldSettings* WS = World->GetWorldSettings())
			{
				WS->DefaultGameMode = ABasicCombatGameMode::StaticClass();
			}
			World->InitializeActorsForPlay(URL);
			World->SetGameMode(URL);
			GameMode = World->GetAuthGameMode<ABasicCombatGameMode>();
			World->BeginPlay();
		}

		~FScopedTestWorld()
		{
			if (World)
			{
				GEngine->DestroyWorldContext(World);
				World->DestroyWorld(false);
				World = nullptr;
			}
			if (GameInstance)
			{
				GameInstance->RemoveFromRoot();
				GameInstance = nullptr;
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo01GASCorePipelineTest,
	"UEGASTutorial.Demo01.GASCorePipeline",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo01GASCorePipelineTest::RunTest(const FString& Parameters)
{
	Demo01TestHelper::FScopedTestWorld Env;
	TestNotNull(TEXT("Transient UWorld created"), Env.World);
	if (!Env.World)
	{
		return false;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ABasicCombatPlayerCharacter* Player = Env.World->SpawnActor<ABasicCombatPlayerCharacter>(
		ABasicCombatPlayerCharacter::StaticClass(), FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
	ABasicCombatEnemyCharacter* Enemy = Env.World->SpawnActor<ABasicCombatEnemyCharacter>(
		ABasicCombatEnemyCharacter::StaticClass(), FVector(120.f, 0.f, 100.f), FRotator(0.f, 180.f, 0.f), Params);

	TestNotNull(TEXT("Player spawned"), Player);
	TestNotNull(TEXT("Enemy spawned"), Enemy);
	if (!Player || !Enemy)
	{
		return false;
	}

	UAbilitySystemComponent* PlayerASC = Player->GetAbilitySystemComponent();
	UAbilitySystemComponent* EnemyASC = Enemy->GetAbilitySystemComponent();
	UBasicCombatAttributeSet* PlayerAS = Player->GetAttributeSet();
	UBasicCombatAttributeSet* EnemyAS = Enemy->GetAttributeSet();

	TestNotNull(TEXT("Player ASC valid"), PlayerASC);
	TestNotNull(TEXT("Enemy ASC valid"), EnemyASC);
	TestEqual(TEXT("Player initial Health == 120"), PlayerAS->GetHealth(), 120.f);
	TestEqual(TEXT("Player initial AttackPower == 30"), PlayerAS->GetAttackPower(), 30.f);
	TestEqual(TEXT("Enemy initial Health == 80"), EnemyAS->GetHealth(), 80.f);

	// 1. Activate melee ability: Enemy is at X=120 right in front of Player at X=0
	const bool bActivated = Player->TryActivateMeleeAttack();
	TestTrue(TEXT("Player melee attack GA activated"), bActivated);
	TestTrue(TEXT("Player owns State.Attacking tag while swinging"), PlayerASC->HasMatchingGameplayTag(Demo01Tags::State_Attacking));
	TestEqual(TEXT("Enemy HP reduced by 30 via IncomingDamage GE (80 -> 50)"), EnemyAS->GetHealth(), 50.f);
	TestEqual(TEXT("Enemy IncomingDamage Meta Attribute reset to 0"), EnemyAS->GetIncomingDamage(), 0.f);

	// 2. While State.Attacking is active, second immediate activation must be blocked
	const bool bBlocked = Player->TryActivateMeleeAttack();
	TestFalse(TEXT("Re-activation blocked while State.Attacking is active"), bBlocked);

	// 3. Cancel active attack to simulate recovery completion, then strike twice more to kill enemy (50 -> 20 -> 0)
	PlayerASC->CancelAllAbilities();
	TestFalse(TEXT("State.Attacking removed after end/cancel"), PlayerASC->HasMatchingGameplayTag(Demo01Tags::State_Attacking));

	TestTrue(TEXT("Second melee strike activated"), Player->TryActivateMeleeAttack());
	TestEqual(TEXT("Enemy HP 50 -> 20"), EnemyAS->GetHealth(), 20.f);

	PlayerASC->CancelAllAbilities();
	TestTrue(TEXT("Third lethal melee strike activated"), Player->TryActivateMeleeAttack());
	TestEqual(TEXT("Enemy HP clamped to 0"), EnemyAS->GetHealth(), 0.f);
	TestTrue(TEXT("Enemy is marked Dead"), Enemy->IsDead());
	TestTrue(TEXT("Enemy owns State.Dead tag from UGE_DeadState"), EnemyASC->HasMatchingGameplayTag(Demo01Tags::State_Dead));

	// 4. Dead enemy must NOT be able to activate melee ability
	TestFalse(TEXT("Dead enemy blocked from activating GA_BasicMeleeAttack"), Enemy->TryActivateMeleeAttack());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo01FullCombatLoopTest,
	"UEGASTutorial.Demo01.FullCombatLoop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo01FullCombatLoopTest::RunTest(const FString& Parameters)
{
	Demo01TestHelper::FScopedTestWorld Env;
	if (!Env.World || !Env.GameMode)
	{
		AddError(TEXT("Failed to initialize test world or GameMode"));
		return false;
	}

	TestEqual(TEXT("GameMode spawned 3 default arena enemies"), Env.GameMode->GetTotalEnemies(), 3);
	TestEqual(TEXT("Match state starts InProgress"), static_cast<uint8>(Env.GameMode->GetCombatMatchState()), static_cast<uint8>(EBasicCombatMatchState::InProgress));

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABasicCombatPlayerCharacter* Player = Env.World->SpawnActor<ABasicCombatPlayerCharacter>(
		ABasicCombatPlayerCharacter::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);

	TestNotNull(TEXT("Player spawned for victory loop"), Player);
	if (!Player)
	{
		return false;
	}

	// Kill all enemies using real UGE_BasicDamage GameplayEffect from Player ASC
	UAbilitySystemComponent* PlayerASC = Player->GetAbilitySystemComponent();
	int32 KilledCount = 0;
	for (TActorIterator<ABasicCombatEnemyCharacter> It(Env.World); It; ++It)
	{
		ABasicCombatEnemyCharacter* Enemy = *It;
		UAbilitySystemComponent* EnemyASC = Enemy->GetAbilitySystemComponent();

		FGameplayEffectContextHandle Context = PlayerASC->MakeEffectContext();
		Context.AddInstigator(Player, Player);
		FGameplayEffectSpecHandle Spec = PlayerASC->MakeOutgoingSpec(UGE_BasicDamage::StaticClass(), 1.f, Context);
		Spec.Data->SetSetByCallerMagnitude(Demo01Tags::Data_Damage, 100.f);
		PlayerASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), EnemyASC);
		KilledCount++;
	}

	TestEqual(TEXT("Applied lethal GE to all 3 enemies"), KilledCount, 3);
	TestEqual(TEXT("Alive enemies count reached 0"), Env.GameMode->GetAliveEnemies(), 0);
	TestEqual(TEXT("GameMode transitioned to Victory"),
		static_cast<uint8>(Env.GameMode->GetCombatMatchState()),
		static_cast<uint8>(EBasicCombatMatchState::Victory));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
