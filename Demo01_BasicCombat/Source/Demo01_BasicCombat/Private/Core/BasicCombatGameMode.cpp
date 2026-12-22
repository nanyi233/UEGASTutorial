#include "Core/BasicCombatGameMode.h"
#include "Characters/BasicCombatEnemyCharacter.h"
#include "Characters/BasicCombatPlayerCharacter.h"
#include "Core/BasicCombatPlayerController.h"
#include "Demo01_BasicCombat.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "UI/BasicCombatHUD.h"

ABasicCombatGameMode::ABasicCombatGameMode()
{
	DefaultPawnClass = ABasicCombatPlayerCharacter::StaticClass();
	PlayerControllerClass = ABasicCombatPlayerController::StaticClass();
	HUDClass = ABasicCombatHUD::StaticClass();
	EnemyClass = ABasicCombatEnemyCharacter::StaticClass();
}

void ABasicCombatGameMode::BeginPlay()
{
	Super::BeginPlay();

	CombatMatchState = EBasicCombatMatchState::InProgress;
	EnsureArenaEnemies();
	AddCombatLogEntry(FString::Printf(TEXT("[MATCH] Combat started! Defeat all %d enemies."), TotalEnemies));
}

void ABasicCombatGameMode::EnsureArenaEnemies()
{
	TrackedEnemies.Empty();
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	int32 ExistingIndex = 1;
	for (TActorIterator<ABasicCombatEnemyCharacter> It(World); It; ++It)
	{
		ABasicCombatEnemyCharacter* Enemy = *It;
		if (IsValid(Enemy))
		{
			Enemy->SetEnemyIndex(ExistingIndex++);
			TrackedEnemies.Add(Enemy);
		}
	}

	if (TrackedEnemies.Num() == 0 && EnemyClass)
	{
		const TArray<FVector> DefaultOffsets = {
			FVector(650.f, -320.f, 100.f),
			FVector(780.f, 0.f, 100.f),
			FVector(650.f, 320.f, 100.f)
		};

		for (int32 i = 0; i < DefaultEnemyCount; ++i)
		{
			const FVector SpawnLoc = DefaultOffsets.IsValidIndex(i)
				? DefaultOffsets[i]
				: FVector(650.f + i * 160.f, (i - 1) * 260.f, 100.f);

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

			if (ABasicCombatEnemyCharacter* Spawned = World->SpawnActor<ABasicCombatEnemyCharacter>(EnemyClass, SpawnLoc, FRotator(0.f, 180.f, 0.f), Params))
			{
				Spawned->SetEnemyIndex(i + 1);
				TrackedEnemies.Add(Spawned);
			}
		}
	}

	TotalEnemies = TrackedEnemies.Num();
	AliveEnemies = TotalEnemies;
}

void ABasicCombatGameMode::RegisterEnemy(ABasicCombatEnemyCharacter* Enemy)
{
	if (!Enemy)
	{
		return;
	}

	if (!TrackedEnemies.Contains(Enemy))
	{
		TrackedEnemies.Add(Enemy);
		TotalEnemies = TrackedEnemies.Num();
		if (!Enemy->IsDead())
		{
			AliveEnemies++;
		}
	}
}

void ABasicCombatGameMode::NotifyCharacterDied(ABasicCombatCharacterBase* DeadCharacter)
{
	if (!DeadCharacter || CombatMatchState != EBasicCombatMatchState::InProgress)
	{
		return;
	}

	if (DeadCharacter->IsA<ABasicCombatPlayerCharacter>())
	{
		CombatMatchState = EBasicCombatMatchState::Defeat;
		AddCombatLogEntry(TEXT("[MATCH] DEFEAT! Player fell in combat. Press R to restart."));
		UE_LOG(LogDemo01GAS, Log, TEXT("[Match] Defeat triggered"));
		return;
	}

	int32 Remaining = 0;
	for (const TWeakObjectPtr<ABasicCombatEnemyCharacter>& EnemyPtr : TrackedEnemies)
	{
		if (EnemyPtr.IsValid() && !EnemyPtr->IsDead())
		{
			Remaining++;
		}
	}
	AliveEnemies = Remaining;

	if (TotalEnemies > 0 && AliveEnemies <= 0)
	{
		CombatMatchState = EBasicCombatMatchState::Victory;
		AddCombatLogEntry(TEXT("[MATCH] VICTORY! All enemies defeated! Press R to play again."));
		UE_LOG(LogDemo01GAS, Log, TEXT("[Match] Victory triggered"));
	}
}

void ABasicCombatGameMode::AddCombatLogEntry(const FString& Entry)
{
	CombatLog.Add(Entry);
	constexpr int32 MaxLogEntries = 7;
	if (CombatLog.Num() > MaxLogEntries)
	{
		CombatLog.RemoveAt(0, CombatLog.Num() - MaxLogEntries);
	}
}

void ABasicCombatGameMode::RestartCombat()
{
	if (UWorld* World = GetWorld())
	{
		const FName CurrentLevelName(*UGameplayStatics::GetCurrentLevelName(World, true));
		UGameplayStatics::OpenLevel(World, CurrentLevelName);
	}
}
