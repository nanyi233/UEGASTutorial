#include "Core/BuffDebuffGameMode.h"
#include "Characters/BuffDebuffEnemyCharacter.h"
#include "Characters/BuffDebuffPlayerCharacter.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "UI/BuffDebuffHUD.h"

ABuffDebuffGameMode::ABuffDebuffGameMode()
{
	DefaultPawnClass = ABuffDebuffPlayerCharacter::StaticClass();
	HUDClass = ABuffDebuffHUD::StaticClass();
}

void ABuffDebuffGameMode::BeginPlay()
{
	Super::BeginPlay();
	MatchState = EDemo03MatchState::InProgress;
	EnsureEnemies();
	AddCombatLogEntry(FString::Printf(TEXT("[MATCH] Stack Poison, Slow, Shield & Cleanse to defeat %d Wardens!"), TotalEnemies));
}

void ABuffDebuffGameMode::EnsureEnemies()
{
	TrackedEnemies.Empty();
	UWorld* W = GetWorld();
	if (!W) { return; }

	int32 Idx = 1;
	for (TActorIterator<ABuffDebuffEnemyCharacter> It(W); It; ++It)
	{
		if (IsValid(*It)) { (*It)->SetEnemyIndex(Idx++); TrackedEnemies.Add(*It); }
	}

	if (TrackedEnemies.Num() == 0)
	{
		const TArray<FVector> Spawns = { FVector(520.f, -340.f, 100.f), FVector(680.f, 0.f, 100.f), FVector(520.f, 340.f, 100.f) };
		for (int32 i = 0; i < Spawns.Num(); ++i)
		{
			FActorSpawnParameters P;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			if (ABuffDebuffEnemyCharacter* E = W->SpawnActor<ABuffDebuffEnemyCharacter>(ABuffDebuffEnemyCharacter::StaticClass(), Spawns[i], FRotator(0.f, 180.f, 0.f), P))
			{
				E->SetEnemyIndex(i + 1);
				TrackedEnemies.Add(E);
			}
		}
	}
	TotalEnemies = TrackedEnemies.Num();
	AliveEnemies = TotalEnemies;
}

void ABuffDebuffGameMode::NotifyCharacterDied(ABuffDebuffCharacterBase* DeadChar)
{
	if (!DeadChar || MatchState != EDemo03MatchState::InProgress) { return; }
	if (DeadChar->IsA<ABuffDebuffPlayerCharacter>())
	{
		MatchState = EDemo03MatchState::Defeat;
		AddCombatLogEntry(TEXT("[MATCH] DEFEAT! Press R to retry."));
		return;
	}
	int32 Alive = 0;
	for (const auto& Ptr : TrackedEnemies) { if (Ptr.IsValid() && !Ptr->IsDead()) { Alive++; } }
	AliveEnemies = Alive;
	if (TotalEnemies > 0 && AliveEnemies <= 0)
	{
		MatchState = EDemo03MatchState::Victory;
		AddCombatLogEntry(TEXT("[MATCH] VICTORY! All Venom Wardens defeated!"));
	}
}

void ABuffDebuffGameMode::AddCombatLogEntry(const FString& Entry)
{
	CombatLog.Add(Entry);
	if (CombatLog.Num() > 7) { CombatLog.RemoveAt(0, CombatLog.Num() - 7); }
}

void ABuffDebuffGameMode::RestartCombat()
{
	if (UWorld* W = GetWorld()) { UGameplayStatics::OpenLevel(W, FName(*UGameplayStatics::GetCurrentLevelName(W, true))); }
}
