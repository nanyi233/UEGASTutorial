#include "Core/RPGGameMode.h"
#include "Characters/RPGEnemyCharacter.h"
#include "Characters/RPGPlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "UI/RPGHUD.h"

ARPGGameMode::ARPGGameMode()
{
	DefaultPawnClass = ARPGPlayerCharacter::StaticClass();
	HUDClass = ARPGHUD::StaticClass();
}

void ARPGGameMode::BeginPlay()
{
	Super::BeginPlay();
	MatchState = EDemo04MatchState::InProgress;
	SpawnWave(1);
}

void ARPGGameMode::SpawnWave(int32 WaveNumber)
{
	UWorld* W = GetWorld();
	if (!W) { return; }

	CurrentWave = WaveNumber;
	WaveEnemies.Empty();

	auto SpawnOne = [&](const FVector& Loc, int32 Lv, float HP, float ATK, float Armor, float XP, const FString& Name, const FLinearColor& Col)
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (ARPGEnemyCharacter* E = W->SpawnActor<ARPGEnemyCharacter>(ARPGEnemyCharacter::StaticClass(), Loc, FRotator(0.f, 180.f, 0.f), P))
		{
			E->ConfigureStats(Lv, HP, ATK, Armor, XP, Name, Col);
			WaveEnemies.Add(E);
		}
	};

	if (WaveNumber == 1)
	{
		SpawnOne(FVector(520.f, -240.f, 100.f), 1, 65.f, 12.f, 10.f, 65.f, TEXT("Lv1 Scout A"), FLinearColor(0.85f, 0.35f, 0.25f, 1.f));
		SpawnOne(FVector(520.f, 240.f, 100.f), 1, 65.f, 12.f, 10.f, 65.f, TEXT("Lv1 Scout B"), FLinearColor(0.85f, 0.35f, 0.25f, 1.f));
	}
	else if (WaveNumber == 2)
	{
		SpawnOne(FVector(620.f, -260.f, 100.f), 2, 115.f, 18.f, 30.f, 110.f, TEXT("Lv2 Knight A"), FLinearColor(0.8f, 0.2f, 0.45f, 1.f));
		SpawnOne(FVector(620.f, 260.f, 100.f), 2, 115.f, 18.f, 30.f, 110.f, TEXT("Lv2 Knight B"), FLinearColor(0.8f, 0.2f, 0.45f, 1.f));
	}
	else
	{
		SpawnOne(FVector(720.f, 0.f, 100.f), 3, 210.f, 26.f, 45.f, 180.f, TEXT("Lv3 Elite Champion"), FLinearColor(0.65f, 0.12f, 0.85f, 1.f));
	}

	AliveEnemies = WaveEnemies.Num();
	AddCombatLogEntry(FString::Printf(TEXT("[WAVE %d/%d] %d enemy(s) entered the arena!"), CurrentWave, TotalWaves, AliveEnemies));
}

void ARPGGameMode::NotifyCharacterDied(ARPGCharacterBase* DeadChar)
{
	if (!DeadChar || MatchState != EDemo04MatchState::InProgress) { return; }

	if (DeadChar->IsA<ARPGPlayerCharacter>())
	{
		MatchState = EDemo04MatchState::Defeat;
		AddCombatLogEntry(TEXT("[MATCH] DEFEAT! Press R to retry."));
		return;
	}

	int32 Alive = 0;
	for (const auto& Ptr : WaveEnemies) { if (Ptr.IsValid() && !Ptr->IsDead()) { Alive++; } }
	AliveEnemies = Alive;

	if (AliveEnemies <= 0)
	{
		if (CurrentWave < TotalWaves)
		{
			SpawnWave(CurrentWave + 1);
		}
		else
		{
			MatchState = EDemo04MatchState::Victory;
			AddCombatLogEntry(TEXT("[MATCH] VICTORY! All 3 RPG Waves conquered!"));
		}
	}
}

void ARPGGameMode::AddCombatLogEntry(const FString& Entry)
{
	CombatLog.Add(Entry);
	if (CombatLog.Num() > 7) { CombatLog.RemoveAt(0, CombatLog.Num() - 7); }
}

void ARPGGameMode::RestartCombat()
{
	if (UWorld* W = GetWorld()) { UGameplayStatics::OpenLevel(W, FName(*UGameplayStatics::GetCurrentLevelName(W, true))); }
}
