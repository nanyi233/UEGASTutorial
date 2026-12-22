#include "Core/CostCooldownGameMode.h"
#include "Characters/CostCooldownEnemyCharacter.h"
#include "Characters/CostCooldownPlayerCharacter.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "UI/CostCooldownHUD.h"

ACostCooldownGameMode::ACostCooldownGameMode()
{
	DefaultPawnClass = ACostCooldownPlayerCharacter::StaticClass();
	HUDClass = ACostCooldownHUD::StaticClass();
}

void ACostCooldownGameMode::BeginPlay()
{
	Super::BeginPlay();
	MatchState = EDemo02MatchState::InProgress;
	EnsureEnemies();
	AddCombatLogEntry(FString::Printf(TEXT("[MATCH] Manage Mana/Stamina & Cooldowns to defeat %d Guards!"), TotalEnemies));
}

void ACostCooldownGameMode::EnsureEnemies()
{
	TrackedEnemies.Empty();
	UWorld* World = GetWorld();
	if (!World) { return; }

	int32 Index = 1;
	for (TActorIterator<ACostCooldownEnemyCharacter> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			(*It)->SetEnemyIndex(Index++);
			TrackedEnemies.Add(*It);
		}
	}

	if (TrackedEnemies.Num() == 0)
	{
		const TArray<FVector> Spawns = {
			FVector(550.f, -380.f, 100.f),
			FVector(700.f, -130.f, 100.f),
			FVector(700.f, 130.f, 100.f),
			FVector(550.f, 380.f, 100.f)
		};
		for (int32 i = 0; i < Spawns.Num(); ++i)
		{
			FActorSpawnParameters P;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			if (ACostCooldownEnemyCharacter* E = World->SpawnActor<ACostCooldownEnemyCharacter>(ACostCooldownEnemyCharacter::StaticClass(), Spawns[i], FRotator(0.f, 180.f, 0.f), P))
			{
				E->SetEnemyIndex(i + 1);
				TrackedEnemies.Add(E);
			}
		}
	}

	TotalEnemies = TrackedEnemies.Num();
	AliveEnemies = TotalEnemies;
}

void ACostCooldownGameMode::NotifyCharacterDied(ACostCooldownCharacterBase* DeadChar)
{
	if (!DeadChar || MatchState != EDemo02MatchState::InProgress) { return; }

	if (DeadChar->IsA<ACostCooldownPlayerCharacter>())
	{
		MatchState = EDemo02MatchState::Defeat;
		AddCombatLogEntry(TEXT("[MATCH] DEFEAT! Press R to retry."));
		return;
	}

	int32 Alive = 0;
	for (const auto& Ptr : TrackedEnemies)
	{
		if (Ptr.IsValid() && !Ptr->IsDead()) { Alive++; }
	}
	AliveEnemies = Alive;

	if (TotalEnemies > 0 && AliveEnemies <= 0)
	{
		MatchState = EDemo02MatchState::Victory;
		AddCombatLogEntry(TEXT("[MATCH] VICTORY! All Guards defeated! Press R to restart."));
	}
}

void ACostCooldownGameMode::AddCombatLogEntry(const FString& Entry)
{
	CombatLog.Add(Entry);
	if (CombatLog.Num() > 7) { CombatLog.RemoveAt(0, CombatLog.Num() - 7); }
}

void ACostCooldownGameMode::RestartCombat()
{
	if (UWorld* World = GetWorld())
	{
		UGameplayStatics::OpenLevel(World, FName(*UGameplayStatics::GetCurrentLevelName(World, true)));
	}
}
