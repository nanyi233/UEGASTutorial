#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "Characters/BuffDebuffEnemyCharacter.h"
#include "Characters/BuffDebuffPlayerCharacter.h"
#include "Core/BuffDebuffGameMode.h"
#include "Core/Demo03GameplayTags.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/WorldSettings.h"
#include "GAS/Attributes/BuffDebuffAttributeSet.h"
#include "GAS/Effects/Demo03Effects.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace Demo03TestHelper
{
	struct FScopedWorld
	{
		UWorld* World = nullptr;
		UGameInstance* GI = nullptr;
		ABuffDebuffGameMode* GM = nullptr;

		FScopedWorld()
		{
			GI = NewObject<UGameInstance>(GEngine);
			GI->AddToRoot();
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("Demo03_TestWorld"));
			FWorldContext& Ctx = GEngine->CreateNewWorldContext(EWorldType::Game);
			Ctx.OwningGameInstance = GI;
			Ctx.SetCurrentWorld(World);
			World->SetGameInstance(GI);
			FURL URL;
			if (AWorldSettings* WS = World->GetWorldSettings()) { WS->DefaultGameMode = ABuffDebuffGameMode::StaticClass(); }
			World->InitializeActorsForPlay(URL);
			World->SetGameMode(URL);
			GM = World->GetAuthGameMode<ABuffDebuffGameMode>();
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
	FDemo03StackingShieldSlowTest,
	"UEGASTutorial.Demo03.StackingShieldSlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo03StackingShieldSlowTest::RunTest(const FString& Parameters)
{
	Demo03TestHelper::FScopedWorld Env;
	if (!Env.World) { return false; }

	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABuffDebuffPlayerCharacter* Player = Env.World->SpawnActor<ABuffDebuffPlayerCharacter>(ABuffDebuffPlayerCharacter::StaticClass(), FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, P);
	ABuffDebuffEnemyCharacter* Enemy = Env.World->SpawnActor<ABuffDebuffEnemyCharacter>(ABuffDebuffEnemyCharacter::StaticClass(), FVector(120.f, 0.f, 100.f), FRotator(0.f, 180.f, 0.f), P);

	UAbilitySystemComponent* PASC = Player->GetAbilitySystemComponent();
	UAbilitySystemComponent* EASC = Enemy->GetAbilitySystemComponent();

	// 1. Infinite Vigor Aura adds +20 MaxHealth (120 -> 140)
	TestEqual(TEXT("Player Infinite Vigor MaxHealth == 140"), Player->GetAttributeSet()->GetMaxHealth(), 140.f);
	TestTrue(TEXT("Player has Status.Buff.Vigor"), PASC->HasMatchingGameplayTag(Demo03Tags::Status_Buff_Vigor));

	// 2. Poison stacking capped at 5
	for (int32 i = 0; i < 7; ++i)
	{
		FGameplayEffectContextHandle Ctx = PASC->MakeEffectContext();
		PASC->ApplyGameplayEffectSpecToTarget(*PASC->MakeOutgoingSpec(UGE_Debuff_Poison::StaticClass(), 1.f, Ctx).Data.Get(), EASC);
	}
	TestEqual(TEXT("Poison stacks capped at StackLimitCount == 5"), Enemy->GetPoisonStackCount(), 5);
	TestTrue(TEXT("Enemy owns Status.Debuff.Poison"), EASC->HasMatchingGameplayTag(Demo03Tags::Status_Debuff_Poison));

	// 3. Frost Slow reduces MoveSpeed 500 -> 320 and updates MaxWalkSpeed
	TestTrue(TEXT("FrostSlow activated"), Player->TryActivateSkillByTag(Demo03Tags::Ability_Skill_FrostSlow));
	TestEqual(TEXT("Enemy MoveSpeed reduced 500 -> 320"), Enemy->GetAttributeSet()->GetMoveSpeed(), 320.f);
	TestEqual(TEXT("Enemy CharacterMovement MaxWalkSpeed synced to 320"), Enemy->GetCharacterMovement()->MaxWalkSpeed, 320.f);

	// 4. Shield absorbs damage before Health + Battle Fury increases AttackPower
	TestTrue(TEXT("ArcaneShield activated"), Player->TryActivateSkillByTag(Demo03Tags::Ability_Skill_ArcaneShield));
	TestEqual(TEXT("Player Shield == 60"), Player->GetAttributeSet()->GetShield(), 60.f);
	TestEqual(TEXT("Player AttackPower boosted 20 -> 35"), Player->GetAttributeSet()->GetAttackPower(), 35.f);

	FGameplayEffectContextHandle DmgCtx = EASC->MakeEffectContext();
	FGameplayEffectSpecHandle DmgSpec = EASC->MakeOutgoingSpec(UGE_Demo03Damage::StaticClass(), 1.f, DmgCtx);
	DmgSpec.Data->SetSetByCallerMagnitude(Demo03Tags::Data_Damage, 80.f);
	EASC->ApplyGameplayEffectSpecToTarget(*DmgSpec.Data.Get(), PASC);

	TestEqual(TEXT("Shield fully absorbed 60 -> 0"), Player->GetAttributeSet()->GetShield(), 0.f);
	TestEqual(TEXT("Remaining 20 overflow reduced HP 140 -> 120"), Player->GetAttributeSet()->GetHealth(), 120.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo03CleanseImmunityVictoryTest,
	"UEGASTutorial.Demo03.CleanseImmunityVictory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo03CleanseImmunityVictoryTest::RunTest(const FString& Parameters)
{
	Demo03TestHelper::FScopedWorld Env;
	if (!Env.World || !Env.GM) { return false; }

	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABuffDebuffPlayerCharacter* Player = Env.World->SpawnActor<ABuffDebuffPlayerCharacter>(ABuffDebuffPlayerCharacter::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, P);
	UAbilitySystemComponent* PASC = Player->GetAbilitySystemComponent();

	// Apply both Poison and Slow to Player
	FGameplayEffectContextHandle Ctx = PASC->MakeEffectContext();
	PASC->ApplyGameplayEffectSpecToSelf(*PASC->MakeOutgoingSpec(UGE_Debuff_Poison::StaticClass(), 1.f, Ctx).Data.Get());
	PASC->ApplyGameplayEffectSpecToSelf(*PASC->MakeOutgoingSpec(UGE_Debuff_Slow::StaticClass(), 1.f, Ctx).Data.Get());
	TestTrue(TEXT("Player is poisoned before Cleanse"), PASC->HasMatchingGameplayTag(Demo03Tags::Status_Debuff_Poison));
	TestTrue(TEXT("Player is slowed before Cleanse"), PASC->HasMatchingGameplayTag(Demo03Tags::Status_Debuff_Slow));

	// Activate CleanseWard -> purges BOTH Poison & Slow + grants Debuff Immunity
	TestTrue(TEXT("CleanseWard activated"), Player->TryActivateSkillByTag(Demo03Tags::Ability_Skill_CleanseWard));
	TestFalse(TEXT("Poison removed by URemoveOtherGameplayEffectComponent"), PASC->HasMatchingGameplayTag(Demo03Tags::Status_Debuff_Poison));
	TestFalse(TEXT("Slow removed by URemoveOtherGameplayEffectComponent"), PASC->HasMatchingGameplayTag(Demo03Tags::Status_Debuff_Slow));
	TestTrue(TEXT("Status.Buff.Immune active"), PASC->HasMatchingGameplayTag(Demo03Tags::Status_Buff_Immune));

	// Attempt to re-apply Poison while Immune -> MUST be blocked by UImmunityGameplayEffectComponent
	FActiveGameplayEffectHandle BlockedHandle = PASC->ApplyGameplayEffectSpecToSelf(*PASC->MakeOutgoingSpec(UGE_Debuff_Poison::StaticClass(), 1.f, Ctx).Data.Get());
	TestFalse(TEXT("Poison blocked by Debuff Immunity"), BlockedHandle.WasSuccessfullyApplied());
	TestEqual(TEXT("Poison stack count remains 0"), Player->GetPoisonStackCount(), 0);

	// Defeat all 3 Wardens -> Victory
	for (TActorIterator<ABuffDebuffEnemyCharacter> It(Env.World); It; ++It)
	{
		FGameplayEffectSpecHandle KillSpec = PASC->MakeOutgoingSpec(UGE_Demo03Damage::StaticClass(), 1.f, Ctx);
		KillSpec.Data->SetSetByCallerMagnitude(Demo03Tags::Data_Damage, 300.f);
		PASC->ApplyGameplayEffectSpecToTarget(*KillSpec.Data.Get(), (*It)->GetAbilitySystemComponent());
	}
	TestEqual(TEXT("MatchState == Victory"), static_cast<uint8>(Env.GM->GetMatchState()), static_cast<uint8>(EDemo03MatchState::Victory));
	return true;
}

#endif
