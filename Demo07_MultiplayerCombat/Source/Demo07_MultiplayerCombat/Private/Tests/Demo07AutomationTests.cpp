#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "Characters/MPCombatCharacter.h"
#include "Core/Demo07GameplayTags.h"
#include "Core/MPCombatGameMode.h"
#include "Core/MPCombatGameState.h"
#include "Core/MPCombatPlayerState.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "GAS/Abilities/Demo07Abilities.h"
#include "GAS/Attributes/MPCombatAttributeSet.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace Demo07TestHelper
{
	struct FScopedMPWorld
	{
		UWorld* World = nullptr;
		UGameInstance* GI = nullptr;
		AMPCombatGameMode* GM = nullptr;

		FScopedMPWorld()
		{
			GI = NewObject<UGameInstance>(GEngine);
			GI->AddToRoot();
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("Demo07_TestWorld"));
			FWorldContext& Ctx = GEngine->CreateNewWorldContext(EWorldType::Game);
			Ctx.OwningGameInstance = GI;
			Ctx.SetCurrentWorld(World);
			World->SetGameInstance(GI);
			FURL URL;
			if (AWorldSettings* WS = World->GetWorldSettings()) { WS->DefaultGameMode = AMPCombatGameMode::StaticClass(); }
			World->InitializeActorsForPlay(URL);
			World->SetGameMode(URL);
			GM = World->GetAuthGameMode<AMPCombatGameMode>();
			World->BeginPlay();
		}

		~FScopedMPWorld()
		{
			if (World) { GEngine->DestroyWorldContext(World); World->DestroyWorld(false); }
			if (GI) { GI->RemoveFromRoot(); }
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo07PlayerStateASCAndAuthorityTest,
	"UEGASTutorial.Demo07.PlayerStateASCAndServerAuthority",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo07PlayerStateASCAndAuthorityTest::RunTest(const FString& Parameters)
{
	Demo07TestHelper::FScopedMPWorld Env;
	if (!Env.World || !Env.GM) { return false; }

	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Spawn 2 Players with separate PlayerControllers & PlayerStates
	APlayerController* PC1 = Env.World->SpawnActor<APlayerController>(APlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, P);
	AMPCombatPlayerState* PS1 = Env.World->SpawnActor<AMPCombatPlayerState>(AMPCombatPlayerState::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, P);
	PS1->SetPlayerName(TEXT("Player1"));
	PC1->PlayerState = PS1;

	APlayerController* PC2 = Env.World->SpawnActor<APlayerController>(APlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, P);
	AMPCombatPlayerState* PS2 = Env.World->SpawnActor<AMPCombatPlayerState>(AMPCombatPlayerState::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, P);
	PS2->SetPlayerName(TEXT("Player2"));
	PC2->PlayerState = PS2;

	AMPCombatCharacter* Char1 = Env.World->SpawnActor<AMPCombatCharacter>(AMPCombatCharacter::StaticClass(), FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, P);
	AMPCombatCharacter* Char2 = Env.World->SpawnActor<AMPCombatCharacter>(AMPCombatCharacter::StaticClass(), FVector(220.f, 0.f, 100.f), FRotator(0.f, 180.f, 0.f), P);
	PC1->Possess(Char1);
	PC2->Possess(Char2);

	UAbilitySystemComponent* ASC1 = Char1->GetAbilitySystemComponent();
	UAbilitySystemComponent* ASC2 = Char2->GetAbilitySystemComponent();
	TestNotNull(TEXT("Player1 ASC valid via PlayerState"), ASC1);
	TestNotNull(TEXT("Player2 ASC valid via PlayerState"), ASC2);
	if (!ASC1 || !ASC2) { return false; }

	// 1. Verify Owner = PlayerState, Avatar = Character, ReplicationMode = Mixed
	TestEqual(TEXT("ASC1 OwnerActor == PlayerState1"), ASC1->GetOwnerActor(), static_cast<AActor*>(PS1));
	TestEqual(TEXT("ASC1 AvatarActor == Char1"), ASC1->GetAvatarActor(), static_cast<AActor*>(Char1));
	TestEqual(TEXT("ASC1 ReplicationMode == Mixed"), static_cast<uint8>(ASC1->ReplicationMode), static_cast<uint8>(EGameplayEffectReplicationMode::Mixed));

	// 2. Verify NetExecutionPolicy of abilities (LocalPredicted vs ServerOnly)
	TestEqual(TEXT("PredictedBolt is LocalPredicted"),
		static_cast<uint8>(GetDefault<UGA_MPPredictedBolt>()->GetNetExecutionPolicy()),
		static_cast<uint8>(EGameplayAbilityNetExecutionPolicy::LocalPredicted));
	TestEqual(TEXT("ServerHeal is ServerOnly"),
		static_cast<uint8>(GetDefault<UGA_MPServerHeal>()->GetNetExecutionPolicy()),
		static_cast<uint8>(EGameplayAbilityNetExecutionPolicy::ServerOnly));

	// 3. Player1 attacks Player2 with PredictedBolt (ServerAuth hit -> 35 dmg each, 4 hits kill 120 HP)
	for (int32 i = 0; i < 4; ++i)
	{
		TestTrue(TEXT("Player1 fires PredictedBolt"), Char1->TryActivateSkillByTag(Demo07Tags::Ability_MP_PredictedBolt));
	}
	TestEqual(TEXT("Player2 HP reached 0"), PS2->GetAttributeSet()->GetHealth(), 0.f);
	TestTrue(TEXT("Player2 Char marked Dead"), Char2->IsDead());
	TestEqual(TEXT("Player1 KillCount persisted on PlayerState == 1"), PS1->GetKillCount(), 1);
	TestEqual(TEXT("Player2 DeathCount persisted on PlayerState == 1"), PS2->GetDeathCount(), 1);

	// 4. Respawn Player2 -> New Avatar pawn links to SAME PlayerState & ASC with restored Health and preserved DeathCount!
	AMPCombatCharacter* RespawnedChar2 = Env.World->SpawnActor<AMPCombatCharacter>(AMPCombatCharacter::StaticClass(), FVector(220.f, 0.f, 100.f), FRotator(0.f, 180.f, 0.f), P);
	PC2->Possess(RespawnedChar2);
	TestEqual(TEXT("Respawned Char2 shares SAME PlayerState ASC"), RespawnedChar2->GetAbilitySystemComponent(), ASC2);
	TestEqual(TEXT("Respawned Char2 AvatarActor updated"), ASC2->GetAvatarActor(), static_cast<AActor*>(RespawnedChar2));
	TestEqual(TEXT("Respawned Char2 Health restored to 120"), PS2->GetAttributeSet()->GetHealth(), 120.f);
	TestEqual(TEXT("Player2 DeathCount survived respawn"), PS2->GetDeathCount(), 1);

	// 5. ServerOnly Heal works when Player2 is damaged
	PS2->GetAttributeSet()->SetHealth(60.f);
	TestTrue(TEXT("Player2 activates ServerOnly Heal"), RespawnedChar2->TryActivateSkillByTag(Demo07Tags::Ability_MP_ServerHeal));
	TestEqual(TEXT("ServerOnly Heal restored 60 -> 100 HP"), PS2->GetAttributeSet()->GetHealth(), 100.f);

	return true;
}

#endif
