#include "Core/ElementalGameMode.h"
#include "Characters/ElementalEnemyCharacter.h"
#include "Characters/ElementalPlayerCharacter.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "UI/ElementalHUD.h"

AElementalGameMode::AElementalGameMode()
{
	DefaultPawnClass = AElementalPlayerCharacter::StaticClass();
	HUDClass = AElementalHUD::StaticClass();
}

void AElementalGameMode::BeginPlay()
{
	Super::BeginPlay();
	MatchState = EDemo06MatchState::InProgress;
	EnsureEnemies();
	AddCombatLogEntry(FString::Printf(TEXT("[MATCH] Trigger Melt/Overload/Superconduct to defeat %d Golems!"), TotalEnemies));
}

void AElementalGameMode::EnsureEnemies()
{
	TrackedEnemies.Empty();
	UWorld* W = GetWorld();
	if (!W) { return; }

	int32 Idx = 1;
	for (TActorIterator<AElementalEnemyCharacter> It(W); It; ++It)
	{
		if (IsValid(*It)) { (*It)->SetEnemyIndex(Idx++); TrackedEnemies.Add(*It); }
	}
	if (TrackedEnemies.Num() == 0)
	{
		const TArray<FVector> Spawns = { FVector(450.f, -240.f, 100.f), FVector(560.f, -80.f, 100.f), FVector(560.f, 80.f, 100.f), FVector(450.f, 240.f, 100.f) };
		for (int32 i = 0; i < Spawns.Num(); ++i)
		{
			FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			if (AElementalEnemyCharacter* E = W->SpawnActor<AElementalEnemyCharacter>(AElementalEnemyCharacter::StaticClass(), Spawns[i], FRotator(0.f, 180.f, 0.f), P))
			{
				E->SetEnemyIndex(i + 1);
				TrackedEnemies.Add(E);
			}
		}
	}
	TotalEnemies = TrackedEnemies.Num();
	AliveEnemies = TotalEnemies;
}

void AElementalGameMode::NotifyCharacterDied(AElementalCharacterBase* DeadChar)
{
	if (!DeadChar || MatchState != EDemo06MatchState::InProgress) { return; }
	if (DeadChar->IsA<AElementalPlayerCharacter>()) { MatchState = EDemo06MatchState::Defeat; return; }

	int32 Alive = 0;
	for (const auto& Ptr : TrackedEnemies) { if (Ptr.IsValid() && !Ptr->IsDead()) { Alive++; } }
	AliveEnemies = Alive;
	if (TotalEnemies > 0 && AliveEnemies <= 0)
	{
		MatchState = EDemo06MatchState::Victory;
		AddCombatLogEntry(TEXT("[MATCH] VICTORY! Elemental squad annihilated!"));
	}
}

void AElementalGameMode::AddCombatLogEntry(const FString& Entry)
{
	CombatLog.Add(Entry);
	if (CombatLog.Num() > 7) { CombatLog.RemoveAt(0, CombatLog.Num() - 7); }
}

void AElementalGameMode::RestartCombat()
{
	if (UWorld* W = GetWorld()) { UGameplayStatics::OpenLevel(W, FName(*UGameplayStatics::GetCurrentLevelName(W, true))); }
}
