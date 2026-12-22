#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "Characters/ComboEnemyCharacter.h"
#include "Characters/ComboPlayerCharacter.h"
#include "Core/ComboCombatGameMode.h"
#include "Core/Demo05GameplayTags.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "GAS/Abilities/Demo05Abilities.h"
#include "GAS/Attributes/ComboAttributeSet.h"
#include "GAS/Effects/Demo05Effects.h"
#include "GAS/Tasks/AbilityTask_ComboPhase.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace Demo05TestHelper
{
	struct FScopedWorld
	{
		UWorld* World = nullptr;
		UGameInstance* GI = nullptr;
		AComboCombatGameMode* GM = nullptr;

		FScopedWorld()
		{
			GI = NewObject<UGameInstance>(GEngine);
			GI->AddToRoot();
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("Demo05_TestWorld"));
			FWorldContext& Ctx = GEngine->CreateNewWorldContext(EWorldType::Game);
			Ctx.OwningGameInstance = GI;
			Ctx.SetCurrentWorld(World);
			World->SetGameInstance(GI);
			FURL URL;
			if (AWorldSettings* WS = World->GetWorldSettings()) { WS->DefaultGameMode = AComboCombatGameMode::StaticClass(); }
			World->InitializeActorsForPlay(URL);
			World->SetGameMode(URL);
			GM = World->GetAuthGameMode<AComboCombatGameMode>();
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
	FDemo05ComboBufferAndInterruptTest,
	"UEGASTutorial.Demo05.ComboBufferAndInterrupt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo05ComboBufferAndInterruptTest::RunTest(const FString& Parameters)
{
	Demo05TestHelper::FScopedWorld Env;
	if (!Env.World) { return false; }

	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AComboPlayerCharacter* Player = Env.World->SpawnActor<AComboPlayerCharacter>(AComboPlayerCharacter::StaticClass(), FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, P);
	AComboEnemyCharacter* Enemy = Env.World->SpawnActor<AComboEnemyCharacter>(AComboEnemyCharacter::StaticClass(), FVector(120.f, 0.f, 100.f), FRotator(0.f, 180.f, 0.f), P);

	// 1. Start Combo Step 1
	TestTrue(TEXT("Combo Step 1 started"), Player->RequestMeleeComboInput());
	TestEqual(TEXT("CurrentComboStep == 1"), Player->GetCurrentComboStep(), 1);
	TestTrue(TEXT("Player owns State.Attacking"), Player->GetAbilitySystemComponent()->HasMatchingGameplayTag(Demo05Tags::State_Attacking));

	// 2. Buffer next attack BEFORE combo window opens
	TestTrue(TEXT("Attack input buffered during windup"), Player->RequestMeleeComboInput());
	TestTrue(TEXT("HasBufferedAttack == true"), Player->HasBufferedAttack());

	// 3. Trigger Step 1 HitFrame -> deals 20 dmg AND opens ComboWindow -> consumes buffer -> auto-advances to Step 2!
	UGA_ComboMelee* ComboGA = Player->GetActiveComboAbilityInstance();
	TestNotNull(TEXT("Active Combo GA found"), ComboGA);
	if (!ComboGA || !ComboGA->GetActivePhaseTask()) { return false; }

	ComboGA->GetActivePhaseTask()->TriggerHitFrameNow();
	TestEqual(TEXT("Step 1 dealt 20 dmg (140 -> 120)"), Enemy->GetAttributeSet()->GetHealth(), 120.f);
	TestEqual(TEXT("Buffered input auto-advanced to Combo Step 2"), Player->GetCurrentComboStep(), 2);
	TestFalse(TEXT("Buffer cleared after consumption"), Player->HasBufferedAttack());

	// 4. Trigger Step 2 HitFrame (30 dmg -> 90 HP), ComboWindow opens; now press Attack directly to enter Step 3
	ComboGA->GetActivePhaseTask()->TriggerHitFrameNow();
	TestEqual(TEXT("Step 2 dealt 30 dmg (120 -> 90)"), Enemy->GetAttributeSet()->GetHealth(), 90.f);
	TestTrue(TEXT("State.ComboWindow open after Step 2 hit"), Player->GetAbilitySystemComponent()->HasMatchingGameplayTag(Demo05Tags::State_ComboWindow));

	// Start enemy attack so we can prove Step 3 Finisher interrupts it via Event.Combat.HitReact!
	TestTrue(TEXT("Enemy started melee attack"), Enemy->TryActivateSkillByTag(Demo05Tags::Ability_Combat_Melee));
	TestTrue(TEXT("Enemy owns State.Attacking"), Enemy->GetAbilitySystemComponent()->HasMatchingGameplayTag(Demo05Tags::State_Attacking));

	// Advance to Step 3 and trigger Finisher hit (50 dmg -> 40 HP + Event.Combat.HitReact!)
	TestTrue(TEXT("Advance event entered Step 3"), Player->RequestMeleeComboInput());
	TestEqual(TEXT("CurrentComboStep == 3"), Player->GetCurrentComboStep(), 3);
	ComboGA->GetActivePhaseTask()->TriggerHitFrameNow();

	TestEqual(TEXT("Step 3 Finisher dealt 50 dmg (90 -> 40)"), Enemy->GetAttributeSet()->GetHealth(), 40.f);
	TestTrue(TEXT("Enemy interrupted with State.HitStun via GameplayEvent"), Enemy->GetAbilitySystemComponent()->HasMatchingGameplayTag(Demo05Tags::State_HitStun));
	TestFalse(TEXT("Enemy active attack cancelled by HitReact"), Enemy->GetAbilitySystemComponent()->HasMatchingGameplayTag(Demo05Tags::State_Attacking));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDemo05DodgeCancelBranchVictoryTest,
	"UEGASTutorial.Demo05.DodgeCancelBranchVictory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemo05DodgeCancelBranchVictoryTest::RunTest(const FString& Parameters)
{
	Demo05TestHelper::FScopedWorld Env;
	if (!Env.World || !Env.GM) { return false; }

	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AComboPlayerCharacter* Player = Env.World->SpawnActor<AComboPlayerCharacter>(AComboPlayerCharacter::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, P);
	UAbilitySystemComponent* PASC = Player->GetAbilitySystemComponent();

	// HeavyBranch requires State.ComboWindow -> blocked outside combo
	TestFalse(TEXT("HeavyBranch rejected outside ComboWindow"), Player->TryActivateSkillByTag(Demo05Tags::Ability_Combat_HeavyBranch));

	// Start Combo -> open window -> HeavyBranch activates & cancels Melee Combo
	TestTrue(TEXT("Start Combo"), Player->RequestMeleeComboInput());
	Player->GetActiveComboAbilityInstance()->GetActivePhaseTask()->TriggerHitFrameNow();
	TestTrue(TEXT("HeavyBranch succeeds during State.ComboWindow"), Player->TryActivateSkillByTag(Demo05Tags::Ability_Combat_HeavyBranch));

	// Start Combo again -> Dodge cancels Melee Combo & grants State.Invulnerable (blocks incoming damage!)
	TestTrue(TEXT("Restart Combo"), Player->RequestMeleeComboInput());
	TestTrue(TEXT("Dodge cancels active Combo"), Player->TryActivateSkillByTag(Demo05Tags::Ability_Combat_Dodge));
	TestFalse(TEXT("Melee Combo cancelled by Dodge"), PASC->HasMatchingGameplayTag(Demo05Tags::State_Attacking));
	TestTrue(TEXT("Player has State.Invulnerable"), PASC->HasMatchingGameplayTag(Demo05Tags::State_Invulnerable));

	const float HPBefore = Player->GetAttributeSet()->GetHealth();
	FGameplayEffectContextHandle Ctx = PASC->MakeEffectContext();
	FGameplayEffectSpecHandle DmgSpec = PASC->MakeOutgoingSpec(UGE_ComboDamage::StaticClass(), 1.f, Ctx);
	DmgSpec.Data->SetSetByCallerMagnitude(Demo05Tags::Data_Damage, 50.f);
	PASC->ApplyGameplayEffectSpecToSelf(*DmgSpec.Data.Get());
	TestEqual(TEXT("Invulnerable player took 0 damage"), Player->GetAttributeSet()->GetHealth(), HPBefore);

	// Defeat all 3 Bruisers -> Victory
	for (TActorIterator<AComboEnemyCharacter> It(Env.World); It; ++It)
	{
		FGameplayEffectSpecHandle KillSpec = PASC->MakeOutgoingSpec(UGE_ComboDamage::StaticClass(), 1.f, Ctx);
		KillSpec.Data->SetSetByCallerMagnitude(Demo05Tags::Data_Damage, 300.f);
		PASC->ApplyGameplayEffectSpecToTarget(*KillSpec.Data.Get(), (*It)->GetAbilitySystemComponent());
	}
	TestEqual(TEXT("MatchState == Victory"), static_cast<uint8>(Env.GM->GetMatchState()), static_cast<uint8>(EDemo05MatchState::Victory));
	return true;
}

#endif
