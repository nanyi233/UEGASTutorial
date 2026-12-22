#include "Misc/AutomationTest.h"
#include "Characters/CostCooldownEnemyCharacter.h"
#include "Characters/CostCooldownPlayerCharacter.h"
#include "Core/CostCooldownGameMode.h"
#include "Core/Demo02GameplayTags.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "GAS/Attributes/CostCooldownAttributeSet.h"
#include "GAS/CostCooldownASC.h"
#include "GAS/Effects/Demo02Effects.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace Demo02TestHelper
{
	struct FScopedWorld
	{
		UWorld* World = nullptr;
		UGameInstance* GI = nullptr;
		ACostCooldownGameMode* GM = nullptr;

		FScopedWorld()
		{
			GI = NewObject<UGameInstance>(GEngine);
			GI->AddToRoot();
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("Demo02_TestWorld"));
			FWorldContext& Ctx = GEngine->CreateNewWorldContext(EWorldType::Game);
			Ctx.OwningGameInstance = GI;
			Ctx.SetCurrentWorld(World);
			World->SetGameInstance(GI);

			FURL URL;
			if (AWorldSettings* WS = World->GetWorldSettings())
			{
				WS->DefaultGameMode = ACostCooldownGameMode::StaticClass();
			}
			World->InitializeActorsForPlay(URL);
			World->SetGameMode(URL);
			GM = World->GetAuthGameMode<ACostCooldownGameMode>();
			World->BeginPlay();
		}

		~FScopedWorld()
		{
			if (World)
			{
				GEngine->DestroyWorldContext(World);
				World->DestroyWorld(false);
				World = nullptr;
			}
			if (GI) { GI->RemoveFromRoot(); GI = nullptr; }
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo02CostAndCooldownTest,
	"UEGASTutorial.Demo02.CostAndCooldown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo02CostAndCooldownTest::RunTest(const FString& Parameters)
{
	Demo02TestHelper::FScopedWorld Env;
	if (!Env.World) { return false; }

	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACostCooldownPlayerCharacter* Player = Env.World->SpawnActor<ACostCooldownPlayerCharacter>(
		ACostCooldownPlayerCharacter::StaticClass(), FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, P);
	ACostCooldownEnemyCharacter* Enemy = Env.World->SpawnActor<ACostCooldownEnemyCharacter>(
		ACostCooldownEnemyCharacter::StaticClass(), FVector(130.f, 0.f, 100.f), FRotator(0.f, 180.f, 0.f), P);

	UCostCooldownASC* ASC = Player->GetCostCooldownASC();
	UCostCooldownAttributeSet* AS = Player->GetAttributeSet();

	TestEqual(TEXT("Initial Mana == 100"), AS->GetMana(), 100.f);
	TestEqual(TEXT("Initial Stamina == 100"), AS->GetStamina(), 100.f);

	// 1. Activate HeavyCleave via InputTag routing -> spends 30 Mana & enters 4.0s cooldown
	TestTrue(TEXT("HeavyCleave activated via InputTag"), ASC->AbilityInputTagPressed(Demo02Tags::InputTag_Skill_HeavyCleave));
	TestEqual(TEXT("Mana reduced 100 -> 70 by Cost GE"), AS->GetMana(), 70.f);
	TestTrue(TEXT("Cooldown.Skill.HeavyCleave tag granted"), ASC->HasMatchingGameplayTag(Demo02Tags::Cooldown_Skill_HeavyCleave));
	TestTrue(TEXT("Enemy damaged by HeavyCleave"), Enemy->GetAttributeSet()->GetHealth() < 95.f);

	float Rem = 0.f, Total = 0.f;
	TestTrue(TEXT("GetCooldownRemainingByTag returns active CD"), ASC->GetCooldownRemainingByTag(Demo02Tags::Cooldown_Skill_HeavyCleave, Rem, Total));
	TestTrue(TEXT("Cooldown duration == 4.0s"), FMath::IsNearlyEqual(Total, 4.0f, 0.05f));

	// 2a. Immediate re-activation while still in 0.4s swing recovery -> Already Active
	FString LastRejectReason;
	ASC->OnAbilityActivationRejected.AddLambda([&](FGameplayTag, FString Reason) { LastRejectReason = Reason; });
	TestFalse(TEXT("HeavyCleave rejected while still active"), ASC->AbilityInputTagPressed(Demo02Tags::InputTag_Skill_HeavyCleave));
	TestTrue(TEXT("Rejection reason mentions Already Active"), LastRejectReason.Contains(TEXT("Already Active")));

	// 2b. End the 0.4s swing ability while 4.0s Cooldown GE remains active -> must reject with Cooldown
	ASC->CancelAllAbilities();
	TestFalse(TEXT("HeavyCleave rejected while on Cooldown"), ASC->AbilityInputTagPressed(Demo02Tags::InputTag_Skill_HeavyCleave));
	TestTrue(TEXT("Rejection reason mentions Cooldown"), LastRejectReason.Contains(TEXT("Cooldown")));

	// 3. Remove cooldown tag manually & lower Mana to 10 -> must reject due to Insufficient Resource
	ASC->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(Demo02Tags::Cooldown_Skill_HeavyCleave));
	AS->SetMana(10.f);
	TestFalse(TEXT("HeavyCleave rejected when Mana < 30"), ASC->AbilityInputTagPressed(Demo02Tags::InputTag_Skill_HeavyCleave));
	TestTrue(TEXT("Rejection reason mentions Insufficient Resource"), LastRejectReason.Contains(TEXT("Insufficient")));

	// 4. LightSlash costs 0 Mana and restores +15 Mana on hit
	TestTrue(TEXT("LightSlash activates with 10 Mana"), ASC->AbilityInputTagPressed(Demo02Tags::InputTag_Skill_LightSlash));
	TestTrue(TEXT("LightSlash hit restored Mana (> 10)"), AS->GetMana() > 10.f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo02CancelAndVictoryTest,
	"UEGASTutorial.Demo02.CancelAndVictory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo02CancelAndVictoryTest::RunTest(const FString& Parameters)
{
	Demo02TestHelper::FScopedWorld Env;
	if (!Env.World || !Env.GM) { return false; }

	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACostCooldownPlayerCharacter* Player = Env.World->SpawnActor<ACostCooldownPlayerCharacter>(
		ACostCooldownPlayerCharacter::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, P);

	UCostCooldownASC* ASC = Player->GetCostCooldownASC();
	UCostCooldownAttributeSet* AS = Player->GetAttributeSet();

	// Lower player HP to 50, start ChannelHeal -> spends 25 Mana and grants State.Channeling
	AS->SetHealth(50.f);
	TestTrue(TEXT("ChannelHeal activated"), ASC->AbilityInputTagPressed(Demo02Tags::InputTag_Skill_Heal));
	TestTrue(TEXT("State.Channeling active"), ASC->HasMatchingGameplayTag(Demo02Tags::State_Channeling));
	TestEqual(TEXT("Mana reduced 100 -> 75"), AS->GetMana(), 75.f);

	// Activating Dash must spend 25 Stamina AND cancel ChannelHeal via CancelAbilitiesWithTag
	TestTrue(TEXT("Dash activated while channeling"), ASC->AbilityInputTagPressed(Demo02Tags::InputTag_Skill_Dash));
	TestEqual(TEXT("Stamina reduced 100 -> 75"), AS->GetStamina(), 75.f);
	TestFalse(TEXT("ChannelHeal cancelled (State.Channeling removed)"), ASC->HasMatchingGameplayTag(Demo02Tags::State_Channeling));
	TestEqual(TEXT("Cancelled Heal restored 0 HP (still 50)"), AS->GetHealth(), 50.f);

	// Defeat all 4 guards via GAS damage -> Victory
	for (TActorIterator<ACostCooldownEnemyCharacter> It(Env.World); It; ++It)
	{
		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		Ctx.AddInstigator(Player, Player);
		FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(UGE_Demo02Damage::StaticClass(), 1.f, Ctx);
		Spec.Data->SetSetByCallerMagnitude(Demo02Tags::Data_Damage, 200.f);
		ASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), (*It)->GetAbilitySystemComponent());
	}

	TestEqual(TEXT("All 4 guards defeated"), Env.GM->GetAliveEnemies(), 0);
	TestEqual(TEXT("MatchState == Victory"), static_cast<uint8>(Env.GM->GetMatchState()), static_cast<uint8>(EDemo02MatchState::Victory));
	return true;
}

#endif
